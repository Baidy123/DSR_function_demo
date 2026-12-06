# 文档规范（Rules · Documentation）

Last-Modified: 2026-12-06T10:10:00+08:00

范围：`Documents/` 的结构、索引、ChangesLog、任务分级与生命周期、轮次简报、每轮对账。

本文件的规则源自参考仓库 Just-DataInspector 的 `Code_Review` 分支文档体系，
按本项目形态（单人 + 单 Agent、即时模式 UI、单产物 Demo）裁剪。

## R-DOC-001（MUST）每次提交 / 每轮收口必须同步文档

按顺序完成：

1. 更新受影响的 `Documents/Design_Features/*.md` 或 `Documents/Rules/*.md`，只保留最新有效内容；
2. 在对应的 `ChangesLog.md` **顶部**写入带时间戳、原因、验证的条目：
   规则变更写 `Rules/ChangesLog.md`，Feature/行为变更写 `Design_Features/ChangesLog.md`，
   跨两类时用同一个 Change Set ID 两边同写；**不再有根级 ChangesLog**；
3. 更新 `Documents/README.md` 的 Feature/Task 状态与当前重点；
4. 行为变化附测试/检查结果（见 `Rules/Testing.md`）；
5. 大任务同步 `Documents/Tasks/<Task>/Plan.md`、`Progress.md`、`Report.md`。

“一轮”= 一次提交或一次自主任务的阶段收口，不是每条聊天消息。

## R-DOC-002（MUST）只保留最新有效内容

- `Design_Features/` 与 `Rules/` 不保留历史版本；正文描述“现在是什么”。
- 历史原因、旧值、推翻关系写入 ChangesLog，不在正文里堆叠。
- 被删除/取代的条目不留正文；在 ChangesLog 记录“被取代/删除”，并用 `~~删除线~~` 或
  “已被 R-XXX-00N 取代”标注。

## R-DOC-003（MUST）ChangesLog 条目 schema

```text
## 2026-12-01T12:00:00+08:00 · CS-2026-12-01-01
- 类型：Rule / Design / 文档结构 / 修复
- 对象：R-... / F-... / D-...
- 变更：...
- 原因：...
- 影响文件：...
- 验证：...
- 取代/关联：D-... / CS-...
```

- 时间戳统一 `YYYY-MM-DDTHH:MM:SS+08:00`，最新在最上方。
- 文件头 `Last-Modified` 必须与对应 ChangesLog 条目时间戳一致。
- 一次跨文件夹变更使用同一个 Change Set ID。
- 新增/删除/弃用文件也要记录；ChangesLog 不记录自身。

## R-DOC-004（MUST）README 是索引，不是第二份规格

- `Documents/README.md` 只做：目录地图、Feature/Task 状态摘要、当前重点、阅读顺序、历史索引。
- 详细行为以 `Design_Features/` 与 `Rules/` 为准；冲突时立即修正 README，不扩大 README。
- Feature 状态统一 `planned / in_progress / implemented / verified / deprecated`；
  Task 状态统一 `planned / active / done / blocked`。

## R-DOC-005（MUST）任务分级

必须建 `Documents/Tasks/<Task>/`（Plan → Progress → Report）的条件，满足任一条：

- 预计超过一轮；
- 跨两个以上 Feature 或 Rule 领域（如同时改 `Render` 与 `Game`）；
- 涉及架构、性能、数据语义；
- 需要多阶段验证；
- 需要多个 Agent 协作。

小任务不建 Task 文件夹，但必须完成 R-DOC-001 的 1–4 项。

## R-DOC-006（MUST）Agent_Memory 是工作轮简报

- `Documents/Archives/Agent_Memory.md` 只记录**多轮工作的简报**，不定义需求或规则。
- 每条固定格式：

```text
## YYYY-MM-DDTHH:MM:SS+08:00 · 轮次标题
作者：<Agent 模型名称>
- 本轮做了什么（1–3 条）
- 验证/结果（可选）
- 遗留/下一步（可选）
```

