# Rules ChangesLog

Last-Modified: 2026-12-01T12:00:00+08:00

本文件管理 `Documents/Rules/` 内所有规则文件；最新在最上方。

## 2026-12-01T12:00:00+08:00 · CS-2026-12-01-01
- 类型：Rule / 文档体系迁移
- 对象：R-SCOPE-001…004、R-LAYOUT-001…002、R-NAME-001…006、R-CODE-001…009、R-BUILD-001…007、R-ASSET-001…008、R-ART-001…008、R-TEST-001…008、R-GIT-001…006、R-DOC-001…012
- 变更：`Documents/Project_Rules.md`（单文件 12 章）拆分为 `Documents/Rules/` 下 9 个域文件，并为每条规则分配稳定 ID 与 `（MUST/SHOULD）` 级别、补“验证：”字段；新增 `Documentation.md`（R-DOC-001…012，源自参考仓库 Just-DataInspector `Code_Review` 分支并裁剪）。
- 修正（同 ID 内）：
  1. 原 §7 存在两个 `5.` 编号，重排为 R-ASSET-005/006；
  2. 原 §8.1“内部渲染 `480×270`、整数倍放大 + 黑边”与实现不符，改为 R-ART-001 的“3D 目标跟随窗口客户区、UI 逻辑坐标 480×270、按 16:9 铺满仅单方向留边”（依据 `RenderDevice::CreateInternalTargets` / `UpdateLetterbox`）；
  3. 原 §9.6 与 §11.2“每阶段在 `Agent_Mem.md` 记录”改为写 ChangesLog + 轮次简报（R-DOC-001 / R-DOC-006）；
  4. 原 §11 的“多 Agent 协作规范”拆为 R-DOC-012（接手与交接）+ R-CODE-003（分层）+ `AGENTS.md` §1；
  5. 原 §12 验收清单迁入 R-TEST-008。
- 新增（借鉴参考仓库）：
  - R-CODE-009 布局与几何来源唯一（适配本项目即时模式 UI）；
  - R-TEST-005 行为变化必须附可复核断言；
  - R-TEST-007 动画与姿态必须捕获中间态（对应 `OffscreenTest --pose`）；
  - R-DOC-001…012 全套文档台账与对账规则。
- 原因：规则单文件混装且无稳定 ID，无法被引用、无法对账；`Agent_Mem.md` 同时承载状态/历史/契约导致漂移（已发现测试基线 93 与 103 并存、渲染分辨率描述过期）。
- 影响文件：`Documents/Rules/*.md`（新增 9 个 + 本日志）、`Documents/Project_Rules.md`（删除）、`AGENTS.md`、`Documents/README.md`。
- 验证：逐条对照原 `Project_Rules.md` §1–§12，无条款丢失（§11 见上文拆分映射）；原文用 `git log --all -- Documents/Project_Rules.md` 定位后用 `git show <hash>^:Documents/Project_Rules.md` 核对；R-ART-001 依据 `Render_Device.cpp:1758-1785` 与 `Shared_Types.hpp:14-23`；R-ASSET-005 依据 `Render_Device.cpp:1078-1091`（顶点 56 字节布局）。
- 取代/关联：D-2026-12-01-01。
