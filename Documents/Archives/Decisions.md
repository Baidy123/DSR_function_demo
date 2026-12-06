# Decisions

Last-Modified: 2026-12-07T12:00:00+08:00

本文件只索引**跨 Feature / 跨 Rule 域**的决策；具体行为见 `../Design_Features/`，具体约束见 `../Rules/`。
状态：`active / superseded / deprecated`。

| ID | 状态 | 决定 | 关联 |
| --- | --- | --- | --- |
| D-2026-12-01-01 | active | 文档体系改为 `AGENTS.md` 入口 + `Documents/{Rules,Design_Features,Tasks,Archives}`，规则与功能一律带稳定 ID，历史只进 ChangesLog | R-DOC-001…011、F-DOC-001 |
| D-2026-12-01-02 | active | `Agent_Mem.md` 降级为“工作轮简报”并移入 `Archives/Agent_Memory.md`；状态进 README、接口契约进 `Design_Features/Technical.md` §11 | R-DOC-006、R-DOC-012 |
| D-2026-12-01-03 | active | 美术零二进制：静态道具用 `.fcm` 文本网格，材质与图案由着色器程序化生成 | R-ASSET-003/004/005、F-REND-002 |
| D-2026-12-01-04 | active | 3D 渲染目标按窗口客户区像素建立，不用降分辨率表达“复古” | R-ART-001、F-REND-001 |
| D-2026-12-01-05 | active | 角色骨架固定 16 段（含 `weaponR`），武器是挂在 `handR` 下的可选部件，空手时不绘制 | F-CHAR-001、`Design_Features/Technical.md` §11.1 |
| D-2026-12-01-06 | superseded | ~~旋转道具的碰撞盒用 OBB 在 XZ 轴的投影公式（`\|cos\|·hx + \|sin\|·hz`），不用最大半径近似~~ → 投影后仍是 AABB，车身 90° 摆放时会多出一圈空气墙，由 D-2026-12-07-01 取代 | F-WORLD-002 |
| D-2026-12-01-07 | active | 相机采用“区域机位 + 位置跟随”，不跟随鼠标、不做自由环视 | R-ART-002、F-GAME-001 |
| D-2026-12-01-08 | active | 玻璃走透明队列（测试深度不写深度），alpha 由菲涅尔控制，不做真实折射 | F-REND-002 |
| D-2026-12-01-09 | active | UI 采用即时模式 `SpriteBatch` 绘制，不引入保留模式控件树；单一来源落在布局常量与几何函数 | R-CODE-009 |
| D-2026-12-01-10 | active | 弹道俯仰限制 ±6° + 准星压身时吸附胸口；瞄准落点永远落在地面平面，绝不允许“落到天上” | F-GAME-002、`Design_Features/Gameplay.md` §4 |
| D-2026-12-01-11 | active | 门扇/门帘由渲染层生成单位网格 + 场景只描述 `AnimPropDef`；不写进 `.fcm`（原点约定冲突） | F-WORLD-003、F-GAME-006、`Design_Features/Technical.md` §11.6 |
| D-2026-12-01-12 | active | 临街橱窗统一用镀膜玻璃（材质 12）+ 明亮发光背板；透明 alpha 只能在着色器里按材质白名单处理 | F-REND-002、`Design_Features/Art.md` §3.3 |
| D-2026-12-02-01 | active | 初始化拆成分帧状态机（6 步），窗口出现后立即画加载界面；无头工具用 `animateBoot=false` 一次跑完 | F-CORE-003、`Design_Features/Technical.md` §1.1 |
| D-2026-12-02-02 | active | `box`/`bevel` 的 sx/sy/sz 一律是全尺寸；整体资产必须连通且贴地，由 `--meshaudit` 把关 | F-WORLD-004、`Design_Features/Art.md` §4.2 |
| D-2026-12-02-03 | active | 橱窗背后是 1.6 m 深真实内景，不用贴图/屏幕空间伪造；点光源上限因此提到 12 | F-REND-002、`Design_Features/Art.md` §4.3 |
| D-2026-12-06-01 | active | ChangesLog 只保留两份（`Rules/` 与 `Design_Features/`），删除根级 ChangesLog；`Design/` 改名 `Design_Features/` | R-DOC-001、R-DOC-003、F-DOC-001 |
| D-2026-12-06-02 | active | 测试覆盖与视觉验收清单归 `Design_Features/Technical.md` §12，工具用法归 `Tools/README.md`；删除 `Test_Plan.md` | R-TEST-004/005/006、F-TOOL-001 |
| D-2026-12-06-03 | active | 原始剧本改为纯文本 `Archives/Scene_Script.md`，仓库不再保留二进制文档，文档文件名一律 ASCII | R-NAME-001、R-ASSET-003、R-SCOPE-004 |
| D-2026-12-06-04 | active | 资产按类型分文件：一个 `.fcm` 只放一个模型整体并按类别分目录，一个 `.fmat` 一个材质；`Resources.rc` 用连续数字 ID 当清单 | R-ASSET-004、R-BUILD-005、F-WORLD-005 |
| D-2026-12-06-05 | active | 材质参数（power/specular/metalness/diffuse/env）以 `.fmat` 文本为唯一来源，通过 b2 常量缓冲上传，不在着色器里写死 | R-ASSET-005、F-REND-002 |
| D-2026-12-06-06 | active | 启动必须先隐藏窗口，设备就绪后再 Show 并立即画加载界面；场景着色器在后台线程编译 | F-CORE-003、`Design_Features/Technical.md` §1.1 |
| D-2026-12-06-07 | active | 武器几何按 +Z 建模，挂在手腕时必须补 90° 使枪身沿前臂；持枪姿态用 `weaponPitch` 反算俯仰 | F-GAME-008、F-CHAR-001 |
| D-2026-12-06-08 | active | 系统鼠标指针只在 PLAYING 模式隐藏（用自绘准星），其余状态一律显示 | F-GAME-009 |
| D-2026-12-07-01 | active | 碰撞盒一律是**有向盒**：判定在盒的局部空间做（`lx = c·dx - s·dz`、`lz = s·dx + c·dz`），旋转件不再投影成 AABB；盒可“关掉”而不删建，门扇碰撞随开度联动；玩家按 1.7 m 身高判定 | R-ART-010、F-GAME-010、F-WORLD-002 |
| D-2026-12-07-02 | active | 相机避让按“改动最小 → 最大”四档搜索：拉近 → 绕角色 换方位 → 抬高俯视 → 头顶；任一档生效时注视点同步收到角色身上；修正量单独平滑（≈0.2 s），不写回区域机位的混合状态 | R-ART-002、F-GAME-011 |
| D-2026-12-07-03 | active | 音乐按场景现算三套编排（酒吧/街道/铁港），交互音效按构件类型区分（`DOOR_OPEN` / `ROLLER` / `CURTAIN`），不再统一用一声 `DOOR` | F-AUDIO-002、`Design_Features/Technical.md` §7 |
| D-2026-12-07-04 | active | 带图标的状态块宽度由内容算出并双轴居中（`TagContentWidth` / `DrawTag`）；准星用整数坐标关于中心像素格对称 | R-ART-009、F-GAME-005、F-GAME-009 |

## 变更规则

- 新决策先追加本表，再改 `Design_Features/` 或 `Rules/`；旧决策不删除，标 `superseded` 并写新 ID。
- 每条决策在对应的 `ChangesLog.md` 有 Change Set 记录。
- 历史流水（含被推翻的早期结论）只进 `Agent_Memory.md`，不作为现行依据。
