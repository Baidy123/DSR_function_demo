# Design ChangesLog

Last-Modified: 2026-12-01T13:20:00+08:00

本文件管理 `Documents/Design/` 内所有设计文件；最新在最上方。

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
