# Design_Features ChangesLog

Last-Modified: 2026-12-07T12:00:00+08:00

本文件管理 `Documents/Design_Features/` 内所有设计文件；最新在最上方。
本日志同时承接原 `Documents/ChangesLog.md` 中与 Feature 相关的条目（该文件已移除）。

## 2026-12-07T12:00:00+08:00 · CS-2026-12-07-01
- 类型：Design / UI 对齐、任务指引、碰撞体积、相机避让、分场景音频
- 对象：F-GAME-010（新增）、F-GAME-011（新增）、F-AUDIO-002（新增）、
  F-GAME-005（补充）、F-GAME-006（补充）、F-GAME-007（补充）、F-WORLD-002、F-GAME-001
- 变更：
  1. `Gameplay.md` §1 目标指引落点表改为**按场景分列**：同一阶段在酒吧内 / 街道 / 铁港
     各有落点（例：`GO_WAREHOUSE` 在酒吧内指出口门、街道指车、铁港指货物区），
     并补“标记永不消失”（相机背后按前向/右向点积推方向，再沿该方向夹到
     `[16,464]×[24,246]` 的边缘并画四向实心箭头）。
  2. `Gameplay.md` §2 修正旧结论“门扇不参与碰撞”：门扇在开度 < 0.35 时挡人 ，
     推开即放行；准星改为关于中心像素格严格对称的整数布局。
  3. `Gameplay.md` §3 新增「碰撞体积（F-GAME-010）」与「相机（F-GAME-001、F-GAME-011）」：
     有向盒碰撞、碰撞盒由网格包围盒推导、1.7 m 身高判定、
     遮挡时四档避让（拉近 → 换方位 → 抬高 → 头顶）与注视点同步。
  4. `Technical.md` §2 组件职责改“可开关的有向盒（OBB）碰撞世界”；
     §7 音频补三场景 BGM 编排表与开门 / 卷帘 / 门帘音效；
     §11.4 补 `--phys` / `--mouse`；新增 §11.7 碰撞世界与相机避让契约、§11.8 HUD 内容尺寸；
     §12.3 增加 `--phys` 八条断言；§12.4 增加 HUD 居中、准星对称、遮挡机位 三项。
- 原因：用户实机反馈——准星中心的点看着偏、金钱文字压住 UI 边框、
  “找东子领完装备后应出门”的指引却浮在酒馆角落的箱子上、
  不开门可以直接穿门走出酒馆、上车点有一圈虚空空气墙、角色走到场景角落相机看不到人、
  全程一个 BGM 且开门没有声音。
- 影响文件：`Design_Features/{Gameplay,Technical}.md`、`Components/Game/**`、
  `Components/World/**`、`Components/Audio/**`、`Components/Platform/Inc/Platform_Input.hpp`、
  `Tools/OffscreenTest/**`、`Tools/README.md`、本日志。
- 验证：`--phys` 8 / 8（门扇挡人、开门可过、车身中心挡人、无空气墙、
  开阔处角色在画面内且无遮挡、集装箱后角色仍在画面内且无遮挡）；
  `UnitTests` 103、`--flow` 25、`--combat` 6 全过；
  `--scene bar --stage 4` 截图指引落在酒吧出口门；`--mouse 720 405` 准星放大后严格对称；
  `--scene harbor --player 8.6 0.6` 角色在集装箱后仍在画面中央。
- 取代/关联：CS-2026-12-06-03、`Rules/ChangesLog.md` 的 CS-2026-12-07-01。
  取代旧结论“门扇不参与碰撞”（该写法会让玩家不开门就穿门出屋）。

## 2026-12-06T17:40:00+08:00 · CS-2026-12-06-03
- 类型：Design / 启动体验与战斗表现
- 对象：F-CORE-003、F-GAME-008（新增）、F-GAME-009（新增）、F-CHAR-001、F-GAME-002
- 变更：
  1. `Technical.md` §1.1 重写启动流程：窗口先隐藏、设备就绪后才 Show，
     首帧直接是加载界面；场景着色器改为**后台线程编译**，与网格/角色/音频并行。
  2. `Technical.md` §11.3 新增武器姿态契约：`Pose::weaponPitch` 默讠 π/2，
     枪身是前臂的延长线；持枪姿态统一用 `-(armR+foreR+handR)+tiltDown` 反算。
  3. `Technical.md` §11.4 补 `--yaw` / `--fire`。
  4. `Characters.md` 重写动画描述（待机/行走/奔跑/瞄准/换弹），并补武器朝向说明。
  5. `Gameplay.md` 新增「鼠标指针」与「开火表现」「持枪姿态」三节；
     新增 F-GAME-008、F-GAME-009。
- 原因：用户实机反馈——启动黑屏很久、插枪时枪口朝天且开火动作不对、
  主菜单看不到鼠标。三项都是行为约定缺失导致的回归。
