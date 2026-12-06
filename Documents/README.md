# Ember of Free City — 文档索引

Last-Modified: 2026-12-07T12:00:00+08:00

本文件是 `Documents/` 的**唯一目录索引与状态摘要**。详细行为以 `Design_Features/` 与 `Rules/` 为准；
本文件不复制规格正文（R-DOC-004）。入口与工作方式见仓库根 `AGENTS.md`。

## 1. 目录结构

```text
AGENTS.md                     # 仓库根：阅读顺序、优先级、每轮文档义务、任务分级
Documents/
  README.md                   # 本文件（唯一索引与状态摘要）
  Rules/                      # 当前有效约束（R-* ID）+ ChangesLog.md
  Design_Features/            # 当前有效功能与行为（F-* ID）+ ChangesLog.md
  Tasks/                      # 大任务 Plan / Progress / Report
  Archives/                   # 轮次简报、跨域决策、原始剧本
```

ChangesLog 只有两份：`Rules/ChangesLog.md`（规则与文档流程）与
`Design_Features/ChangesLog.md`（功能与行为）。跨类变更用同一个 Change Set ID 两边同写。

## 2. 阅读顺序

1. 本文件的 Feature / Task 状态表，决定下一步读哪份文件；
2. 与任务相关的 `Rules/*.md`（至少 `Documentation.md` 与 `Scope.md`）；
3. 与任务相关的 `Design_Features/*.md`；
4. 需要“为什么”时读 `Archives/Decisions.md`；
5. 大任务读 `Tasks/<Task>/Plan.md`；
6. `Archives/Agent_Memory.md` 只在需要了解上一轮做了什么时浏览，不作为规范。

## 3. 规则索引（`Rules/`）

| 文件 | 范围 | 主要 ID |
| --- | --- | --- |
| `Scope.md` | 项目定位、完成标准、非目标、创作边界（最高优先级） | R-SCOPE-001…004 |
| `Layout_Naming.md` | 目录结构、目录硬性规则、文件与标识符命名 | R-LAYOUT、R-NAME-001…006 |
| `Code.md` | C++17、RAII、分层、头文件、注释契约、错误处理、布局来源唯一 | R-CODE-001…009 |
| `Build.md` | 构建入口、目录登记、静态链接、D3D11、RCDATA、`-Wall`、产物命名 | R-BUILD-001…007 |
| `Assets.md` | UTF-8/LF、禁止二进制、美术三来源、图案+材质成对、路径与密钥 | R-ASSET-001…008 |
| `Art_Interaction.md` | 分辨率与放大、世界尺度、色板、场景氛围、UI 风格、交互反馈 | R-ART-001…010 |
| `Testing.md` | 针对性测试、无头、工具分工、断言、中间态、提交前清单 | R-TEST-001…008 |
| `Repository_Git.md` | 提交身份、分支、按节点提交、不推送、`Temp/`、工作区检查 | R-GIT-001…006 |
| `Documentation.md` | 每轮文档义务、ChangesLog、任务生命周期、简报、收口对账 | R-DOC-001…012 |

## 4. 设计索引（`Design_Features/`）

| 文件 | 内容 | 何时读 |
| --- | --- | --- |
| `World.md` | 世界观、地理、势力、基调、空间动线 | 写剧情或搭场景时 |
| `Characters.md` | 四名原始角色 + 三类敌人 + 配色与强度 | 改角色或对白时 |
| `Story.md` | 主线/支线结构、台词基调、结局、数据结构 | 改剧情时 |
| `Gameplay.md` | 操作、移动与相机、战斗、商店、任务、交互 | 改玩法时 |
| `Art.md` | 渲染规格、光照模型、图案与材质表、`.fcm` 格式、UI 视觉 | 调画面时 |
| `Technical.md` | 组件职责、渲染管线、数学约定、文字渲染、性能预算、技术债、**接口契约**、**测试覆盖与验收清单** | 改引擎、改接口或验收时 |

## 4.1 归档（`Archives/`）

| 文件 | 内容 |
| --- | --- |
| `Agent_Memory.md` | 工作轮简报（时间戳 + 作者 + 1–3 条），非规范 |
| `Decisions.md` | 跨 Feature / Rule 的决策索引（active / superseded） |
| `Scene_Script.md` | 原始剧本（由 `场景剧本.docx` 转换，唯一设定来源，R-SCOPE-004） |

