#pragma once
#include <cstdint>

/// Two-pump drain control: one pump leads, the second helps at high level,
/// the lead changes every cycle, and a failed pump is replaced at once.
class PumpAlternator {
public:
    struct Config {
        float stop = 20, start = 60, assist = 80, alarm = 90;  // level, %
        uint32_t staggerMs = 5000;    // never start both motors together
        uint32_t minRestMs = 60000;   // limits the starts per hour of each motor
    };
    struct Inputs { float level; bool levelValid; bool fault[2]; };
    struct Outputs { bool run[2]; bool highAlarm; bool noPump; bool sensorAlarm; };

    explicit PumpAlternator(Config c) : c_(c) {}

    Outputs update(const Inputs& in, uint32_t now) {
        if (!in.levelValid) {
            // Without a level, running dry and overflowing are both possible.
            // Stop and raise the alarm; a float switch should back this up in hardware.
            wanted_ = 0;
        } else if (in.level <= c_.stop) {
            if (wanted_ > 0) lead_ ^= 1;  // cycle finished: the other pump leads next
            wanted_ = 0;
        } else if (in.level >= c_.assist) {
            wanted_ = 2;
        } else if (in.level >= c_.start && wanted_ == 0) {
            wanted_ = 1;
        }

        // Hand the running places to healthy pumps, the lead first.
        bool want[2] = {false, false};
        int left = wanted_;
        for (int k = 0; k < 2 && left; ++k) {
            const int p = lead_ ^ k;
            if (!in.fault[p]) { want[p] = true; --left; }
        }
        for (int p = 0; p < 2; ++p)
            if (!want[p] && run_[p]) { run_[p] = false; stoppedAt_[p] = now; ran_[p] = true; }
        for (int k = 0; k < 2; ++k) {
            const int p = lead_ ^ k;
            if (!want[p] || run_[p]) continue;
            // A pump that must rest may start early at alarm level: overflow is worse.
            const bool rested = !ran_[p] || now - stoppedAt_[p] >= c_.minRestMs || in.level >= c_.alarm;
            const bool clear = !anyStart_ || now - lastStart_ >= c_.staggerMs;
            if (rested && clear) { run_[p] = true; lastStart_ = now; anyStart_ = true; ++starts_[p]; }
        }
        return {{run_[0], run_[1]}, in.levelValid && in.level >= c_.alarm,
                in.fault[0] && in.fault[1], !in.levelValid};
    }
    uint32_t starts(int p) const { return starts_[p]; }

private:
    Config c_;
    int lead_ = 0, wanted_ = 0;
    bool run_[2] = {}, ran_[2] = {}, anyStart_ = false;
    uint32_t stoppedAt_[2] = {}, lastStart_ = 0, starts_[2] = {};
};
