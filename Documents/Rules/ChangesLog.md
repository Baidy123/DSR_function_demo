# Rules ChangesLog

Last-Modified: 2026-12-07T12:00:00+08:00

本文件管理 `Documents/Rules/` 内所有规则文件；最新在最上方。
本日志同时承接原 `Documents/ChangesLog.md` 中与文档结构 / 任务流程相关的条目（该文件已移除）。

## 2026-12-07T12:00:00+08:00 · CS-2026-12-07-01
- 类型：Rule / UI 对齐、碰撞体积、相机可见性
- 对象：R-ART-002（补充）、R-ART-009（新增）、R-ART-010（新增）、R-TEST-003
- 变更：
  1. R-ART-002 增加“任何时刻角色都必须可见”：机位被遮挡要自动拉近 / 换方位 / 抬高，
     不允许把角色丢在画面外，也不允许把相机塞进实体内部。
  2. 新增 R-ART-009：带图标状态块的宽度先由内容算出、内容双轴居中；
     自绘准星必须关于中心像素格严格对称且全部用整数坐标。
  3. 新增 R-ART-010：实体碰撞盒必须由网格包围盒推导（乘缩放、带朝向），
     禁止把旋转件投影成 AABB；门扇碰撞必须与开合动画联动；
     玩家碰撞按身高判定而不是半径球形。
  4. R-TEST-003 工具分工补 `--combat` / `--phys`，并规定“看得见但不好截图”的
     物理/相机行为优先补 `--phys` 断言。
- 原因：用户实机反馈——准星中心点看起来歪、金钱 UI 的文字压住边框、
  任务指引浮在酒馆角落的杂物上、不开门就能走出酒馆、上车点有一圈空气墙、
  角色走到场景角落时相机完全看不到人。这些都是缺少成文约束导致的反复回归。
- 影响文件：`Rules/{Art_Interaction,Testing}.md`、`Components/{Game,World}/**`、
  `Tools/OffscreenTest/**`、本日志。
- 验证：`--phys` 8 / 8；`UnitTests` 103 / 103；`--flow` 25 / 25；`--combat` 6 / 6；
  `--mouse 720 405` 准星放大截图四条臂与中心点严格对称；
  `--scene bar --stage 4` 指引改落在酒吧出口门；`--stage 4` 截图 HUD 四块内容居中。
- 取代/关联：`Design_Features/ChangesLog.md` 的 CS-2026-12-07-01（同一 Change Set）。

## 2026-12-06T17:40:00+08:00 · CS-2026-12-06-03
- 类型：Rule / 启动体积与交互可见性
- 对象：R-ART-007（关联）、R-CODE-007、R-TEST-005
- 变更：
  1. R-CODE-007 补充：初始化阶段的重活（着色器编译、资源解析）必须可分解，
     不允许在窗口已显示时同步阻塞几秒；不能拆分的部分应放到后台线程或放在首帧之前。
  2. R-ART-007 补充：系统鼠标指针只在场景操作时隐藏，任何带菜单/面板的状态
     都必须可见（“提示 + 反馈”同样适用于指针本身）。
  3. R-TEST-005 补充：启动类改动要看日志里的实测时间戳（`Boot screen shown at N ms`），
     不能只凭截图为“能打开加载界面”。
- 原因：启动黑屏 6 s、标题菜单无鼠标两项都是“可感知的体验缺陷”，需要写进规则避免回退。
- 影响文件：`Rules/{Code,Art_Interaction,Testing}.md`、`Documents/Design_Features/**`。
- 验证：启动日志 `Boot screen shown at ≈450 ms`；`--flow`/`--combat`/`--meshaudit` 全通。
- 取代/关联：CS-2026-12-06-02。

## 2026-12-06T14:30:00+08:00 · CS-2026-12-06-02
- 类型：Rule / 资产结构与内置流程
- 对象：R-ASSET-004、R-ASSET-005、R-BUILD-002、R-BUILD-005
- 变更：
  1. R-ASSET-004 由“三处来源”扩为四处：网格 `.fcm`（一模型一文件、按类别分目录）与
     材质 `.fmat`（一材质一文件）拆开；图案仍在着色器里。
  2. R-ASSET-005 补充“材质参数以 `Resources/Materials/*.fmat` 为唯一来源”，
     验证方式改为 `--meshaudit` 的材质审计。
  3. R-BUILD-005 改为“`Resources.rc` 是资产清单”：网格 ID 从 1、材质从 1001 连续编号，
     `Main_Entry` 按序号连续读取。
  4. R-BUILD-002 的资源登记要求扩到 `.fmat`。
