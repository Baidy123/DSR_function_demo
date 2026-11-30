# Doc_Restructure · 文档体系结构化改建 — Plan

Last-Modified: 2026-12-01T13:00:00+08:00

状态：done（见同目录 `Progress.md`、`Report.md`）。

## 目标

参考 `git.luchichick.cn/LuChiChick/Just-DataInspector` 的 `Code_Review` 分支文档体系，把本项目
“单文件规则 + 单文件记忆 + 散落设计文档” 改造成带 ID、可对账、可考古的结构：

1. 仓库根新增 `AGENTS.md` 作为唯一入口（阅读顺序 / 优先级 / 每轮义务 / 任务分级）；
2. `Project_Rules.md` 拆为 `Documents/Rules/` 域文件，每条规则带 `R-*` 稳定 ID 与 MUST/SHOULD；
3. `Design_*.md` 迁入 `Documents/Design/`，每个功能带 `F-*` ID 与状态；
4. 三层 ChangesLog（`Rules/`、`Design/`、`Documents/`）+ `Archives/Decisions.md`；
5. `Agent_Mem.md` 降级为 `Archives/Agent_Memory.md` 轮次简报，状态进 README、契约进 Technical；
6. 建立 `Tasks/` 与任务分级/清理规则，把已完成的 `Dev_Plan.md` 收口为 `Tasks/Scene_Visual_Pass/`。

## 节点

| 节点 | 内容 | 验收 |
| --- | --- | --- |
| D1 | 分支重命名 `dev` → `fish_experiment` | `git branch --show-current` |
| D2 | `Rules/` 九份域规则 + `Rules/ChangesLog.md` | 条款对照原文无丢失；原文删除 |
| D3 | `Design/` 六份 + `Design/ChangesLog.md` + Technical §11 接口契约 | 交叉引用可达；契约不丢 |
| D4 | `Archives/`（Agent_Memory 简报 + Decisions）+ `Documents/ChangesLog.md` | 首条简报即本轮 |
| D5 | `Tasks/`（Scene_Visual_Pass 收口 + 本轮任务）+ `AGENTS.md` + 新 `Documents/README.md` | 索引链接全部可达 |
| D6 | 漂移修正（测试基线、渲染分辨率、快进时长、顶点布局）与全仓引用更新 | R-DOC-011 五项检查通过 |

## 设计约束

- **不丢内容**：所有原 `Project_Rules.md`、`Agent_Mem.md` 的有效信息必须有归宿
  （规则 → `Rules/`，状态 → README，契约 → `Design/Technical.md`，历史 → 简报/ChangesLog）。
- **不改代码行为**：本轮只改文档与分支名，不动 `Components/`、`Tools/`、`Resources/`。
- **引用可解析**：文档内的相对路径与文件名必须真实存在，命令必须真实可跑（R-DOC-011）。
- 文档命名沿用本项目 ASCII 下划线风格，不引入中文文件名。

## 风险

- `Agent_Mem.md` 里有大量“踩坑记录”，直接压缩会丢失根因；处理方式是把可执行结论写进
  `Design/Technical.md`（顶点布局、自发光默认值、OBB 投影），把过程留在 Git 历史与简报。
- 规则拆分容易出现条款遗漏：逐条对照 §1–§12 并映射到 `R-*` ID，映射关系写进
  `Rules/ChangesLog.md` 的条目正文。
- 索引先行、文件后建会短暂出现死链：本轮的提交顺序固定为 规则 → 设计 → 归档 → 任务 → 索引。
