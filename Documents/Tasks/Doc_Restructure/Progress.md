# Doc_Restructure · 文档体系结构化改建 — Progress

Last-Modified: 2026-12-01T13:00:00+08:00

## 已完成

- **D1** 分支 `dev` 重命名为 `fish_experiment`。
- **D2** `Project_Rules.md` → `Rules/{Scope,Layout_Naming,Code,Build,Assets,Art_Interaction,Testing,Repository_Git,Documentation}.md`，
  共 9 份 79 条规则；新增 `Rules/ChangesLog.md`（CS-2026-12-01-01）。
- **D3** `Design_*.md` → `Design/{World,Characters,Story,Gameplay,Art,Technical}.md`；
  Technical 新增 §11 接口契约，修正顶点布局（56 字节）与性能预算口径；
  新增 `Design/ChangesLog.md`（CS-2026-12-01-02）。
- **D4** `Agent_Mem.md` → `Archives/Agent_Memory.md`（轮次简报，首条即本轮）；
  新增 `Archives/Decisions.md`（D-2026-12-01-01…09）。
- **D5** `Dev_Plan.md` → `Tasks/Scene_Visual_Pass/{Plan,Report}.md`；新建 `Tasks/Doc_Restructure/`；
  新增根 `AGENTS.md`；重写 `Documents/README.md` 为索引 + Feature/Task 状态表。
- **D6** 漂移修正与全仓引用更新（`Documents/ChangesLog.md` CS-2026-12-01-03…05）。

## 验证

- `UnitTests` 实跑：`PASSED: 103  FAILED: 0`（旧 `README.md`/`Test_Plan.md`/`Tools/README.md` 仍写 93/93，已修正）。
- 全仓 `grep` 旧路径（`Project_Rules`、`Agent_Mem`、`Design_*`、`Dev_Plan`）无残留引用。
- R-DOC-011 五项检查：见同目录 `Report.md`。

## 未做/后续

- 不在本轮修改任何代码与资产；`Components/`、`Tools/`、`Resources/` 零改动。
- `Resources/README.md` 与 `Tools/README.md` 只做路径/基线修正，不做结构改造。