- 最新记录在最上方；每条必须有作者署名（实际执行该轮的 Agent 模型名），不得匿名。
- 具体功能/规则细节写 `Design_Features/` + ChangesLog，不复制到 Agent_Memory。

## R-DOC-007（MUST）新工作轮开始时清理旧任务文档

- `Tasks/` 下的 Plan / Progress / Report 只代表**当前仍在进行**的大任务。
- 下一轮工作开始时检查 `Tasks/`：已完成/过时的任务整目录删除；同名任务重做时先删旧目录再重建。
- 不移动到归档目录、不复制进新任务；旧内容只用 Git 历史查看：

```powershell
git log -- Documents/Tasks/<Task>
git show <commit>:Documents/Tasks/<Task>/Report.md
```

## R-DOC-008（MUST）完成任务后保留到下一轮再清理

- 任务完成时，最终 Plan / Progress / Report 保留在 `Tasks/<Task>/`，作为该轮交付的一部分。
- 不建 `Archives/Completed_Tasks/` 之类的堆积目录。
- `Documents/README.md` 的 Task 表只列 active 任务，已完成未清理的可一句话带过。

## R-DOC-009（MUST）多 Feature 变更必须先建任务再实施

- 一次工作涉及两个及以上 Feature（或跨 `Render`/`Game`/`World` 的改动）时，
  必须先建立 `Tasks/<Task>/{Plan,Progress,Report}`，按 Feature 划节点后再改代码。
- 不得只改代码、只在报告里口头说“完成”。
- 发现“已完成”的 Feature 状态与代码不符时，必须回退该状态并重新开任务。

## R-DOC-010（MUST）用户输入后必须回写并同步 ChangesLog

- 每次用户完成一次需求/交互输入后，先总结其中对 Feature / Rule 的变更点，再改对应文档。
- Feature / Rule 文档修改必须在同一提交内更新所属 `ChangesLog.md`。
- `Last-Modified` 必须等于该文档在 ChangesLog 中最新条目的时间戳。
- 回写顺序：用户输入 → Feature/Rule 最新内容 → ChangesLog（新条目在最上方）→ README / Tasks。

## R-DOC-011（MUST）每轮收口必须做文档一致性检查

逐项核对，发现冲突先修文档再提交：

1. **状态一致**：`Documents/README.md` 的 Feature/Task 状态与该文件内“状态：”一致；
2. **引用真实**：文档里引用的命令、文件、类、宏必须真实存在
   （命令以 `Tools/README.md` 与 `Tools/*/Src` 为唯一来源；常量以源码 `constexpr` 为唯一来源）；
3. **无残留描述**：不得描述已删除的文件、类、字段、开关、基线数字；
4. **时间戳对齐**：改动过的 `Design_Features/`、`Rules/` 文件头 `Last-Modified` 等于其 ChangesLog 最新条目时间戳；
5. **正文干净**：无未展开的转义序列、无失效相对路径、无复制粘贴断行、无重复编号。

无法判定（代码与文档谁对）时按 `AGENTS.md` §2 报告冲突并等待用户裁决，不得擅自选边。

## R-DOC-012（MUST）接手与交接

1. 接手工作第一步：读 `AGENTS.md` → `Documents/README.md` 状态表 → 相关 `Rules/` 与 `Design_Features/`
   → `git log --oneline -5` 与 `git status`。
2. `Archives/Agent_Memory.md` 只在需要了解“上一轮做了什么”时按时间倒序浏览，不作为规范依据。
3. 接口变更（函数签名、资源名、场景 ID、资产格式、顶点布局）必须写入
   `Documents/Design_Features/Technical.md` 的“接口契约”，不能只写在简报里。
4. 未经用户明确要求不删除他人阶段成果；必须替换时先登记原因。

验证：每轮收口按 R-DOC-011 五项逐条核对，结果写入 ChangesLog 的“验证”字段。
