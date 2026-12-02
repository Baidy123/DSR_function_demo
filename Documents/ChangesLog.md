# Documents ChangesLog

Last-Modified: 2026-12-02T12:10:00+08:00

本文件管理 `Documents/` 根级文档（`README.md`、`ChangesLog.md`、`Test_Plan.md`、
`Tasks/`、`Archives/`）与仓库根 `AGENTS.md` 的变更；`Rules/` 与 `Design/` 各自有独立 ChangesLog。
最新在最上方。

## 2026-12-02T12:10:00+08:00 · CS-2026-12-02-04
- 类型：文档同步 / 提交前收尾
- 对象：F-WORLD-004、F-GAME-007、F-REND-002
- 变更：
  1. `Tasks/Boot_And_Model_Fix/Progress.md` 新增 B7「收尾复核」，记录提交前截图复查后追加的 5 处修正；
  2. `Tasks/Boot_And_Model_Fix/Report.md` 的指引表把「街道 → 车」改为「街道 → 酒吧门口」；
  3. `Documents/README.md` 当前重点与服务描述同步（本轮不需要新增 Feature）。
- 原因：按 R-DOC-011 在提交前逐张复查截图，发现观感与指引各有一批问题，修完后必须回写任务文档。
- 影响文件：`Documents/Tasks/Boot_And_Model_Fix/{Progress,Report}.md`、`Documents/README.md`、本文件。
- 验证：`--meshaudit` 72/72；`--flow` 25/25；`--combat` 6/6；`UnitTests` 103/103。
- 取代/关联：CS-2026-12-02-02、Design `CS-2026-12-02-03`。

## 2026-12-02T10:20:00+08:00 · CS-2026-12-02-02
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-007、R-DOC-008、F-CORE-003、F-REND-004、F-WORLD-004、F-GAME-007
- 变更：
  1. 按 R-DOC-007 删除上一轮的 `Tasks/Scene_Polish/`（历史用 `git show` 查阅）；
  2. 新增 `Tasks/Boot_And_Model_Fix/{Plan,Progress,Report}.md`；
  3. `Documents/README.md` 补 4 个 Feature，Task 表改为本轮，当前重点更新；
  4. `Test_Plan.md` 新增 §3.3 网格整体性（`--meshaudit`）与 §3.4 启动加载/目标指引截图；
  5. `Archives/Decisions.md` 追加 D-2026-12-02-01…03；`Archives/Agent_Memory.md` 追加本轮简报。
- 原因：本轮跨 `Render` / `Game` / `World` / `Tools` 四个域，按 R-DOC-005/R-DOC-009 必须建任务。
- 影响文件：`Documents/Tasks/**`、`Documents/README.md`、`Documents/Test_Plan.md`、
  `Documents/Archives/{Decisions,Agent_Memory}.md`、本文件。
- 验证：`--meshaudit` 72/72；`UnitTests` 103；`--flow` 25；`--combat` 6。

## 2026-12-01T16:20:00+08:00 · CS-2026-12-01-08
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-007、R-DOC-008、F-WORLD-003、F-GAME-006
- 变更：
  1. 按 R-DOC-007 删除上一轮已完成的 `Tasks/Doc_Restructure/`、`Tasks/Scene_Visual_Pass/`（历史用 `git show` 查阅）；
  2. 新增本轮 `Tasks/Scene_Polish/{Plan,Progress,Report}.md`；
  3. `Documents/README.md` 新增 F-WORLD-003、F-GAME-006，Task 表改为本轮任务，当前重点更新；
  4. `Documents/Test_Plan.md` 新增 §3.1 战斗回归（`--combat`）与 §3.2 交互动画截图（`--open`）；
  5. `Archives/Decisions.md` 追加 D-2026-12-01-10…12；`Archives/Agent_Memory.md` 追加本轮简报。
- 原因：本轮跨 `World` / `Render` / `Game` / `Tools` 四个域，按 R-DOC-005/R-DOC-009 必须建任务；
  上一轮任务已完成，必须在开新一轮时清理（R-DOC-007）。
- 影响文件：`Documents/Tasks/**`、`Documents/README.md`、`Documents/Test_Plan.md`、
  `Documents/Archives/{Decisions,Agent_Memory}.md`、本文件。
- 验证：`UnitTests` 103 PASSED；`--flow` 25 PASSED；`--combat` 6 PASSED；
  `--open bar_door` / `--open booth_curtain` 截图三态正常；`git log -- Documents/Tasks/Doc_Restructure` 仍可考古。

