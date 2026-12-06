# 项目定位与创作边界（Rules · Scope）

Last-Modified: 2026-12-06T10:10:00+08:00

范围：项目定位、完成标准、非目标、创作边界。本文件夹内其余规则都为满足这些目标服务；
本文件的创作边界优先于一切实现偏好。

## R-SCOPE-001（MUST）项目定位

| 项目 | 内容 |
| --- | --- |
| 作品名 | 《余烬自由城》 / **Ember of Free City** |
| 类型 | 复古低清多面体（low-poly）第三人称叙事动作 Demo |
| 主题 | 接入、归属、灰色生存；自由城的霓虹与制度性排斥 |
| 输入 | `Documents/Archives/Scene_Script.md`（唯一原始设定，角色设定必须保护）+ 远端 Godot 仓库的既有世界观 |
| 产出 | 单个 `Build/Release/Target.exe`，双击即玩，不依赖外部资产或运行时 DLL |
| 时长 | 15–25 分钟（探索、对话、商店、一场遭遇战、结局） |
| 技术栈 | C++17 + Win32 + Direct3D 11 + 自研 3D/UI/音频管线（无第三方引擎、无第三方运行时库） |
| 构建 | MinGW-w64（`x86_64-win32-seh-rev0` 16.1.0）+ GNU Make |

## R-SCOPE-002（MUST）完成标准（Definition of Done）

1. 标题界面进入游戏，可完成“进酒吧 → 接委托 → 铁港仓库取货 → 遭遇公司特工 → 返回酒吧交差 → 结局”的闭环。
2. 四名原始角色（小明、大美、东子、小帅）形象可辨认、对白符合原剧本性格。
3. 商店、支线（点唱机零件）、战斗、任务日志、暂停、死亡、结局界面全部可用。
4. Release 产物为单文件静态 exe；资源以文本资产 + 程序化生成的方式内嵌。
5. `Tools` 下至少有 `UnitTests`（纯逻辑）与 `OffscreenTest`（离屏截图 + 主线流程）两个编译型工具。
6. 所有源码、资源、文档符合 `Documents/Rules/` 下的命名、注释、编码与换行规范。

## R-SCOPE-003（MUST）非目标

- 不做联网、云存档、多语言、手柄、开放世界。
- 不引入图片/音频/字体等二进制素材；美术一律来自程序化几何与着色器。
- 不引入第三方引擎、第三方运行时库、需要安装的依赖。

## R-SCOPE-004（MUST）创作边界（最高优先级）

1. **原始角色不可改写**：姓名、身份、背景、性格、动机、人物关系必须与 `Archives/Scene_Script.md` 一致。
2. 允许扩展：世界观细节、城市地理、组织与科技名词、敌人类型、支线事件、视觉设计。
3. 扩展与原文冲突时以原文为准，并在 `Documents/Archives/Decisions.md` 与
   `Documents/Design_Features/ChangesLog.md` 登记冲突点与取舍。
4. 基调保持“克制的赛博黑色”：不惰情、不说教，用环境、交易和短对白表达制度性困境。
5. 不添加与原文气质不符的要素（魔法、无厘头搞笑、过度血腥）。

验证：对白与角色设定对照 `Documents/Design_Features/Characters.md`、`Documents/Design_Features/Story.md`；
冲突登记见 `Documents/Design_Features/ChangesLog.md`。
