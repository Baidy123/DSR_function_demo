#include "Game_Renderer.hpp"

#include "Shared_Log.hpp"
#include "Shared_Math.hpp"
#include "World_Collision.hpp"

#include <algorithm>
#include <cmath>

namespace fc {

namespace {

const Color WHITE = Color(1.0f, 1.0f, 1.0f, 1.0f);

Color FlickerColor(const LightDef& light, float time)
{
    float intensity = light.intensity;
    if (light.flicker > 0.0f) {
        const float n = std::sin(time * 11.0f + light.position.x * 3.1f) *
                        std::sin(time * 4.3f + light.position.z * 1.7f);
        intensity *= 1.0f - light.flicker * 0.5f * (0.5f + 0.5f * n);
    }
    return Color(light.color.r * intensity, light.color.g * intensity,
                 light.color.b * intensity, 1.0f);
}

} // namespace

void UpdateCameraMatrices(CameraRuntime& camera, float aspect)
{
    camera.view = Mat4::LookAt(camera.current.eye, camera.current.target,
                               camera.current.up);
    // 近平面不要贴得太近：0.08/90 的深度比会让远处大平面在掠射角下抖动。
    camera.projection = Mat4::Perspective(
        camera.current.fovDegrees * PI / 180.0f, aspect, 0.22f, 75.0f);
    camera.viewProjection = camera.view * camera.projection;
}

bool GameRenderer::Initialize(RenderDevice* device, MeshLibrary* meshes,
                              CharacterLibrary* characters)
{
    m_device = device;
    m_meshes = meshes;
    m_characters = characters;
    if (m_device == nullptr || m_meshes == nullptr || m_characters == nullptr) {
        return false;
    }

    MeshBuilder cubeBuilder;
    cubeBuilder.BeginPart("default", Vec3());
    cubeBuilder.SetColor(WHITE);
    cubeBuilder.SetPattern(8);
    cubeBuilder.AddBox(Vec3(0.0f, 0.0f, 0.0f), Vec3(0.5f, 0.5f, 0.5f));
    m_cube = m_meshes->AddMesh(cubeBuilder.Finish("FX_CUBE"), "FX_CUBE");

    MeshBuilder shadowBuilder;
    shadowBuilder.BeginPart("default", Vec3());
    shadowBuilder.SetColor(Color(0.02f, 0.02f, 0.03f, 1.0f));
    shadowBuilder.SetPattern(0);
    const int segments = 16;
    for (int i = 0; i < segments; ++i) {
        const float a0 = static_cast<float>(i) / segments * 2.0f * PI;
        const float a1 = static_cast<float>(i + 1) / segments * 2.0f * PI;
        shadowBuilder.AddTriangle(Vec3(0.0f, 0.0f, 0.0f),
                                  Vec3(std::sin(a0), 0.0f, std::cos(a0)),
                                  Vec3(std::sin(a1), 0.0f, std::cos(a1)));
    }
    m_shadowMesh = m_meshes->AddMesh(shadowBuilder.Finish("FX_SHADOW"),
                                     "FX_SHADOW");

    MeshBuilder sphereBuilder;
    sphereBuilder.BeginPart("default", Vec3());
    sphereBuilder.SetColor(WHITE);
    sphereBuilder.SetPattern(8);
    sphereBuilder.AddSphere(Vec3(0.0f, 0.0f, 0.0f), 0.5f, 8, 5);
    m_sphere = m_meshes->AddMesh(sphereBuilder.Finish("FX_SPHERE"), "FX_SPHERE");

    // ---- 可交互动画构件：单位尺寸的门扇与门帘片 ----
    // 门扇：铰链在 x=0、底面在 y=0，向 +X 展开 1 m；实例里按 (宽, 高, 1) 缩放后
    // 绕铰链旋转，所以同一份网格可以给所有门复用。
    MeshBuilder doorBuilder;
    doorBuilder.BeginPart("leaf", Vec3());
    doorBuilder.SetUvScale(1.2f);
    doorBuilder.SetColor(Color(0.36f, 0.23f, 0.14f, 1.0f));
    doorBuilder.SetPattern(2);
    doorBuilder.SetMaterial(static_cast<int>(SurfaceMaterial::WOOD));
    doorBuilder.AddBox(Vec3(0.5f, 0.5f, 0.0f), Vec3(0.5f, 0.5f, 0.022f));
    // 两面各压两条凹板线，避免整扇门是一块光板。
    doorBuilder.SetColor(Color(0.26f, 0.16f, 0.10f, 1.0f));
    for (int face = 0; face < 2; ++face) {
        const float z = face == 0 ? 0.024f : -0.024f;
        doorBuilder.AddBox(Vec3(0.5f, 0.74f, z), Vec3(0.33f, 0.22f, 0.006f));
        doorBuilder.AddBox(Vec3(0.5f, 0.30f, z), Vec3(0.33f, 0.18f, 0.006f));
    }
    // 门上的磨砂小窗（暖光），从街上看是一块发亮的方形，读得出“门”。
    doorBuilder.SetColor(Color(0.95f, 0.72f, 0.42f, 1.0f));
    doorBuilder.SetPattern(14);
    doorBuilder.SetMaterial(static_cast<int>(SurfaceMaterial::EMISSIVE));
    doorBuilder.AddBox(Vec3(0.5f, 0.80f, 0.0f), Vec3(0.15f, 0.09f, 0.024f));
    // 黄铜把手与下摆踢板。
    doorBuilder.SetColor(Color(0.72f, 0.55f, 0.24f, 1.0f));
    doorBuilder.SetPattern(0);
    doorBuilder.SetMaterial(static_cast<int>(SurfaceMaterial::METAL_POLISHED));
    doorBuilder.AddBox(Vec3(0.88f, 0.52f, 0.06f), Vec3(0.035f, 0.10f, 0.02f));
    doorBuilder.AddBox(Vec3(0.88f, 0.52f, -0.06f), Vec3(0.035f, 0.10f, 0.02f));
    doorBuilder.SetColor(Color(0.32f, 0.34f, 0.36f, 1.0f));
    doorBuilder.SetPattern(3);
    doorBuilder.SetMaterial(static_cast<int>(SurfaceMaterial::METAL_MATTE));
    doorBuilder.AddBox(Vec3(0.5f, 0.07f, 0.0f), Vec3(0.48f, 0.07f, 0.026f));
    m_doorMesh = m_meshes->AddMesh(doorBuilder.Finish("FX_DOOR_LEAF"),
                                   "FX_DOOR_LEAF");

    // 门帘：以 x=0 为中心的竖直布片，竖向褶皱用交替前后的小块模拟。
    // 收拢时只压窄 X，不改几何，因此两片布会自然“堆”到门框两侧。
    MeshBuilder curtainBuilder;
    curtainBuilder.BeginPart("panel", Vec3());
    curtainBuilder.SetUvScale(1.8f);
    curtainBuilder.SetPattern(5);
    curtainBuilder.SetMaterial(static_cast<int>(SurfaceMaterial::FABRIC));
    const int folds = 9;
    for (int i = 0; i < folds; ++i) {
        const float x0 = static_cast<float>(i) / folds - 0.5f;
        const float x1 = static_cast<float>(i + 1) / folds - 0.5f;
        const float shade = (i % 2 == 0) ? 0.42f : 0.32f;
        curtainBuilder.SetColor(Color(shade, 0.13f, 0.18f, 1.0f));
        const float z = (i % 2 == 0) ? 0.014f : -0.014f;
        curtainBuilder.AddBox(Vec3((x0 + x1) * 0.5f, 0.5f, z),
                              Vec3((x1 - x0) * 0.5f * 0.96f, 0.5f, 0.010f));
    }
    // 上下卷边（深一档），让帘子有重量感。
    curtainBuilder.SetColor(Color(0.22f, 0.08f, 0.11f, 1.0f));
    curtainBuilder.AddBox(Vec3(0.0f, 0.985f, 0.0f), Vec3(0.5f, 0.015f, 0.028f));
    curtainBuilder.AddBox(Vec3(0.0f, 0.015f, 0.0f), Vec3(0.5f, 0.015f, 0.028f));
    m_curtainMesh = m_meshes->AddMesh(curtainBuilder.Finish("FX_CURTAIN"),
                                      "FX_CURTAIN");
    return true;
}

bool GameRenderer::LoadScene(const SceneDef& scene, CollisionWorld& collision)
{
    m_props.clear();
    m_transparentProps.clear();
    m_contactShadows.clear();
    collision.Clear();
    m_collision = &collision;

    MeshBuilder builder;
    builder.BeginPart("room", Vec3());
    // 房间体块用世界坐标做 UV，半密度可以保持砖墙与地砖的实际尺寸。
    builder.SetUvScale(0.5f);
    for (const RoomBlock& block : scene.blocks) {
        builder.SetColor(block.color);
        builder.SetPattern(block.pattern);
        builder.SetMaterial(block.material);
        builder.AddBox(block.center, block.half);
        if (block.solid) {
            collision.AddBox(
                MakeAABB(block.center, block.half));
        }
    }
    const MeshData data = builder.Finish("SCENE_ROOM");
    const std::string roomName =
        std::string("SCENE_ROOM_") + std::to_string(static_cast<int>(scene.id));
    m_roomMesh = m_meshes->AddMesh(MeshData(data), roomName);

    for (const PropDef& def : scene.props) {
        const Mesh* mesh = m_meshes->Get(def.mesh);
        if (mesh == nullptr || !mesh->IsValid()) {
            LogWarn("Scene %s: missing prop mesh %s",
                    scene.displayName.c_str(), def.mesh.c_str());
            continue;
        }
        PropInstance prop;
        prop.mesh = mesh;
        prop.position = def.position;
        prop.yaw = def.yawDegrees * PI / 180.0f;
        prop.scale = def.scale;
        prop.tint = def.tint;

        const Vec3 halfExtent((mesh->boundsMax.x - mesh->boundsMin.x) * 0.5f,
                              (mesh->boundsMax.y - mesh->boundsMin.y) * 0.5f,
                              (mesh->boundsMax.z - mesh->boundsMin.z) * 0.5f);
        // 网格包围盒的中心（局部空间）。很多道具的原点不在几何中心
        // （例如路灯、货架），碰撞盒必须以真实几何中心为准，否则会偏出模型。
        const Vec3 localCenter((mesh->boundsMin.x + mesh->boundsMax.x) * 0.5f,
                               (mesh->boundsMin.y + mesh->boundsMax.y) * 0.5f,
                               (mesh->boundsMin.z + mesh->boundsMax.z) * 0.5f);
        Vec3 colliderHalf = def.colliderHalf;
        if (colliderHalf.x <= 0.0f || colliderHalf.y <= 0.0f ||
            colliderHalf.z <= 0.0f) {
            colliderHalf = halfExtent;
        }
        colliderHalf *= prop.scale;

        // 碰撞盒跟着道具一起缩放、旋转、平移：与渲染用的变换完全一致，
        // 这样“看得见的边界”就是“走得过去的边界”。
        const Vec3 scaledCenter = localCenter * prop.scale;
        const float cosYaw = std::cos(prop.yaw);
        const float sinYaw = std::sin(prop.yaw);
        const Vec3 center =
            def.position + def.colliderOffset +
            Vec3(cosYaw * scaledCenter.x + sinYaw * scaledCenter.z,
                 scaledCenter.y,
                 -sinYaw * scaledCenter.x + cosYaw * scaledCenter.z);
        prop.bounds = MakeAABB(center, colliderHalf);
        prop.solid = def.solid;
        prop.transparent = def.transparent;
        if (def.solid) {
            // 用带偏航的盒子做碰撞：旋转过的汽车/集装箱不再需要
            // “把 OBB 投影成更大的 AABB”，也就没有围着车身一圈的空气墙。
            collision.AddOrientedBox(center, colliderHalf, prop.yaw);
        }
        m_props.push_back(prop);

        // 落地道具烘两层接地投影：贴地的一圈深、外扩的一圈淡，
        // 相当于廉价的环境光遮蔽。没有它，大件物体在俯视角下会读成“悬空”。
        const float footprintX = halfExtent.x * prop.scale;
        const float footprintZ = halfExtent.z * prop.scale;
        if (def.solid && prop.position.y < 0.35f &&
            std::max(footprintX, footprintZ) >= 0.45f) {
            ContactShadow tight;
            tight.position = Vec3(prop.position.x, 0.020f, prop.position.z);
            tight.radiusX = footprintX + 0.03f;
            tight.radiusZ = footprintZ + 0.03f;
            tight.alpha = 0.52f;
            m_contactShadows.push_back(tight);

            ContactShadow soft;
            soft.position = Vec3(prop.position.x, 0.015f, prop.position.z);
            soft.radiusX = footprintX * 1.18f + 0.10f;
            soft.radiusZ = footprintZ * 1.18f + 0.10f;
            soft.alpha = 0.26f;
            m_contactShadows.push_back(soft);
        }
    }
    LogInfo("Scene '%s' loaded: %zu props, %zu colliders",
            scene.displayName.c_str(), m_props.size(),
            static_cast<size_t>(collision.Count()));

    m_transparentProps.clear();
    for (const PropInstance& prop : m_props) {
        if (prop.transparent && !prop.hidden) {
            m_transparentProps.push_back(&prop);
        }
    }

    // 可交互动画构件：门扇与门帘共用单位网格，这里只记录实例参数。
    m_animProps.clear();
    for (const AnimPropDef& def : scene.animProps) {
        AnimPropInstance inst;
        inst.id = def.id;
        inst.kind = def.kind;
        inst.mesh = def.kind == AnimPropKind::DOOR ? m_doorMesh : m_curtainMesh;
        inst.position = def.position;
        inst.yaw = def.yawDegrees * PI / 180.0f;
        inst.openAngle = def.openAngleDegrees * PI / 180.0f;
        inst.width = def.width;
        inst.height = def.height;
        inst.openSpeed = def.openSpeed;
        inst.open = def.startOpen ? 1.0f : 0.0f;
        inst.target = inst.open;

        // 门扇在关闭状态下要有碰撞：否则玩家能直接从门洞里穿出去，
        // 看起来像“模型和碰撞体不是同一个东西”。
        if (def.kind == AnimPropKind::DOOR) {
            const Vec3 localCenter(def.width * 0.5f, def.height * 0.5f, 0.0f);
            const float c = std::cos(inst.yaw);
            const float s = std::sin(inst.yaw);
            const Vec3 offset(c * localCenter.x + s * localCenter.z,
                              localCenter.y,
                              -s * localCenter.x + c * localCenter.z);
            inst.collider = collision.AddOrientedBox(
                def.position + offset,
                Vec3(def.width * 0.5f, def.height * 0.5f, 0.06f), inst.yaw);
        }
        SyncAnimPropCollider(inst);
        m_animProps.push_back(inst);
    }
    return true;
}

void GameRenderer::SyncAnimPropCollider(AnimPropInstance& prop)
{
    if (prop.collider < 0 || m_collision == nullptr) {
        return;
    }
    // 推开约三分之一就认为“可以过去了”：太晚会让玩家撞在已经敞开的门上。
    m_collision->SetEnabled(prop.collider, prop.open < 0.35f);
}

void GameRenderer::UpdateAnimProps(float dt)
{
    for (AnimPropInstance& prop : m_animProps) {
        if (prop.open != prop.target) {
            prop.open = MoveTowards(prop.open, prop.target, prop.openSpeed * dt);
        }
        SyncAnimPropCollider(prop);
    }
}

void GameRenderer::SetAnimPropOpen(const std::string& id, bool open,
                                   bool instant)
{
    for (AnimPropInstance& prop : m_animProps) {
        if (prop.id != id) {
            continue;
        }
        prop.target = open ? 1.0f : 0.0f;
        if (instant) {
            prop.open = prop.target;
        }
        SyncAnimPropCollider(prop);
    }
}

float GameRenderer::AnimPropOpen(const std::string& id) const
{
    for (const AnimPropInstance& prop : m_animProps) {
        if (prop.id == id) {
            return prop.open;
        }
    }
    return 0.0f;
}

void GameRenderer::DrawAnimProps() const
{
    for (const AnimPropInstance& prop : m_animProps) {
        if (prop.mesh == nullptr) {
            continue;
        }
        // smoothstep：起步和收尾都慢一点，避免门扇一帧内“啪”地弹开。
        const float e = prop.open * prop.open * (3.0f - 2.0f * prop.open);
        if (prop.kind == AnimPropKind::DOOR) {
            const Mat4 world =
                Mat4::Scale(Vec3(prop.width, prop.height, 1.0f)) *
                Mat4::RotationY(prop.yaw + prop.openAngle * e) *
                Mat4::Translation(prop.position);
            m_device->DrawMesh(*prop.mesh, world, WHITE);
            continue;
        }
        // 门帘：两片各自从门框一侧向内收，收到底只剩门框边的一条。
        const float half = prop.width * 0.5f;
        const float sc = 1.0f - 0.68f * e;
        const Vec3 right(std::cos(prop.yaw), 0.0f, -std::sin(prop.yaw));
        for (int i = 0; i < 2; ++i) {
            const float sgn = (i == 0) ? -1.0f : 1.0f;
            const float offset = sgn * (half - half * 0.5f * sc);
            const Mat4 world = Mat4::Scale(Vec3(half * sc, prop.height, 1.0f)) *
                               Mat4::RotationY(prop.yaw) *
                               Mat4::Translation(prop.position + right * offset);
            m_device->DrawMesh(*prop.mesh, world, WHITE);
        }
    }
}

void GameRenderer::DrawShadow(const Vec3& position, float radius, float alpha)
{
    if (m_shadowMesh == nullptr) {
        return;
    }
    const Mat4 world = Mat4::Scale(Vec3(radius, 1.0f, radius)) *
                       Mat4::Translation(
                           Vec3(position.x, position.y + 0.021f, position.z));
    m_device->DrawMesh(*m_shadowMesh, world,
                       Color(1.0f, 1.0f, 1.0f, alpha),
                       Color(0.0f, 0.0f, 0.0f, 0.0f), true);
}

void GameRenderer::DrawScene(const SceneDef& scene, const Player& player,
                             const std::vector<NpcInstance>& npcs,
                             const std::vector<Enemy>& enemies,
                             const std::vector<Bullet>& bullets,
                             const std::vector<Particle>& particles,
                             const std::vector<Pickup>& pickups,
                             const CameraRuntime& camera,
                             const std::vector<LightDef>& lights, float time,
                             bool drawPlayer)
{
    if (m_device == nullptr || m_roomMesh == nullptr) {
        return;
    }

    SceneFrame frame;
    frame.viewProjection = camera.viewProjection;
    frame.cameraPosition = camera.current.eye;
    frame.ambient = scene.ambient;
    frame.fogColor = scene.fogColor;
    frame.fogNear = scene.fogNear;
    frame.fogFar = scene.fogFar;
    frame.fogDensity = scene.fogDensity;
    frame.time = time;
    frame.lightCount = 0;
    for (const LightDef& light : lights) {
        if (frame.lightCount >= MAX_POINT_LIGHTS) {
            break;
        }
        const Color color = FlickerColor(light, time);
        if (color.r + color.g + color.b <= 0.001f) {
            continue;
        }
        PointLight& target = frame.lights[frame.lightCount++];
        target.position = light.position;
        target.range = light.range;
        target.color = light.color;
        target.intensity = light.intensity;
        if (light.flicker > 0.0f) {
            target.intensity *= 1.0f - light.flicker * 0.5f *
                                            (0.5f + 0.5f * std::sin(time * 11.0f +
                                                                    light.position.x));
        }
    }

    m_device->BeginScene3D(frame);

    m_device->DrawMesh(*m_roomMesh, Mat4::Identity(), WHITE);

    // 道具接地投影：先铺，再画道具，避免投影盖到道具身上。
    for (const ContactShadow& shadow : m_contactShadows) {
        const Mat4 world =
            Mat4::Scale(Vec3(shadow.radiusX, 1.0f, shadow.radiusZ)) *
            Mat4::Translation(shadow.position);
        m_device->DrawMesh(*m_shadowMesh, world,
                           Color(1.0f, 1.0f, 1.0f, shadow.alpha),
                           Color(0.0f, 0.0f, 0.0f, 0.0f), true);
    }

    DrawShadow(player.position, 0.42f, 0.60f);
    for (const NpcInstance& npc : npcs) {
        if (npc.visible) {
            DrawShadow(npc.position, 0.4f, 0.55f);
        }
    }
    for (const Enemy& enemy : enemies) {
        if (!enemy.dead) {
            DrawShadow(enemy.position, 0.38f, 0.5f);
        }
    }

    for (const PropInstance& prop : m_props) {
        if (prop.mesh == nullptr || prop.hidden || prop.transparent) {
            continue;
        }
        const Mat4 world = Mat4::Scale(Vec3(prop.scale, prop.scale, prop.scale)) *
                           Mat4::RotationY(prop.yaw) *
                           Mat4::Translation(prop.position);
        m_device->DrawMesh(*prop.mesh, world, prop.tint);
    }

    // 门扇与门帘：位置随交互开合，绘制在静态道具之后、角色之前。
    DrawAnimProps();

    // NPC
    for (const NpcInstance& npc : npcs) {
        if (!npc.visible) {
            continue;
        }
        const Mesh* mesh = m_characters->Get(npc.id);
        if (mesh == nullptr) {
            continue;
        }
        CharacterAnim anim;
        anim.time = time;
        anim.walkAmp = 0.0f;
        anim.aiming = false;
        anim.weapon = m_characters->Style(npc.id).weapon;
        anim.showWeapon = true;
        const float height = m_characters->Style(npc.id).height;
        const Mat4 base = Mat4::Scale(Vec3(height, height, height)) *
                          Mat4::RotationY(npc.yaw) *
                          Mat4::Translation(npc.position);
        m_characters->Draw(*m_device, *mesh, base, anim, WHITE);
    }

    // 敌人
    for (const Enemy& enemy : enemies) {
        const Mesh* mesh = m_characters->Get(enemy.character);
        if (mesh == nullptr) {
            continue;
        }
        const float height = m_characters->Style(enemy.character).height;
        CharacterAnim anim;
        anim.time = enemy.time;
        anim.walkPhase = enemy.walkPhase;
        anim.walkAmp = enemy.walkAmp;
        anim.running = enemy.melee && enemy.moving;
        anim.aiming = enemy.aiming && !enemy.dead;
        anim.aimPitch = enemy.aimPitch;
        anim.hitFlash = enemy.hitFlash;
        anim.weapon = m_characters->Style(enemy.character).weapon;
        anim.showWeapon = true;
        if (enemy.meleeTimer > 0.0f) {
            anim.meleeProgress = 1.0f - Clamp(enemy.meleeTimer / MELEE_SWING_TIME,
                                              0.0f, 1.0f);
        }
        if (enemy.dead) {
            anim.deathLean = 1.0f - Clamp(enemy.deathTimer / 0.6f, 0.0f, 1.0f);
        }
        const Mat4 base = Mat4::Scale(Vec3(height, height, height)) *
                          Mat4::RotationY(enemy.yaw) *
                          Mat4::Translation(enemy.position);
        const Color tint = enemy.dead ? Color(0.6f, 0.55f, 0.55f, 1.0f) : WHITE;
        m_characters->Draw(*m_device, *mesh, base, anim, tint);

        // 敌人开火时的枪口闪光：没有它就看不出敌人什么时候开的枪。
        if (enemy.muzzleTimer > 0.0f && !enemy.dead) {
            const Vec3 dir(std::sin(enemy.yaw), 0.0f, std::cos(enemy.yaw));
            const Vec3 muzzle = enemy.position + Vec3(0.0f, 1.18f, 0.0f) +
                                dir * 0.55f;
            const float size = 0.08f + 0.10f * enemy.muzzleTimer / 0.08f;
            m_device->DrawMesh(*m_sphere,
                               Mat4::Scale(Vec3(size, size, size)) *
                                   Mat4::Translation(muzzle),
                               Color(1.0f, 0.55f, 0.62f, 1.0f),
                               Color(0.95f, 0.28f, 0.34f, 1.0f));
        }
    }

    // 玩家
    if (drawPlayer) {
        const Mesh* mesh = m_characters->Get(CharacterId::PLAYER);
        if (mesh != nullptr) {
            CharacterAnim anim;
            anim.time = player.time;
            anim.walkPhase = player.walkPhase;
            anim.walkAmp = player.walkAmp;
            anim.running = player.running;
            anim.aiming = player.aiming;
            anim.aimOffset = WrapAngle(player.yaw - player.facing);
            anim.aimPitch = player.aimPitch;
            anim.recoil = player.recoil;
            anim.hitFlash = player.hitFlash;
            const bool armed = player.slot == WeaponSlot::PISTOL;
            anim.weapon = armed ? WeaponKind::PISTOL : WeaponKind::NONE;
            anim.showWeapon = armed;
            if (player.reloading) {
                anim.reloadProgress =
                    1.0f - Clamp(player.reloadTimer / RELOAD_TIME, 0.0f, 1.0f);
            }
            if (player.meleeTimer > 0.0f) {
                anim.meleeProgress =
                    1.0f - Clamp(player.meleeTimer / MELEE_SWING_TIME, 0.0f, 1.0f);
                anim.meleeCombo = player.meleeCombo;
            }
            const float height = m_characters->Style(CharacterId::PLAYER).height;
            const Mat4 base = Mat4::Scale(Vec3(height, height, height)) *
                              Mat4::RotationY(player.facing) *
                              Mat4::Translation(player.position);
            m_characters->Draw(*m_device, *mesh, base, anim, WHITE);
        }
        if (player.recoil > 0.02f) {
            // 枪口闪光：尺寸随后坐力衰减，与粒子的枪口焰叠在一起。
            const Vec3 muzzle = MuzzlePosition(player);
            const float size = 0.10f + 0.16f * player.recoil;
            m_device->DrawMesh(*m_sphere,
                               Mat4::Scale(Vec3(size, size, size)) *
                                   Mat4::Translation(muzzle),
                               Color(1.0f, 0.88f, 0.55f, 1.0f),
                               Color(0.95f, 0.62f, 0.22f, 1.0f));
        }
    }

    for (const Bullet& bullet : bullets) {
        if (bullet.active) {
            DrawBullet(bullet);
        }
    }
    for (const Pickup& pickup : pickups) {
        if (pickup.active) {
            DrawPickup(pickup);
        }
    }
    for (const Particle& particle : particles) {
        if (particle.life > 0.0f) {
            DrawParticle(particle);
        }
    }

    // 透明道具（玻璃窗）最后绘制：按到相机的距离由远到近，避免互相遮挡。
    if (!m_transparentProps.empty()) {
        const Vec3 eye = camera.current.eye;
        std::sort(m_transparentProps.begin(), m_transparentProps.end(),
                  [&eye](const PropInstance* a, const PropInstance* b) {
                      return Distance(eye, a->position) >
                             Distance(eye, b->position);
                  });
        for (const PropInstance* prop : m_transparentProps) {
            if (prop->hidden) {
                continue;
            }
            const Mat4 world =
                Mat4::Scale(Vec3(prop->scale, prop->scale, prop->scale)) *
                Mat4::RotationY(prop->yaw) * Mat4::Translation(prop->position);
            m_device->DrawMesh(*prop->mesh, world, prop->tint,
                               Color(0.0f, 0.0f, 0.0f, 0.0f), true);
        }
    }

    m_device->EndScene3D();
}

Vec3 GameRenderer::MuzzlePosition(const Player& player) const
{
    const Vec3 forward(std::sin(player.aimYaw), 0.0f, std::cos(player.aimYaw));
    return player.position + Vec3(0.0f, 1.16f, 0.0f) + forward * 0.62f;
}

void GameRenderer::DrawBullet(const Bullet& bullet) const
{
    const float yaw = YawFromDirection(bullet.direction);
    const Mat4 world = Mat4::Scale(Vec3(0.05f, 0.05f, 0.32f)) *
                       Mat4::RotationY(yaw) * Mat4::Translation(bullet.position);
    const Color color = bullet.hostile ? Color(1.0f, 0.28f, 0.34f, 0.95f)
                                       : Color(1.0f, 0.82f, 0.45f, 0.95f);
    m_device->DrawMesh(*m_cube, world, color,
                       Color(color.r, color.g, color.b, 1.0f), false);
}

void GameRenderer::DrawPickup(const Pickup& pickup) const
{
    const float y = pickup.position.y + 0.28f + std::sin(pickup.bob) * 0.05f;
    Color color(0.85f, 0.85f, 0.8f, 1.0f);
    float size = 0.14f;
    switch (pickup.type) {
    case PickupType::AMMO: color = Color(0.95f, 0.75f, 0.35f, 1.0f); break;
    case PickupType::MEDKIT: color = Color(0.9f, 0.92f, 0.85f, 1.0f); break;
    case PickupType::MONEY: color = Color(0.95f, 0.8f, 0.3f, 1.0f); break;
    case PickupType::PART: color = Color(0.45f, 0.9f, 0.85f, 1.0f); break;
    }
    const Mat4 world = Mat4::Scale(Vec3(size, size, size)) *
                       Mat4::RotationY(pickup.bob) *
                       Mat4::Translation(Vec3(pickup.position.x, y,
                                              pickup.position.z));
    m_device->DrawMesh(*m_cube, world, color, color, false);
}

void GameRenderer::DrawParticle(const Particle& particle) const
{
    const float t = Clamp(particle.life / std::max(0.001f, particle.maxLife),
                          0.0f, 1.0f);
    Color color = particle.color;
    color.a *= t;
    const Mat4 world =
        Mat4::Scale(Vec3(particle.size, particle.size, particle.size)) *
        Mat4::Translation(particle.position);
    m_device->DrawMesh(*m_cube, world, color, color, false);
}

bool GameRenderer::WorldToScreen(const CameraRuntime& camera, const Vec3& world,
                                 Vec2& screen) const
{
    const Mat4& m = camera.viewProjection;
    const float x = world.x * m.m[0] + world.y * m.m[4] + world.z * m.m[8] + m.m[12];
    const float y = world.x * m.m[1] + world.y * m.m[5] + world.z * m.m[9] + m.m[13];
    const float w = world.x * m.m[3] + world.y * m.m[7] + world.z * m.m[11] + m.m[15];
    if (w <= 0.0001f) {
        return false;
    }
    const float ndcX = x / w;
    const float ndcY = y / w;
    screen.x = (ndcX * 0.5f + 0.5f) * static_cast<float>(UI_WIDTH);
    screen.y = (1.0f - (ndcY * 0.5f + 0.5f)) * static_cast<float>(UI_HEIGHT);
    return true;
}

void GameRenderer::DrawLightGlows(const CameraRuntime& camera,
                                  const std::vector<LightDef>& lights, float time,
                                  const Player& player, bool alarm)
{
    if (m_device == nullptr) {
        return;
    }
    SpriteBatch& batch = m_device->Batch();
    const Texture& glow = m_device->Glow();

    for (const LightDef& light : lights) {
        Vec2 screen;
        if (!WorldToScreen(camera, light.position, screen)) {
            continue;
        }
        const float distance = Length(light.position - camera.current.eye);
        float strength = light.intensity;
        if (light.flicker > 0.0f) {
            strength *= 1.0f - light.flicker * 0.4f *
                                    (0.5f + 0.5f * std::sin(time * 13.0f +
                                                            light.position.z));
        }
        if (strength <= 0.01f) {
            continue;
        }
        const float size = Clamp(light.range * 26.0f / std::max(distance, 0.6f),
                                 8.0f, 120.0f);
        Color color(light.color.r, light.color.g, light.color.b,
                    Clamp(strength * 0.16f, 0.0f, 0.45f));
        batch.DrawTexture(glow, screen.x - size * 0.5f, screen.y - size * 0.5f,
                          size, size, color, true, false);
    }

    if (player.recoil > 0.02f) {
        Vec2 screen;
        if (WorldToScreen(camera, MuzzlePosition(player), screen)) {
            batch.DrawTexture(glow, screen.x - 14.0f, screen.y - 14.0f, 28.0f,
                              28.0f, Color(1.0f, 0.8f, 0.45f, 0.55f), true,
                              false);
        }
    }

    if (alarm) {
        Vec2 screen;
        if (WorldToScreen(camera, Vec3(11.0f, 2.8f, 0.0f), screen)) {
            const float pulse = 0.35f + 0.35f * std::sin(time * 7.0f);
            batch.DrawTexture(glow, screen.x - 60.0f, screen.y - 60.0f, 120.0f,
                              120.0f, Color(1.0f, 0.15f, 0.2f, pulse * 0.4f),
                              true, false);
        }
    }
}

bool GameRenderer::BuildPortraits()
{
    if (m_portraitsReady || m_device == nullptr) {
        return m_portraitsReady;
    }

    CameraRuntime camera;
    camera.current.eye = Vec3(0.42f, 1.62f, 0.82f);
    camera.current.target = Vec3(0.0f, 1.5f, 0.0f);
    camera.current.fovDegrees = 38.0f;
    UpdateCameraMatrices(camera, 1.0f);

    for (int i = 0; i < CHARACTER_COUNT; ++i) {
        if (!m_device->CreateRenderTarget(80, 80, true, m_portraits[i])) {
            return false;
        }
        m_device->BeginRenderTarget(m_portraits[i],
                                    Color(0.05f, 0.045f, 0.05f, 1.0f));

        SceneFrame frame;
        frame.viewProjection = camera.viewProjection;
        frame.cameraPosition = camera.current.eye;
        frame.ambient = Color(0.20f, 0.22f, 0.26f, 1.0f);
        frame.fogColor = Color(0.05f, 0.045f, 0.05f, 1.0f);
        frame.fogNear = 20.0f;
        frame.fogFar = 40.0f;
        frame.fogDensity = 0.0f;
        frame.lightCount = 2;
        frame.lights[0].position = Vec3(0.7f, 1.9f, 1.1f);
        frame.lights[0].range = 4.0f;
        frame.lights[0].color = Color(1.0f, 0.72f, 0.45f, 1.0f);
        frame.lights[0].intensity = 2.6f;
        frame.lights[1].position = Vec3(-0.9f, 1.6f, -0.4f);
        frame.lights[1].range = 3.5f;
        frame.lights[1].color = Color(0.35f, 0.6f, 0.95f, 1.0f);
        frame.lights[1].intensity = 1.1f;
        m_device->BeginScene3D(frame);

        const CharacterId id = static_cast<CharacterId>(i);
        const Mesh* mesh = m_characters->Get(id);
        if (mesh != nullptr) {
            CharacterAnim anim;
            anim.time = 0.0f;
            anim.aiming = false;
            const Mat4 base = Mat4::RotationY(-0.42f) *
                              Mat4::Translation(Vec3(0.0f, 0.0f, 0.0f));
            m_characters->Draw(*m_device, *mesh, base, anim, WHITE);
        }
        m_device->EndScene3D();
    }
    m_device->BeginInternalTarget();
    m_portraitsReady = true;
    return true;
}

const Texture* GameRenderer::Portrait(CharacterId id) const
{
    const int index = static_cast<int>(id);
    if (!m_portraitsReady || index < 0 || index >= CHARACTER_COUNT) {
        return nullptr;
    }
    return &m_portraits[index].colorView;
}

void GameRenderer::HidePropsByMesh(const std::string& meshName)
{
    for (PropInstance& prop : m_props) {
        if (prop.mesh != nullptr && prop.mesh->name == meshName) {
            prop.hidden = true;
        }
    }
}

} // namespace fc
