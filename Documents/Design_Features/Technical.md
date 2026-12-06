# 技术（Design · Technical）

Last-Modified: 2026-12-07T12:00:00+08:00

| Feature | 状态 | 验收 |
| --- | --- | --- |
| F-CORE-001 组件分层与依赖方向 | verified | 审查 `Components/*/Inc` 的 include 方向 |
| F-CORE-002 构建与单文件产物 | verified | `make release TARGET_FILE_NAME=TargetDev` |
| F-CORE-003 分帧启动与加载界面 | verified | `--boot` 截图；日志中加载界面 ≤ 0.5 s 出现 |
| F-REND-001 3D 管线与后处理 | verified | `OffscreenTest` 截图、`make release` 零警告 |
| F-WORLD-002 碰撞世界 | verified | `UnitTests` 碰撞组、`--phys` |
| F-WORLD-003 门 / 门帘动画几何 | verified | `--open` 三态截图 |
| F-WORLD-004 网格整体性与落地 | verified | `--meshaudit` 72/72 |
| F-CHAR-001 骨骼与角色建模 | verified | 姿态截图（`--pose`） |
| F-AUDIO-001 程序化音频 | verified | 运行期听感 + 警报停止 |
| F-AUDIO-002 分场景 BGM 与交互音效 | verified | 三个场景 + 开门/卷帘/门帘操作听感 |
| F-TOOL-001 测试与验收覆盖 | verified | 本文件 §12、`--flow` / `--combat` / `--phys` / `--meshaudit` |

> 构建规则见 `../Rules/Build.md`，测试规则见 `../Rules/Testing.md`，
> 接口变更必须同步本文件的 §11 接口契约（R-DOC-012）；
> 测试覆盖与视觉验收清单见本文件 §12。

---

## 1. 总览

```mermaid
flowchart TB
    Main[Main<br/>入口 / 窗口 / 资源] --> Game[Game<br/>编排 / 剧情 / UI]
    Game --> World[World<br/>场景数据 / 碰撞]
    Game --> Render[Render<br/>D3D11 / 3D / 2D / 文字]
    Game --> Audio[Audio<br/>waveOut 程序化]
    Render --> Shared[Shared<br/>类型 / 数学 / 日志]
    World --> Shared
    Main --> Platform[Platform<br/>窗口 / 输入 / 计时 / RCDATA]
    Platform --> Shared
```

- 依赖方向单向：`Main → Game → {World, Render, Audio} → Shared`；`Platform` 只被 `Main` 与 `Game` 调用。
- 所有 D3D 对象封装在 `Render`；玩法层只通过 `SceneFrame`、`SpriteBatch`、`TextRenderer` 等接口间接使用。

### 1.1 启动流程

窗口创建后不允许出现“黑底窗口”。初始化被拆成可逐步推进的状态机，并按成本分层：

```text
WinMain
  1. Window::Create(..., visible = false)   ← 先隐藏，避免露出黑底窗口
  2. 读取内嵌网格 / 材质（~10 ms）
  3. GameApp::Initialize
       RenderDevice::Initialize：设备 + 交换链 + 目标 + 状态
                                 + 精灵/后处理着色器（合计 ~40 ms）
       TextRenderer::Initialize
       StartScenePipelineCompile()          ← 场景着色器丢到后台线程编译
  4. Window::Show() + Render() + Present()  ← 首帧就是加载界面（约 0.45 s）
  5. 主循环：UpdateBoot 推进 6 步，其余时间照常渲染加载界面

UpdateBoot(dt) 每帧最多推进一步（每步至少展示 0.12 s）：
  0 解析 .fcm 网格库 + 材质 → 1 构建角色 → 2 启动音频 →
  3 等待后台着色器编译完成并建 D3D 对象 → 4 烘头像 → 5 载入旧城区场景
  → 进度补满 → m_bootFade 淡出 → m_booting = false → 主菜单
```

`Render()` 在 `m_booting` 时走 `RenderBoot()`，只清屏并画 `GameUI::DrawLoading`。
`Update()` 在 `m_booting` 时不接受任何玩法输入。

