# Resources 目录说明

> 本目录存放**可审阅、可 diff 的文本资产**与 `windres` 资源脚本。
> 仓库中没有任何图片、音频或字体文件：所有画面与声音都由几何、程序化图案、
> 着色器与代码合成产生。最终 exe 通过 `windres` 把网格库以 `RCDATA` 内嵌，
> 运行时不读取任何外部文件。

---

## 1. 目录结构

```text
Resources/
├─ Meshes/                  # 网格模型：一个文件一个完整模型，按用途分类
│  ├─ Bar/                  # 酒馆内元素：卡座、酒桌、酒柜、酒架、龙头、收银机…
│  ├─ Street/               # 街道：汽车、路灯、穿虹招牌、垃圾桶、锥桶、售货机…
│  ├─ Harbor/               # 铁港仓库：集装箱、叉车、货物、货架、油桶、工作台…
│  ├─ Misc/                 # 通用杂物：纸箱、木箱、塑料箱、托盘、油布、瓶、酒桶…
│  └─ Fixtures/             # 建筑构件与家具：门框、卷帘门、窗、灯具、管线、椅子…
├─ Materials/               # 材质描述：一个材质一个 .fmat 文件
│  ├─ plaster.fmat          # 灰泥 / 混凝土
│  ├─ wood.fmat             # 木材
│  └─ …（共 13 个）
├─ Resources.rc             # 资产清单：把每个 .fcm / .fmat 以 RCDATA 嵌入 exe
└─ README.md                # 本文件
```

命名约定：网格文件名就是网格名（`PROP_CAR.fcm` 内部只有 `mesh PROP_CAR`），
材质文件名就是材质名（`wood.fmat` 内部是 `material wood`）。

构建关联：根 `Makefile` 把 `Resources/Meshes/**/*.fcm` 作为 `Resources.rc` 的依赖，
**改动任何 `.fcm` / `.fmat` 后重新 `make` 即可生效**，不需要改代码；
但新增文件必须同步登记到 `Resources.rc`（R-BUILD-002）。

---

## 2. 为什么用文本网格

1. **可审阅**：`.fcm` 是纯文本，能 `git diff`，也能直接读出不合理的尺寸或材质。
2. **零二进制**：没有 `.obj/.gltf/.png`，避免仓库体积膨胀与无法审查的二进制资产。
3. **低清多面体**：所有造型由少量平面构成，靠色块与光照建立体积，符合美术方向。
4. **程序化材质**：表面细节由着色器按图案编号生成，不依赖贴图，缩放不失真。

---

## 3. `.fcm` 格式

一条命令一行，`#` 开头为注释。坐标单位为**米**，物件原点位于底面中心。

```text
mesh <网格名>                       # 开始一个网格（全局唯一，供 Prop 引用）
part <部件名> pivot <x> <y> <z>     # 开始一个部件；pivot 为骨骼旋转支点
mat 0xRRGGBB                        # 后续面片的基色
pattern <编号>                      # 表面图案（见第 4 节）
surface <材质名>                     # 反射模型（见第 5 节）
uvscale <倍率>                       # 纹理密度：每米重复多少次图案，默认 1.0
box    <cx> <cy> <cz> <hx> <hy> <hz> [yaw]     # 盒体：中心 + 半长
bevel  <cx> <cy> <cz> <hx> <hy> <hz> <bevel> [yaw]
cyl    <bx> <by> <bz> <rBottom> <rTop> <height> <segments>
cone   <bx> <by> <bz> <radius> <height> <segments>
sphere <cx> <cy> <cz> <radius> <segments> <rings>
plane  <cx> <cy> <cz> <halfX> <halfZ>
wall   <cx> <cy> <cz> <halfWidth> <halfHeight> <yawDegrees>  # 双面薄墙
quad   <x0> <y0> <z0> <x1> <y1> <z1> <x2> <y2> <z2> <x3> <y3> <z3>
tri    <x0> <y0> <z0> <x1> <y1> <z1> <x2> <y2> <z2>
endpart
endmesh
```

说明：

