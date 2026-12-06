# 测试与验证（Rules · Testing）

Last-Modified: 2026-12-07T12:00:00+08:00

范围：测试执行时机、无头约束、工具分工、断言要求、视觉验收、提交前清单。

## R-TEST-001（MUST）默认只做针对性测试

- 默认只做与本次改动相关的针对性测试，不自动跑全量。
- 只有用户明确要求“跑一遍所有测试”时才全量执行（`UnitTests` + `OffscreenTest --flow` + 截图）。

## R-TEST-002（MUST）所有自动化测试必须无头

- 不抢占鼠标、键盘、屏幕焦点，不做屏幕抓取。
- `OffscreenTest` 用隐藏窗口创建真实渲染管线，输出 BMP 到 `Temp/Screenshots/`。

## R-TEST-003（MUST）工具分工固定

| 工具 | 责任 | 禁止 |
| --- | --- | --- |
| `Tools/UnitTests` | 纯逻辑：数学、碰撞、背包、任务、对话、剧情数据一致性 | 依赖 D3D 与窗口 |
| `Tools/OffscreenTest` | 隐藏窗口真实渲染、场景/界面截图、`--flow` 跑完整主线、`--combat` / `--phys` 行为回归 | 抢占前台窗口 |

- 物理、碰撞、相机这类“看得见但不好截图”的行为，优先补 `--phys` 断言（有数值判据），
  截图只用来补充观感确认。

## R-TEST-004（MUST）改工具必须同步说明

- 修改 `Tools/` 的检查项、参数或输出，必须在同一提交同步：
  `Tools/README.md`（用途/命令/产物/注意事项）与 `Documents/Design_Features/Technical.md` §12（覆盖与清单）。
- 新增命令行开关必须在 `Tools/README.md` 给出可复跑示例。

## R-TEST-005（MUST）行为变化必须附可复核断言

- 新功能或修 Bug 至少增加/更新一个 `Tools` 断言，或在 `Design_Features/Technical.md` §12
  写明人工核对步骤。
- 不能只提供“看起来正常”的截图；像素、状态或数据至少有一个可自动判据。
- 验证命令写进 `Documents/Design_Features/<对应文件>.md` 的“验收”或 §12，不能只留在聊天记录里。

## R-TEST-006（MUST）视觉验收以离屏截图为准

- 禁止占用用户屏幕；截图只写 `Temp/Screenshots/`。
- 提交前按 `Documents/Design_Features/Technical.md` §12.4 清单逐项核对关键画面。

## R-TEST-007（MUST）动画与姿态必须捕获中间态

- 走路、奔跑、瞄准、换弹、近战、受击、死亡等骨骼动画不得只看首尾帧。
- 用 `OffscreenTest --pose aim|melee|walk` 等钩子分别捕获关键姿态；改动动画时必须同步扩展钩子。
- 动画类 Bug 修复后至少附：起始帧 + 中间帧 + 结束帧 三张截图或断言。

## R-TEST-008（MUST）提交前验收清单

- [ ] `make release TARGET_FILE_NAME=TargetDev` 零警告。
- [ ] Release 产物可启动并完成主线。
- [ ] `make -C Tools` 通过；针对性测试全部 PASS。
- [ ] 四名角色形象、对白、性格与 `Documents/Design_Features/Characters.md`、`Story.md` 一致。
- [ ] 商店、支线、战斗失败重试、两个结局可达。
- [ ] 截图写在 `Temp/`，仓库无二进制素材与临时文件。
- [ ] 文档按 R-DOC-001 更新完毕（`Documents/README.md` 状态与对应 ChangesLog 对齐）。

验证：清单逐项打勾；结果写入 `Documents/Design_Features/ChangesLog.md` 或 `Documents/Rules/ChangesLog.md` 的“验证”字段。