> **为什么要分层**：场景着色器（图案/材质/光照全在一个 PS 里，约 900 行）
> 在运行期编译要 5 s 以上；如果放在窗口显示之后同步编译，玩家会先看到 5–6 s 的黑屏。
> 现在它跑在后台线程，与网格解析/角色构建/音频初始化并行，主线程只管把进度条画顺。
> 编译结果用 `ComPtr<ID3DBlob>` 交给主线程建 D3D 对象，**D3D 调用仍只在主线程**。
> `Shutdown()` 必须 join 该线程，否则 `std::thread` 析构会 terminate。

> **点光源上限**：`MAX_POINT_LIGHTS = 12`（C++ 与 HLSL 保持同步）。街景需要同时点亮
> 路灯/雨棚/霓虹与两扇橱窗背后的内景，8 盏会被截断。

---

## 2. 组件职责
| 组件 | 关键文件 | 职责 |
| --- | --- | --- |
| `Shared` | `Shared_Types.hpp`、`Shared_Math.*`、`Shared_Log.*` | Vec2/Vec3/Mat4/AABB/Color、碰撞与射线、日志 |
| `Platform` | `Platform_Window.*`、`Platform_Input.*`、`Platform_Time.*`、`Platform_Resource.*` | Win32 窗口、键鼠状态、高精度计时、RCDATA 读取 |
| `Render` | `Render_Device.*`、`Render_Mesh.*`、`Render_SpriteBatch.*`、`Render_Text.*`、`Render_Texture.*` | 设备与状态、文本网格解析、2D 精灵批次、GDI 文字纹理 |
| `World` | `World_Types.hpp`、`World_Scenes.*`、`World_Collision.*` | 场景体块/道具/灯光/机位/交互、可开关的有向盒（OBB）碰撞世界 |
| `Game` | `Game_App.*`、`Game_Renderer.*`、`Game_Characters.*`、`Game_Story.*`、`Game_UI.*`、`Game_Quest.*`、`Game_Inventory.*`、`Game_Dialogue.*` | 玩法编排与所有界面 |
| `Audio` | `Audio_System.*` | 程序化音乐与音效（无音频文件） |
| `Main` | `Main_Entry.cpp` | 命令行解析、窗口与主循环、内嵌网格库拼接 |

---

## 3. 渲染管线

```mermaid
flowchart LR
    A[BeginFrame<br/>清 internal] --> B[BeginScene3D<br/>绑定当前 RT + 深度]
    B --> C[DrawScene<br/>体块 / 道具 / 角色 / 子弹 / 粒子]
    C --> D[EndScene3D]
    D --> E[SpriteBatch<br/>辉光 / 雨 / HUD / 文字（深度禁用）]
    E --> F[RunPostPass<br/>抖动 + 扫描线 + 暗角 + 颗粒 + 色差]
    F --> G[Present<br/>按宽高比铺满窗口]
```

要点：

1. `m_currentTarget` 记录当前渲染目标；`BeginScene3D` 按其尺寸设置视口（头像 RT 依赖这一点）。
2. `SpriteBatch::Flush` 每次绑定：输入布局、顶点/索引缓冲、VS/PS、常量缓冲、SRV、采样器、混合状态、光栅状态、**禁用深度的深度模板状态**。缺一不可。
3. 后处理在独立的 `m_capture` RT 上进行；`CaptureOffscreen` 读回该 RT 并写 BMP。
4. 3D 目标尺寸跟随窗口客户区（`CreateInternalTargets` 用窗口尺寸建立 RT，`Resize` 时重建）；
   透视矩阵使用实际宽高比。`INTERNAL_WIDTH/HEIGHT` 只作为参考基准。
5. 字体纹理与精灵同样按窗口像素密度重建，因此场景与界面都是高清的；
   “复古”只体现在模型面数、色块与后处理风格上。

---

## 4. 场景、几何与材质

- `World_Scenes` 用 `Block(center, half, color, pattern, solid, material)` 描述房间与家具体块；`half` 是半长。
  只给 `pattern` 时，材质由图案推导（砖/混凝土→灰泥、木→木材、金属筋→哑光金属…），
  特例（台面黄铜、窗玻璃）再显式指定。
