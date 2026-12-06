# Agent Memory

Last-Modified: 2026-12-07T12:00:00+08:00

> 工作轮简报日志，**非规范文件**。最新记录在最上方。
> 需求见 `../Design_Features/`，规则见 `../Rules/`；历史详情见各 ChangesLog 与 Git 提交。
> 每条格式：时间戳 + 轮次标题 + 作者（实际执行 Agent 模型名）+ 1–3 条简述。
> 本文件由旧 `Documents/Agent_Mem.md` 降级而来（R-DOC-006）：状态并入 `../README.md`，
> 接口契约并入 `../Design_Features/Technical.md` §11，历轮改动细节见 `../Design_Features/ChangesLog.md` 与 Git 历史。

## 2026-12-07T12:00:00+08:00 · UI 居中、指引落点、真实碰撞、相机避让、分场景音频
作者：DeepSeek-V4.1-Flash

- 准星：旧实现左臂 `[x-6,x-2)`、右臂 `[x+3,x+7)`（中点 x+0.5）却把中心点画在 `x`，
  再加上 `py-0.5` 这种半像素坐标，缩放后就是“中间的点歪了”。改为整数像素格布局：
  中心 1×1 格 + 四向 2 格空隙 + 4 格臂，关于中心格严格镜像。
- HUD：金钱/弹药/医疗包/武器槽的框宽是硬编码，文字左对齐 ⇒ 右留白 2 px、文字从 6 px 起，
  看上去“金币数字压在 UI 上”。新增 `TagContentWidth` / `DrawTag`，宽度先算内容再定框、双轴居中。
- 指引：`ObjectiveWorldPosition` 只认识街道坐标，在酒吧内也返回街道的车/门口，
  所以标浮在酒馆角落的杂物上。改为**按场景分表**（酒吧内 → 出口门、街道 → 车、铁港 → 货物区），
  并让标永不消失（相机背后按前向/右向点积推方向 → 夹到安全区边缘 → 画四向实心 箭头）。
- 碰撞：`CollisionWorld` 重写为有向盒 + 句柄式可开关；道具碰撞盒改由网格包围盒推导
  （不再把 OBB 投影成 AABB，那就是车旁那圈空气墙）；门扇注册碰撞体并在开度 < 0.35 时
  生效；玩家判定按 1.7 m 身高，不再像 0.56 m 高的小球黐着吧台/桌沿/集装箱穿透。
- 相机：区域机位遇到遮挡时原来直接把相机塞进箱体。改为四档搜索
  （拉近 → 绕角色换方位 → 抬高俯视 → 头顶）加候选点“在实体内”检查，
  并在生效时把注视点收到角色身上；修正量单独平滑，不动区域机位的混合状态。
  先试“换方位”而不是直接抬到俯视：俯视会让箱顶占满画面，观感像换了个镜头。
- 音频：原先全程一段 BGM、所有交互共用一声 `DOOR`。新增 `RenderMusic` 三套编排
  （酒吧爵士/街道雨夜/铁港工业）与 `DOOR_OPEN` / `ROLLER` / `CURTAIN` 三种交互音。
- 工具：新增 `--phys`（8 条断言：门扇挡人、开门可过、车身中心挡人、无空气墙、
  开阔处角色在画面内且无遮挡、箱后角色仍在画面内且无遮挡）与 `--mouse`
  （隐藏窗口收不到 WM_MOUSEMOVE，准星要手动定位）。
- 验证：Release 零警告；`UnitTests` 103、`--flow` 25、`--combat` 6、`--phys` 8 全过。
  截图核对：`--mouse 720 405` 准星对称、HUD 四块居中、`--scene bar --stage 4` 指引落在出口门、
  `--scene harbor --player 8.6 0.6` 机位切到侧后方且角色与两个敌人都可见。

## 2026-12-06T17:40:00+08:00 · 启动不再黑屏、持枪姿态与开火表现、鼠标指针
作者：DeepSeek-V4.1-Flash