- 影响文件：`Design_Features/{Technical,Characters,Gameplay}.md`、`Components/**`、
  `Tools/OffscreenTest/**`、本日志。
- 验证：启动日志 `Boot screen shown at ≈450 ms`（之前是 6200 ms），
  `Scene pipeline ready` 在后台完成；`--pose aim` / `--fire` / 俯视截图确认枪口水平；
  `UnitTests` 103、`--flow` 25、`--combat` 6、`--meshaudit` 72/72 + 材质 PASS。
- 取代/关联：CS-2026-12-06-02、`Rules/ChangesLog.md` 的 CS-2026-12-06-03。

## 2026-12-06T14:30:00+08:00 · CS-2026-12-06-02
- 类型：Design / 资产组织与材质管线
- 对象：F-WORLD-005（新增）、F-REND-002、F-WORLD-004、F-TOOL-001
- 变更：
  1. `Art.md` §4：`.fcm` 资产改为“一模型一文件”，按 `Bar/Street/Harbor/Misc/Fixtures` 分类；
     新增 F-WORLD-005。
  2. `Art.md` §3.2：材质参数改为来自 `Resources/Materials/<名称>.fmat`，
     由 `RenderDevice::SetMaterialTable` 上传到 b2 常量缓冲。
  3. `Technical.md` §4 材质着色：补充 `uMaterialA/uMaterialB` 布局与名称别名表；
     §8 资源与内嵌：改为数字 ID 清单 + `Main_Entry` 连续读取；
     §11.5 内嵌资源 ID 范围；§12.3 `--meshaudit` 增加材质审计判据。
- 原因：原先 4 个大 `.fcm` 混装 72 个模型，改一个模型要在上千行里定位；
  材质参数写死在着色器里，改高光必须改代码并重新编译着色器。
- 影响文件：`Design_Features/{Art,Technical}.md`、`Resources/**`、`Components/Render/**`、
  `Components/Main/Src/Main_Entry.cpp`、`Tools/OffscreenTest/**`、本日志。
- 验证：`--meshaudit` 输出 `checked=72 failed=0` 与 `Material audit: 13 materials defined / PASS`；
  `UnitTests` 103、`--flow` 25、`--combat` 6 均通过；把 `wood.fmat` 的 `diffuse` 改为 0.15
  后重拍街道截图，与改前相比 92032 字节不同，确认材质文件确实驱动渲染（已还原）。
- 取代/关联：CS-2026-12-06-01、`Rules/ChangesLog.md` 的 CS-2026-12-06-02。

## 2026-12-06T10:10:00+08:00 · CS-2026-12-06-01
- 类型：文档结构 / 目录重命名与日志合并
- 对象：F-DOC-001、F-TOOL-001
- 变更：
  1. `Documents/Design/` 重命名为 `Documents/Design_Features/`（`git mv` 保留历史），
     六份设计文件与 `ChangesLog.md` 一并迁移；
  2. 原 `Documents/ChangesLog.md` 中与 Feature 相关的条目（CS-2026-12-02-04）迁入本日志，
     其余结构性条目迁入 `../Rules/ChangesLog.md`，根级 ChangesLog 已删除；
  3. 原 `Documents/Test_Plan.md` 移除：工具用法保留在 `Tools/README.md`，
     测试覆盖、流程步骤、视觉验收清单并入 `Technical.md` 新增的 §12；
     新增 Feature `F-TOOL-001 测试与验收覆盖`；
  4. 原 `Documents/场景剧本.docx` 转为 `../Archives/Scene_Script.md`（纯文本，可检索），
     docx 已删除。
- 原因：根级 ChangesLog 与两本 Domain 日志职责重叠，维护三份台账反而容易漏记；
  `Test_Plan.md` 是旧文档体系的残留（与 `Tools/README.md`、`Rules/Testing.md` 重复）。
- 影响文件：`Documents/Design_Features/**`、`Documents/Archives/Scene_Script.md`、本日志。
- 验证：全仓 `grep` 无 `Test_Plan`、`Documents/ChangesLog.md`、`Documents/Design/` 残留引用；
  `Scene_Script.md` 共 873 行，与 docx 的 539 段逐段对应（只加标题层级与空行，未删节）。
- 取代/关联：CS-2026-12-02-03、`Rules/ChangesLog.md` 的 CS-2026-12-06-01。

## 2026-12-02T12:10:00+08:00 · CS-2026-12-02-04
- 类型：文档同步 / 提交前收尾
- 对象：F-WORLD-004、F-GAME-007、F-REND-002
- 变更：
  1. `Tasks/Boot_And_Model_Fix/Progress.md` 新增 B7「收尾复核」，记录提交前截图复查后追加的 5 处修正；
  2. `Tasks/Boot_And_Model_Fix/Report.md` 的指引表把「街道 → 车」改为「街道 → 酒吧门口」；
  3. `Documents/README.md` 当前重点与服务描述同步（该轮不需要新增 Feature）。