- `GameRenderer::DrawScene` 在场景加载时把体块合成为一份网格（`SCENE_ROOM_<id>`），之后每帧只提交一次索引绘制。
- 静态道具来自 `.fcm`，按 `Prop` 的位置与朝向实例化；`hidden` 的道具可在运行时隐藏。
- 角色由 `Game_Characters` 按 16 段骨骼生成网格，动画在 CPU 侧按骨骼链计算变换，逐部件提交。

### 顶点格式

```cpp
struct MeshVertex {
    Vec3  position;  // 12 B
    Vec3  normal;    // 12 B
    Color color;     // 16 B（RGBA）
    float pattern;   // 4 B
    float material;  // 4 B
    Vec2  uv;        // 8 B
};                   // 共 56 B
```

| 语义 | 格式 | 偏移 |
| --- | --- | --- |
| POSITION（position） | R32G32B32_FLOAT | 0 |
| NORMAL（normal） | R32G32B32_FLOAT | 12 |
| COLOR（color） | R32G32B32A32_FLOAT | 24 |
| TEXCOORD0（pattern） | R32_FLOAT | 40 |
| TEXCOORD1（material） | R32_FLOAT | 44 |
| TEXCOORD2（uv） | R32G32_FLOAT | 48 |

> **踩过的坑**：`uv` 字段曾先加进结构体、却漏改输入布局，导致 `pattern` 读到颜色 alpha、
> `material` 读到 `pattern`，全场景所有物体被当成同一种砖墙。新增顶点字段必须同时改
> `MeshVertex`、输入布局与 HLSL 语义三处（见 `Render_Device.cpp` 输入布局处的注释）。

### 材质着色

像素着色器先按 `pattern` 生成细节 albedo，再用 `material` 查表得到
`{高光锐度, 高光强度, 金属感, 漫反射比例, 环境反射}`，逐灯做 Blinn-Phong，
并在最后叠加一层用反射方向构造的假环境色。金属与塑料的差异主要来自这一项。

材质表来自 `Resources/Materials/<名称>.fmat`：`Render_Materials` 解析成
`MaterialTable`，`RenderDevice::SetMaterialTable` 把它上传到 b2 常量缓冲
（`uMaterialA[16]` = power/specular/metalness/diffuse，`uMaterialB[16].x` = env），
像素着色器用 `GetSurface(material)` 按编号查表。材质在运行期不变，因此只在
置脏后上传一次，不每帧重传。

透明 alpha 只对两种材质生效：`GLASS(4)` 菲涅尔 0.10–0.48、`TINTED(12)` 菲涅尔 0.16–0.60。
其余材质即使写了 `transparent` 也是不透明，**新增透明材质必须同步改着色器**，
否则会出现“橱窗整块发黑”这类现象。

材质名与别名（`chrome`/`paper`/`cloth`/`tint`…）统一在
`Render_Materials.cpp::ResolveMaterialIndex`，`.fcm` 解析与 `--meshaudit` 共用这一张表。

### 场景构件动画

`GameRenderer` 在 `Initialize` 里生成两份单位网格（门扇、门帘片），
`LoadScene` 按 `SceneDef::animProps` 实例化，`DrawScene` 在静态道具之后调用 `DrawAnimProps()`：

```text
门：world = Scale(宽, 高, 1) * RotationY(yaw + openAngle * ease(open)) * Translation(铰链)
帘：两片各自 Scale(半宽 * sc, 高, 1) * RotationY(yaw) * Translation(中心 ± 右向量 * 偏移)
     sc = 1 - 0.68 * ease(open)，偏移 = ±(半宽 - 半宽 * 0.5 * sc)
```

`ease(t) = t²(3-2t)`；开合速度与目标值由 `GameRenderer::SetAnimPropOpen` 驱动，
`UpdateAnimProps(dt)` 在 `GameApp::Update` 每帧推进（对话/暂停/过渡期间也继续）。

---

## 5. 数学约定

