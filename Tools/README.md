# Tools 目录说明

> 本目录只放**验证工具**。每个工具都有自己的 `Inc/`、`Src/`，并通过 `Tools/Makefile` 编译。
> 工具**不参与**最终游戏产物的构建；根 `Makefile` 永远只构建游戏本体。
> **默认只做针对性测试**，只有用户明确要求“跑一遍所有测试”时才全量执行。

---

## 1. 目录结构

```text
Tools/
├─ Makefile                      # 工具统一构建入口
├─ README.md                     # 本文件
├─ UnitTests/
│  ├─ Inc/UnitTests_Config.hpp
│  └─ Src/UnitTests_Main.cpp
└─ OffscreenTest/
   ├─ Inc/OffscreenTest_Config.hpp
   └─ Src/OffscreenTest_Main.cpp
```

构建产物输出到 `Tools/<工具>/Build/`（已被 `.gitignore` 忽略）。
截图与临时文件统一写 `Temp/`，禁止写入 `Tools/` 或仓库根目录。

---

## 2. 工具清单

| 工具 | 用途 | 依赖 D3D | 产物 |
| --- | --- | --- | --- |
| `UnitTests` | 纯逻辑测试：数学、碰撞、背包、任务、对话、剧情数据完整性 | 否 | `Tools/UnitTests/Build/UnitTests.exe` |
| `OffscreenTest` | 隐藏窗口渲染真实场景/界面并截图；`--flow` 跑完整主线 | 是 | `Tools/OffscreenTest/Build/OffscreenTest.exe` + `Temp/Screenshots/*.bmp` |

当前基线：`UnitTests` **103/103**，`OffscreenTest --flow` **25/25**。

---

## 3. 构建

在项目根目录执行：

```powershell
# 构建全部工具
make -C Tools

# 只构建单元测试
make -C Tools unit

# 只构建离屏测试
make -C Tools offscreen

# 清理产物
make -C Tools clean
```

---

## 4. 运行

### 4.1 UnitTests

```powershell
& .\Tools\UnitTests\Build\UnitTests.exe
```

- 输出 `[PASS]/[FAIL]` 列表与汇总；有失败时退出码非 0。
- 不创建窗口、不初始化 D3D、不读资源文件。

### 4.2 OffscreenTest

```powershell
# 默认：标题界面
& .\Tools\OffscreenTest\Build\OffscreenTest.exe

# 指定场景与界面
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene bar --ui dialogue --out Temp/Screenshots/bar_dialogue.bmp

# 门 / 门帘的三态截图（关闭 → 中间态 → 全开）
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene street --player 0.6 3.2 --open bar_door --frames 8  --out Temp/Screenshots/door_mid.bmp
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene bar    --player 4.7 0.6 --open booth_curtain --out Temp/Screenshots/curtain_open.bmp

# 战斗回归（命中 / 俯仰限制 / 子弹存活）
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --combat

# 碰撞与相机回归（门扇挡人 / 车身轮廓 / 角色始终可见）
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --phys

# 把准星摆到画面正中再截图（隐藏窗口收不到 WM_MOUSEMOVE）
& .\Tools\OffscreenTest\Build\OffscreenTest.exe --scene street --mouse 720 405 --out Temp/Screenshots/cross.bmp
```

| 参数 | 取值 | 说明 |
| --- | --- | --- |
| `--scene` | `title` / `street` / `bar` / `harbor` | 载入指定场景 |
| `--ui` | `none` / `dialogue` / `shop` / `journal` / `ending` / `death` / `pause` | 切换到指定界面 |
| `--choice` | `accept` / `wait` | 结局分支（配合 `--ui ending`） |
| `--pose` | `none` / `aim` / `melee` / `walk` | 角色姿态：举枪、近战出拳或原地行走 |
| `--open` | 构件 id（`bar_door` / `harbor_door` / `booth_curtain`） | 打开该门扇/门帘；配合 `--frames` 拍中间态 |
| `--yaw` | 角度（度） | 固定玩家朝向，便于从侧面看持枪姿态 |
| `--mouse` | `x y`（客户区像素） | 指定鼠标位置；准星与鼠标类 UI 靠它定位 |
| `--fire` | 无 | 开一枪后再截图，用于看枪口火焰与抛壳 |
| `--stage` | `0`–`8` | 直接跳到指定主线阶段（验证目标指引落点） |
| `--frames` | 正整数 | 推进帧数，默认 150 |
| `--out` | 路径 | 截图输出，默认 `Temp/Screenshots/<scene>_<ui>.bmp` |
| `--meshes` | 目录 | 文本网格目录（递归），默认 `Resources/Meshes` |
| `--flow` | 无 | 跑完整主线流程并断言，不截图 |
| `--combat` | 无 | 战斗回归：命中扣血、俯仰限制、天空方向子弹不消失 |
| `--phys` | 无 | 碰撞与相机回归（8 条）：关着的门挡人、开门可过、车身中心挡人、旋转车身轮廓外无空气墙、角色被遮挡时仍在画面内且到机位无遮挡 |
| `--meshaudit` | 无 | 网格与材质审计：连通性 + 落地 + 材质名可识别（不需要 D3D） |
| `--boot` | 无 | 保留分帧启动，用于截取加载界面 |

`OffscreenTest` 递归读取 `Resources/Meshes/<类别>/**/*.fcm` 与 `Resources/Materials/*.fmat`
并拼接成网格库与材质库，所以改完 `.fcm` / `.fmat` 重新运行即可看到效果，不需要重新编译 exe。

---

## 5. 注意事项

1. 两个工具都必须**无头**运行：不创建可见窗口、不抢焦点、不抓屏、不移动鼠标。
2. 截图一律写 `Temp/`，不允许写进 `Tools/` 或仓库根目录。
3. 新增工具时：建 `Inc/` + `Src/`，在 `Tools/Makefile` 里加目标，并同步更新本文件、
   `Documents/Design_Features/Technical.md` §12、受影响的 `Documents/Design_Features/*.md`
   与对应 ChangesLog（`Rules/` 或 `Design_Features/`，R-TEST-004、R-DOC-001）。
4. 工具里可以用 `GameApp` 的 `Debug*` 钩子，但正式玩法路径不得依赖这些钩子。
5. 修改渲染相关代码后，至少跑一次 `--scene bar --ui dialogue`、`--scene street --pose aim`
   与 `--flow`，确认 UI、角色姿态与流程不回归。
