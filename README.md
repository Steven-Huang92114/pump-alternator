# pump-alternator

兩台排水泵的交替控制：輪流當主泵、高水位時一起抽、故障時自動換手。單一 C++ 標頭檔。

*Lead/lag control of two drain pumps with alternation, failover and start limits.*

## 流程

```mermaid
flowchart TD
  a{"液位訊號正常？"} -->|"否"| b["停泵並警報"]
  a -->|"是"| c{"液位？"}
  c -->|"20% 以下"| d["全停，下次換另一台當主泵"]
  c -->|"60% 以上"| e["需要 1 台"]
  c -->|"80% 以上"| f["需要 2 台"]
  e --> g{"主泵故障？"}
  f --> g
  g -->|"是"| h["改用另一台"]
  g -->|"否"| i["主泵優先"]
  h --> j{"休息夠久，且距上次啟動超過 5 秒？"}
  i --> j
  j -->|"是"| k["啟動"]
  j -->|"否"| l["等待"]
```

20% 到 60% 之間維持原狀，避免泵頻繁啟停。

## 設計重點

- **交替**：每個循環換主泵，讓兩台磨損接近。
- **錯開啟動**：兩台間隔 5 秒，避免啟動電流疊加。
- **啟動間隔**：每台停機後休息 60 秒，防止馬達過熱。水位到 90% 時不等，因為溢流的後果更嚴重。
- **液位計失效**：停泵並警報。實際設備應另外用浮球開關做硬體備援。

## 模擬 12 小時

第 4 小時暴雨，第 8 小時一號泵故障：

```
first 8 h (both healthy): pump 1 7 starts 2.08 h, pump 2 5 starts 1.98 h
after 12 h (pump 1 failed at 8 h): pump 1 2.08 h, pump 2 3.50 h, peak level 80 %
```

```sh
cmake -B build && cmake --build build && ./build/tests && ./build/demo
```

只在模擬中驗證，水量與抽水速度為假設值。
