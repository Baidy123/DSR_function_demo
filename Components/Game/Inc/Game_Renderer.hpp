#ifndef __GAME_RENDERER_HPP__
#define __GAME_RENDERER_HPP__

#include "Game_Characters.hpp"
#include "Game_Types.hpp"
#include "Render_Device.hpp"
#include "Render_Mesh.hpp"
#include "World_Types.hpp"

#include <string>
#include <vector>

namespace fc {

/**
 * @brief 场景中的静态道具实例。
 */
struct PropInstance {
    const Mesh* mesh = nullptr;
    Vec3 position;
    float yaw = 0.0f;
    float scale = 1.0f;
    Color tint{1.0f, 1.0f, 1.0f, 1.0f};
    AABB bounds;
    bool solid = false;
    bool hidden = false;
    bool transparent = false;  ///< 玻璃等需要透明排序的道具。
};

/**
 * @brief 场景中的 NPC 实例。
 */
struct NpcInstance {
    CharacterId id = CharacterId::BARTENDER;
    Vec3 position;
    float yaw = 0.0f;
    bool visible = true;
    bool armed = false;
};

/**
 * @brief 可交互动画构件的运行时实例（门扇 / 门帘）。
 */
struct AnimPropInstance {
    std::string id;
    AnimPropKind kind = AnimPropKind::DOOR;
    const Mesh* mesh = nullptr;
    Vec3 position;
    float yaw = 0.0f;
    float openAngle = 0.0f;  ///< 门扇完整推开的角度（带符号，弧度）。
    float width = 1.5f;
    float height = 2.2f;
    float openSpeed = 3.2f;
    float open = 0.0f;       ///< 当前开度（0 关闭，1 全开）。
    float target = 0.0f;     ///< 目标开度。
    int collider = -1;       ///< 关着时的碰撞盒句柄（-1 表示不参与碰撞）。
};

/**
 * @brief 3D 场景渲染器：房间、道具、角色、子弹与掉落物。
 */
class GameRenderer {
public:
    GameRenderer() = default;

    /**
     * @brief 初始化。
     * @param [IN] device 渲染设备。
     * @param [IN] meshes 网格库。
     * @param [IN] characters 角色库。
     * @return 成功返回 true。
     */
    bool Initialize(RenderDevice* device, MeshLibrary* meshes,
                    CharacterLibrary* characters);

    /**
     * @brief 加载场景静态几何与道具。
     * @param [IN] scene 场景定义。
     * @param [IN/OUT] collision 碰撞世界（追加盒）。
     * @return 成功返回 true。
     */
    bool LoadScene(const SceneDef& scene, class CollisionWorld& collision);

    /**
     * @brief 绘制场景。
     * @param [IN] scene 场景定义。
     * @param [IN] player 玩家。
     * @param [IN] npcs NPC 列表。
     * @param [IN] enemies 敌人列表。
     * @param [IN] bullets 子弹列表。
     * @param [IN] particles 粒子列表。
     * @param [IN] pickups 掉落物列表。
     * @param [IN] camera 摄像机（含视图/投影矩阵）。
     * @param [IN] lights 光源列表（可被玩法层修改）。
     * @param [IN] time 累计时间。
     * @param [IN] drawPlayer 是否绘制玩家（标题界面为 false）。
     */
    void DrawScene(const SceneDef& scene, const Player& player,
                   const std::vector<NpcInstance>& npcs,
                   const std::vector<Enemy>& enemies,
                   const std::vector<Bullet>& bullets,
                   const std::vector<Particle>& particles,
                   const std::vector<Pickup>& pickups,
                   const CameraRuntime& camera,
                   const std::vector<LightDef>& lights, float time,
                   bool drawPlayer = true);

    /**
     * @brief 绘制世界空间辉光（在 2D 覆盖层之前调用）。
     * @param [IN] camera 摄像机。
     * @param [IN] lights 光源列表。
     * @param [IN] time 时间。
     * @param [IN] player 玩家（枪口辉光）。
     * @param [IN] alarm 是否警报（红色脉冲）。
     */
    void DrawLightGlows(const CameraRuntime& camera,
                        const std::vector<LightDef>& lights, float time,
                        const Player& player, bool alarm);

    /**
     * @brief 推进一步门扇/门帘的开合动画。
     * @param [IN] dt 帧间隔（秒）。
     */
    void UpdateAnimProps(float dt);