- 左手还是右手：视图矩阵为右手系（`LookAt`），透视矩阵为 D3D 深度约定（近平面 0，远平面 1）。
- 矩阵行主序，与 HLSL `row_major float4x4` + `mul(rowVector, matrix)` 一致：

```
Perspective(fov, aspect, near, far):
    m00 = 1 / (aspect * tan(fov/2))
    m05 = 1 / tan(fov/2)
    m10 = far / (near - far)
    m11 = -1
    m14 = near * far / (near - far)
```

- 世界坐标 y 向上；角色朝向用绕 Y 的弧度表示，`0` 面向 `+Z`。
- 2D 屏幕坐标 y 向下；`SpriteBatch` 的正交矩阵负责翻转。

---

## 6. 文字渲染

1. `TextRenderer::Get(text, size, maxWidth)` 按 `text + size + maxWidth` 缓存 `TextBlock`。
2. 首次构建：创建 32 位 DIB → GDI `TextOutW` → 用亮度生成 alpha、RGB 置白 → 上传为 BGRA 纹理 → 记录每行的宽度与换行信息。
3. 绘制：按 `visibleUnits` 截取源矩形，实现逐字显示；阴影是偏移 1 px 的半透明副本。
4. 已知代价：数值型文本（血量、弹药、计时）每帧变化会不断新建纹理。若出现卡顿，应改为字形图集 + 逐字形四边形。

---

## 7. 音频

- 全部由代码合成（正弦/方波/噪声 + 包络），通过 `waveOut` 双缓冲输出。
- 音乐由 `RenderMusic(scene, combat, absolute, t)` 按场景现算，不存音频数据：

| 场景 | 拍点与和声 | 音色 |
| --- | --- | --- |
| 酒吧内 | 4 s 循环，根音 {55, 49, 65.41, 58.27} Hz，0.62 s 一拍的贝斯 + 五度 | 三角波琶音、pad、每 7.3 s 一次玻璃碰撞（2650/3750 Hz） |
| 街道 | 6 s 循环，根音 {43.65, 41.2, 49, 38.89} Hz，0.86 s 一拍 + 八度下沉 | 每 19 s 一次远处汽笛扫频，雨声噪声床 |
| 铁港 | 5 s 循环，恒定的 41.2/82.4 Hz 低频嗡鸣 + 100 Hz 调幅 | 0.55 s 脉冲、金属碰撞每 5.3 s（660/990/1520 Hz） |

- 战斗状态在环境音乐上叠加强拍（铁港 0.42 s、其余 0.5 s），不改和声。
- 交互音效通过 `SfxId` 触发：枪声、拾取、购买、警报、死亡、
  以及开门（`DOOR_OPEN`）、卷帘门（`ROLLER`）、掀门帘（`CURTAIN`）。
  进出门/上车不再统一用一声 `DOOR`，避免“所有交互一个声”。
- 无外部音频文件；静音通过 `M` 键或 `Initialize(..., muted)` 控制。

---

## 8. 资源与内嵌

- `Resources/Resources.rc` 是资产清单：把 `Resources/Meshes/<类别>/*.fcm`（网格，ID 从 1 起）
  与 `Resources/Materials/*.fmat`（材质，ID 从 1001 起）逐个以 `RCDATA` 登记。
- `Main_Entry` 按序号连续读取（读到缺失 ID 即停）并拼接成两份文本：网格库与材质库。
- `GameApp::Initialize` 的启动分帧第 0 步同时解析网格与材质（`ApplyMaterialText`）。
- 最终 exe 不读取任何外部文件；`Tools/OffscreenTest` 例外，它递归读
  `Resources/Meshes` 与 `Resources/Materials` 以支持热改。

---

## 9. 性能预算（1440×810 截图 / 任意窗口尺寸运行）

| 项 | 预算 | 现状 |
| --- | --- | --- |
| 场景三角形 | < 60k | 约 20–30k |
| 每帧绘制调用 | < 200 | 场景 1 + 道具 N + 角色部件 + 精灵批次若干 |
| 精灵四边形 | < 1000 | 雨 160 + HUD 若干 |
| 内存 | < 200 MB | 约 60 MB（含 32 位 DIB 缓存） |
| 主帧时间 | 同负载不低于上一轮基线 | 以同机位 A/B 取中位帧为准 |

