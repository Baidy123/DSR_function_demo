# Scene_Polish · 场景建模补全、交互动画与弹道修正 — Progress

Last-Modified: 2026-12-01T16:20:00+08:00

## 已完成

- **S1 酒吧外**：门洞加内衬侧壁、门槛石；新增可开合门扇（`bar_door`）；雨棚补前檐垂布与两侧挡布；
  橱窗玻璃改镀膜玻璃并让背板更亮更靠前；立牌缩到 0.52 并贴墙。
- **S2 酒吧内**：东侧卡座改成三面围合的包厢（西隔断 + 临房间两段 + 门楣 + 顶部压条 + 踢脚 + 黄铜帘杆），
  新增门帘 `booth_curtain`；卡座朝向由 180° 改为 0°（靠背朝墙）；大美移到 (5.75, -3.55)。
- **S3 铁港**：`PROP_CONTAINER` 端门/门缝/锁杆整体外移到箱体表面之外，消除共面闪烁；新增 `harbor_door`。
- **S4 交互动画**：`GameRenderer` 新增单位门扇与门帘网格、`UpdateAnimProps` / `SetAnimPropOpen` /
  `AnimPropOpen` / `DrawAnimProps`；`GameApp` 在进入/离开酒吧、离开仓库、与开启大美对话时触发。
- **S5 弹道**：`AimPointFromMouse` 不再返回“天上的点”；`FirePlayerWeapon` 限制俯仰角并加入辅助瞄准；
  新增 `--combat` 离屏回归。

## 验证

- `make release TARGET_FILE_NAME=TargetDev -j4`：零警告。
- `make -C Tools -j4`：通过。
- `UnitTests`：`PASSED: 103  FAILED: 0`。
- `OffscreenTest --flow`：`PASSED=25 FAILED=0`。
- `OffscreenTest --combat`：`PASSED=6 FAILED=0`。
- 截图（`Temp/Screenshots/`）：`v3_street`（橱窗透光）、`v4_door_open`（门全开）、
  `v5_door_mid`（门中间态）、`v2_bar_booth` / `v2_bar_booth_open`（门帘关闭 / 全开）、
  `v5_curtain_mid`（门帘中间态）、`v4_harbor`（集装箱端门）。

## 未做/后续

- 门扇关闭时不做碰撞（门洞本身可通行），避免把玩家卡在门口。
- 铁港的卷帘门（东侧）仍为静态道具，本轮不做开合。
- 包厢内部只加了壁灯与告示，后续可补桌面陈设。