## 5. Feature 状态

状态：`planned / in_progress / implemented / verified / deprecated`。

| ID | 功能 | 状态 | 规格文件 | 验收 |
| --- | --- | --- | --- | --- |
| F-CORE-001 | 组件分层与依赖方向 | verified | `Design_Features/Technical.md` | 审查 include 方向 |
| F-CORE-002 | 构建与单文件产物 | verified | `Design_Features/Technical.md` | `make release TARGET_FILE_NAME=TargetDev` |
| F-CORE-003 | 分帧启动与加载界面 | verified | `Design_Features/Technical.md` | `--boot` 截图；加载界面 ≤ 0.5 s 出现 |
| F-REND-001 | 3D 管线与后处理 | verified | `Design_Features/Technical.md` | `OffscreenTest` 截图 |
| F-REND-002 | 程序化图案与材质 | verified | `Design_Features/Art.md` | 截图确认材质差异；`--meshaudit` 材质审计 |
| F-REND-003 | 文字渲染与 UI 高清化 | verified | `Design_Features/Art.md` | 截图文字锐利 |
| F-REND-004 | 启动加载界面 | verified | `Design_Features/Art.md` | `--boot` 截图 |
| F-WORLD-001 | 场景与地形体块 | verified | `Design_Features/World.md`、`Design_Features/Art.md` | 三场景截图 |
| F-WORLD-002 | 碰撞世界 | verified | `Design_Features/Technical.md` | `UnitTests` 碰撞组 |
| F-WORLD-003 | 门 / 门帘动画几何 | verified | `Design_Features/Art.md`、`Design_Features/Technical.md` | `--open` 三态截图 |
| F-WORLD-004 | 网格整体性与落地 | verified | `Design_Features/Art.md`、`Design_Features/Technical.md` | `--meshaudit` 72/72 |
| F-WORLD-005 | 资产按类型分文件管理 | verified | `Design_Features/Art.md` | 一模型一 `.fcm`、一材质一 `.fmat` |
| F-CHAR-001 | 骨骼与角色建模 | verified | `Design_Features/Characters.md`、`Design_Features/Technical.md` | `--pose` 截图 |
| F-CHAR-002 | 敌人类型与强度 | verified | `Design_Features/Characters.md` | `--flow` 遭遇战 |
| F-GAME-001 | 移动与相机 | verified | `Design_Features/Gameplay.md` | `--flow`、机位截图 |
| F-GAME-002 | 战斗与武器槽 | verified | `Design_Features/Gameplay.md` | `UnitTests`、`--pose aim\|melee`、`--combat` |
| F-GAME-003 | 交互与对话（含快进） | verified | `Design_Features/Gameplay.md` | `UnitTests`、`--ui dialogue` |
| F-GAME-004 | 商店 / 背包 / 任务日志 | verified | `Design_Features/Gameplay.md` | `UnitTests` |
| F-GAME-005 | HUD / 暂停 / 死亡 / 结局 | verified | `Design_Features/Gameplay.md` | `--flow`、HUD 居中截图 |
| F-GAME-006 | 门与门帘交互动画 | verified | `Design_Features/Gameplay.md` | `--open bar_door` / `--open booth_curtain`、`--phys` |
| F-GAME-007 | 任务目标指引 | verified | `Design_Features/Gameplay.md` | `--stage 4` / `--stage 7` 三场景截图 |
| F-GAME-008 | 开火表现与持枪姿态 | verified | `Design_Features/Gameplay.md`、`Design_Features/Characters.md` | `--pose aim` / `--fire` 截图 |
| F-GAME-009 | 系统鼠标指针可见性 | verified | `Design_Features/Gameplay.md` | 标题菜单/面板实机验证 |
| F-GAME-010 | 碰撞体与模型边界一致 | verified | `Design_Features/Gameplay.md`、`Design_Features/Technical.md` | `--phys` 前四条 |
| F-GAME-011 | 相机视线遮挡处理 | verified | `Design_Features/Gameplay.md` 、`Design_Features/Technical.md` | `--phys` 中二条 + 后二条 |
| F-STORY-001 | 主线闭环 | verified | `Design_Features/Story.md` | `UnitTests`、`--flow` |
| F-STORY-002 | 支线：点唱机 | verified | `Design_Features/Story.md` | `UnitTests`、`--flow` |
| F-AUDIO-001 | 程序化音频 | verified | `Design_Features/Technical.md` | 运行期听感 |
| F-AUDIO-002 | 分场景 BGM 与交互音效 | verified | `Design_Features/Technical.md` §7 | 三场景 + 开门/卷帘/门帘听感 |
| F-TOOL-001 | 测试与验收覆盖 | verified | `Design_Features/Technical.md` §12 | `UnitTests` 103/103、`--combat` 6/6、`--phys` 8/8 |
| F-TOOL-002 | 离屏测试与主线流程 | verified | `Design_Features/Technical.md` §12 | `--flow` 25/25 |
| F-DOC-001 | 文档体系 | verified | `Rules/Documentation.md` | 本轮 R-DOC-011 检查 |

