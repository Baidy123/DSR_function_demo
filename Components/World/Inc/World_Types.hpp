#ifndef __WORLD_TYPES_HPP__
#define __WORLD_TYPES_HPP__

#include "Shared_Types.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace fc {

/**
 * @brief 可玩场景 ID。
 */
enum class SceneId : std::uint8_t {
    BAR_EXTERIOR = 1,
    BAR_INTERIOR = 2,
    IRON_HARBOR = 3
};

/**
 * @brief 敌人类型。
 *
 * `SCAVENGER` 远程拾荒者、`THUG` 近战打手、`AGENT` 公司特工。
 * 三者的移动、攻击节奏与威胁方式均不同。
 */
enum class EnemyType : std::uint8_t {
    SCAVENGER = 0,
    AGENT = 1,
    THUG = 2
};

/**
 * @brief 场景中的静态房间块（墙、地板、天花板、管道等）。
 */
struct RoomBlock {
    Vec3 center;
    Vec3 half;
    Color color{0.5f, 0.5f, 0.5f, 1.0f};
    int pattern = 0;      ///< 程序化图案（见 `SurfacePattern`）。
    int material = 0;     ///< 表面材质（见 `SurfaceMaterial`）。
    bool solid = true;
};

/**
 * @brief 场景道具（使用文本网格资产）。
 */
struct PropDef {
    std::string mesh;
    Vec3 position;
    float yawDegrees = 0.0f;
    float scale = 1.0f;
    Color tint{1.0f, 1.0f, 1.0f, 1.0f};
    bool solid = true;
    Vec3 colliderHalf;   ///< 为零时按网格包围盒推导。
    Vec3 colliderOffset; ///< 相对于道具位置的碰撞盒中心偏移。
    bool transparent = false; ///< 玻璃等需要透明排序的道具。
};

/**
 * @brief 点光源定义。
 */
struct LightDef {
    Vec3 position;
    Color color{1.0f, 0.8f, 0.5f, 1.0f};
    float intensity = 1.0f;
    float range = 6.0f;
    float flicker = 0.0f;  ///< 0 稳定，>0 为闪烁强度。
};

/**
 * @brief 交互点定义。
 */
struct InteractDef {
    std::string id;
    Vec3 position;
    float radius = 1.4f;
    std::string prompt;
};

/**
 * @brief 敌人出生点。
 */
struct EnemySpawnDef {
    EnemyType type = EnemyType::SCAVENGER;
    Vec3 position;
    float yawDegrees = 0.0f;
};

/**
 * @brief 固定摄像机区域；玩家进入区域时平滑切换到对应机位。
 */
struct CameraZoneDef {
    AABB bounds;
    CameraPose pose;
};

/**
 * @brief 可交互动画的场景构件类型。
 *
 * `DOOR` 绕铰链回转到门后的墙边；`CURTAIN` 由左右两片同时向两侧收拢，
 * 读起来像掀开门帘而不是整块消失。
 */
enum class AnimPropKind : std::uint8_t {
    DOOR = 0,
    CURTAIN = 1
};

/**
 * @brief 可交互动画的场景构件（门扇、门帘）。
 *
 * 几何本身由渲染层按单位尺寸程序化生成，这里只描述位置与尺寸，
 * 避免为每扇门、每片帘子在 `.fcm` 里再写一份重复网格。
 */
struct AnimPropDef {
    std::string id;                  ///< 构件标识，交互逻辑按它触发。
    AnimPropKind kind = AnimPropKind::DOOR;
    Vec3 position;                   ///< 门：铰链底部；帘：门洞中心底部。
    float yawDegrees = 0.0f;         ///< 关闭状态的朝向。
    float width = 1.5f;              ///< 门扇宽度 / 门帘总宽。
    float height = 2.2f;             ///< 高度。
    float openAngleDegrees = 90.0f;  ///< 门扇打开角度（带符号，决定推开方向）。
    float openSpeed = 3.2f;          ///< 开合速度（单位值/秒）。
    bool startOpen = false;
};

/**
 * @brief 场景定义。
 */
struct SceneDef {
    SceneId id = SceneId::BAR_EXTERIOR;
    std::string displayName;
    Color fogColor{0.02f, 0.03f, 0.05f, 1.0f};
    float fogNear = 5.0f;
    float fogFar = 30.0f;
    float fogDensity = 0.8f;
    Color ambient{0.10f, 0.11f, 0.14f, 1.0f};
    std::vector<RoomBlock> blocks;
    std::vector<PropDef> props;
    std::vector<LightDef> lights;
    std::vector<InteractDef> interactions;
    std::vector<EnemySpawnDef> enemies;
    std::vector<CameraZoneDef> cameras;
    std::vector<AnimPropDef> animProps;   ///< 门扇 / 门帘等可动画构件。
    Vec3 playerSpawn;
    float playerYawDegrees = 180.0f;
    bool rain = false;
    bool outdoor = false;
};

/**
 * @brief 构建场景定义。
 * @param [IN] id 场景 ID。
 * @return 场景定义。
 */
SceneDef BuildScene(SceneId id);

/**
 * @brief 场景显示名。
 * @param [IN] id 场景 ID。
 * @return UTF-8 名称。
 */
const char* SceneDisplayName(SceneId id);

} // namespace fc

#endif // __WORLD_TYPES_HPP__