---

## 10. 已知技术债与已知问题

| 项 | 影响 | 说明 |
| --- | --- | --- |
| 文本纹理按字符串缓存，无上限 | 中 | 血量/弹药/计时每帧变化会不断新建纹理；长期运行需改字形图集或 LRU |
| 角色动画在 CPU 侧逐部件计算 | 低 | 部件多时有一定开销 |
| `.fcm` 解析器对错误输入只做跳过与日志 | 低 | 没有严格校验，依赖资产作者自觉 |
| 后处理参数散落在 `PostConstants` | 低 | 缺少统一配置入口 |
| 铁港部分机位右侧被西墙占去一块 | 轻微 | 已缩到 56°，继续调整需改机位或加壁面内容 |
| 玻璃只有菲涅尔透明度 | 轻微 | 室内窗外用一块暖光背板充当“内景”，不是真穿透 |
| 角色脚部在行走相位极端时会轻微入地 | 轻微 | 低模可接受 |

---

## 11. 接口契约

> 修改下列任一项都算接口变更：必须同步本节，并在 `ChangesLog.md` 记录（R-DOC-012）。
### 11.1 骨骼与角色网格

部件名固定为 16 个骨骼名（含 `weaponR`），`part.pivot` 存**相对父关节的偏移**，
绘制时 `CharacterLibrary::Draw` 按 `kSkeleton` 顺序做 FK：

```text
world[bone] = R_bone * T(offset_bone) * world[parent]
```

`weaponR` 的父骨骼是 `handR`；当 `CharacterAnim.showWeapon == false` 或
`weapon == WeaponKind::NONE` 时跳过该部件，因此不需要为每个角色准备空手/持枪两套模型。
角色缩放通过 `base` 矩阵最左侧的 `Scale(style.height)` 完成，模型原点在脚底，缩放不会离地。

### 11.2 坐标空间

| 空间 | 尺寸 | 使用者 |
| --- | --- | --- |
| 世界 | 米，y 向上 | 玩法、碰撞、相机 |
| 3D 目标 | 跟随窗口客户区（`RenderWidth/Height`） | 场景、后处理输入 |
| UI 逻辑 | `UI_WIDTH × UI_HEIGHT`（480×270） | 所有界面与 HUD |
| 窗口/截图 | letterbox 区域（截图 1440×810） | 最终输出 |

`GameRenderer::WorldToScreen` 返回 **UI 逻辑坐标**；`RenderDevice::ScreenToInternal` 同样返回 UI 逻辑坐标。
`INTERNAL_WIDTH/HEIGHT`（720×405）只用于 16:9 宽高比与截图整数倍缩放，不再是 3D 渲染分辨率。

### 11.3 材质与武器

- `SurfacePattern`（0–28）与 `SurfaceMaterial`（0–12）定义在 `Shared_Types.hpp`，C++ 与 `.fcm` 共享编号。
- 自发光判定收紧为 `pattern == 14` 或 `material == 11`；`DrawMesh` 的 `emission` 默认必须是黑色，
  传白色会把整场冲淡（曾导致阴影变成白椭圆）。
- `WeaponSlot { FISTS, PISTOL }`；`Player::slot` 决定 `aiming`、`showWeapon` 与左键行为。

**武器姿态**：`Pose` 新增 `weaponPitch`（默认 π/2）与 `weaponOffset{0,-0.015,0.085}`，
`BoneRotation("weaponR") = RotationX(weaponPitch) * Translation(weaponOffset)`。

- 武器几何按“枪管沿 +Z”建模，而手臂静止时沿 -Y 垂下，两者差 90°；
  默认 π/2 让枪身成为前臂的延长线（垂手朝下、水平举臂朝前）。
  **漏掉这 90° 就会出现“举枪时枪口朝天”**。
- 瞄准/持枪姿态统一用 `weaponPitch = -(armR + foreR + handR) + tiltDown` 反算，
  其中 `tiltDown` 是“枪口相对水平线向下”的角度：瞄准 ≈ 0、`与准星联动`，
  待机 0.30、走路 0.36、奔跑 0.42。

