#ifndef __WORLD_COLLISION_HPP__
#define __WORLD_COLLISION_HPP__

#include "Shared_Types.hpp"

#include <vector>

namespace fc {

/**
 * @brief 静态碰撞世界：以盒子表示墙、道具与货箱。
 *
 * 角色使用竖直圆柱（XZ 圆 + 高度区间）进行碰撞；子弹使用线段与盒子求交。
 *
 * 盒子既可以是**轴对齐**的（墙、地面），也可以是**带偏航的 OBB**
 * （横停的汽车、旋转过的集装箱）。后者把圆/线段变换到盒子局部空间再求交，
 * 因此碰撞边界与模型自身边界一致，不会出现围着车身一圈的空气墙。
 */
class CollisionWorld {
public:
    /**
     * @brief 清空全部碰撞体。
     */
    void Clear();

    /**
     * @brief 添加一个轴对齐碰撞盒。
     * @param [IN] box 包围盒。
     * @return 句柄（可用于 `SetEnabled`）。
     */
    int AddBox(const AABB& box);

    /**
     * @brief 添加一个带偏航的碰撞盒（绕 Y 轴旋转的盒子）。
     * @param [IN] center 盒子中心。
     * @param [IN] half 半长（局部空间）。
     * @param [IN] yawRadians 绕 Y 轴的偏航（与渲染的 `prop.yaw` 一致）。
     * @return 句柄（可用于 `SetEnabled`）。
     */
    int AddOrientedBox(const Vec3& center, const Vec3& half, float yawRadians);

    /**
     * @brief 启用/禁用某个碰撞体。
     *
     * 门扇这类会开合的构件由玩法层按动画状态开关：关着时挡人挡子弹，
     * 推开后立刻失效，玩家可以直接走过去。
     * @param [IN] handle 句柄（`AddBox` / `AddOrientedBox` 的返回值）。
     * @param [IN] enabled 是否启用。
     */
    void SetEnabled(int handle, bool enabled);

    /**
     * @brief 碰撞体数量（含已禁用的）。
     * @return 数量。
     */
    int Count() const { return static_cast<int>(m_boxes.size()); }

    /**
     * @brief 圆是否与任何碰撞体相交。
     * @param [IN] center 圆心（脚底位置）。
     * @param [IN] radius 半径。
     * @return 相交返回 true。
     */
    bool Blocked(const Vec3& center, float radius) const;

    /**
     * @brief 轴分离移动（先 X 后 Z），遇阻沿另一轴滑动。
     * @param [IN/OUT] position 位置。
     * @param [IN] delta 位移。
     * @param [IN] radius 半径。
     * @return 发生移动返回 true。
     */
    bool Move(Vec3& position, const Vec3& delta, float radius) const;

    /**
     * @brief 线段是否被遮挡。
     * @param [IN] from 起点。
     * @param [IN] to 终点。
     * @param [OUT] hitT 命中参数（0–1）。
     * @return 被遮挡返回 true。
     */
    bool SegmentBlocked(const Vec3& from, const Vec3& to, float& hitT) const;

    /**
     * @brief 带半径的线段检测：把盒子向外扩张后求交。
     *
     * 用于子弹：即使弹道贴着箱子边缘擦过，也会被判为命中，避免出现
     * “子弹穿过障碍物”的视觉错觉。
     * @param [IN] from 起点。
     * @param [IN] to 终点。
     * @param [IN] dilation 扩张量（米）。
     * @param [OUT] hitT 命中参数（0–1）。
     * @return 命中返回 true。
     */
    bool SegmentBlockedDilated(const Vec3& from, const Vec3& to,
                               float dilation, float& hitT) const;

    /**
     * @brief 点是否落在某个碰撞体内部（用于相机避让）。
     *
     * 与 `Blocked` 不同：这里不用“身高圆柱”，而是直接判断点是否在盒子内。
     * @param [IN] point 世界坐标点。
     * @param [IN] padding 向外扩张量（米）。
     * @return 落在实体内返回 true。
     */
    bool PointBlocked(const Vec3& point, float padding) const;

    /**
     * @brief 线段是否被遮挡。
     * @param [IN] from 起点。
     * @param [IN] to 终点。
     * @return 被遮挡返回 true。
     */
    bool LineBlocked(const Vec3& from, const Vec3& to) const;

private:
    /**
     * @brief 一个碰撞盒：轴对齐盒是 `yaw = 0` 的特例。
     */
    struct Box {
        Vec3 center;
        Vec3 half;
        float cosYaw = 1.0f;
        float sinYaw = 0.0f;
        bool enabled = true;
    };

    /**
     * @brief 把世界坐标点变换到盒子局部空间（去掉平移与偏航）。
     */
    Vec3 ToLocal(const Box& box, const Vec3& point) const;

    /**
     * @brief 圆与单个盒子是否相交。
     */
    bool CircleHitsBox(const Box& box, const Vec3& center, float radius) const;

    std::vector<Box> m_boxes;
};

} // namespace fc

#endif // __WORLD_COLLISION_HPP__