- 原因：资产按类型分文件后，清单与加载流程必须同步改为序号式，否则新增模型要改 C++ 资源名列表。
- 影响文件：`Rules/{Assets,Build}.md`、`Resources/Resources.rc`、`Makefile`、`Components/Main/Src/Main_Entry.cpp`。
- 验证：`make release TARGET_FILE_NAME=TargetDev` 零警告；`--meshaudit` 72/72 + 材质 PASS；
  `Makefile` 资源依赖已改为 `Resources/Meshes/*/*.fcm` 与 `Resources/Materials/*.fmat`。
- 取代/关联：CS-2026-12-06-01。

## 2026-12-06T10:10:00+08:00 · CS-2026-12-06-01
- 类型：Rule / 文档结构与日志合并
- 对象：R-DOC-001、R-DOC-003、R-DOC-004、R-DOC-011、R-LAYOUT-001、R-NAME-001、R-ASSET-003、R-ASSET-007、R-TEST-004、R-TEST-005、R-TEST-006、R-ART-008
- 变更：
  1. **ChangesLog 只保留两份**：删除根级 `Documents/ChangesLog.md`，其条目按性质并入本文件与
     `Design_Features/ChangesLog.md`；R-DOC-001 / R-DOC-003 的“三选一”改为“两份，按 Rule/Feature 归类”；
  2. `Documents/Design/` → `Documents/Design_Features/`（R-LAYOUT-001 目录树、R-DOC 各处引用同步）；
  3. 删除 `Documents/Test_Plan.md`：工具用法归 `Tools/README.md`，测试覆盖与验收清单归
     `Design_Features/Technical.md` §12；R-TEST-004/005/006 与 R-ART-008 的引用改为指向这两处；
  4. `Documents/场景剧本.docx` → `Documents/Archives/Scene_Script.md`：原始设定改为纯文本入库，
     R-NAME-001 的“中文文件名例外”随之取消，R-ASSET-003 的“docx 例外”改为“仓库内不再有 docx”，
     R-ASSET-007 的文档路径示例同步；
  5. R-DOC-004 明确 `Documents/README.md` 是唯一索引（不含 ChangesLog 职责）。
- 原因：三份台账职责重叠，维护成本高且容易漏记；`Test_Plan.md` 与 `Tools/README.md`、`Rules/Testing.md`
  内容重复，属于旧文档体系残留；二进制 docx 无法检索，与“文档可 diff”的目标冲突。
- 影响文件：`Documents/Rules/*.md`、`Documents/Design_Features/**`、`Documents/Archives/Scene_Script.md`、
  `AGENTS.md`、`Documents/README.md`、`Tools/README.md`、根 `README.md`、本日志。
- 验证：全仓 `grep` 无 `Test_Plan`、`Documents/ChangesLog.md`、`Documents/Design/`、`场景剧本.docx` 残留引用；
  两份 ChangesLog 的 `Last-Modified` 与最新条目时间戳一致（R-DOC-011 第 4 项）。
- 取代/关联：`Design_Features/ChangesLog.md` 的 CS-2026-12-06-01。

## 2026-12-02T10:20:00+08:00 · CS-2026-12-02-02（迁移自根级 ChangesLog）
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-007、R-DOC-008、F-CORE-003、F-REND-004、F-WORLD-004、F-GAME-007
- 变更：
  1. 按 R-DOC-007 删除上一轮的 `Tasks/Scene_Polish/`（历史用 `git show` 查阅）；
  2. 新增 `Tasks/Boot_And_Model_Fix/{Plan,Progress,Report}.md`；
  3. `Documents/README.md` 补 4 个 Feature，Task 表改为本轮，当前重点更新；
  4. 测试相关新增 §3.3 网格整体性（`--meshaudit`）与 §3.4 启动加载/目标指引截图；
  5. `Archives/Decisions.md` 追加 D-2026-12-02-01…03；`Archives/Agent_Memory.md` 追加本轮简报。
- 原因：本轮跨 `Render` / `Game` / `World` / `Tools` 四个域，按 R-DOC-005/R-DOC-009 必须建任务。
- 验证：`--meshaudit` 72/72；`UnitTests` 103；`--flow` 25；`--combat` 6。

## 2026-12-01T16:20:00+08:00 · CS-2026-12-01-08（迁移自根级 ChangesLog）
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-007、R-DOC-008、F-WORLD-003、F-GAME-006
- 变更：
  1. 按 R-DOC-007 删除上一轮已完成的 `Tasks/Doc_Restructure/`、`Tasks/Scene_Visual_Pass/`（历史用 `git show` 查阅）；
  2. 新增本轮 `Tasks/Scene_Polish/{Plan,Progress,Report}.md`；
  3. `Documents/README.md` 新增 F-WORLD-003、F-GAME-006，Task 表改为本轮任务，当前重点更新；
  4. 测试相关新增 §3.1 战斗回归（`--combat`）与 §3.2 交互动画截图（`--open`）；
  5. `Archives/Decisions.md` 追加 D-2026-12-01-10…12；`Archives/Agent_Memory.md` 追加本轮简报。