## 6. Task 状态

状态：`planned / active / done / blocked`。

| Task | 状态 | 说明 |
| --- | --- | --- |
| `Boot_And_Model_Fix` | done | 启动加载、模型整体性、橱窗内景、目标指引；文档保留，下一轮按 R-DOC-007 清理 |

已完成的任务目录不在本轮删除（R-DOC-008）；需要旧内容时用
`git log -- Documents/Tasks/<Task>` 与 `git show <commit>:.../Report.md`。

## 7. 当前重点

1. 场景：铁港西侧机位仍被西墙占去一块，可加货架或广告牌丰富立面（F-WORLD-001）。
2. 场景：铁港东侧卷帘门与集装箱端门仍是静态面板，可补开合动画（F-GAME-006）。
3. 资产：新加的可辨识整体必须通过 `--meshaudit`（连通性 + 落地），否则视为未完成（F-WORLD-004）。
4. 材质：玻璃是平面且无折射，只用菲涅尔控制 alpha（F-REND-002）。
5. 碰撞：新增实体道具若不写 `solid` 或缩放后忘记同步碰撞盒，会出现“空气墙”或“穿透”，
   必须补 `--phys` 断言（F-GAME-010）。
6. 相机：新增机位若被箱体挡住，避让会切到俯视视角，观感上像“换了个镜头”，
   布景时应避免机位正对高箱（F-GAME-011）。
7. 音频：场景切换时确认音源不叠加；警报循环需要显式停止（F-AUDIO-001）。
8. 文本纹理缓存无上限，长期运行建议字形图集或 LRU（技术债，见 `Design_Features/Technical.md` §10）。

## 8. 历史索引

旧文档已合并进本轮结构，只在需要考古时按提交查看：

| 提交 | 内容 | 查看命令 |
| --- | --- | --- |
| 本轮规则拆分之前 | `Documents/Project_Rules.md` 原文（12 章单文件） | `git log --all -- Documents/Project_Rules.md` |
| 本轮设计迁移之前 | `Documents/Agent_Mem.md` 原文（状态/历史/契约/日志） | `git log --all -- Documents/Agent_Mem.md` |
| 本轮设计迁移之前 | `Documents/Design_*.md` 六份原文 | `git log --all -- Documents/Design_Technical.md` |
| 本轮文档目录重命名之前 | `Documents/Design/*` 旧路径（现为 `Design_Features/`） | `git log --all -- Documents/Design` |
| 本轮剧本转文本之前 | `Documents/场景剧本.docx` 原文（二进制） | `git log --all -- "Documents/场景剧本.docx"` |
| 本轮删除之前 | `Documents/Test_Plan.md` 与 `Documents/ChangesLog.md` | `git log --all -- Documents/Test_Plan.md` |

## 9. 维护规则

1. 改动行为 → 同步 `Design_Features/`；改动约束 → 同步 `Rules/`；两者都要在对应 `ChangesLog.md` 记录。
2. 改动状态 → 同步本文件 §5/§6/§7，并确保与 `Design_Features/*.md` 顶部状态表一致（R-DOC-011）。
3. 新增工具 → 同步 `Tools/README.md` 与 `Design_Features/Technical.md` §12（R-TEST-004）。
4. 不在文档里写机器绝对路径；路径一律相对仓库根目录（R-ASSET-007）。
5. 文档保持短句与表格，避免长篇叙述；本文件只做索引，不写规格。
6. 不新建根级 ChangesLog，也不新建第二份“总规则”：变更只进 `Rules/` 或 `Design_Features/` 的日志。
