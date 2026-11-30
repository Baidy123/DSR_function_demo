# 目录与命名（Rules · Layout & Naming）

Last-Modified: 2026-12-01T12:00:00+08:00

范围：仓库目录结构、目录硬性规则、文件与标识符命名。

## R-LAYOUT-001（MUST）目录结构

```text
./
├─ AGENTS.md                   # Agent 与人类协作者的唯一入口
├─ Components/                 # 最终产物的功能组件块
│  ├─ Main/                    # 入口、窗口生命周期、内嵌资源装载
│  ├─ Shared/                  # 基础类型、数学、字符串、随机数、日志
│  ├─ Platform/                # Win32 窗口、输入、计时、内嵌资源读取
│  ├─ Render/                  # D3D11 设备、3D 场景管线、文本网格、SpriteBatch、文字纹理、后处理
│  ├─ World/                   # 场景定义、碰撞世界
│  ├─ Game/                    # 角色、渲染编排、剧情、任务、背包、商店、UI
│  └─ Audio/                   # 程序化音乐与音效（waveOut）
│     └─ Inc/ + Src/           # 每个组件必须有 Inc 与 Src
├─ Documents/
│  ├─ README.md                # 唯一索引与状态摘要
│  ├─ Rules/                   # 当前有效约束（含 ChangesLog）
│  ├─ Design/                  # 当前有效设计与行为（含 ChangesLog）
│  ├─ Tasks/                   # 大任务 Plan / Progress / Report
│  ├─ Archives/                # 轮次简报与非规则类决策
│  ├─ Test_Plan.md             # 工具用法、用例覆盖、验收清单
│  ├─ ChangesLog.md            # 根级文档（索引/任务/归档）变更流水
│  └─ 场景剧本.docx            # 唯一原始设定（二进制，只读）
├─ Resources/
│  ├─ Meshes/Props/*.fcm       # 文本网格资产（UTF-8、LF）
│  └─ Resources.rc             # 把 .fcm 以 RCDATA 打进 exe
├─ Tools/                      # 验证工具（独立 Makefile，编译型）
│  ├─ UnitTests/  ├─ OffscreenTest/  ├─ Makefile  └─ README.md
├─ Temp/                       # 临时文件、截图（不入库）
├─ Build/                      # 构建产物（不入库）
├─ Makefile
├─ .gitattributes
└─ .gitignore
```

## R-LAYOUT-002（MUST）目录硬性规则

- `Components/<组件>/Inc` 放头文件，`Components/<组件>/Src` 放源文件。
- `Tools/` 下每个工具同样有 `Inc/` 与 `Src/`，产物写入各自的 `Build/`。
- `Tools/Makefile` 独立于根 `Makefile`；根 `Makefile` 只构建最终游戏。
- `Tools/` 只接受“源码 + 自有 Makefile”的编译型工具，禁止脚本型测试。
- 临时输出、截图、诊断导出一律写 `Temp/`，禁止写入 `Tools/`、`Documents/` 或仓库根目录。

验证：`git status` 无 `Build/`、`Temp/`、`*.o`、`*.exe`；新增目录已登记到 `Makefile`（见 R-BUILD-002）。

## R-NAME-001（MUST）文件名只用 ASCII

文件名只用 ASCII 字母、数字、下划线，禁止空格与中文（`场景剧本.docx` 为唯一历史例外，只读不改名）。

## R-NAME-002（MUST）源码文件以组件名作前缀

`Render_SpriteBatch.cpp`、`Game_Quest.hpp`、`World_Collision.cpp`。
`Tools/` 内同理（`UnitTests_Main.cpp`、`OffscreenTest_Config.hpp`）。

## R-NAME-003（MUST）缩写保持大写

`UI`、`HUD`、`D3D11`、`FS`、`NPC`、`SFX`、`AABB`、`RT`、`ID`。
不把 `UI` 拆成 `Ui`，不写 `uiPtr`、`UiWidget`。

## R-NAME-004（MUST）扩展名与头文件保护宏

1. C++ 头文件 `.hpp`、源文件 `.cpp`；本仓库不写 C 代码。
2. 头文件保护宏固定为“文件名全大写 + 双下划线”：

```cpp
#ifndef __GAME_QUEST_HPP__
#define __GAME_QUEST_HPP__
// ...
#endif // __GAME_QUEST_HPP__
```

## R-NAME-005（MUST）标识符大小写

| 类别 | 规则 | 示例 |
| --- | --- | --- |
| 宏、枚举常量 | 全大写 + 下划线 | `MAX_ENEMY_COUNT` |
| 类、结构体 | 大驼峰 | `SpriteBatch` |
| 函数、局部变量 | 小驼峰 | `DrawScene`、`currentHealth` |
| 成员变量 | `m_` 前缀 | `m_currentTarget` |
| 资产名 | ASCII 大写下划线 | `PROP_LAMPPOST`、`PORTRAIT_PLAYER` |

## R-NAME-006（MUST）常量与语言边界

1. 常量用 `constexpr` 集中定义，禁止魔法数字散落（`SKIP_HOLD_TIME`、`STEP_HEIGHT`、`CAMERA_*`）。
2. 中文只出现在数据、文档与注释中；标识符、文件名、资源名一律 ASCII。

验证：代码审查 + `grep` 检查散落数值；新增常量必须带注释说明单位与用途。