- 原因：按 R-DOC-011 在提交前逐张复查截图，发现观感与指引各有一批问题，修完后必须回写任务文档。
- 影响文件：`Tasks/Boot_And_Model_Fix/{Progress,Report}.md`、`Documents/README.md`、原根级 ChangesLog。
- 验证：`--meshaudit` 72/72；`--flow` 25/25；`--combat` 6/6；`UnitTests` 103/103。
- 取代/关联：CS-2026-12-02-02、CS-2026-12-02-03。

## 2026-12-02T12:10:00+08:00 · CS-2026-12-02-03
- 类型：Design / 资产约定与指引落点
- 对象：F-WORLD-004、F-WORLD-001、F-GAME-007、F-REND-002
- 变更：
  1. `Art.md` §4.2 补两条资产生成的通用坑：壳体套壳体必须比外壳最窄处更窄；
     大面积金属材质会整片提亮（集装箱顶板、引擎盖）。
  2. `Art.md` 点光源上限由 8 更正为 12（本次实现值）。
  3. `Gameplay.md` 指引表：`RETURN_BAR` 在街道由「车」改为「酒吧门口」——
     该阶段车会拒绝出发，指车会把玩家引到走不通的点。
  4. 车辆：引擎盖/后备箱盖改平整车漆面；座舱内腔收窄并补 A/B/C 柱与车窗压条。
  5. `PROP_WORKBENCH` 重做为四条落地腿 + 围板 + 下层搁板。
- 原因：提交前逐张截图复查发现三处「结构贴合但读起来散架」的观感问题，
  以及一条会卡住玩家的指引落点。都属于上面两条通用坑的具体表现，需要写进约定。
- 影响文件：`Design/{Art,Gameplay}.md`、`Resources/Meshes/Props/{street,harbor}.fcm`、本日志。
- 验证：`--meshaudit` 72/72 不变；`--flow` 25/25；截图 `ck_car4` / `ck_harborW2` / `ck_box`。
- 取代/关联：CS-2026-12-02-01。

## 2026-12-02T10:20:00+08:00 · CS-2026-12-02-01
- 类型：Design / 启动流程、场景与资产
- 对象：F-CORE-003（新增）、F-REND-004（新增）、F-WORLD-004（新增）、F-GAME-007（新增）、F-REND-002、F-WORLD-001
- 变更：
  1. `Technical.md` 新增 §1.1 启动流程：分帧初始化（6 步）、`UpdateBoot` / `RenderBoot`、
     `animateBoot` 参数语义；并说明 `MAX_POINT_LIGHTS` 从 8 提到 12 的原因。
  2. `Technical.md` §11.4 补 `--stage` / `--meshaudit` / `--boot` 三个参数。
  3. `Art.md` 新增 §4.2 网格整体性（全尺寸约定、连通性、落地）与 §4.3 橱窗内景
     （1.6 m 深真实房间 + 两盏点光源 + 镀膜玻璃）。
  4. `Gameplay.md` 新增「目标指引的落点规则」表：上车指车、铁港撤退指出口、
     战斗阶段指最近敌人；并补 F-GAME-007。
  5. 移除主菜单底部的「多面体建模 · 程序化材质 · 无贴图」说明文字。
- 原因：用户实机反馈：启动黑屏、车辆与纸箱散架、橱窗看不到店内、上车与撤退没有正确指引。
- 影响文件：`Design/{Technical,Art,Gameplay}.md`、`Components/**`、`Resources/Meshes/Props/*.fcm`、
  `Tools/OffscreenTest/**`、本日志。
- 验证：`--meshaudit` 72/72；`UnitTests` 103；`--flow` 25；`--combat` 6；
  `--boot` 与 `--stage` 截图见 `Temp/Screenshots/`。
- 取代/关联：D-2026-12-02-01…03。

## 2026-12-01T16:20:00+08:00 · CS-2026-12-01-07
- 类型：Design / 场景与战斗行为
- 对象：F-WORLD-003（新增）、F-GAME-006（新增）、F-REND-002、F-GAME-002
- 变更：
  1. `Gameplay.md` 新增「瞄准与弹道」：落点水平距离收进 1.6–15 m；射线不交地面时改用水平朝向
     8.25 m 处的点；子弹竖直分量限制在 ±tan(6°)；20 m / 7° 内且有视线的敌人吸附胸口。
  2. `Gameplay.md` 新增「门与门帘」：酒吧内外门、铁港人行门为可开合门扇（≈90° 回旋），
     大美卡座门帘向两侧收拢 68%；门扇不参与碰撞。
  3. `Art.md` 补充镀膜玻璃（材质 12）必须保持半透明（菲涅尔 0.16–0.60），
     以及“普通玻璃大面积平铺会被环境反射打成白板”的取舍。
  4. `Art.md` 新增 §4.1：门扇/门帘不写进 `.fcm`，由 `MeshBuilder` 生成单位网格。
  5. `Technical.md` §4 补充透明材质白名单与场景构件动画的变换公式；
     §11.4 补 `--open` / `--combat` 与新的 Debug 钩子；§11.6 新增 `AnimPropDef` 契约。
