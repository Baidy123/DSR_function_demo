#ifndef __OFFSCREENTEST_CONFIG_HPP__
#define __OFFSCREENTEST_CONFIG_HPP__

namespace fc {
namespace offscreen {

/** @brief 默认网格资产目录（按类别分子目录，递归读取）。 */
constexpr const char* DEFAULT_MESH_DIR = "Resources/Meshes";

/** @brief 默认材质描述目录（.fmat）。 */
constexpr const char* DEFAULT_MATERIAL_DIR = "Resources/Materials";

/** @brief 默认截图输出目录。 */
constexpr const char* DEFAULT_OUTPUT_DIR = "Temp/Screenshots";

/** @brief 默认推进帧数。 */
constexpr int DEFAULT_FRAMES = 150;

} // namespace offscreen
} // namespace fc

#endif // __OFFSCREENTEST_CONFIG_HPP__