- 启动：实测 `RenderDevice::Initialize` 单是编译场景着色器就要 6 s，这正是黑屏时长。
  改为「窗口先隐藏 → 设备就绪 → Show 并立即画加载界面（≈0.45 s）」，
  同时把场景着色器丢到后台线程编译，与网格/角色/音频并行；`Shutdown` 里 join 线程。
- 持枪：根因是武器几何沿 +Z、手臂沿 -Y，少补 90° 时一抬臂枪口就朝天。
  新增 `Pose::weaponPitch`（默认 π/2）与 `weaponOffset`，瞄准/走/跑/待机各自反算俯仰；
  瞄准改成双手托枪、左臂真正靠近枪身。
- 开火：新增枪口焰（拉长闪光 + 火星 + 硝烟）与抛壳粒子；敌人开火也有枪口闪光；
  后坐力驱动手臂回弹。
- 鼠标：`WM_SETCURSOR` 原来无条件隐藏指针，标题菜单看不到鼠标。
  新增 `Window::SetCursorVisible`，由 `GameApp::WantsSystemCursor()` 每帧同步（只有 PLAYING 隐藏）。
- 工具：`OffscreenTest` 新增 `--yaw`（固定朝向，侧面看枪）与 `--fire`（开火后拍枪口焰）。
- 验证：Release 零警告；`UnitTests` 103；`--flow` 25；`--combat` 6；`--meshaudit` 72/72 + 材质 PASS。

## 2026-12-06T14:30:00+08:00 · 资产拆分：一模型一文件 + 材质文本化
作者：DeepSeek-V4.1-Flash

- 把 4 个大 `.fcm`（72 个模型）拆成 `Meshes/{Bar,Street,Harbor,Misc,Fixtures}/PROP_*.fcm`，
  一个文件一个模型整体；`Resources.rc` 改为连续数字 ID 清单（网格 1–72、材质 1001–1013），
  `Main_Entry` 按序号连续读取，代码不再维护资源名列表。
- 新增 `Resources/Materials/*.fmat`（13 个）作为材质唯一来源；`Render_Materials` 解析后由
  `RenderDevice::SetMaterialTable` 上传到 b2 常量缓冲，着色器 `GetSurface` 改为查表；
  材质名/别名统一在 `ResolveMaterialIndex`，`.fcm` 解析与审计共用。
- `--meshaudit` 增加材质审计；删除旧 `Props/` 目录后 `--meshaudit` 仍为 72/72 + 13 材质 PASS。
- 验证：Release 零警告；`UnitTests` 103、`--flow` 25、`--combat` 6；改 `wood.fmat` 后截图差异 92032 字节。

## 2026-12-06T10:10:00+08:00 · 文档结构精简：双日志 + 剧本转文本
作者：DeepSeek-V4.1-Flash

- 删除根级 `Documents/ChangesLog.md`，条目按 Rule / Feature 归入 `Rules/ChangesLog.md` 与
  `Design_Features/ChangesLog.md`；`Design/` 更名为 `Design_Features/`。
- 删除 `Documents/Test_Plan.md`：工具用法归 `Tools/README.md`，测试覆盖与视觉验收清单并入
  `Design_Features/Technical.md` §12（新增 F-TOOL-001）。
- `场景剧本.docx` 转为 `Archives/Scene_Script.md`（873 行，逐段对应，未删节）；仓库不再有中文文件名与二进制文档。
- 验证：全仓 `grep` 无 `Test_Plan` / `Documents/ChangesLog.md` / `Documents/Design/` / `场景剧本.docx` 残留引用。

## 2026-12-02T10:20:00+08:00 · 启动加载 + 模型整体性 + 目标指引
作者：DeepSeek-V4.1-Flash

- 新增 `OffscreenTest --meshaudit`：按包围盒连通性 + 落地检查全部 `.fcm`，首轮 24 项失败。
- 重写车辆（旧车身只有 2.08 m，引擎盖/后备箱盖悬在车外）、三个纸箱（半尺寸当全尺寸导致悬空）、
  集装箱/货架/酒柜/收银机/吊扇/售货机等；审计从 24 项失败归零。