- 原因：游玩发现三处问题——门洞只有写死的木板、卡座只有一片孤墙且提示“掀开门帘”却没有帘子、
  鼠标抬高时子弹飞向天空打不中敌人。三处都需要把“行为约定”写进设计文档，否则下一轮又会漂移。
- 影响文件：`Design/Gameplay.md`、`Design/Art.md`、`Design/Technical.md`、本日志。
- 验证：`OffscreenTest --combat` 6/6 PASS；`--open bar_door` / `--open booth_curtain` 三态截图；
  `UnitTests` 103 PASSED；`--flow` 25 PASSED。
- 取代/关联：D-2026-12-01-10、D-2026-12-01-11。

## 2026-12-01T13:20:00+08:00 · CS-2026-12-01-06
- 类型：Design / 引用纠正
- 对象：F-CHAR-001、F-TOOL-002
- 变更：`Technical.md` §11.4 调试参数按 `Tools/OffscreenTest/Src/OffscreenTest_Main.cpp` 的 `ParseOptions` 重写：删除不存在的 `--walk`、`--px/--pz`，补上 `--player <x> <z>`、`--frames <n>`、`--choice accept|wait`、`--meshes <dir>`、`--out <path>`；注明动画中间态用 `--frames` 逐帧捕获（R-TEST-007）。
- 原因：R-DOC-011 第 2 项（引用必须真实）检查时发现旧 `Agent_Mem.md` 记录的参数名不存在。
- 影响文件：`Design/Technical.md`、本日志。
- 验证：`grep` 对照 `OffscreenTest_Main.cpp:87-110` 的分支列表逐一核对；`Tools/README.md` §4.2 参数表一致。
- 取代/关联：CS-2026-12-01-02。

## 2026-12-01T12:20:00+08:00 · CS-2026-12-01-02
- 类型：Design / 文档结构迁移 + 内容修正
- 对象：F-WORLD-001、F-CHAR-001/002、F-STORY-001/002、F-REND-002/003、F-GAME-001…005、F-CORE-001/002、F-REND-001、F-WORLD-002、F-AUDIO-001
- 变更：`Design_*.md` 六份迁入 `Documents/Design/`（`World.md`、`Characters.md`、`Story.md`、`Gameplay.md`、`Art.md`、`Technical.md`），文件名去掉 `Design_` 前缀；每份补 `Last-Modified` 与 Feature 状态/验收表；交叉引用改为同目录相对路径。
- 内容修正：
  1. `Technical.md` 顶点格式补 `uv` 字段与 RGBA 颜色，纠正为 56 字节
     （position 0 / normal 12 / color 24 / pattern 40 / material 44 / uv 48），并补“踩过的坑”注释；
  2. `Technical.md` §9 标题由“性能预算（480×270）”改为与实现一致的口径，并补主帧 A/B 预算行；
  3. `Gameplay.md` 对话快进由 `0.8 s` 改为 `0.4 s`（`SKIP_HOLD_TIME = 0.4f`，`Game_Types.hpp:68`）；
  4. `Technical.md` §10 由四条流水改为表格式“已知技术债与已知问题”，并入原 `Agent_Mem.md` 的已知问题表；
  5. `Technical.md` 新增 §11 接口契约（骨骼 FK 公式、坐标空间、材质与武器、调试入口、`.fcm` 格式），
     承接原 `Agent_Mem.md` §5 的接口契约内容（R-DOC-012 要求契约写在这里）。
     （调试参数名有误，已在 CS-2026-12-01-06 修正。）
- 原因：设计文档散在 `Documents/` 根目录且无 Feature ID、无状态标记，无法与 README 索引对账；
  两处内容已与代码不一致（顶点布局、快进时长）。
- 影响文件：`Documents/Design/{World,Characters,Story,Gameplay,Art,Technical}.md`、本日志。
- 验证：顶点布局对照 `Render_Device.cpp:1078-1091`（输入布局注释写明 56 字节）与 `Render_Mesh.hpp:26-32`；
  `SKIP_HOLD_TIME` 对照 `Components/Game/Inc/Game_Types.hpp:68`；`UnitTests` 实跑 103 PASSED 作为
  Story/Gameplay 验收依据；`git log --follow` 保留各文件历史。
- 取代/关联：D-2026-12-01-01；旧路径文件已在同一提交删除。
