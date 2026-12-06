# 资源与编码（Rules · Assets）

Last-Modified: 2026-12-06T14:30:00+08:00

范围：文本编码、换行、二进制禁入、美术资产的三处来源、命名与隐私。

## R-ASSET-001（MUST）UTF-8（无 BOM）+ LF

- 所有文本文件 UTF-8（无 BOM）+ LF；唯一例外：Windows 专用 `.bat` 用 CRLF。

## R-ASSET-002（MUST）新扩展名登记 `.gitattributes`

- 新增文本扩展名必须同步登记到 `.gitattributes`。
- `eol` 取值必须小写（`lf` / `crlf`）；大写会被忽略（本工作区 `core.autocrlf=false`、`core.eol=lf`）。

## R-ASSET-003（MUST）禁止入库二进制素材

- `.png`、`.bmp`、`.jpg`、`.wav`、`.ttf`、`.bin`、`.docx` 等一律不入库；截图与导出只写 `Temp/`。
- 原始剧本已转为纯文本 `Documents/Archives/Scene_Script.md`，仓库内不再保留任何二进制文档。

## R-ASSET-004（MUST）三维美术只来自四处

1. 代码内几何：`Components/World`（房间、墙、台面等体块）、`Components/Game/Game_Characters`（角色骨架）。
2. 文本网格 `.fcm`：`Resources/Meshes/<类别>/PROP_*.fcm`（**一个文件一个模型整体**）。
3. 材质描述 `.fmat`：`Resources/Materials/<名称>.fmat`（一个文件一个材质）。
4. 着色器程序化图案：`Render_Device` 中的 `ApplyPattern`。

四者都必须可用文本审阅与 diff。

## R-ASSET-005（MUST）图案与材质必须成对

- 每个几何体都必须同时指定 **图案**（`SurfacePattern`）与 **材质**（`SurfaceMaterial`）：
  图案负责细节纹理，材质负责高光/金属感/环境反射。
- 只给图案时材质由图案推导；木头、玻璃、金属不得共用同一套反射参数。
- `.fcm` 用 `pattern <名称|编号>` 与 `surface <名称|编号>` 指令；编号与
  `Shared_Types.hpp` 的枚举一致（图案 0–28、材质 0–12）。
- **材质参数以 `Resources/Materials/*.fmat` 为唯一来源**：不得把 `power/specular/
  metalness/diffuse/env` 重新写回着色器；新增材质必须同时有枚举、`.fmat` 与名称表。

验证：`OffscreenTest --meshaudit`（含材质审计：0–12 号槽齐全、`.fcm` 里的材质名均可识别）；
离屏截图确认材质差异（见 `Documents/Design_Features/Technical.md` §12）。

## R-ASSET-006（MUST）资产名 ASCII 大写下划线

`PROP_LAMPPOST`、`PROP_CARGO`、`PORTRAIT_PLAYER`、`PROP_BAR_CABINET`。

## R-ASSET-007（MUST）禁止绝对路径与密钥

- 禁止把机器绝对路径、用户名、密钥写入任何入库文件；文档路径以 `./` 或相对仓库根目录表示。

## R-ASSET-008（MUST）外部素材先进 `Temp/`

- 外部素材只能先放 `Temp/`，确认授权与必要性后再决定是否以文本形式转写进仓库。
- 转写时必须记录来源与授权说明。

验证：`git status --short` 无二进制；`grep -rn "[A-Z]:\\\\"` 无绝对路径。