- 橱窗后建 1.6 m 深真实内景（吧台/酒架/酒保/吊灯 + 两盏暖光），点光源上限 8 → 12。
- 启动改为分帧初始化 + 终端风格加载界面；删除主菜单底部无意义文案。
- 修指引：上车指车、铁港撤退指出口、战斗阶段指最近敌人。
- 验证：Release 零警告；`--combat` 6/6、`--flow` 25/25、`UnitTests` 103/103、`--meshaudit` 72/72。

## 2026-12-01T16:20:00+08:00 · 场景建模补全 + 门帘动画 + 弹道修正
作者：DeepSeek-V4.1-Flash

- 先跑一遍 `--flow` 与三场景截图审计：发现门洞只有写死的木板、大美卡座只有一片孤墙却提示“掀开门帘”、
  橱窗时而白板时而全黑、集装箱端门共面闪烁、鼠标抬高时子弹飞向天空。
- 补模型：门框改纯框 + 栏杆，街道雨棚补前檐/侧挡，橱窗换镀膜玻璃并在着色器里给它菲涅尔 alpha；
  酒吧东侧卡座围成三面包厢（隔断/门楣/压条/踢脚/帘杆）；集装箱端门外移消除共面。
- 加动画：`GameRenderer` 新增单位门扇与门帘网格、开合插值与绘制，`GameApp` 在进出酒吧/离开仓库/
  掀帘时触发；`OffscreenTest` 新增 `--open`。
- 修弹道：瞄准落点收回 1.6–15 m 且永不上天，子弹俯仰限制 ±6°，准星压身时吸附胸口；
  新增 `--combat` 6 项回归。
- 验证：Release 零警告；`UnitTests` 103/103；`--flow` 25/25；`--combat` 6/6。

## 2026-12-01T12:40:00+08:00 · 文档体系结构化改建
作者：DeepSeek-V4.1-Flash

- 参考 Just-DataInspector `Code_Review` 分支，建立 `AGENTS.md` 入口 + `Documents/{Rules,Design,Tasks,Archives}` 结构；
  `Project_Rules.md` 拆为 9 个域规则文件并分配 `R-*` 稳定 ID，`Design_*.md` 迁入 `Design/` 并补 `F-*` 状态表。
- 引入 ChangesLog 三件套（`Rules/`、`Design/`、`Documents/`）、`Archives/Decisions.md` 决策索引与 `Tasks/` 任务分级；
  `Agent_Mem.md` 降级为本简报，接口契约迁入 `Design/Technical.md` §11，状态并入 `Documents/README.md`。
- 验证：`UnitTests` 实跑 103 PASSED；修正四处漂移（测试基线 93→103、渲染分辨率 480×270 口径、快进 0.8→0.4 s、顶点 44→56 字节）。
  分支由 `dev` 重命名为 `fish_experiment`。

## 2026-11-20T21:00:00+08:00 · 迁移前阶段汇总（阶段 1–7）
作者：DeepSeek-V4.1-Flash（迁移整理：压缩自旧 `Agent_Mem.md` §2 与阶段日志）

- 阶段 1–2：2D 像素 Demo（68/68 + 25/25）→ 清理二进制美术，改为纯程序化资产。
- 阶段 3–4：3D 重写（数学/网格/场景/角色/剧情/UI），修复 UI 深度裁剪与剧情事件缺失（93/93 + 25/25）。
- 阶段 5–7：文档按 3D 现状重写；UI 高清化、相机跟随、OBB 碰撞修正、16 段骨骼与动画；
  材质与图案系统、三场景密度提升、双手持枪/换弹/近战、武器槽、子弹扩径碰撞。
- 细节（顶点布局错位、集装箱顶面闪烁、积水材质、玻璃透明队列、碰撞巨块等根因）见
  `../Design/ChangesLog.md` 与 `git log --oneline`。