### 11.4 调试与截图入口

- `GameApp::SetCaptureMode(bool)`：截图模式，渲染到离屏 `1440×810` 目标。
- `DebugSetWalkPose(bool)` / `DebugSetAimPose(bool)` / `DebugSetMeleePose(bool)`：无头截图时固定姿态。
- `DebugSetPlayerYaw(deg)`：固定玩家朝向，便于从侧面观察持枪姿态（`--yaw`）。
- `DebugSetAnimPropOpen(id, open, instant)`：无头截图时直接设置门/门帘的开合。
- `DebugAimAtEnemy(index)` / `DebugAimAtSky(distance, height)` / `DebugFireWeapon()`：
  `--combat` 用的瞄准与开火钩子；`DebugEnemyHealth()` / `DebugActiveBullets()` /
  `DebugLastBulletDirection()` 供断言使用。
- `OffscreenTest` 参数（以 `Tools/OffscreenTest/Src/OffscreenTest_Main.cpp` 的解析为准）：
  `--scene title|street|bar|harbor`、`--ui none|dialogue|shop|journal|ending|death|pause`、
  `--pose none|aim|melee|walk`、`--open <构件 id>`、`--frames <n>`、`--choice accept|wait`、
- `--player <x> <z>`、`--yaw <deg>`、`--mouse <x> <y>`、`--stage <0-8>`、`--out <path>`、`--meshes <dir>`、
  `--flow`、`--combat`、`--phys`、`--meshaudit`、`--boot`、`--fire`。
- 动画中间态用 `--frames` 逐帧推进 + 多次截图捕获（R-TEST-007）。
- `--stage` 用于直接跳到某个主线阶段截图，验证目标指引落点。
- `--meshaudit` 不需要 D3D：解析 `.fcm` 后检查每个网格的连通性与落地。

### 11.5 资产格式

- `.fcm`：`mesh <NAME>` / `part <name> pivot x y z` / `mat 0xRRGGBB` / `pattern <名称|编号>` /
  `surface <名称|编号>` / `endpart` / `endmesh`，单位为米，原点在物件底面中心。
- 体块原语：`box`、`bevel`、`cyl`、`cone`、`sphere`、`disc`、`plane`、`wall`、`quad`、`tri`。
- 内嵌资源 ID：网格 1–72 连续编号，材质 1001–1013 连续编号（清单见 `Resources/Resources.rc`）。

### 11.6 可交互动画构件

```cpp
enum class AnimPropKind : std::uint8_t { DOOR = 0, CURTAIN = 1 };

struct AnimPropDef {
    std::string id;                  // 交互/调试按它定位
    AnimPropKind kind;
    Vec3 position;                   // 门：铰链底部；帘：门洞中心底部
    float yawDegrees;                // 关闭状态朝向
    float width;                     // 门扇宽 / 门帘总宽
    float height;
    float openAngleDegrees;          // 带符号，决定推门方向
    float openSpeed;                 // 单位值/秒
    bool startOpen;
};
// SceneDef::animProps 承载；运行时由 GameRenderer 管理开度。
```

现有构件：`bar_door`（街道 / 室内各一份）、`harbor_door`、`booth_curtain`。
新增门或帘只需在 `World_Scenes.cpp` 里追加一条 `AnimProp`，
再由交互逻辑调用 `m_renderer.SetAnimPropOpen(id, true)`。

### 11.7 碰撞世界与相机避让

```cpp
struct Box {
    Vec3 center;
    Vec3 half;
    float cosYaw;
    float sinYaw;
    bool enabled;
};

int  AddBox(const AABB& aabb);                       // 轴对齐，返回句柄
int  AddOrientedBox(Vec3 center, Vec3 half, float yawRadians);
void SetEnabled(int handle, bool enabled);           // 门扇随开度切换，不删建
bool Blocked(const Vec3& foot, float radius) const;  // 按 kBodyHeight = 1.7 m 求交
bool Move(Vec3& position, Vec3 delta, float radius) const;  // 先 X 后 Z，可滑墙
bool PointBlocked(const Vec3& point, float padding) const;
bool LineBlocked(const Vec3& from, const Vec3& to) const;
```