## 2026-12-01T13:20:00+08:00 · CS-2026-12-01-05
- 类型：文档修复 / 漂移收敛
- 对象：F-TOOL-001、F-DOC-001
- 变更：
  1. 测试基线由 `93/93` 修正为 `103/103`（`README.md` §5、`Documents/Test_Plan.md` §2、
     `Tools/README.md` §2）；依据是实跑 `Tools/UnitTests/Build/UnitTests.exe` 输出 `PASSED: 103 FAILED: 0`。
  2. 根 `README.md` §7 分支表更新为 `fish_experiment`（原 `fish-dev`／`dev`），并补“历史分支只作参考”。
  3. 根 `README.md` §8“文档”改为指向 `AGENTS.md` 与 `Documents/README.md`，删除旧 `Project_Rules`／`Agent_Mem` 引用。
  4. `Tools/README.md` §5 的“同步更新 `Documents/Test_Plan.md`”补上 `Documents/Design/*.md` 与 ChangesLog 义务（R-TEST-004）。
- 原因：R-DOC-011 第 2、3 项检查发现基线数字与文档引用不一致（旧路径与旧数字并存）。
- 影响文件：`README.md`、`Documents/Test_Plan.md`、`Tools/README.md`。
- 验证：`Tools/UnitTests/Build/UnitTests.exe` → `PASSED: 103  FAILED: 0`；
  全仓 `grep` 无 `93/93`、无 `Project_Rules.md`／`Dev_Plan.md`／`Design_*.md` 引用。
- 取代/关联：CS-2026-12-01-03、CS-2026-12-01-04。

## 2026-12-01T13:00:00+08:00 · CS-2026-12-01-04
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-005、R-DOC-007、R-DOC-008、R-DOC-009
- 变更：
  1. 新增 `Documents/Tasks/Doc_Restructure/{Plan,Progress,Report}.md`（本轮改建任务）；
  2. 已完成的 `Documents/Dev_Plan.md` 迁入 `Documents/Tasks/Scene_Visual_Pass/Plan.md`，
     并补 `Report.md`（M0–M7 结果、证据、残留）；
  3. `Documents/README.md` §6 建立 Task 状态表（`planned / active / done / blocked`），
     两个已完成任务标 `done` 并注明“下一轮按 R-DOC-007 清理”。
- 原因：`Dev_Plan.md` 已交付却仍以“待做”口吻留在仓库根级文档区，与 `Agent_Mem.md` 的阶段日志重复。
- 影响文件：`Documents/Tasks/**`、`Documents/Dev_Plan.md`（删除）、`Documents/README.md`。
- 验证：`git log --follow Documents/Tasks/Scene_Visual_Pass/Plan.md` 可追到 `Dev_Plan.md` 历史；
  里程碑提交哈希与 `git log --oneline` 对照一致（`51cbe9e`、`0ed47bc`、`8b559bc`、`43072d0`、`e528fff`、`61fd65d`）。
- 取代/关联：CS-2026-12-01-03。

## 2026-12-01T12:40:00+08:00 · CS-2026-12-01-03
- 类型：文档结构 / Agent 入口与记忆降级
- 对象：F-DOC-001、R-DOC-004、R-DOC-006、R-DOC-012、D-2026-12-01-01/02
- 变更：
  1. 新增仓库根 `AGENTS.md`：阅读顺序、优先级链、每轮文档义务、任务分级、构建与验证入口、文档目录；
  2. `Documents/Agent_Mem.md` 降级为 `Documents/Archives/Agent_Memory.md`（工作轮简报，最新在上，作者署名），
     其“当前状态/下一步”并入 `Documents/README.md` §5–§7，“接口契约”并入 `Design/Technical.md` §11，
     “历轮改动/阶段日志”压缩为一条阶段汇总简报；
  3. 新增 `Documents/Archives/Decisions.md`（D-2026-12-01-01…09，含文档体系、零二进制、渲染分辨率、
     16 段骨骼、OBB 碰撞、相机方案、玻璃透明队列、即时模式 UI）；
  4. `Documents/README.md` 重写为“目录结构 + 阅读顺序 + 规则索引 + 设计索引 + Feature 状态表 +
     Task 状态表 + 当前重点 + 历史索引 + 维护规则”；
  5. 新增本文件（根级 ChangesLog）。
- 原因：仓库内原本没有任何 Agent 入口文件（全仓无 `AGENTS.md`/`copilot-instructions.md`），
  入口信息只存在于本地 Agent 记忆；`Agent_Mem.md` 同时承载状态/历史/契约/命令，已出现三处 `## 2.` 重号与内容漂移。
- 影响文件：`AGENTS.md`、`Documents/README.md`、`Documents/Archives/Agent_Memory.md`、
  `Documents/Archives/Decisions.md`、`Documents/Agent_Mem.md`（删除）、本文件。
- 验证：README 内所有相对路径与文件均存在；`grep` 旧路径无残留（除历史索引表中的 `git log --all` 命令）；
  迁移映射见 `Documents/Tasks/Doc_Restructure/Report.md` “内容归属”表。
- 取代/关联：CS-2026-12-01-01、CS-2026-12-01-02。
