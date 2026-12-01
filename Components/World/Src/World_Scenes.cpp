#include "World_Types.hpp"

#include "Shared_Math.hpp"

#include <string>

namespace fc {

namespace {

/** @brief 取表面材质编号，便于在体块参数里直接写材质。 */
int Mat(SurfaceMaterial material)
{
    return static_cast<int>(material);
}

/**
 * @brief 由程序化图案推导默认表面材质。
 *
 * 场景体块在大多数情况下只需要指定图案，材质跟随图案就能得到合理的
 * 反射表现；需要特例时再显式传入材质编号。
 * @param [IN] pattern 图案编号。
 * @return 材质编号。
 */
int DefaultMaterialForPattern(int pattern)
{
    using M = SurfaceMaterial;
    switch (pattern) {
    case 1:
    case 6:
        return Mat(M::PLASTER);
    case 2:
        return Mat(M::WOOD);
    case 3:
    case 4:
        return Mat(M::METAL_MATTE);
    case 5:
        return Mat(M::FABRIC);
    case 7:
    case 8:
        return Mat(M::CARDBOARD);
    case 9:
        return Mat(M::GLASS);
    case 10:
    case 11:
        return Mat(M::CERAMIC);
    case 12:
        return Mat(M::FABRIC);
    case 13:
        return Mat(M::RUBBER);
    case 14:
        return Mat(M::EMISSIVE);
    case 15:
    case 16:
    case 20:
        return Mat(M::METAL_MATTE);
    case 17:
        return Mat(M::WOOD);
    case 18:
    case 21:
        return Mat(M::FABRIC);
    case 19:
        return Mat(M::PLASTIC);
    default:
        return Mat(M::PLASTER);
    }
}

RoomBlock Block(const Vec3& center, const Vec3& half, unsigned int rgb,
                int pattern, bool solid = true, int material = -1)
{
    RoomBlock block;
    block.center = center;
    block.half = half;
    block.color = ColorFromHex(rgb);
    block.pattern = pattern;
    block.material =
        material >= 0 ? material : DefaultMaterialForPattern(pattern);
    block.solid = solid;
    return block;
}

PropDef Prop(const char* mesh, const Vec3& position, float yawDegrees,
             float scale = 1.0f, unsigned int tint = 0xFFFFFF, bool solid = true,
             bool transparent = false)
{
    PropDef prop;
    prop.mesh = mesh;
    prop.position = position;
    prop.yawDegrees = yawDegrees;
    prop.scale = scale;
    prop.tint = ColorFromHex(tint);
    prop.solid = solid;
    prop.transparent = transparent;
    return prop;
}

LightDef Light(const Vec3& position, unsigned int rgb, float intensity,
               float range, float flicker = 0.0f)
{
    LightDef light;
    light.position = position;
    light.color = ColorFromHex(rgb);
    light.intensity = intensity;
    light.range = range;
    light.flicker = flicker;
    return light;
}

InteractDef Interact(const char* id, const Vec3& position, float radius,
                     const char* prompt)
{
    InteractDef interact;
    interact.id = id;
    interact.position = position;
    interact.radius = radius;
    interact.prompt = prompt;
    return interact;
}

EnemySpawnDef Spawn(EnemyType type, const Vec3& position, float yawDegrees)
{
    EnemySpawnDef spawn;
    spawn.type = type;
    spawn.position = position;
    spawn.yawDegrees = yawDegrees;
    return spawn;
}

AnimPropDef AnimProp(const char* id, AnimPropKind kind, const Vec3& position,
                     float yawDegrees, float width, float height,
                     float openAngleDegrees, bool startOpen = false)
{
    AnimPropDef prop;
    prop.id = id;
    prop.kind = kind;
    prop.position = position;
    prop.yawDegrees = yawDegrees;
    prop.width = width;
    prop.height = height;
    prop.openAngleDegrees = openAngleDegrees;
    prop.startOpen = startOpen;
    return prop;
}

CameraZoneDef CameraZone(const Vec3& min, const Vec3& max, const Vec3& eye,
                         const Vec3& target, float fov)
{
    CameraZoneDef zone;
    zone.bounds = AABB(min, max);
    zone.pose.eye = eye;
    zone.pose.target = target;
    zone.pose.fovDegrees = fov;
    return zone;
}

// ---------------------------------------------------------------------------
// 酒吧外：雨夜街道。一侧是酒吧砖墙与雨棚，两侧是老楼立面（窗、消防梯、
// 空调、管线），路面有积水、垃圾桶、售货机与杂物。
// ---------------------------------------------------------------------------
SceneDef BuildExterior()
{
    SceneDef scene;
    scene.id = SceneId::BAR_EXTERIOR;
    scene.displayName = "旧城区 · 余烬酒吧外";
    scene.fogColor = ColorFromHex(0x0A0E16);
    scene.fogNear = 5.0f;
    scene.fogFar = 28.0f;
    scene.fogDensity = 0.60f;
    scene.ambient = ColorFromHex(0x5A6478);
    scene.rain = true;
    scene.outdoor = true;
    scene.playerSpawn = Vec3(0.6f, 0.0f, 8.6f);
    scene.playerYawDegrees = 180.0f;

    // ---- 地面：沥青车行道 + 抬高的人行道 + 路缘石 ----
    // 车行道（沥青，低反光）
    scene.blocks.push_back(Block(Vec3(0.0f, -0.1f, 8.35f),
                                 Vec3(7.0f, 0.1f, 5.95f), 0x232831, 23, false,
                                 Mat(SurfaceMaterial::RUBBER)));
    // 人行道（抬高 0.15 m，可站立；方砖）
    scene.blocks.push_back(Block(Vec3(0.0f, 0.075f, 1.0f),
                                 Vec3(7.0f, 0.075f, 1.0f), 0x3F454D, 24, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 路缘石
    scene.blocks.push_back(Block(Vec3(0.0f, 0.075f, 2.02f),
                                 Vec3(7.0f, 0.075f, 0.05f), 0x5A6068, 0, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 门前两级矮台阶，从人行道下到车行道
    scene.blocks.push_back(Block(Vec3(0.6f, 0.05f, 2.35f),
                                 Vec3(1.4f, 0.05f, 0.24f), 0x4A5058, 26, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    scene.blocks.push_back(Block(Vec3(0.6f, 0.10f, 2.12f),
                                 Vec3(1.35f, 0.05f, 0.12f), 0x4F555D, 26, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 街心排水沟与井盖
    scene.blocks.push_back(Block(Vec3(0.0f, 0.005f, 2.6f),
                                 Vec3(7.0f, 0.012f, 0.16f), 0x2A2F37, 26, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));
    scene.blocks.push_back(Block(Vec3(-2.2f, 0.005f, 6.4f),
                                 Vec3(0.32f, 0.014f, 0.32f), 0x33383F, 26, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));
    // 车道中线（磨损的黄漆）
    for (int i = 0; i < 4; ++i) {
        scene.blocks.push_back(Block(
            Vec3(0.0f, 0.005f, 4.4f + static_cast<float>(i) * 2.6f),
            Vec3(0.07f, 0.012f, 0.7f), 0x9A7C2E, 0, false,
            Mat(SurfaceMaterial::PLASTIC)));
    }
    // 斑马线：横向的白条，给街道一个“路口”的暗示。
    for (int i = 0; i < 9; ++i) {
        scene.blocks.push_back(Block(
            Vec3(-3.6f + static_cast<float>(i) * 0.9f, 0.006f, 6.4f),
            Vec3(0.28f, 0.012f, 0.9f), 0xB9BEC4, 0, false,
            Mat(SurfaceMaterial::PLASTIC)));
    }
    // 路缘排水格栅
    for (int i = 0; i < 3; ++i) {
        scene.blocks.push_back(Block(
            Vec3(-4.6f + static_cast<float>(i) * 4.6f, 0.008f, 2.28f),
            Vec3(0.34f, 0.014f, 0.16f), 0x4C5661, 26, false,
            Mat(SurfaceMaterial::METAL_MATTE)));
    }
    // 西端巷口：抬高的平台 + 斜坡，制造第一种高低落差。
    scene.blocks.push_back(Block(Vec3(-6.0f, 0.14f, 8.7f),
                                 Vec3(1.05f, 0.14f, 1.5f), 0x3B414A, 24, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    scene.blocks.push_back(Block(Vec3(-4.86f, 0.07f, 8.7f),
                                 Vec3(0.09f, 0.07f, 1.5f), 0x454C55, 24, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 巷口围栏
    for (int i = 0; i < 3; ++i) {
        scene.blocks.push_back(Block(
            Vec3(-6.95f, 0.85f, 7.35f + static_cast<float>(i) * 0.85f),
            Vec3(0.05f, 0.62f, 0.05f), 0x3A4046, 3, true,
            Mat(SurfaceMaterial::METAL_MATTE)));
    }
    // 人行道沿街的花岗岩花坛（可站立的小平台）
    for (int i = 0; i < 2; ++i) {
        const float x = -6.1f + static_cast<float>(i) * 12.2f;
        scene.blocks.push_back(Block(Vec3(x, 0.28f, 0.55f),
                                     Vec3(0.55f, 0.28f, 0.42f), 0x5A6068, 22,
                                     true, Mat(SurfaceMaterial::PLASTER)));
    }

    // ---- 酒吧外墙：砖墙 + 石质墙裙 + 门洞 + 两扇临街橱窗 ----
    // 墙体被门洞与窗洞切开，窗洞里放「窗内景 + 玻璃」，从街上能看见吧台暖光。
    const float facadeZ = -0.2f;
    const float facadeHalfZ = 0.25f;
    scene.blocks.push_back(Block(Vec3(-6.625f, 2.6f, facadeZ),
                                 Vec3(0.375f, 2.6f, facadeHalfZ), 0x2A2422, 1));
    scene.blocks.push_back(Block(Vec3(-2.225f, 2.6f, facadeZ),
                                 Vec3(1.325f, 2.6f, facadeHalfZ), 0x2A2422, 1));
    scene.blocks.push_back(Block(Vec3(0.6f, 3.9f, facadeZ),
                                 Vec3(1.5f, 1.3f, facadeHalfZ), 0x241E1C, 1));
    scene.blocks.push_back(Block(Vec3(3.2f, 2.6f, facadeZ),
                                 Vec3(1.1f, 2.6f, facadeHalfZ), 0x2A2422, 1));
    scene.blocks.push_back(Block(Vec3(6.75f, 2.6f, facadeZ),
                                 Vec3(0.25f, 2.6f, facadeHalfZ), 0x2A2422, 1));
    // 两扇窗的窗台与窗楣
    for (int i = 0; i < 2; ++i) {
        const float cx = i == 0 ? -4.9f : 5.4f;
        const float halfX = i == 0 ? 1.35f : 1.1f;
        scene.blocks.push_back(Block(Vec3(cx, 0.525f, facadeZ),
                                     Vec3(halfX, 0.525f, facadeHalfZ),
                                     0x2A2422, 1));
        scene.blocks.push_back(Block(Vec3(cx, 3.975f, facadeZ),
                                     Vec3(halfX, 1.225f, facadeHalfZ),
                                     0x2A2422, 1));
        // 石质窗台板，稍微外挑
        scene.blocks.push_back(Block(Vec3(cx, 1.03f, 0.02f),
                                     Vec3(halfX + 0.1f, 0.045f, 0.16f),
                                     0x50545C, 6, false,
                                     Mat(SurfaceMaterial::PLASTER)));
        // 窗框 + 玻璃（玻璃走透明队列，在场景绘制最后统一混合）
        scene.props.push_back(Prop("PROP_WINDOW_FRAME",
                                   Vec3(cx, 1.9f, 0.03f), 0.0f,
                                   i == 0 ? 1.05f : 0.86f));
        scene.props.push_back(Prop("PROP_WINDOW_GLASS",
                                   Vec3(cx, 1.9f, 0.12f), 0.0f,
                                   i == 0 ? 1.1f : 0.9f, 0xFFFFFF, false,
                                   true));
        // 窗后真实内景：一间 1.6 m 深的暖光小间（地板 / 天花 / 后墙 / 侧墙 +
        // 吧台 + 酒架 + 酒保剪影 + 吊灯）。用真实几何代替原来的发光背板，
        // 走近窗户时能看出纵深与视差，而不是一张贴死的卡片。
        const float innerZ0 = -0.45f;   // 与外墙面内侧相接
        const float innerZ1 = -2.05f;   // 后墙
        const float innerMidZ = (innerZ0 + innerZ1) * 0.5f;
        const float innerHalfZ = (innerZ0 - innerZ1) * 0.5f;
        scene.blocks.push_back(Block(Vec3(cx, 1.03f, innerMidZ),
                                     Vec3(halfX, 0.03f, innerHalfZ), 0x3A2A20, 2,
                                     false, Mat(SurfaceMaterial::WOOD)));
        scene.blocks.push_back(Block(Vec3(cx, 2.79f, innerMidZ),
                                     Vec3(halfX + 0.06f, 0.05f, innerHalfZ),
                                     0x1E1816, 6, false,
                                     Mat(SurfaceMaterial::WOOD)));
        // 后墙：吧台背光板（酒馆常见的内打光背板），保证透过玻璃看进去是暖的；
        // 前景的吧台、酒瓶、酒保仍是真实几何，走近会有视差。
        scene.blocks.push_back(Block(Vec3(cx, 1.9f, innerZ1),
                                     Vec3(halfX + 0.06f, 0.9f, 0.05f),
                                     0x6E4A2A, 2, false,
                                     Mat(SurfaceMaterial::WOOD)));
        scene.blocks.push_back(Block(Vec3(cx - halfX - 0.04f, 1.9f, innerMidZ),
                                     Vec3(0.04f, 0.9f, innerHalfZ), 0x3A2A1E, 2,
                                     false, Mat(SurfaceMaterial::WOOD)));
        scene.blocks.push_back(Block(Vec3(cx + halfX + 0.04f, 1.9f, innerMidZ),
                                     Vec3(0.04f, 0.9f, innerHalfZ), 0x3A2A1E, 2,
                                     false, Mat(SurfaceMaterial::WOOD)));
        // 吧台：沿后墙，黄铜压边
        scene.blocks.push_back(Block(Vec3(cx, 1.28f, innerZ1 + 0.44f),
                                     Vec3(halfX * 0.78f, 0.22f, 0.22f),
                                     0x4A3220, 2, false,
                                     Mat(SurfaceMaterial::WOOD)));
        scene.blocks.push_back(Block(Vec3(cx, 1.53f, innerZ1 + 0.44f),
                                     Vec3(halfX * 0.82f, 0.025f, 0.25f),
                                     0x8C6A2E, 0, false,
                                     Mat(SurfaceMaterial::METAL_POLISHED)));
        // 后墙两层酒架与酒瓶
        scene.blocks.push_back(Block(Vec3(cx, 2.10f, innerZ1 + 0.11f),
                                     Vec3(halfX * 0.85f, 0.05f, 0.09f),
                                     0x3A2818, 2, false,
                                     Mat(SurfaceMaterial::WOOD)));
        scene.blocks.push_back(Block(Vec3(cx, 2.44f, innerZ1 + 0.11f),
                                     Vec3(halfX * 0.85f, 0.05f, 0.09f),
                                     0x3A2818, 2, false,
                                     Mat(SurfaceMaterial::WOOD)));
        for (int b = 0; b < 5; ++b) {
            const float bx =
                cx - halfX * 0.60f + static_cast<float>(b) * halfX * 0.30f;
            scene.blocks.push_back(Block(
                Vec3(bx, 2.24f, innerZ1 + 0.13f), Vec3(0.045f, 0.13f, 0.045f),
                (b % 2 == 0) ? 0x2E4A2C : 0x4A2A20, 9, false,
                Mat(SurfaceMaterial::GLASS)));
        }
        // 吧台后的酒保剪影（躯干 + 头）
        scene.blocks.push_back(Block(Vec3(cx + halfX * 0.44f, 1.42f,
                                          innerZ1 + 0.80f),
                                     Vec3(0.20f, 0.28f, 0.14f), 0x1C1512, 0,
                                     false, Mat(SurfaceMaterial::FABRIC)));
        scene.blocks.push_back(Block(Vec3(cx + halfX * 0.44f, 1.78f,
                                          innerZ1 + 0.80f),
                                     Vec3(0.10f, 0.11f, 0.10f), 0x1C1512, 0,
                                     false, Mat(SurfaceMaterial::FABRIC)));
        // 吊灯：吊杆 + 发光灯罩
        scene.blocks.push_back(Block(Vec3(cx, 2.68f, innerZ1 + 0.95f),
                                     Vec3(0.03f, 0.08f, 0.03f), 0x1A1410, 3,
                                     false, Mat(SurfaceMaterial::METAL_MATTE)));
        scene.blocks.push_back(Block(Vec3(cx, 2.55f, innerZ1 + 0.95f),
                                     Vec3(0.17f, 0.06f, 0.17f), 0xFFD79A, 14,
                                     false, Mat(SurfaceMaterial::EMISSIVE)));
        scene.lights.push_back(Light(Vec3(cx, 2.25f, innerZ1 + 1.05f), 0xFFB268,
                                     2.6f, 3.6f, 0.05f));
        // 室内向窗外投的一盏很弱的暖光，让窗台与外墙有一圈反射
        scene.lights.push_back(Light(Vec3(cx, 2.25f, -0.30f), 0xE8A860,
                                     0.7f, 2.6f, 0.06f));
    }
    scene.blocks.push_back(Block(Vec3(0.0f, 0.42f, -0.02f),
                                 Vec3(7.0f, 0.42f, 0.06f), 0x3A3A40, 6));
    // 门两侧壁柱
    scene.blocks.push_back(Block(Vec3(-0.95f, 2.1f, 0.02f),
                                 Vec3(0.16f, 2.1f, 0.14f), 0x35302E, 1));
    scene.blocks.push_back(Block(Vec3(2.15f, 2.1f, 0.02f),
                                 Vec3(0.16f, 2.1f, 0.14f), 0x35302E, 1));

    // ---- 两侧老楼立面 ----
    scene.blocks.push_back(Block(Vec3(-7.2f, 3.2f, 7.0f),
                                 Vec3(0.25f, 3.2f, 7.2f), 0x1E2126, 1));
    scene.blocks.push_back(Block(Vec3(7.2f, 3.2f, 7.0f),
                                 Vec3(0.25f, 3.2f, 7.2f), 0x1E2126, 1));
    // 窗：西侧三扇、东侧两扇
    for (int i = 0; i < 3; ++i) {
        const float z = 2.6f + static_cast<float>(i) * 3.1f;
        scene.blocks.push_back(Block(Vec3(-6.93f, 2.5f, z),
                                     Vec3(0.04f, 0.55f, 0.75f), 0x1E3038, 9,
                                     false));
        scene.blocks.push_back(Block(Vec3(-6.92f, 2.5f, z),
                                     Vec3(0.03f, 0.42f, 0.6f), 0x4A6A72, 9,
                                     false, Mat(SurfaceMaterial::GLASS)));
    }
    for (int i = 0; i < 2; ++i) {
        const float z = 4.2f + static_cast<float>(i) * 4.0f;
        scene.blocks.push_back(Block(Vec3(6.93f, 2.7f, z),
                                     Vec3(0.04f, 0.55f, 0.75f), 0x1E3038, 9,
                                     false));
        scene.blocks.push_back(Block(Vec3(6.92f, 2.7f, z),
                                     Vec3(0.03f, 0.42f, 0.6f), 0x3A5A64, 9,
                                     false, Mat(SurfaceMaterial::GLASS)));
    }
    // 消防梯平台与栏杆
    for (int i = 0; i < 2; ++i) {
        const float y = 3.6f + static_cast<float>(i) * 1.5f;
        scene.blocks.push_back(Block(Vec3(-6.5f, y, 4.4f),
                                     Vec3(0.55f, 0.05f, 1.6f), 0x3A4046, 3));
        scene.blocks.push_back(Block(Vec3(-6.0f, y + 0.5f, 4.4f),
                                     Vec3(0.04f, 0.5f, 1.6f), 0x3A4046, 3,
                                     false));
    }
    // 东侧落水管与壁挂空调托架
    scene.blocks.push_back(Block(Vec3(6.9f, 2.2f, 8.6f),
                                 Vec3(0.07f, 2.2f, 0.07f), 0x3A3E44, 3,
                                 false));
    scene.blocks.push_back(Block(Vec3(6.78f, 3.0f, 6.4f),
                                 Vec3(0.24f, 0.06f, 0.7f), 0x3A3E44, 3));
    // 雨棚（布料）与支撑杆
    scene.blocks.push_back(Block(Vec3(0.6f, 2.85f, 1.35f),
                                 Vec3(1.9f, 0.06f, 1.25f), 0x5C2530, 5,
                                 true, Mat(SurfaceMaterial::FABRIC)));
    scene.blocks.push_back(Block(Vec3(-1.2f, 2.55f, 2.45f),
                                 Vec3(0.04f, 0.28f, 0.04f), 0x3A3030, 3));
    scene.blocks.push_back(Block(Vec3(2.4f, 2.55f, 2.45f),
                                 Vec3(0.04f, 0.28f, 0.04f), 0x3A3030, 3));
    // 雨棚前檐（下垂的布边）与两侧挡布：只有一块悬空板会读成“漂浮的瓦片”。
    scene.blocks.push_back(Block(Vec3(0.6f, 2.68f, 2.52f),
                                 Vec3(1.9f, 0.14f, 0.05f), 0x4E1F29, 5,
                                 false, Mat(SurfaceMaterial::FABRIC)));
    for (int i = 0; i < 2; ++i) {
        const float x = i == 0 ? -1.28f : 2.48f;
        scene.blocks.push_back(Block(Vec3(x, 2.55f, 1.9f),
                                     Vec3(0.05f, 0.28f, 0.6f), 0x55232D, 5,
                                     false, Mat(SurfaceMaterial::FABRIC)));
    }
    // 门洞内衬：给门框内部一层深色侧壁，避免看进去是一整片砖墙的接缝。
    scene.blocks.push_back(Block(Vec3(0.6f, 1.1f, -0.62f),
                                 Vec3(0.82f, 1.1f, 0.05f), 0x1A1412, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(-0.22f, 1.1f, -0.3f),
                                 Vec3(0.06f, 1.1f, 0.32f), 0x241C18, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(1.42f, 1.1f, -0.3f),
                                 Vec3(0.06f, 1.1f, 0.32f), 0x241C18, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    // 门槛石与两侧門垫石
    scene.blocks.push_back(Block(Vec3(0.6f, 0.03f, 0.24f),
                                 Vec3(0.86f, 0.03f, 0.28f), 0x4A4A50, 6,
                                 false, Mat(SurfaceMaterial::PLASTER)));

    // ---- 对面的背街建筑：厚重墙体 + 天际线剪影 ----
    scene.blocks.push_back(Block(Vec3(0.0f, 2.6f, 14.3f),
                                 Vec3(7.2f, 2.6f, 0.25f), 0x1B1E23, 1));
    scene.blocks.push_back(Block(Vec3(-4.2f, 6.4f, 15.2f),
                                 Vec3(2.6f, 3.0f, 1.2f), 0x14181F, 6,
                                 false));
    scene.blocks.push_back(Block(Vec3(2.6f, 5.4f, 15.0f),
                                 Vec3(3.2f, 2.0f, 1.0f), 0x171B22, 6,
                                 false));
    scene.blocks.push_back(Block(Vec3(6.2f, 7.2f, 15.6f),
                                 Vec3(1.3f, 3.8f, 1.0f), 0x121620, 6,
                                 false));
    // 对面楼的窗光
    for (int i = 0; i < 4; ++i) {
        const float x = -5.6f + static_cast<float>(i) * 3.4f;
        scene.blocks.push_back(Block(Vec3(x, 4.2f, 14.02f),
                                     Vec3(0.5f, 0.4f, 0.04f), 0x6E8296, 14,
                                     false));
    }
    // 电线（横跨街道）
    for (int i = 0; i < 2; ++i) {
        const float y = 5.2f + static_cast<float>(i) * 0.5f;
        scene.blocks.push_back(Block(Vec3(0.0f, y, 4.0f + i * 3.0f),
                                     Vec3(7.0f, 0.02f, 0.02f), 0x1A1A1E, 13,
                                     false));
    }

    // ---- 道具 ----
    scene.props.push_back(Prop("PROP_NEON_BAR", Vec3(0.6f, 2.55f, -0.35f), 0.0f));
    // 门口的人行立牌：缩小到真实尺寸并贴墙，避免看起来像一块斜插在人行道上的木板。
    scene.props.push_back(Prop("PROP_SHOP_SIGN", Vec3(2.05f, 0.15f, 0.62f), 14.0f, 0.52f, 0xFFFFFF, false));
    // 酒吧门：只有门框 + 可开合门扇，交互时向内推开。
    scene.props.push_back(Prop("PROP_DOOR_FRAME", Vec3(0.6f, 0.0f, -0.05f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.animProps.push_back(AnimProp("bar_door", AnimPropKind::DOOR,
                                       Vec3(-0.16f, 0.02f, -0.02f), 0.0f,
                                       1.52f, 2.22f, 92.0f));
    // 车沿路边停放，车头朝向镜头，能看到格栅、大灯与车身折线。
    scene.props.push_back(Prop("PROP_CAR", Vec3(-4.6f, 0.0f, 4.3f), 248.0f));
    scene.props.push_back(Prop("PROP_BIN", Vec3(5.5f, 0.0f, 2.6f), 12.0f));
    scene.props.push_back(Prop("PROP_BIN", Vec3(6.1f, 0.0f, 3.3f), -20.0f));
    scene.props.push_back(Prop("PROP_LAMPPOST", Vec3(5.4f, 0.0f, 12.2f), 0.0f));
    scene.props.push_back(Prop("PROP_LAMPPOST", Vec3(-5.9f, 0.0f, 1.4f), 180.0f));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(-2.0f, 0.02f, 6.2f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(3.2f, 0.02f, 4.4f), 30.0f, 1.2f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(-5.4f, 0.02f, 11.4f), -14.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_VENDING", Vec3(6.35f, 0.0f, 5.6f), -90.0f));
    scene.props.push_back(Prop("PROP_DUMPSTER", Vec3(-6.0f, 0.0f, 12.0f), 8.0f));
    scene.props.push_back(Prop("PROP_CONE", Vec3(3.6f, 0.0f, 10.8f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CONE", Vec3(-3.0f, 0.0f, 7.6f), 16.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOLLARD", Vec3(-6.4f, 0.0f, 2.35f), 0.0f));
    scene.props.push_back(Prop("PROP_BOLLARD", Vec3(3.9f, 0.0f, 2.35f), 0.0f));
    scene.props.push_back(Prop("PROP_CRATE_STACK", Vec3(-6.5f, 0.0f, 6.4f), -12.0f));
    scene.props.push_back(Prop("PROP_BOX_A", Vec3(6.5f, 0.0f, 7.8f), 24.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOX_B", Vec3(6.1f, 0.0f, 8.4f), -8.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOX_C", Vec3(-6.75f, 0.0f, 9.4f), 12.0f, 0.95f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_TARP", Vec3(-4.9f, 0.02f, 11.8f), 14.0f, 1.0f, 0xFFFFFF, false));
    // 橱窗与门之间的电箱、消防箱（墙面原本大片空白）
    scene.props.push_back(Prop("PROP_AC", Vec3(-3.4f, 3.15f, -0.02f), 0.0f, 0.8f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_AC", Vec3(6.45f, 3.06f, 6.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PLANT", Vec3(-2.7f, 0.15f, 0.95f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_FIRE_EXT", Vec3(1.95f, 1.02f, 0.06f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PIPE", Vec3(-6.85f, 0.0f, 12.6f), 0.0f, 1.0f, 0xFFFFFF, false));
    // ---- 街边杂物：纸箱堆、酒瓶、报纸、托盘，填满墙脚的空白 ----
    scene.props.push_back(Prop("PROP_BOX_A", Vec3(-6.85f, 0.0f, 3.1f), -12.0f, 0.92f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOX_C", Vec3(-6.5f, 0.0f, 3.6f), 26.0f, 0.8f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE", Vec3(-6.7f, 0.15f, 1.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE", Vec3(-6.45f, 0.15f, 1.55f), 40.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PALLET", Vec3(6.6f, 0.0f, 11.4f), 8.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CRATE_S", Vec3(6.2f, 0.0f, 10.6f), 20.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(1.4f, 0.02f, 9.6f), 12.0f, 1.1f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(-1.2f, 0.02f, 12.0f), -22.0f, 0.8f, 0xFFFFFF, false));
    // 墙面附属：电箱、管线、配电管
    scene.blocks.push_back(Block(Vec3(-6.9f, 1.9f, 1.0f),
                                 Vec3(0.08f, 0.42f, 0.34f), 0x4E565F, 16, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));
    scene.blocks.push_back(Block(Vec3(-6.88f, 1.35f, 1.0f),
                                 Vec3(0.05f, 0.55f, 0.05f), 0x3E464E, 3, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));
    scene.blocks.push_back(Block(Vec3(-6.88f, 3.1f, 6.8f),
                                 Vec3(0.05f, 3.1f, 0.05f), 0x3E464E, 3, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));

    // ---- 灯光 ----
    scene.lights.push_back(Light(Vec3(0.6f, 2.45f, 1.35f), 0xFFC785, 2.6f, 7.5f));
    scene.lights.push_back(Light(Vec3(2.5f, 2.55f, 0.9f), 0xFF2F7A, 1.6f, 7.5f, 0.55f));
    scene.lights.push_back(Light(Vec3(5.2f, 3.7f, 10.15f), 0xFFD8A0, 1.5f, 9.5f));
    scene.lights.push_back(Light(Vec3(-5.6f, 3.7f, 4.95f), 0xFFD8A0, 1.2f, 8.0f));
    scene.lights.push_back(Light(Vec3(-4.0f, 0.8f, 4.3f), 0xFFC46B, 0.9f, 4.8f));
    scene.lights.push_back(Light(Vec3(6.1f, 1.4f, 5.4f), 0x6AC8E0, 1.1f, 5.0f));
    scene.lights.push_back(Light(Vec3(-4.9f, 1.9f, 0.6f), 0xFFB066, 0.9f, 4.0f));
    scene.lights.push_back(Light(Vec3(5.4f, 1.9f, 0.6f), 0xFFB066, 0.9f, 4.0f));

    scene.interactions.push_back(
        Interact("bar_entrance", Vec3(0.6f, 1.2f, 0.85f), 1.7f,
                 "[E] 进入余烬酒吧"));    scene.interactions.push_back(
        Interact("car", Vec3(-3.2f, 1.1f, 4.3f), 2.2f, "[E] 上车前往铁港"));
    scene.interactions.push_back(
        Interact("street_sign", Vec3(2.2f, 1.3f, 0.9f), 1.9f, "[E] 看看招牌"));

    scene.cameras.push_back(CameraZone(
        Vec3(-7.0f, 0.0f, 0.0f), Vec3(7.0f, 4.6f, 14.0f),
        Vec3(0.0f, 4.05f, 13.2f), Vec3(-0.85f, 0.95f, 3.2f), 56.0f));

    return scene;
}

// ---------------------------------------------------------------------------
// 余烬酒吧：吧台、后柜、卡座、圆桌、点唱机、账本终端、吊灯与壁灯。
// ---------------------------------------------------------------------------
SceneDef BuildInterior()
{
    SceneDef scene;
    scene.id = SceneId::BAR_INTERIOR;
    scene.displayName = "旧城区 · 余烬酒吧";
    scene.fogColor = ColorFromHex(0x0C0708);
    scene.fogNear = 5.0f;
    scene.fogFar = 28.0f;
    scene.fogDensity = 0.5f;
    scene.ambient = ColorFromHex(0x4A5468);
    scene.rain = false;
    scene.outdoor = false;
    scene.playerSpawn = Vec3(0.6f, 0.0f, 4.2f);
    scene.playerYawDegrees = 180.0f;

    // ---- 地板 / 天花板 ----
    scene.blocks.push_back(Block(Vec3(0.0f, -0.1f, 0.0f),
                                 Vec3(7.0f, 0.1f, 5.0f), 0x3A2A20, 2, false,
                                 Mat(SurfaceMaterial::WOOD)));
    // 吧台前的瓷砖带
    scene.blocks.push_back(Block(Vec3(-1.8f, 0.005f, -1.6f),
                                 Vec3(5.0f, 0.01f, 0.8f), 0x4A4038, 10,
                                 false));
    scene.blocks.push_back(Block(Vec3(0.0f, 3.5f, 0.0f),
                                 Vec3(7.0f, 0.12f, 5.0f), 0x1A1416, 6, false));

    // ---- 墙体 ----
    scene.blocks.push_back(Block(Vec3(0.0f, 1.7f, -5.2f),
                                 Vec3(7.2f, 1.8f, 0.25f), 0x2C2420, 1));
    scene.blocks.push_back(Block(Vec3(-7.2f, 1.7f, 0.0f),
                                 Vec3(0.25f, 1.8f, 5.2f), 0x2C2420, 1));
    scene.blocks.push_back(Block(Vec3(7.2f, 1.7f, 0.0f),
                                 Vec3(0.25f, 1.8f, 5.2f), 0x2C2420, 1));

    // 临街前墙留出两处窗洞，与外观立面的窗户位置对应；
    // 窗洞内嵌玻璃，从街上能看到吧台暖光，从室内能看到街景反光。
    struct FrontWindow {
        float centerX;
        float halfWidth;
    };
    const FrontWindow frontWindows[2] = {{-4.9f, 0.55f}, {5.4f, 0.5f}};
    const float windowBottom = 1.02f;
    const float windowTop = 2.72f;

    // 先铺整段前墙，再按窗洞切成左右上下的片段。
    auto addFrontWall = [&](float minX, float maxX, float minY, float maxY) {
        scene.blocks.push_back(Block(
            Vec3((minX + maxX) * 0.5f, (minY + maxY) * 0.5f, 5.2f),
            Vec3((maxX - minX) * 0.5f, (maxY - minY) * 0.5f, 0.25f),
            0x2C2420, 1));
    };
    // 左段：西墙到第一扇窗。
    addFrontWall(-7.2f, frontWindows[0].centerX - frontWindows[0].halfWidth,
                 0.0f, 3.5f);
    // 中段左：第一扇窗到门洞。
    addFrontWall(frontWindows[0].centerX + frontWindows[0].halfWidth, -0.35f,
                 0.0f, 3.5f);
    // 中段右：门洞到第二扇窗。
    addFrontWall(1.55f, frontWindows[1].centerX - frontWindows[1].halfWidth,
                 0.0f, 3.5f);
    // 右段：第二扇窗到东墙。
    addFrontWall(frontWindows[1].centerX + frontWindows[1].halfWidth, 7.2f,
                 0.0f, 3.5f);
    // 门上方门楣。
    addFrontWall(-0.35f, 1.55f, 2.0f, 3.5f);
    for (const FrontWindow& window : frontWindows) {
        addFrontWall(window.centerX - window.halfWidth,
                     window.centerX + window.halfWidth, 0.0f, windowBottom);
        addFrontWall(window.centerX - window.halfWidth,
                     window.centerX + window.halfWidth, windowTop, 3.5f);
        // 窗框木框 + 玻璃
        scene.props.push_back(Prop("PROP_WINDOW_FRAME",
                                   Vec3(window.centerX, 1.87f, 5.06f), 180.0f,
                                   window.halfWidth * 2.0f + 0.12f, 0xFFFFFF,
                                   false));
        scene.props.push_back(Prop("PROP_WINDOW_GLASS",
                                   Vec3(window.centerX, 1.87f, 5.0f), 180.0f,
                                   window.halfWidth * 2.0f + 0.1f, 0xFFFFFF,
                                   false, true));
        // 窗台板
        scene.blocks.push_back(Block(
            Vec3(window.centerX, windowBottom - 0.03f, 5.02f),
            Vec3(window.halfWidth + 0.08f, 0.05f, 0.14f), 0x4A4038, 0, false,
            Mat(SurfaceMaterial::PLASTIC)));
    }
    // 门洞上方的装饰横梁。
    scene.blocks.push_back(Block(Vec3(0.6f, 2.02f, 4.9f),
                                 Vec3(1.06f, 0.06f, 0.07f), 0x241D1B, 1,
                                 false, Mat(SurfaceMaterial::WOOD)));


    // ---- 天花板横梁与踢脚线 ----
    for (int i = -1; i <= 1; ++i) {
        scene.blocks.push_back(
            Block(Vec3(static_cast<float>(i) * 3.2f, 3.32f, 0.0f),
                  Vec3(0.16f, 0.18f, 5.0f), 0x241C18, 2, false,
                  Mat(SurfaceMaterial::WOOD)));
    }
    scene.blocks.push_back(Block(Vec3(0.0f, 0.12f, -5.0f),
                                 Vec3(7.0f, 0.12f, 0.1f), 0x1E1816, 2, false,
                                 Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(-7.0f, 0.12f, 0.0f),
                                 Vec3(0.1f, 0.12f, 5.0f), 0x1E1816, 2, false,
                                 Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(7.0f, 0.12f, 0.0f),
                                 Vec3(0.1f, 0.12f, 5.0f), 0x1E1816, 2, false,
                                 Mat(SurfaceMaterial::WOOD)));
    // 墙面护墙板
    scene.blocks.push_back(Block(Vec3(0.0f, 0.55f, -4.93f),
                                 Vec3(7.0f, 0.55f, 0.03f), 0x3A2A1E, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(-6.93f, 0.55f, 0.0f),
                                 Vec3(0.03f, 0.55f, 5.0f), 0x3A2A1E, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(6.93f, 0.55f, 0.0f),
                                 Vec3(0.03f, 0.55f, 5.0f), 0x3A2A1E, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));

    // ---- 长吧台：台体 + 台面 + 黄铜压边 + 前立面木条 + 脚踏杆 ----
    scene.blocks.push_back(Block(Vec3(-1.8f, 0.55f, -2.35f),
                                 Vec3(3.3f, 0.55f, 0.3f), 0x4A3220, 2, true,
                                 Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(-1.8f, 1.12f, -2.35f),
                                 Vec3(3.45f, 0.06f, 0.42f), 0x8C6A2E, 0, true,
                                 Mat(SurfaceMaterial::METAL_POLISHED)));
    scene.blocks.push_back(Block(Vec3(-1.8f, 1.02f, -2.06f),
                                 Vec3(3.45f, 0.05f, 0.05f), 0xC79A4A, 0, true,
                                 Mat(SurfaceMaterial::METAL_POLISHED)));
    scene.blocks.push_back(Block(Vec3(-1.8f, 0.18f, -1.95f),
                                 Vec3(3.3f, 0.035f, 0.035f), 0x8C6A2E, 3,
                                 false, Mat(SurfaceMaterial::METAL_POLISHED)));
    // 台体竖向木条
    for (int i = 0; i < 11; ++i) {
        const float x = -4.95f + static_cast<float>(i) * 0.6f;
        scene.blocks.push_back(Block(Vec3(x, 0.55f, -2.03f),
                                     Vec3(0.04f, 0.55f, 0.03f), 0x3A2818, 2,
                                     false, Mat(SurfaceMaterial::WOOD)));
    }
    // 吧台后置物架背板
    scene.blocks.push_back(Block(Vec3(-1.8f, 1.75f, -4.72f),
                                 Vec3(3.4f, 1.1f, 0.08f), 0x3A2A1E, 2, true,
                                 Mat(SurfaceMaterial::WOOD)));
    // ---- 东侧卡座包厢：三面隔断 + 门楣 + 门帘 ----
    // 之前只有一片孤立隔断板，读起来像“包厢只剩一面墙”。现在围成三面：
    // 西侧隔断、临房间一侧的左/右两段（中间留 1.76 m 门洞）+ 门楣。
    scene.blocks.push_back(Block(Vec3(3.4f, 1.35f, -3.35f),
                                 Vec3(0.12f, 1.35f, 1.7f), 0x33262A, 5));
    scene.blocks.push_back(Block(Vec3(3.62f, 1.35f, -1.68f),
                                 Vec3(0.22f, 1.35f, 0.1f), 0x33262A, 5));
    scene.blocks.push_back(Block(Vec3(6.3f, 1.35f, -1.68f),
                                 Vec3(0.7f, 1.35f, 0.1f), 0x33262A, 5));
    scene.blocks.push_back(Block(Vec3(4.7f, 2.5f, -1.68f),
                                 Vec3(0.9f, 0.2f, 0.1f), 0x2C2024, 5));
    // 门楣上方到天花板的填充，避免门洞上方露出一条缝。
    scene.blocks.push_back(Block(Vec3(4.7f, 3.05f, -1.68f),
                                 Vec3(0.9f, 0.35f, 0.1f), 0x2A1F22, 5));
    // 隔断顶部的木压条与底部踢脚，让三面围合看起来是“造出来的房间”。
    scene.blocks.push_back(Block(Vec3(3.4f, 2.66f, -3.35f),
                                 Vec3(0.16f, 0.06f, 1.72f), 0x1E1618, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    scene.blocks.push_back(Block(Vec3(3.4f, 0.1f, -3.35f),
                                 Vec3(0.16f, 0.1f, 1.72f), 0x1E1616, 2,
                                 false, Mat(SurfaceMaterial::WOOD)));
    // 门帘横杆（黄铜），帘子收起时贴着它。
    scene.blocks.push_back(Block(Vec3(4.7f, 2.3f, -1.6f),
                                 Vec3(0.88f, 0.035f, 0.035f), 0x9A7834, 0,
                                 false, Mat(SurfaceMaterial::METAL_POLISHED)));
    // 包厢内壁灯与墙上的告示。
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(3.55f, 2.05f, -3.4f), 90.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(4.0f, 0.0f, -5.02f), 0.0f, 0.8f, 0xFFFFFF, false));
    // 门帘：掀开时两片向两侧收拢（交互动画）。
    scene.animProps.push_back(AnimProp("booth_curtain", AnimPropKind::CURTAIN,
                                       Vec3(4.7f, 0.02f, -1.6f), 0.0f,
                                       1.7f, 2.25f, 0.0f));
    // 西侧原有的小隔断保留，作为另一处座位区的分隔。
    scene.blocks.push_back(Block(Vec3(-6.4f, 1.25f, -2.4f),
                                 Vec3(0.12f, 1.25f, 1.4f), 0x33262A, 5));

    // ---- 道具：吧台区 ----
    scene.props.push_back(Prop("PROP_BAR_CABINET", Vec3(-4.6f, 0.0f, -4.6f), 0.0f));
    scene.props.push_back(Prop("PROP_BAR_CABINET", Vec3(1.2f, 0.0f, -4.6f), 0.0f));
    scene.props.push_back(Prop("PROP_BAR_SHELF", Vec3(-1.7f, 1.1f, -4.62f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE_RACK", Vec3(-4.4f, 0.0f, -4.85f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE_RACK", Vec3(3.9f, 0.0f, -4.85f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_FRIDGE", Vec3(2.9f, 0.0f, -4.55f), 0.0f));
    scene.props.push_back(Prop("PROP_SINK", Vec3(5.6f, 0.0f, -4.5f), 0.0f));
    scene.props.push_back(Prop("PROP_TAP", Vec3(-2.9f, 1.18f, -2.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_TAP", Vec3(-2.4f, 1.18f, -2.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_TAP", Vec3(-1.9f, 1.18f, -2.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_REGISTER", Vec3(0.55f, 1.18f, -2.55f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_GLASS", Vec3(-1.35f, 1.18f, -2.45f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_GLASS", Vec3(-1.15f, 1.18f, -2.5f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_GLASS", Vec3(0.9f, 1.18f, -2.42f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_ASHTRAY", Vec3(-0.25f, 1.18f, -2.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_KEG", Vec3(6.2f, 0.0f, -3.6f), 0.0f));
    scene.props.push_back(Prop("PROP_KEG", Vec3(6.2f, 0.0f, -2.9f), 0.0f));
    scene.props.push_back(Prop("PROP_BEER_CASE", Vec3(4.4f, 0.0f, -4.35f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WINE_CRATE", Vec3(-6.1f, 0.0f, -4.3f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WINE_CRATE", Vec3(-6.1f, 0.41f, -4.3f), 24.0f, 0.85f, 0xFFFFFF, false));

    // ---- 道具：座位区 ----
    scene.props.push_back(Prop("PROP_STOOL", Vec3(-3.2f, 0.0f, -1.5f), 0.0f));
    scene.props.push_back(Prop("PROP_STOOL", Vec3(-1.8f, 0.0f, -1.5f), 0.0f));
    scene.props.push_back(Prop("PROP_STOOL", Vec3(-0.4f, 0.0f, -1.5f), 0.0f));
    scene.props.push_back(Prop("PROP_BOOTH", Vec3(4.7f, 0.0f, -3.3f), 0.0f));
    scene.props.push_back(Prop("PROP_BOOTH", Vec3(-5.3f, 0.0f, 1.4f), 90.0f));
    scene.props.push_back(Prop("PROP_TABLE", Vec3(2.4f, 0.0f, 1.4f), 0.0f));
    scene.props.push_back(Prop("PROP_TABLE", Vec3(-3.6f, 0.0f, 2.0f), 20.0f));
    scene.props.push_back(Prop("PROP_TABLE", Vec3(0.4f, 0.0f, 2.9f), -8.0f));
    scene.props.push_back(Prop("PROP_CHAIR", Vec3(1.85f, 0.0f, 1.4f), -90.0f));
    scene.props.push_back(Prop("PROP_CHAIR", Vec3(2.95f, 0.0f, 1.4f), 90.0f));
    scene.props.push_back(Prop("PROP_CHAIR", Vec3(2.4f, 0.0f, 0.85f), 180.0f));
    scene.props.push_back(Prop("PROP_CHAIR", Vec3(-4.15f, 0.0f, 2.0f), 90.0f));
    scene.props.push_back(Prop("PROP_CHAIR", Vec3(-3.05f, 0.0f, 2.0f), -90.0f));
    scene.props.push_back(Prop("PROP_TABLE_LAMP", Vec3(2.4f, 0.78f, 1.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_TABLE_LAMP", Vec3(-3.6f, 0.78f, 2.0f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_RUG", Vec3(0.4f, 0.0f, 1.2f), 6.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_RUG", Vec3(4.2f, 0.0f, -2.6f), -4.0f, 0.72f, 0xFFFFFF, false));

    // ---- 道具：陈设与设备 ----
    scene.props.push_back(Prop("PROP_JUKEBOX", Vec3(6.1f, 0.0f, -0.4f), -90.0f));
    scene.props.push_back(Prop("PROP_TERMINAL", Vec3(4.9f, 0.0f, -4.4f), 0.0f));
    scene.props.push_back(Prop("PROP_SPEAKER", Vec3(-6.2f, 0.0f, -0.6f), 90.0f));
    scene.props.push_back(Prop("PROP_SPEAKER", Vec3(-6.2f, 0.0f, 2.6f), 90.0f));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(-7.05f, 0.0f, -3.4f), 90.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(7.05f, 0.0f, 1.9f), -90.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(2.6f, 0.0f, -5.05f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_MENU_BOARD", Vec3(1.9f, 0.0f, 4.85f), 180.0f));
    scene.props.push_back(Prop("PROP_COAT_RACK", Vec3(-1.3f, 0.0f, 4.6f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PLANT", Vec3(-6.4f, 0.0f, 4.3f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PLANT", Vec3(6.5f, 0.0f, 3.9f), 0.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_FIRE_EXT", Vec3(6.85f, 0.0f, 2.3f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CRATE_S", Vec3(6.3f, 0.0f, 1.0f), 18.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BARREL", Vec3(-6.5f, 0.0f, 4.2f), 0.0f));
    scene.props.push_back(Prop("PROP_BARREL", Vec3(-6.0f, 0.0f, 4.5f), 22.0f));

    // ---- 东墙与后墙右段：补陈设，避免出现整面空砖墙 ----
    scene.props.push_back(Prop("PROP_BAR_SHELF", Vec3(6.9f, 1.55f, 0.4f), -90.0f, 0.85f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE_RACK", Vec3(6.75f, 1.6f, 2.9f), -90.0f, 0.85f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(7.05f, 0.0f, -1.2f), -90.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(7.05f, 0.0f, 3.6f), -90.0f, 0.8f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_SIGN_PANEL", Vec3(7.02f, 0.0f, 0.6f), -90.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BAR_SHELF", Vec3(5.2f, 1.5f, -5.02f), 0.0f, 0.8f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_POSTER", Vec3(5.9f, 0.0f, -5.05f), 0.0f, 0.85f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(4.4f, 2.4f, -5.05f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(6.9f, 2.35f, 2.0f), -90.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CRATE_S", Vec3(6.35f, 0.0f, -3.4f), -14.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE", Vec3(6.42f, 1.0f, -3.1f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_BOTTLE", Vec3(6.28f, 1.0f, -3.0f), 0.0f, 0.9f, 0xFFFFFF, false));

    // ---- 灯饰 ----
    scene.props.push_back(Prop("PROP_PENDANT", Vec3(-3.4f, 3.3f, -2.35f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PENDANT", Vec3(-1.8f, 3.3f, -2.35f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PENDANT", Vec3(-0.2f, 3.3f, -2.35f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PENDANT", Vec3(3.4f, 3.3f, 0.2f), 0.0f, 0.9f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(-6.95f, 2.2f, 1.4f), 90.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(6.95f, 2.2f, -2.6f), -90.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_WALL_LAMP", Vec3(0.6f, 2.55f, 5.05f), 180.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CEILING_FAN", Vec3(0.2f, 3.34f, 2.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_DOOR_FRAME", Vec3(0.6f, 0.0f, 4.9f), 180.0f, 1.0f, 0xFFFFFF, false));
    // 室内一侧的门扇：铰链在右（x=1.35），推开后贴向室内墙面。
    scene.animProps.push_back(AnimProp("bar_door", AnimPropKind::DOOR,
                                       Vec3(1.36f, 0.02f, 4.86f), 180.0f,
                                       1.52f, 2.22f, -92.0f));

    scene.lights.push_back(Light(Vec3(-1.8f, 2.55f, -2.35f), 0xFFA04C, 3.2f, 9.0f));
    scene.lights.push_back(Light(Vec3(-0.2f, 2.55f, -2.35f), 0xFFB262, 2.2f, 7.0f));
    scene.lights.push_back(Light(Vec3(-3.4f, 2.2f, -2.35f), 0xFFC785, 1.6f, 6.0f));
    scene.lights.push_back(Light(Vec3(0.6f, 2.6f, 4.4f), 0xFFC785, 1.9f, 7.5f));
    scene.lights.push_back(Light(Vec3(-6.0f, 2.2f, 1.0f), 0xCC301A, 1.7f, 6.0f));
    scene.lights.push_back(Light(Vec3(-5.3f, 1.7f, 1.4f), 0x66E0D0, 0.9f, 4.5f));
    scene.lights.push_back(Light(Vec3(6.1f, 1.4f, -0.4f), 0xFF3D8B, 1.0f, 4.5f));
    scene.lights.push_back(Light(Vec3(6.6f, 2.1f, 1.6f), 0xFFB066, 1.2f, 5.0f));
    scene.lights.push_back(Light(Vec3(5.0f, 2.2f, -4.9f), 0xFFC785, 0.9f, 4.2f));
    scene.lights.push_back(Light(Vec3(3.4f, 2.5f, 0.2f), 0xFFA860, 1.5f, 6.0f));

    scene.interactions.push_back(
        Interact("bartender", Vec3(-1.8f, 1.2f, -3.3f), 2.2f, "[E] 和酒保聊聊"));
    scene.interactions.push_back(
        Interact("bigsister", Vec3(4.7f, 1.2f, -2.2f), 2.0f, "[E] 掀开门帘"));
    scene.interactions.push_back(
        Interact("merchant", Vec3(-5.3f, 1.2f, 2.5f), 2.0f, "[E] 找东子"));
    scene.interactions.push_back(
        Interact("jukebox", Vec3(6.1f, 1.0f, -0.4f), 1.8f, "[E] 查看点唱机"));
    scene.interactions.push_back(
        Interact("terminal", Vec3(4.9f, 1.0f, -4.4f), 1.8f, "[E] 查看账本终端"));
    scene.interactions.push_back(
        Interact("bar_exit", Vec3(0.6f, 1.2f, 4.7f), 1.9f, "[E] 离开酒吧"));

    scene.cameras.push_back(CameraZone(
        Vec3(-7.0f, 0.0f, -5.0f), Vec3(7.0f, 3.4f, 5.0f),
        Vec3(4.55f, 2.72f, 4.15f), Vec3(-1.5f, 1.12f, -2.2f), 58.0f));
    return scene;
}

// ---------------------------------------------------------------------------
// 铁港仓库：集装箱、货架、油桶、叉车、吊灯与警戒设施。
// ---------------------------------------------------------------------------
SceneDef BuildHarbor()
{
    SceneDef scene;
    scene.id = SceneId::IRON_HARBOR;
    scene.displayName = "铁港 · 仓库区";
    scene.fogColor = ColorFromHex(0x0C1219);
    scene.fogNear = 7.0f;
    scene.fogFar = 34.0f;
    scene.fogDensity = 0.58f;
    scene.ambient = ColorFromHex(0x3C4553);
    scene.rain = false;
    scene.outdoor = false;
    scene.playerSpawn = Vec3(-11.0f, 0.0f, 7.0f);
    scene.playerYawDegrees = 90.0f;

    // ---- 地面与屋顶 ----
    // 水泥地坪：大块浇筑分缝 + 磨损，避免整片纯色地板。
    scene.blocks.push_back(Block(Vec3(0.0f, -0.1f, 0.0f),
                                 Vec3(12.0f, 0.1f, 10.0f), 0x363C45, 24, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 屋顶：拼板而非密集筋条，远景不会闪烁成摩尔纹。
    scene.blocks.push_back(Block(Vec3(0.0f, 6.0f, 0.0f),
                                 Vec3(12.0f, 0.1f, 10.0f), 0x262C33, 16, false,
                                 Mat(SurfaceMaterial::METAL_MATTE)));
    // 地面导向标线
    for (int i = -1; i <= 1; i += 2) {
        scene.blocks.push_back(Block(Vec3(static_cast<float>(i) * 2.6f, 0.02f, 0.0f),
                                     Vec3(0.08f, 0.01f, 8.6f), 0xB0902E, 0,
                                     false, Mat(SurfaceMaterial::PLASTIC)));
    }
    scene.blocks.push_back(Block(Vec3(0.0f, 0.02f, 6.4f),
                                 Vec3(9.0f, 0.01f, 0.06f), 0xB0902E, 0, false,
                                 Mat(SurfaceMaterial::PLASTIC)));

    // ---- 墙体 ----
    scene.blocks.push_back(Block(Vec3(0.0f, 3.5f, -10.2f),
                                 Vec3(12.2f, 3.6f, 0.25f), 0x2D353D, 1));
    scene.blocks.push_back(Block(Vec3(0.0f, 3.5f, 10.2f),
                                 Vec3(12.2f, 3.6f, 0.25f), 0x2D353D, 1));
    scene.blocks.push_back(Block(Vec3(12.2f, 3.5f, 0.0f),
                                 Vec3(0.25f, 3.6f, 10.2f), 0x2D353D, 1));
    scene.blocks.push_back(Block(Vec3(-12.2f, 3.5f, -1.8f),
                                 Vec3(0.25f, 3.6f, 8.2f), 0x2D353D, 1));
    scene.blocks.push_back(Block(Vec3(-12.2f, 3.5f, 8.9f),
                                 Vec3(0.25f, 3.6f, 1.3f), 0x2D353D, 1));
    scene.blocks.push_back(Block(Vec3(-12.2f, 2.9f, 7.0f),
                                 Vec3(0.25f, 0.7f, 0.9f), 0x2D353D, 1));
    // 墙上勒脚与加强柱
    for (int i = -3; i <= 3; ++i) {
        const float x = static_cast<float>(i) * 3.4f;
        scene.blocks.push_back(Block(Vec3(x, 2.4f, -9.9f),
                                     Vec3(0.12f, 2.4f, 0.12f), 0x3A4148, 3,
                                     false, Mat(SurfaceMaterial::METAL_MATTE)));
    }

    // ---- 屋顶桁架与吊灯轨道 ----
    for (int i = -2; i <= 2; ++i) {
        scene.blocks.push_back(Block(Vec3(static_cast<float>(i) * 5.0f, 5.6f, 0.0f),
                                     Vec3(0.12f, 0.12f, 9.6f), 0x3A4148, 3,
                                     false, Mat(SurfaceMaterial::METAL_MATTE)));
    }
    scene.blocks.push_back(Block(Vec3(0.0f, 5.7f, -3.0f),
                                 Vec3(11.6f, 0.1f, 0.16f), 0x3A4148, 3,
                                 false, Mat(SurfaceMaterial::METAL_MATTE)));

    // ---- 卷帘门（东侧）与出口（西侧）----
    scene.props.push_back(Prop("PROP_ROLLER_DOOR", Vec3(11.9f, 0.0f, 0.0f), -90.0f));
    scene.props.push_back(Prop("PROP_DOOR_FRAME", Vec3(-11.9f, 0.0f, 7.0f), 90.0f, 1.0f, 0xFFFFFF, false));
    // 西侧人行门：铰链在 z=7.75，往仓库内（+X）推开。
    scene.animProps.push_back(AnimProp("harbor_door", AnimPropKind::DOOR,
                                       Vec3(-11.88f, 0.02f, 7.76f), 90.0f,
                                       1.5f, 2.2f, -90.0f));

    // ---- 集装箱与货堆 ----
    scene.props.push_back(Prop("PROP_CONTAINER", Vec3(-6.5f, 0.0f, -6.4f), 0.0f, 1.0f, 0x8FA8C4));
    scene.props.push_back(Prop("PROP_CONTAINER", Vec3(5.4f, 0.0f, -6.6f), 8.0f, 1.0f, 0xC09068));
    scene.props.push_back(Prop("PROP_CONTAINER", Vec3(8.4f, 0.0f, 4.6f), 90.0f, 1.0f, 0x8FA890));
    scene.props.push_back(Prop("PROP_CONTAINER", Vec3(-8.4f, 0.0f, -6.2f), 0.0f, 1.0f, 0xB8A090));

    // ---- 装卸月台：抬高 0.5 m，配两级台阶，形成可站立的高低落差 ----
    scene.blocks.push_back(Block(Vec3(11.05f, 0.25f, -3.5f),
                                 Vec3(0.95f, 0.25f, 2.6f), 0x454C55, 26, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    scene.blocks.push_back(Block(Vec3(9.95f, 0.165f, -3.5f),
                                 Vec3(0.18f, 0.165f, 2.6f), 0x4E555E, 26, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    scene.blocks.push_back(Block(Vec3(9.66f, 0.085f, -3.5f),
                                 Vec3(0.14f, 0.085f, 2.6f), 0x565D66, 26, false,
                                 Mat(SurfaceMaterial::PLASTER)));
    // 月台边缘的警示条与护角
    scene.blocks.push_back(Block(Vec3(10.12f, 0.505f, -3.5f),
                                 Vec3(0.06f, 0.012f, 2.55f), 0xB0902E, 19, false,
                                 Mat(SurfaceMaterial::PLASTIC)));
    scene.props.push_back(Prop("PROP_CRATE_L", Vec3(-4.2f, 0.0f, 3.4f), 16.0f));
    scene.props.push_back(Prop("PROP_CRATE_L", Vec3(-3.9f, 0.0f, 5.4f), -8.0f));
    scene.props.push_back(Prop("PROP_CRATE_S", Vec3(-2.4f, 0.0f, 4.4f), 22.0f));
    scene.props.push_back(Prop("PROP_CRATE_L", Vec3(5.0f, 0.0f, 3.0f), 4.0f));
    scene.props.push_back(Prop("PROP_CRATE_S", Vec3(6.4f, 0.0f, 4.2f), -18.0f));
    scene.props.push_back(Prop("PROP_CRATE_L", Vec3(2.6f, 0.0f, 6.6f), 12.0f));
    scene.props.push_back(Prop("PROP_BOX_A", Vec3(-1.0f, 0.0f, 5.6f), 8.0f));
    scene.props.push_back(Prop("PROP_BOX_C", Vec3(-1.6f, 0.0f, 6.3f), -22.0f, 0.92f));
    scene.props.push_back(Prop("PROP_CRATE_PLASTIC", Vec3(-1.4f, 0.0f, 4.6f), -12.0f));

    // ---- 货架、油桶、工作台等 ----
    scene.props.push_back(Prop("PROP_SHELF_RACK", Vec3(-2.6f, 0.0f, -8.6f), 0.0f));
    scene.props.push_back(Prop("PROP_SHELF_RACK", Vec3(2.6f, 0.0f, -8.6f), 0.0f));
    scene.props.push_back(Prop("PROP_DRUM", Vec3(-9.4f, 0.0f, -8.2f), 0.0f));
    scene.props.push_back(Prop("PROP_DRUM", Vec3(-8.6f, 0.0f, -8.5f), 22.0f));
    scene.props.push_back(Prop("PROP_DRUM", Vec3(-9.0f, 0.0f, -7.4f), -16.0f));
    scene.props.push_back(Prop("PROP_DRUM", Vec3(10.4f, 0.0f, -8.0f), 8.0f));
    scene.props.push_back(Prop("PROP_WORKBENCH", Vec3(-10.0f, 0.0f, 1.6f), 90.0f));
    scene.props.push_back(Prop("PROP_CABLE_SPOOL", Vec3(8.8f, 0.0f, -3.4f), 0.0f));
    scene.props.push_back(Prop("PROP_CARDBOARD_PILE", Vec3(6.8f, 0.0f, -8.6f), -6.0f));
    scene.props.push_back(Prop("PROP_BOX_B", Vec3(4.6f, 0.0f, -8.5f), 12.0f));
    scene.props.push_back(Prop("PROP_BOX_C", Vec3(4.1f, 0.0f, -7.9f), -28.0f, 0.9f));
    scene.props.push_back(Prop("PROP_HAZARD_BARRIER", Vec3(3.2f, 0.0f, 4.0f), 90.0f));
    scene.props.push_back(Prop("PROP_HAZARD_BARRIER", Vec3(-3.4f, 0.0f, -3.4f), 18.0f));
    scene.props.push_back(Prop("PROP_TARP", Vec3(-7.8f, 0.02f, 6.4f), 24.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PIPE", Vec3(-11.6f, 0.0f, -8.0f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PIPE", Vec3(11.6f, 0.0f, 6.4f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_FIRE_EXT", Vec3(-11.7f, 0.0f, 5.2f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_FORKLIFT", Vec3(8.2f, 0.0f, 7.8f), -35.0f));
    scene.props.push_back(Prop("PROP_BARREL", Vec3(3.8f, 0.0f, 7.4f), 0.0f));
    scene.props.push_back(Prop("PROP_BARREL", Vec3(4.6f, 0.0f, 7.0f), 0.0f));
    scene.props.push_back(Prop("PROP_PALLET", Vec3(0.0f, 0.0f, 0.0f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CARGO", Vec3(0.0f, 0.1f, 0.0f), 0.0f));
    scene.props.push_back(Prop("PROP_LAMP_HANG", Vec3(-6.0f, 5.4f, 0.0f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_LAMP_HANG", Vec3(0.0f, 5.4f, -2.0f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_LAMP_HANG", Vec3(6.0f, 5.4f, 1.5f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(-2.2f, 0.02f, 7.6f), 24.0f, 1.4f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(4.2f, 0.02f, -2.2f), -10.0f, 1.2f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PUDDLE", Vec3(-7.4f, 0.02f, -2.6f), 8.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_PART", Vec3(9.6f, 0.0f, 6.8f), 18.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CONE", Vec3(1.8f, 0.0f, 8.2f), 0.0f, 1.0f, 0xFFFFFF, false));
    scene.props.push_back(Prop("PROP_CONE", Vec3(2.4f, 0.0f, 8.0f), 12.0f, 1.0f, 0xFFFFFF, false));

    scene.lights.push_back(Light(Vec3(-6.0f, 4.7f, 0.0f), 0xFFB266, 1.7f, 13.0f, 0.25f));
    scene.lights.push_back(Light(Vec3(0.0f, 4.7f, -2.0f), 0xFFC98C, 1.6f, 13.0f, 0.18f));
    scene.lights.push_back(Light(Vec3(6.0f, 4.7f, 1.5f), 0xFFB266, 1.6f, 13.0f, 0.22f));
    scene.lights.push_back(Light(Vec3(-11.0f, 3.0f, 6.5f), 0xE0B478, 1.5f, 11.0f));
    scene.lights.push_back(Light(Vec3(0.0f, 4.4f, -7.5f), 0xFFC080, 1.4f, 12.0f));
    scene.lights.push_back(Light(Vec3(11.0f, 3.0f, 6.5f), 0xE0B478, 1.3f, 10.0f));
    scene.lights.push_back(Light(Vec3(11.0f, 2.8f, 0.0f), 0xFF2440, 0.0f, 9.0f, 0.0f));

    scene.interactions.push_back(
        Interact("cargo", Vec3(0.0f, 1.2f, 0.0f), 2.2f, "[E] 搬起货物"));
    scene.interactions.push_back(
        Interact("part", Vec3(9.6f, 1.0f, 6.8f), 1.5f, "[E] 拾取旧零件"));
    scene.interactions.push_back(
        Interact("warehouse_exit", Vec3(-11.2f, 1.2f, 7.0f), 1.9f, "[E] 返回旧城"));

    scene.enemies.push_back(Spawn(EnemyType::SCAVENGER, Vec3(-4.0f, 0.0f, -1.6f), 180.0f));
    scene.enemies.push_back(Spawn(EnemyType::THUG, Vec3(3.4f, 0.0f, -4.2f), 180.0f));
    scene.enemies.push_back(Spawn(EnemyType::SCAVENGER, Vec3(6.6f, 0.0f, 1.2f), 200.0f));
    scene.enemies.push_back(Spawn(EnemyType::THUG, Vec3(-1.6f, 0.0f, 5.4f), 140.0f));
    scene.enemies.push_back(Spawn(EnemyType::SCAVENGER, Vec3(-8.6f, 0.0f, 2.6f), 90.0f));

    scene.cameras.push_back(CameraZone(
        Vec3(-12.2f, 0.0f, -10.0f), Vec3(-3.2f, 8.0f, 10.0f),
        Vec3(-8.6f, 4.4f, 8.4f), Vec3(-1.6f, 1.1f, -1.2f), 56.0f));
    scene.cameras.push_back(CameraZone(
        Vec3(-3.2f, 0.0f, -10.0f), Vec3(3.2f, 8.0f, 10.0f),
        Vec3(0.0f, 4.8f, 8.2f), Vec3(0.0f, 1.0f, -1.6f), 56.0f));
    scene.cameras.push_back(CameraZone(
        Vec3(3.2f, 0.0f, -10.0f), Vec3(12.2f, 8.0f, 10.0f),
        Vec3(8.6f, 4.4f, 8.4f), Vec3(1.6f, 1.1f, -1.2f), 56.0f));
    return scene;
}

} // namespace

const char* SceneDisplayName(SceneId id)
{
    switch (id) {
    case SceneId::BAR_EXTERIOR:
        return "旧城区 · 余烬酒吧外";
    case SceneId::BAR_INTERIOR:
        return "旧城区 · 余烬酒吧";
    case SceneId::IRON_HARBOR:
        return "铁港 · 仓库区";
    default:
        return "";
    }
}

SceneDef BuildScene(SceneId id)
{
    switch (id) {
    case SceneId::BAR_INTERIOR:
        return BuildInterior();
    case SceneId::IRON_HARBOR:
        return BuildHarbor();
    case SceneId::BAR_EXTERIOR:
    default:
        return BuildExterior();
    }
}

} // namespace fc