- 盒与圆的判定在盒的局部空间做：`ToLocal` 用 `Mat4::RotationY` 的逆
  （`lx = c*dx - s*dz`、`lz = s*dx + c*dz`），与渲染层的行向量约定一致，
  增了偏航旋转就等于有了 OBB，不必再投影成 AABB。
- `position.y` 是**脚底**，所以判定用 `[y, y + kBodyHeight]` 垂直区间，
  而不是 `y ± radius`。
- 道具碰撞盒由网格包围盒推导（`LoadScene`），门扇碰撞盒由 `SyncAnimPropCollider`
  在开度变化时切换 `enabled`（开度 < 0.35 才挡人）。

相机避让（`GameApp::UpdateCamera`）：在切机位混合完成后额外叠加一个
**平滑修正量**（`m_cameraCorrection` / `m_cameraTargetCorrection`，时间常数 ≈0.2 s）：

```text
head = 玩家位置 + (0, 1.45, 0)
clear(eye) = !PointBlocked(eye, 0.28) && !LineBlocked(eye, head)
若 !clear(标称机位)，按“改动最小 → 最大”依次尝试：
  ① 沿 head→eye 拉近：t = 0.85 → 0.30（步长 0.07），y ≥ head.y + 0.85
  ② 绕玩家换方位：以 (0.55, |flat|) 为半径，方位角 ±15°×step（step 1..6），y = head.y + 1.15
  ③ 抬高俯视：head 外移 3.6 → 1.6 m（步长 0.4），高度 2.6 → 4.2 m（步长 0.4）
  ④ 退到 head + (0, 2.6, 0)
一旦触发修正，注视点同步收到 head，角色必定落在画面中央
```

> ② 必须排在 ③ 之前：直接抬到俯视会让箱顶占满画面，读起来像相机坏了；
> 换个侧后方方位仍保持常规的 3/4 平视，是玩家更能接受的结果。
> 修正量与切机位混合分开平滑，所以“区域切换”的 0.55 s 过渡不会被避让逻辑干扰；
> 反过来，避让也不会改写 `m_cameraStart/m_cameraTarget`，不会累积漂移。

### 11.8 HUD 内容尺寸

- 所有带图标的状态块（金钱/弹药/医疗包/武器槽）宽度必须先算内容再定框：
  `TagContentWidth(icon, text, px) = 12 + 4 + TextWidth(...)`，
  绘制统一走 `GameUI::DrawTag(rect, icon, text, px, ...)`，内容在 `rect` 内**双轴居中**。
- 硬编码面板宽度 + 左对齐文字是真实踩过的坑：右侧留白只剩 2 px、
  文字却从 6 px 处起，钱数看起来“压”在边框上。

---

## 12. 测试覆盖与验收清单

> 测试**规则**见 `../Rules/Testing.md`；工具用法见 `../../Tools/README.md`。
> 本节只记录“当前覆盖了什么、用什么判据验收”，所有检查都必须无头运行（R-TEST-002）。

### 12.1 单元测试覆盖（`Tools/UnitTests`）

| 分组 | 用例 |
| --- | --- |
| 数学 | 向量长度/归一化、点积叉积、XZ 距离、偏航与方向互转、平移矩阵、绕 Y 旋转、透视矩阵系数、深度随距离增长 |
| 碰撞 | 圆与 AABB 相交/分离、圆推出、线段命中与未命中、射线与圆、射线 与地面 |
| 背包 | 初始金钱、购买成功/失败、弹药上限、医疗包上限、货币收支 |
| 任务 | 主线阶段推进、支线阶段推进、非法回退被拒绝 |
| 对话 | 逐字显示、选项切换、确认跳转、完成事件、非法目标索引 |
| 剧情 | 全部对白集的节点合法性与可启动性、结局分支存在 |

当前结果：**103 / 103 通过**。

### 12.2 主线流程（`--flow`）

按真实接口顺序推进，验证状态机而不是画面：

