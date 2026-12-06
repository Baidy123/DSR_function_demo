# AGENTS — Agent 工作入口

Last-Modified: 2026-12-06T10:10:00+08:00

本文件只规定“怎么工作、先读什么、冲突时听谁的”。具体规则在 `Documents/Rules/`，
具体行为在 `Documents/Design_Features/`，任务过程在 `Documents/Tasks/`。

## 1. 阅读顺序

1. `Documents/README.md`：目录地图、Feature 状态、Task 状态、当前重点；
2. `Documents/Rules/` 中与任务相关的规则（**至少** `Documentation.md` 与 `Scope.md`）；
3. `Documents/Design_Features/` 中与任务相关的功能文件；
4. `Documents/Archives/Decisions.md` 中与任务相关的 active 决策；
5. 大任务的 `Documents/Tasks/<Task>/{Plan,Progress,Report}.md`；
6. `git log --oneline -5` 与 `git status`。

`Documents/Archives/Agent_Memory.md` 是**工作轮简报**（时间戳 + 简述 + 作者），
用于快速浏览过去几轮做了什么，不是需求或规则依据。

## 2. 优先级与冲突

```text
用户当前指令
  > 最新 active Decision
  > Rules
  > Design_Features
  > Tasks 文档
  > Archives（历史，非规范）
```

- 代码/测试与 active Feature 或 Rule 不一致：**先报告冲突**，不允许按旧文档直接改代码。
- 需求变化：先新增/更新 Decision 或 Rule，再改 Design_Features，再改代码。
- 行为变化：同一次提交更新 `Design_Features`、ChangesLog、`Documents/README.md`、测试。
- 旧规则不靠删正文来“消失”，而是在 ChangesLog 记录“被取代”，正文只保留最新有效内容。

## 3. 每轮/每次提交的文档义务

必须遵守 `Documents/Rules/Documentation.md` 的 R-DOC-001：

1. 更新受影响的 `Design_Features/*.md` 或 `Rules/*.md`，只保留最新内容；
2. 在对应 `ChangesLog.md` 顶部写入带时间戳、原因、验证的条目：
   规则/文档流程写 `Rules/ChangesLog.md`，功能/行为写 `Design_Features/ChangesLog.md`
   （跨两类用同一个 Change Set ID）；**没有根级 ChangesLog**；
3. 更新 `Documents/README.md` 的 Feature/Task 状态与当前重点；
4. 行为变化附对应测试或检查结果；
5. 大任务同步更新 Plan / Progress / Report。

“一轮”指一次提交或一次自主任务的阶段收口，不是每条聊天消息。

每轮收口必须按 R-DOC-011 做一次文档一致性检查（README 状态、引用命令是否存在、
是否有已删除文件/类的残留描述、`Last-Modified` 与 ChangesLog 是否对齐、正文是否有未展开转义）。

## 4. 任务分级

需要 `Documents/Tasks/<Task>/{Plan,Progress,Report}.md`（满足任一条）：

- 预计超过一轮；
- 跨两个以上 Feature 或 Rule 域（例如同时改 `Render` 与 `Game`）；
- 涉及架构、性能、数据语义；
- 需要多阶段验证；
- 需要多个 Agent 协作。

不需要 Task 文件夹的小修，至少也要：ChangesLog 条目、受影响的 `Design_Features`/Rule 更新、
README 状态更新、测试/检查结果。

任务完成时保留最终文档；下一轮开始时按 R-DOC-007 清理旧任务目录，历史用 `git show` 查阅。

## 5. 构建与验证入口

```powershell
make release -j4 TARGET_FILE_NAME=TargetDev   # 不覆盖正在运行的 Target.exe
make debug -j4
make -C Tools

& .\Tools\UnitTests\Build\UnitTests.exe
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --flow
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene bar --ui dialogue
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene street --pose aim
```

截图与临时文件只写 `Temp/`；默认只做针对性测试，用户明确要求时才全量（R-TEST-001）。
提交按节点拆分，未经要求不推送远端（R-GIT-004）。

## 6. 文档目录

- `Documents/Rules/`：当前有效约束（`R-*` ID）；
- `Documents/Design_Features/`：当前有效功能与行为（`F-*` ID）；
- `Documents/Tasks/`：大任务过程；
- `Documents/Archives/`：轮次简报、跨域决策、原始剧本（`Scene_Script.md`）；
- `Documents/README.md`：唯一目录索引与状态摘要；
- 测试覆盖与视觉验收清单：`Documents/Design_Features/Technical.md` §12；工具用法：`Tools/README.md`。

不要新建第二份“总规则”或“总需求”；有变化改对应文件 + ChangesLog。
