# 构建规范（Rules · Build）

Last-Modified: 2026-12-06T14:30:00+08:00

范围：构建入口、目录登记、链接方式、资源内嵌、告警、产物命名。

## R-BUILD-001（MUST）根 Makefile 是唯一入口

- 根 `Makefile` 默认构建 Release 与 Debug 两个目标，是最终产物的唯一入口。
- `Tools/Makefile` 独立，不得被根 `Makefile` 调用，也不得参与产物构建。

```powershell
make release -j4
make debug -j4
make -C Tools
```

## R-BUILD-002（MUST）新目录显式登记

- 新增 `Components/<组件>/{Inc,Src}` 或 `Tools/<工具>/{Inc,Src}` 时，必须同步加入
  `CXX_INCLUDES_PATHS` 与 `CXX_SOURCES_PATHS`（或对应工具的变量）。
- 新增 `.fcm` / `.fmat` 资产必须登记进 `Resources/Resources.rc`（见 R-BUILD-005）。

## R-BUILD-003（MUST）静态链接，单文件产物

- 最终产物静态链接（`-static`），不得依赖 MinGW 运行时 DLL。
- 游戏本体不读取任何外部资产路径；资产以 RCDATA 内嵌（见 R-BUILD-005）。

## R-BUILD-004（MUST）图形接口固定 D3D11

- 图形接口固定 D3D11；着色器运行时由系统组件 `d3dcompiler_47.dll` 编译。
- 不引入 D3D12 / Vulkan / OpenGL 分支。

## R-BUILD-005（MUST）资产以 RCDATA 内嵌

- `Resources/Resources.rc` 是**资产清单**：把 `Resources/Meshes/<类别>/*.fcm` 与
  `Resources/Materials/*.fmat` 逐个以 `RCDATA` 登记，网格从 ID 1 起、材质从 1001 起连续编号。
- `Main_Entry` 按序号连续读取直到缺失，因此代码里不需要再维护资源名列表。
- 例外：`Tools/OffscreenTest` 直接递归读 `Resources/Meshes` 与 `Resources/Materials`，以便热改资产。

验证：新增资产后 `make` 不报 `windres` 错；日志打印 `Embedded mesh files: 72` / `Embedded material files: 13`。

## R-BUILD-006（MUST）保持 `-Wall`，不得掩盖告警

- 构建保持 `-Wall`；不得用关闭告警的方式掩盖问题。
- 交付前 Release 必须零警告。

## R-BUILD-007（MUST）构建输出名

- `Target.exe` 是交付产物。若它正在被运行/测试，构建时必须输出到另一个文件名：

```powershell
make release TARGET_FILE_NAME=TargetDev -j4
```

- 自动化验证统一走独立产物名；交付时提醒用户自行构建一次默认产物。

验证：`make release TARGET_FILE_NAME=TargetDev` 零警告；`Build/Release/Target.exe` 为静态单文件。