- 原因：本轮跨 `World` / `Render` / `Game` / `Tools` 四个域，按 R-DOC-005/R-DOC-009 必须建任务；
  上一轮任务已完成，必须在开新一轮时清理（R-DOC-007）。
- 验证：`UnitTests` 103 PASSED；`--flow` 25 PASSED；`--combat` 6 PASSED；
  `--open bar_door` / `--open booth_curtain` 截图三态正常；`git log -- Documents/Tasks/Doc_Restructure` 仍可考古。

## 2026-12-01T13:20:00+08:00 · CS-2026-12-01-05（迁移自根级 ChangesLog）
- 类型：文档修复 / 漂移收敛
- 对象：F-TOOL-001、F-DOC-001
- 变更：
  1. 测试基线由 `93/93` 修正为 `103/103`（`README.md` §5、测试文档 §2、`Tools/README.md` §2）；
     依据是实跑 `Tools/UnitTests/Build/UnitTests.exe` 输出 `PASSED: 103 FAILED: 0`。
  2. 根 `README.md` §7 分支表更新为 `fish_experiment`（原 `fish-dev`／`dev`），并补“历史分支只作参考”。
  3. 根 `README.md` §8“文档”改为指向 `AGENTS.md` 与 `Documents/README.md`，删除旧 `Project_Rules`／`Agent_Mem` 引用。
  4. `Tools/README.md` §5 的同步义务补上 `Documents/Design_Features/*.md` 与 ChangesLog（R-TEST-004）。
- 原因：R-DOC-011 第 2、3 项检查发现基线数字与文档引用不一致（旧路径与旧数字并存）。
- 验证：`Tools/UnitTests/Build/UnitTests.exe` → `PASSED: 103  FAILED: 0`；
  全仓 `grep` 无 `93/93`、无 `Project_Rules.md`／`Dev_Plan.md`／`Design_*.md` 引用。

## 2026-12-01T13:00:00+08:00 · CS-2026-12-01-04（迁移自根级 ChangesLog）
- 类型：文档结构 / 任务生命周期
- 对象：R-DOC-005、R-DOC-007、R-DOC-008、R-DOC-009
- 变更：
  1. 新增 `Documents/Tasks/Doc_Restructure/{Plan,Progress,Report}.md`（文档体系改建任务）；
  2. 已完成的 `Documents/Dev_Plan.md` 迁入 `Documents/Tasks/Scene_Visual_Pass/Plan.md`，
     并补 `Report.md`（M0–M7 结果、证据、残留）；
  3. `Documents/README.md` §6 建立 Task 状态表（`planned / active / done / blocked`）。
- 原因：`Dev_Plan.md` 已交付却仍以“待做”口吻留在仓库文档区，与 `Agent_Mem.md` 的阶段日志重复。
- 验证：`git log --follow Documents/Tasks/Scene_Visual_Pass/Plan.md` 可追到 `Dev_Plan.md` 历史。

## 2026-12-01T12:40:00+08:00 · CS-2026-12-01-03（迁移自根级 ChangesLog）
- 类型：文档结构 / Agent 入口与记忆降级
- 对象：F-DOC-001、R-DOC-004、R-DOC-006、R-DOC-012、D-2026-12-01-01/02
- 变更：
  1. 新增仓库根 `AGENTS.md`：阅读顺序、优先级链、每轮文档义务、任务分级、构建与验证入口、文档目录；
  2. `Documents/Agent_Mem.md` 降级为 `Documents/Archives/Agent_Memory.md`（工作轮简报，最新在上，作者署名）；
     其“当前状态/下一步”并入 `Documents/README.md` §5–§7，“接口契约”并入 `Design_Features/Technical.md` §11；
  3. 新增 `Documents/Archives/Decisions.md`（D-2026-12-01-01…09）；
  4. `Documents/README.md` 重写为“目录结构 + 阅读顺序 + 规则索引 + 设计索引 + Feature 状态表 +
     Task 状态表 + 当前重点 + 历史索引 + 维护规则”。
- 原因：仓库内原本没有任何 Agent 入口文件；`Agent_Mem.md` 同时承载状态/历史/契约，已出现内容漂移。
- 验证：README 内所有相对路径与文件均存在。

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
