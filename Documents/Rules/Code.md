# 代码规范（Rules · Code）

Last-Modified: 2026-12-06T17:40:00+08:00

范围：C++ 语言级别、所有权、分层、注释契约、错误处理。

## R-CODE-001（MUST）C++17，单文件不依赖第三方库

- 标准固定 C++17；不使用需要 C++20 的语法或标准库设施。
- 单文件不得引入第三方库；只用 Win32 / D3D11 与标准库。
- 不用异常做流程控制（`throw`/`catch` 不用于业务分支）。

## R-CODE-002（MUST）所有权优先 RAII

- D3D 对象一律用 `ComPtr`；禁止裸 `new`/`delete` 管理长期资源。
- 资源在手写构造/析构中成对释放时，必须有明确注释说明配对关系。

## R-CODE-003（MUST）分层单向依赖

- 渲染层不含玩法逻辑；玩法层不直接调用 D3D API；平台层只暴露窗口/输入/资源接口。
- 依赖方向固定为 `Main → Game → {World, Render, Audio} → Shared`；`Platform` 只被 `Main` 与 `Game` 调用。
- `Shared` 不得反向依赖任何上层组件。

验证：`grep` 检查 `Game/` 内是否直接出现 `ID3D11*`；`Shared/` 内不得出现 `Game_`/`Render_` 头。

## R-CODE-004（MUST）头文件最小化

- 头文件只放声明与内联小函数；禁止在头文件定义全局对象。
- 能用前向声明就不用 `#include`；实现细节留在 `.cpp`。

## R-CODE-005（MUST）注释契约

- 每个公开函数、结构体、类都要有 IntelliSense 可识别的注释。
- 输出参数标 `@param [OUT]`，会被修改的标 `@param [IN/OUT]`。
- 注释解释“为什么/约束/踩过的坑”，不重复代码字面意思。

```cpp
/**
 * @brief 把世界坐标投影到内部渲染分辨率。
 * @param [IN] camera 相机运行时数据。
 * @param [IN] world 世界坐标（米）。
 * @param [OUT] screen 内部像素坐标。
 * @return 位于相机前方返回 true。
 */
bool WorldToScreen(const CameraRuntime& camera, const Vec3& world, Vec2& screen) const;
```

## R-CODE-006（MUST）枚举与分支

- 枚举用 `enum class` 并明确底层类型。
- `switch` 必须有 `default`；`default` 要么返回错误，要么写注释说明为何不可达。

## R-CODE-007（MUST）失败必须可见

- 资源加载失败必须写日志并降级，不允许静默崩溃或返回未初始化对象。
- 日志统一走 `Shared_Log`（`LogInfo` / `LogError`），禁止散落 `printf`。

## R-CODE-008（MUST）Release 不留调试输出

- Release 不保留调试输出；需要时临时加入并在同一轮删除。
- 临时探针代码放 `Temp/` 或明确标注后删除，不得入库。

验证：`git diff` 审查；`grep -n "printf\|std::cout" Components/`。

## R-CODE-009（SHOULD）几何与布局来源唯一
本项目没有保留模式 UI 框架（`Game_UI` 直接用 `SpriteBatch` 即时绘制），因此“单一来源”落在**布局常量与几何函数**上：

- 一个 UI 面板/卡片的矩形、间距、字号只在 `Game_Types.hpp` 或该文件的布局函数中出现一次；
  绘制与命中判定（鼠标点选、对话选项、暂停菜单）必须调用同一个函数或同一组常量。
- 禁止“画在这里、点在那里”，也禁止为调试再手算一套矩形。
- 世界尺寸同理：台阶高度、相机跟随幅度、交互距离等只用 `constexpr` 常量表达。

验证：代码审查；新增交互控件时同时检查绘制与命中两处引用同一常量。

## R-CODE-010（MUST）初始化不得长时间阻塞可见窗口

- 窗口一旦对用户可见，任何单帧工作都不允许阻塞数秒：
  着色器编译、大文件解析、头像烘焙这类重活要么拆成分帧步骤，要么放后台线程。
- 需要先完成才能画第一帧的部分（设备/交换链/精灵管线）必须在窗口可见之前做完。
- 后台线程只做纯 CPU 工作；D3D 对象仍在主线程创建，并在退出时 join 线程。

验证：日志中 `Boot screen shown at N ms` 应在 1 s 内；`Design_Features/Technical.md` §1.1 记录分层顺序。