- `box` 的 `h*` 是**半长**，例如 `box 0 0.5 0 1.0 0.5 1.0` 得到 2×1×2 米的方块。
- `bevel` 用于柔化硬边，是低多边形的主要造型手段。
- `uvscale` 会按物体自身局部坐标烘焙 UV，因此大墙面与小桌面各有合适的纹理密度，
  不会出现“所有东西都是同一块水泥砖”的问题。
- 同一网格里可以为不同部件设置不同 `mat / pattern / surface / uvscale`。

---

## 4. 表面图案（`pattern`）

图案由像素着色器按世界/局部 UV 生成，编号对应 `SurfacePattern`：

| 编号 | 名称 | 用途 |
| --- | --- | --- |
| 0 | 平涂 | 素色金属、台面 |
| 1 | 砖缝 | 外立面砖墙 |
| 2 | 木纹 | 地板、吧台、货箱 |
| 3 | 金属加强筋 | 铁皮、屋顶桁架 |
| 4 | 锈蚀 | 老旧钢构件 |
| 5 | 织物 | 沙发、油布、窗帘 |
| 6 | 混凝土 | 地面、墙体 |
| 7 | 纸箱 | 纸板压痕、褶皱与胶带 |
| 8 | 纸张 | 海报、标签、涂装 |
| 9 | 玻璃 | 窗玻璃反光条纹与污渍 |
| 10 | 瓷砖 | 吧台前瓷砖带 |
| 11 | 棋盘 | 装饰地面 |
| 12 | 皮革 | 卡座坐垫 |
| 13 | 橡胶 | 轮胎、地垫 |
| 14 | 自发光 | 霓虹、屏幕、灯罩 |
| 15 | 瓦楞 | 集装箱竖向波纹 |
| 16 | 金属拼板 | 接缝 + 铆钉 |
| 17 | 木桶竖板 | 油桶/酒桶板缝与铁箍 |
| 18 | 地毯 | 短绒与边缘磨损 |
| 19 | 警示斜条 | 危险区域标识 |
| 20 | 装甲板 | 倒角 + 螺栓 |
| 21 | 帘布褶皱 | 门帘、幕布 |
| 22 | 粗石 | 石砌基础 |
| 23 | 沥青 | 车行道细骨料与补丁 |
| 24 | 方砖地坪 | 人行道、仓库地坪分缝 |
| 25 | 小方石 | 老巷卵石路面 |
| 26 | 金属格栅 | 排水沟、井盖、踏板 |
| 27 | 小规格瓷砖 | 吧台前区、厨房 |
| 28 | 镀铬饰条 | 车身与家电的窄高光条 |

---

## 5. 表面材质（`surface`）

材质**不再写死在着色器里**：每个材质是 `Materials/<名称>.fmat` 这样的文本文件，
由 `RenderDevice::SetMaterialTable` 上传到像素着色器的 b2 常量缓冲。
改高光/反射只需要改文件，不需要改代码。

```text
material wood          # 材质名，与 .fcm 里的 `surface wood` 对应
index 1                # 编号，必须与 SurfaceMaterial 枚举一致
power 18               # 高光锐度（Blinn-Phong 指数）
specular 0.08          # 高光强度
metalness 0            # 金属感：高光向 albedo 染色
diffuse 1.00           # 漫反射比例
env 0.05               # 环境反射强度
```

| 名称 | 编号 | 表现 |
| --- | --- | --- |
| `plaster` | 0 | 完全漫反射（灰泥/混凝土） |
| `wood` | 1 | 低高光，带一点清漆 |
| `metal` | 2 | 哑光金属，反射偏灰 |
| `polished` | 3 | 抛光金属，窄而亮的强高光 |
| `glass` | 4 | 低漫反射 + 强菲涅尔，走透明队列（alpha 0.10–0.48） |
| `plastic` | 5 | 中等高光，纯介质反射 |
| `cardboard` | 6 | 极低高光 |
| `fabric` | 7 | 几乎无高光 |
| `ceramic` | 8 | 宽高光（搪瓷灯罩、瓷杯） |
| `rubber` | 9 | 微粗糙 |
| `liquid` | 10 | 镜面反射（积水） |
| `emissive` | 11 | 自发光表面 |
| `tinted` | 12 | 镀膜玻璃（车窗/橱窗）：底色深、反射弱（alpha 0.16–0.60） |

