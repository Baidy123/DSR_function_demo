#ifndef __RENDER_MATERIALS_HPP__
#define __RENDER_MATERIALS_HPP__

#include <string>

namespace fc {

/**
 * @brief 表面材质槽上限。
 *
 * 与 `Shared_Types.hpp` 的 `SurfaceMaterial` 枚举、场景/`.fcm` 里的
 * `surface <名称|编号>` 共用同一套编号；材质描述文件位于 `Resources/Materials/`
 * 目录下，每个材质一个 `.fmat` 文件。
 */
constexpr int MAX_SURFACE_MATERIALS = 16;

/**
 * @brief 一种表面材质的反射参数。
 *
 * 数值来自 `Resources/Materials/<名称>.fmat`，由 `RenderDevice` 上传给像素着色器，
 * 因此调材质只需要改文本文件，不需要改着色器代码。
 */
struct SurfaceMaterialDef {
    std::string name;        ///< 材质名（与 `surface <名称>` 一致）。
    float power = 8.0f;      ///< 高光锐度（Blinn-Phong 指数）。
    float specular = 0.02f;  ///< 高光强度。
    float metalness = 0.0f;  ///< 金属感：高光染色向 albedo 靠拢的程度。
    float diffuse = 1.0f;    ///< 漫反射比例。
    float env = 0.02f;       ///< 环境反射强度。
    bool defined = false;    ///< 该槽是否被材质文件定义过。
};

/**
 * @brief 材质表：按编号索引的材质参数集合。
 */
struct MaterialTable {
    SurfaceMaterialDef entries[MAX_SURFACE_MATERIALS];
    int count = 0;  ///< 成功解析的材质数量。

    /**
     * @brief 取指定编号的材质。
     * @param [IN] index 材质编号（越界时回退到 0 号）。
     * @return 材质定义引用。
     */
    const SurfaceMaterialDef& At(int index) const;
};

/**
 * @brief 内置默认材质表。
 *
 * 与历史上的着色器硬编码值一致，用作解析失败时的兜底，
 * 保证「材质文件坏了也不会把画面变成一片黑」。
 * @return 默认材质表。
 */
MaterialTable DefaultMaterialTable();

/**
 * @brief 解析材质描述文本。
 *
 * 格式（一行一条指令，`#` 开头为注释）：
 * ```text
 * material <名称>
 * index <0-15>
 * power <float>
 * specular <float>
 * metalness <float>
 * diffuse <float>
 * env <float>
 * ```
 * 一次可以解析多个材质（多份文件拼接后传入）。
 * @param [IN] text 材质描述文本。
 * @param [OUT] outParsed 可选，输出成功解析的材质数量。
 * @return 材质表；未定义的槽保留默认值。
 */
MaterialTable ParseMaterialText(const std::string& text, int* outParsed = nullptr);

/**
 * @brief 把材质名（含别名）解析为材质编号。
 *
 * `.fcm` 里的 `surface <名称>` 与审计工具共用这一张表：
 * 新增材质名时只需改这里，不需要同时改解析器与检查工具。
 * @param [IN] name 材质名（已转小写）。
 * @param [OUT] outIndex 材质编号。
 * @return 识别成功返回 true。
 */
bool ResolveMaterialIndex(const std::string& name, int& outIndex);

} // namespace fc

#endif // __RENDER_MATERIALS_HPP__
