#include <cstdio>
#include "pump_alternator.hpp"
static int bad = 0;
#define CHECK(c) do { if (!(c)) { ++bad; std::printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
struct Rig {
    PumpAlternator c{{}}; uint32_t t = 0; bool f0 = false, f1 = false, valid = true;
    PumpAlternator::Outputs o{};
    void at(float level, uint32_t ms = 1000) { t += ms; o = c.update({level, valid, {f0, f1}}, t); }
    bool runs(bool a, bool b) const { return o.run[0] == a && o.run[1] == b; }
};
int main() {
    { Rig r; r.at(50); CHECK(r.runs(0, 0)); r.at(60); CHECK(r.runs(1, 0)); r.at(30); CHECK(r.runs(1, 0));  // hysteresis
      r.at(20); CHECK(r.runs(0, 0)); r.at(61); CHECK(r.runs(0, 0));  // stagger also applies between cycles
      r.at(61, 2000); CHECK(r.runs(0, 1)); r.at(19); r.at(61, 70000); CHECK(r.runs(1, 0)); }
    { Rig r; r.at(85); CHECK(r.runs(1, 0)); r.at(85, 4999); CHECK(r.runs(1, 0)); r.at(85, 1); CHECK(r.runs(1, 1));  // staggered
      r.at(70); CHECK(r.runs(1, 1)); r.at(20); CHECK(r.runs(0, 0)); }
    { Rig r; r.at(65); r.f0 = true; r.at(65, 6000); CHECK(r.runs(0, 1));  // failover
      r.f1 = true; r.at(65); CHECK(r.runs(0, 0) && r.o.noPump); }
    { Rig r; r.f1 = true; r.at(65); r.at(20); r.at(65); CHECK(r.runs(0, 0));  // must rest
      r.at(95); CHECK(r.runs(0, 0)); r.at(95, 5000); CHECK(r.runs(1, 0) && r.o.highAlarm); }
    { Rig r; r.at(65); r.valid = false; r.at(0); CHECK(r.runs(0, 0) && r.o.sensorAlarm && !r.o.highAlarm); }
    std::puts(bad ? "FAILED" : "all passed");
    return bad != 0;
}