别名（`.fcm` 里可以这么写）：`concrete`→plaster、`steel`→metal、`chrome`/`brass`→polished、
`paper`→cardboard、`cloth`→fabric、`enamel`→ceramic、`asphalt`→rubber、`water`→liquid、
`lamp`→emissive、`tint`→tinted。别名表在 `Render_Materials.cpp::ResolveMaterialIndex`。

玻璃类道具在 `World_Scenes` 中以 `transparent = true` 注册，渲染器会把它排到
不透明几何之后绘制，并关闭深度写入，因此能透过玻璃看到室内。

---

## 6. 当前资产清单

| 目录 | 模型数 | 主要内容 |
| --- | --- | --- |
| `Meshes/Bar/` | 18 | 吧台柜、酒架、酒瓶架、卡座、酒桌、吧凳、点唱机、龙头、收银机、冰箱、水槽、啤酒箱、酒杯（吊灯/壁灯/吊扇/地毯/海报/音箱/终端） |
| `Meshes/Street/` | 10 | 汽车、垃圾桶、路灯、霓虹招牌、售货机、锥桶、路桩、店铺招牌、垃圾箱、街边纸箱堆 |
| `Meshes/Harbor/` | 10 | 集装箱、叉车、任务货物、油桶、货架、警戒栏、线缆盘、吊钩、工作台、纸板堆 |
| `Meshes/Misc/` | 17 | 纸箱 A/B/C、通用纸箱、木箱大小、塑料箱、托盘、酒桶、啤酒桶、酒瓶、酒杯、烟灰缸、油布、零件、积水、酒箱 |
| `Meshes/Fixtures/` | 17 | 门框、卷帘门、窗框/玻璃/窗内景、窗栅、空调、管线、消防器、植物、菜单板/标识板、衣帽架、台灯、吊灯、椅子 |
| `Materials/` | 13 | `plaster`、`wood`、`metal`、`polished`、`glass`、`plastic`、`cardboard`、`fabric`、`ceramic`、`rubber`、`liquid`、`emissive`、`tinted` |

新增模型的流程：

1. 在对应类别目录下新建 `<PROP_NAME>.fcm`，只写一个 `mesh ... endmesh`；
2. 在 `Resources.rc` 里追加一行数字 ID（网格从 1 起连续编号，见该文件头部说明）；
3. 在 `Components/World/Src/World_Scenes.cpp` 里用 `Prop("PROP_NAME", ...)` 放置；
4. 重新 `make`，并跑 `OffscreenTest --meshaudit` 确认整体连通、贴地、材质名可识别。

新增材质的流程：

1. 在 `Materials/` 下新建 `<name>.fmat`（`material` / `index` / `power` / `specular` /
   `metalness` / `diffuse` / `env`）；
2. 在 `Shared_Types.hpp` 的 `SurfaceMaterial` 里加同名枚举（编号必须一致）；
3. 在 `Render_Materials.cpp` 的 `ResolveMaterialIndex` 里登记名称（可带别名）；
4. 在 `Resources.rc` 里追加一行（材质从 1001 起连续编号）。

---

## 7. 约束

1. **不入库任何二进制素材**：`.png/.jpg/.wav/.ttf/.obj/.bin` 一律不允许。
   截图与临时导出只写 `Temp/`（已被 `.gitignore` 忽略）。
2. 文件名与网格名使用 ASCII 大写 + 下划线，例如 `PROP_BOTTLE_RACK`。
3. 文本文件统一 **UTF-8（无 BOM）+ LF**，由 `.gitattributes` 锁定。
4. 不写机器绝对路径、用户名或密钥。
5. 新增图案或材质时必须同步更新：`Shared_Types.hpp` 枚举、`Materials/<名称>.fmat`、
   `Render_Materials.cpp` 的名称表、`Resources.rc` 的 ID，以及本文件第 4/5 节的表格。
6. 造型优先“少面 + 明确色块”；单个道具建议不超过 200 个三角形。
7. **一个 `.fcm` 只放一个模型整体**：文件名与 `mesh` 名一致，按用途放进
   `Bar/`、`Street/`、`Harbor/`、`Misc/`、`Fixtures/` 之一；不要在一个文件里堆多个模型。
