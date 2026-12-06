#include "World_Collision.hpp"

#include "Shared_Math.hpp"

#include <cmath>

namespace fc {

void CollisionWorld::Clear()
{
    m_boxes.clear();
}

int CollisionWorld::AddBox(const AABB& box)
{
    Box entry;
    entry.center = Vec3((box.min.x + box.max.x) * 0.5f,
                        (box.min.y + box.max.y) * 0.5f,
                        (box.min.z + box.max.z) * 0.5f);
    entry.half = Vec3((box.max.x - box.min.x) * 0.5f,
                      (box.max.y - box.min.y) * 0.5f,
                      (box.max.z - box.min.z) * 0.5f);
    entry.cosYaw = 1.0f;
    entry.sinYaw = 0.0f;
    entry.enabled = true;
    m_boxes.push_back(entry);
    return static_cast<int>(m_boxes.size()) - 1;
}

int CollisionWorld::AddOrientedBox(const Vec3& center, const Vec3& half,
                                   float yawRadians)
{
    Box entry;
    entry.center = center;
    entry.half = Vec3(std::fabs(half.x), std::fabs(half.y), std::fabs(half.z));
    entry.cosYaw = std::cos(yawRadians);
    entry.sinYaw = std::sin(yawRadians);
    entry.enabled = true;
    m_boxes.push_back(entry);
    return static_cast<int>(m_boxes.size()) - 1;
}

void CollisionWorld::SetEnabled(int handle, bool enabled)
{
    if (handle < 0 || handle >= static_cast<int>(m_boxes.size())) {
        return;
    }
    m_boxes[static_cast<size_t>(handle)].enabled = enabled;
}

Vec3 CollisionWorld::ToLocal(const Box& box, const Vec3& point) const
{
    // 渲染的旋转是 Mat4::RotationY(yaw)，行向量约定下：
    //   world.x =  c*lx + s*lz
    //   world.z = -s*lx + c*lz
    // 逆变换（把世界坐标差转回局部）：
    //   lx = c*dx - s*dz
    //   lz = s*dx + c*dz
    const Vec3 d = point - box.center;
    return Vec3(box.cosYaw * d.x - box.sinYaw * d.z, d.y,
                box.sinYaw * d.x + box.cosYaw * d.z);
}

bool CollisionWorld::CircleHitsBox(const Box& box, const Vec3& center,
                                   float radius) const
{
    const Vec3 local = ToLocal(box, center);
    // 竖直方向按“身高约 1.7 m 的圆柱”判断：角色位置是脚底，
    // 只用 ±radius 做高度区间会让高处的横梁/吊灯误判、矮掩体又挡不住人。
    constexpr float kBodyHeight = 1.7f;
    if (local.y + kBodyHeight < -box.half.y || local.y > box.half.y) {
        return false;
    }
    const float closestX = Clamp(local.x, -box.half.x, box.half.x);
    const float closestZ = Clamp(local.z, -box.half.z, box.half.z);
    const float dx = local.x - closestX;
    const float dz = local.z - closestZ;
    return dx * dx + dz * dz <= radius * radius;
}

bool CollisionWorld::Blocked(const Vec3& center, float radius) const
{
    for (const Box& box : m_boxes) {
        if (!box.enabled) {
            continue;
        }
        if (CircleHitsBox(box, center, radius)) {
            return true;
        }
    }
    return false;
}

bool CollisionWorld::Move(Vec3& position, const Vec3& delta,
                          float radius) const
{
    bool moved = false;
    if (delta.x != 0.0f) {
        Vec3 next = position;
        next.x += delta.x;
        if (!Blocked(next, radius)) {
            position = next;
            moved = true;
        }
    }
    if (delta.z != 0.0f) {
        Vec3 next = position;
        next.z += delta.z;
        if (!Blocked(next, radius)) {
            position = next;
            moved = true;
        }
    }
    return moved;
}

bool CollisionWorld::SegmentBlocked(const Vec3& from, const Vec3& to,
                                    float& hitT) const
{
    bool hit = false;
    float best = 1.0f;
    for (const Box& box : m_boxes) {
        if (!box.enabled) {
            continue;
        }
        // 变换到局部空间后就是轴对齐盒求交；旋转是仿射变换，
        // 线段参数 t 在变换前后保持一致。
        const AABB localBox(Vec3(-box.half.x, -box.half.y, -box.half.z),
                            Vec3(box.half.x, box.half.y, box.half.z));
        float t = 0.0f;
        if (SegmentAABB(ToLocal(box, from), ToLocal(box, to), localBox, t) &&
            t < best) {
            best = t;
            hit = true;
        }
    }
    hitT = best;
    return hit;
}

bool CollisionWorld::SegmentBlockedDilated(const Vec3& from, const Vec3& to,
                                          float dilation, float& hitT) const
{
    bool hit = false;
    float best = 1.0f;
    for (const Box& box : m_boxes) {
        if (!box.enabled) {
            continue;
        }
        const AABB localBox(
            Vec3(-box.half.x - dilation, -box.half.y - dilation,
                 -box.half.z - dilation),
            Vec3(box.half.x + dilation, box.half.y + dilation,
                 box.half.z + dilation));
        float t = 0.0f;
        if (SegmentAABB(ToLocal(box, from), ToLocal(box, to), localBox, t) &&
            t < best) {
            best = t;
            hit = true;
        }
    }
    hitT = best;
    return hit;
}

bool CollisionWorld::PointBlocked(const Vec3& point, float padding) const
{
    for (const Box& box : m_boxes) {
        if (!box.enabled) {
            continue;
        }
        const Vec3 local = ToLocal(box, point);
        if (std::fabs(local.x) <= box.half.x + padding &&
            std::fabs(local.y) <= box.half.y + padding &&
            std::fabs(local.z) <= box.half.z + padding) {
            return true;
        }
    }
    return false;
}

bool CollisionWorld::LineBlocked(const Vec3& from, const Vec3& to) const
{
    float t = 1.0f;
    return SegmentBlocked(from, to, t);
}

} // namespace fc