    /**
     * @brief 设置某个可动画构件的开合状态。
     * @param [IN] id 构件标识（与场景 `AnimPropDef::id` 一致）。
     * @param [IN] open true 打开，false 关闭。
     * @param [IN] instant true 时立即到位，不做插值。
     */
    void SetAnimPropOpen(const std::string& id, bool open,
                         bool instant = false);

    /**
     * @brief 查询某个可动画构件的开度。
     * @param [IN] id 构件标识。
     * @return 0 关闭…1 全开；未找到返回 0。
     */
    float AnimPropOpen(const std::string& id) const;

    /**
     * @brief 初始化角色头像（3D 胸像渲染到 64×64 纹理）。
     * @return 成功返回 true。
     */
    bool BuildPortraits();

    /**
     * @brief 获取角色头像纹理。
     * @param [IN] id 角色。
     * @return 纹理指针；未生成返回 nullptr。
     */
    const Texture* Portrait(CharacterId id) const;

    /**
     * @brief 世界坐标转内部像素坐标。
     * @param [IN] camera 摄像机。
     * @param [IN] world 世界坐标。
     * @param [OUT] screen 内部坐标。
     * @return 在摄像机前方返回 true。
     */
    bool WorldToScreen(const CameraRuntime& camera, const Vec3& world,
                       Vec2& screen) const;

    /**
     * @brief 获取道具实例。
     * @return 列表。
     */
    const std::vector<PropInstance>& Props() const { return m_props; }

    /**
     * @brief 按网格名隐藏道具（取走货物/零件后使用）。
     * @param [IN] meshName 网格名。
     */
    void HidePropsByMesh(const std::string& meshName);

private:
    /**
     * @brief 道具的接地投影（软阴影椭圆）。
     *
     * 场景里的大件道具如果没有贴地的暗部，在俯视角下会读成“悬浮”，
     * 因此为每个落地道具烘一条椭圆投影，绘制时不写深度、只做乘法变暗效果。
     */
    struct ContactShadow {
        Vec3 position;  ///< 投影中心（地面高度）。
        float radiusX;  ///< XZ 平面上的 X 半轴（米）。
        float radiusZ;  ///< XZ 平面上的 Z 半轴（米）。
        float alpha;    ///< 浓度。
    };

    void DrawShadow(const Vec3& position, float radius, float alpha);
    void DrawBullet(const Bullet& bullet) const;
    void DrawPickup(const Pickup& pickup) const;
    void DrawParticle(const Particle& particle) const;
    void DrawAnimProps() const;
    Vec3 MuzzlePosition(const Player& player) const;

    /**
     * @brief 按门扇开度同步它的碰撞盒开关。
     *
     * 门关着时挡人挡子弹，推开后立即失效。由 `UpdateAnimProps` 每帧调用，
     * 无头工具直接 `SetAnimPropOpen(..., instant)` 时也会同步一次。
     * @param [IN/OUT] prop 构件实例。
     */
    void SyncAnimPropCollider(AnimPropInstance& prop);

    RenderDevice* m_device = nullptr;
    MeshLibrary* m_meshes = nullptr;
    CharacterLibrary* m_characters = nullptr;

    const Mesh* m_roomMesh = nullptr;
    const Mesh* m_cube = nullptr;
    const Mesh* m_shadowMesh = nullptr;
    const Mesh* m_sphere = nullptr;
    const Mesh* m_doorMesh = nullptr;      ///< 单位门扇（铰链在 x=0、底面在 y=0）。
    const Mesh* m_curtainMesh = nullptr;   ///< 单位门帘片（以 x=0 居中、底面在 y=0）。

    std::vector<PropInstance> m_props;
    std::vector<AnimPropInstance> m_animProps;
    std::vector<const PropInstance*> m_transparentProps;
    CollisionWorld* m_collision = nullptr;  ///< 场景碰撞世界（用于门扇开关）。
    std::vector<ContactShadow> m_contactShadows;
    RenderTarget m_portraits[CHARACTER_COUNT];
    bool m_portraitsReady = false;
};

/**
 * @brief 由摄像机姿态与宽高比构造视图/投影矩阵。
 * @param [IN/OUT] camera 摄像机运行时。
 * @param [IN] aspect 宽高比。
 */
void UpdateCameraMatrices(CameraRuntime& camera, float aspect);

} // namespace fc

#endif // __GAME_RENDERER_HPP__
