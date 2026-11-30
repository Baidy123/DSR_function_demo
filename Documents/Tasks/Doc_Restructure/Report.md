# Doc_Restructure · 文档体系结构化改建 — Report

Last-Modified: 2026-12-01T13:00:00+08:00

## 结果

文档体系改建完成，结构从“单文件规则 + 单文件记忆 + 散落设计文档”变为：

```text
AGENTS.md                        入口：阅读顺序 / 优先级 / 每轮义务 / 任务分级
Documents/
  README.md                      唯一索引 + Feature/Task 状态 + 当前重点 + 历史索引
  ChangesLog.md                  根级文档（索引/任务/归档）变更流水
  Rules/         9 份规则 + ChangesLog.md          （R-SCOPE/LAYOUT/NAME/CODE/BUILD/ASSET/ART/TEST/GIT/DOC）
  Design/        6 份设计 + ChangesLog.md          （World/Characters/Story/Gameplay/Art/Technical）
  Tasks/         Doc_Restructure/、Scene_Visual_Pass/{Plan,Report}.md
  Archives/      Agent_Memory.md（轮次简报）、Decisions.md
  Test_Plan.md   工具用法、用例覆盖、验收清单
```

## 提交节点

| 节点 | 提交标题 |
| --- | --- |
| D2 | `docs(rules): Project_Rules 拆分为 Rules/ 域文件并引入 R-* 编号` |
| D3 | `docs(design): 设计文档迁入 Documents/Design 并引入 Feature 状态与接口契约` |
| D4 | `docs(archive): Agent_Mem 降级为轮次简报，新增 Decisions 与根级 ChangesLog` |
| D5 | `docs(tasks): 建立 Tasks 分级与任务文档，Dev_Plan 收口为 Scene_Visual_Pass` |
| D6 | `docs(index): 新增 AGENTS.md 入口与 Documents 索引，修正漂移引用与基线` |

## 内容归属（原文件信息去向）

| 原位置 | 新位置 |
| --- | --- |
| `Project_Rules.md` §1–§2 | `Rules/Scope.md`（R-SCOPE-001…004） |
| §3–§4 | `Rules/Layout_Naming.md`（R-LAYOUT/R-NAME） |
| §5 | `Rules/Code.md`（R-CODE-001…009） |
| §6 | `Rules/Build.md`（R-BUILD-001…007） |
| §7 | `Rules/Assets.md`（R-ASSET-001…008） |
| §8 | `Rules/Art_Interaction.md`（R-ART-001…008） |
| §9 | `Rules/Testing.md`（R-TEST-001…008） |
| §10 | `Rules/Repository_Git.md`（R-GIT-001…006） |
| §11 | `Rules/Documentation.md` R-DOC-012 + `Rules/Code.md` R-CODE-003 + `AGENTS.md` §1 |
| §12 | `Rules/Testing.md` R-TEST-008 |
| `Agent_Mem.md` §1 当前状态 | `Documents/README.md` §5 Feature 状态 / §6 当前重点 |
| §2 历轮改动 | `Archives/Agent_Memory.md` 轮次简报 |
| §3 下一步 | `Documents/README.md` §6 当前重点 |
| §4 已知问题 | `Design/Technical.md` §10 |
| §5 接口契约 | `Design/Technical.md` §11 |
| §6 阶段日志 | `Archives/Agent_Memory.md` 阶段汇总条目 |
| §7 常用命令 | `AGENTS.md` §5、`Rules/Build.md`、`Rules/Testing.md` |

## R-DOC-011 一致性检查

1. **状态一致**：`Documents/README.md` 的 21 个 Feature 状态与各 `Design/*.md` 顶部状态表一致；
   Task 表只列 active，`Scene_Visual_Pass` 标 done 并注明待清理。
2. **引用真实**：所有相对路径指向本轮真实创建的文件；命令取自 `Tools/README.md`
   （`make -C Tools`、`UnitTests.exe`、`OffscreenTest.exe --flow/--scene/--ui/--pose`）；
   常量取自源码（`SKIP_HOLD_TIME = 0.4f`、`UI_WIDTH/HEIGHT = 480/270`、`INTERNAL_* = 720/405`）。
   检查中发现旧记忆里的 `--walk`、`--px/--pz` 参数并不存在，已按 `OffscreenTest_Main.cpp`
   的解析改为 `--player <x> <z>`、`--frames <n>`、`--choice`、`--meshes`。
3. **无残留描述**：全仓无 `Project_Rules.md`、`Agent_Mem.md`（根级）、`Design_*`、`Dev_Plan.md` 的失效引用。
4. **时间戳对齐**：CS-2026-12-01-01 → `Rules/*` 12:00；CS-…-02 → `Design/*` 12:20；
   CS-…-03 → `Archives/*`、`Documents/README.md`、`AGENTS.md` 12:40；CS-…-04 → `Tasks/*` 13:00；
   CS-…-05 → 根 `README.md`、`Test_Plan.md`、`Tools/README.md` 13:20。
5. **正文干净**：Markdown 表格与代码块闭合；无未展开转义；无重复编号。

## 残留

- `Scene_Visual_Pass` 任务目录按 R-DOC-007 应在**下一轮**开始时删除，本轮保留。
- 文档内仍存在“迁移前阶段”的压缩描述，细则只能从 Git 历史查阅（有意为之）。
- `Documents/场景剧本.docx` 是唯一中文名与二进制文件，保持只读不改名。