1. 新游戏 → 序章对白 → 进入可操作状态
2. 进入酒吧 → 与小帅对话 → 目标切到大美
3. 与大美对话 → 主线进入“领取装备”
4. 与小帅二次对话 → 接受支线
5. 与东子对话 → 打开商店 → 关闭后获得新手装备
6. 离开酒吧 → 上车 → 抵达铁港
7. 拾取零件 → 支线进入“已获得零件”
8. 搬起货物 → 触发警报 → 特工出现
9. 清理特工 → 目标切到“返回酒吧”
10. 返回街道 → 进入酒吧 → 交付零件 → 支线完成
11. 与大美对话 → 选择“我接” → 进入结局 → 奖励结算

当前结果：**25 / 25 通过**。

### 12.3 战斗与资源检查

| 检查 | 判据 | 现状 |
| --- | --- | --- |
| `--combat` | 准星压敌人连续开火必须扣血；抬向天空开火时俯仰 ≤ `AIM_PITCH_LIMIT`；子弹不撞天花板消失 | 6 / 6 |
| `--phys` | ① 关着的门扇挡住门洞（位移 < 0.85 m）；② 推开后可通过（> 1.2 m）；③ 车身中心仍挡人；④ 旋转车身轮廓外无空气墙；⑤⑥ 开阔处角色在画面内且到机位无遮挡；⑦⑧ 集装箱后角色仍在画面内且到机位无遮挡 | 8 / 8 |
| `--meshaudit` | 每个 `.fcm` 网格在 3.5 cm 容差内连通且整体底面贴地（挂装件白名单）；材质 0–12 号槽齐全且 `.fcm` 中的材质名均可识别 | 72 / 72，材质 PASS |
| `--open <id>` | 门/门帘的关闭 / 中间态 / 全开三态截图，铰链正确且不穿墙 | 三态截图 |

### 12.4 视觉验收清单

离屏截图需逐张确认（`Temp/Screenshots/`）：

- [ ] 启动加载：标题、进度条、步骤文字与百分比齐全，无纯黑帧。
- [ ] 标题界面：标题、副标题、开始提示、操作说明清晰可读。
- [ ] 酒吧外：砖墙、门洞暖光、路灯、积水、雨丝、霓虹可辨认；无大面积死黑；橱窗能看见店内。
- [ ] 酒吧内：吧台、酒柜、冰箱、水槽、啤酒龙头、卡座（三面包厢）、圆桌、椅子、点唱机、终端可辨认；
  木纹、黄铜、玻璃、布料、砖墙的反射明显不同。
- [ ] 铁港：纸箱、木箱、油桶、集装箱、货架、线缆盘、工作台、吊灯、敌人可辨认；
  纸箱有皱纹与胶带，金属容器有锈与高光。
- [ ] 对话框：头像、姓名、正文、选项、继续箭头、快进进度条齐全，对比度足够。
- [ ] 商店：商品名、说明、价格、余额、操作提示齐全。
- [ ] 任务日志：主线/支线/物品/操作四块信息完整。
- [ ] 暂停、死亡、结局：遮罩与文案完整，不遮挡关键信息。
- [ ] HUD：武器槽显示当前是“手枪”还是“空手”，与手上模型一致。
- [ ] HUD：金钱/弹药/医疗包/武器槽的图标 + 文字在面板内**双轴居中**，不压边框。
- [ ] 准星：`--mouse 720 405` 截图放大后，四条臂与中心点关于中心像素格严格对称。
- [ ] 铁港：角色走到集装箱后面时，机位会拉近/抬高，角色仍在画面内。
- [ ] 所有界面在中文字体下无豆腐块、无截断。

### 12.5 手动验收

1. 用与 `Target.exe` 不同的产物名构建（例如 `make release TARGET_FILE_NAME=TargetDev`），
   避免覆盖正在运行/测试的二进制。
2. 用键鼠完整走一遍主线，确认没有输入卡死、镜头穿墙、敌人卡住。
3. 目标指引逐阶段核对：上车阶段指车、铁港撤退指出口、街道撤退指酒吧门口。
