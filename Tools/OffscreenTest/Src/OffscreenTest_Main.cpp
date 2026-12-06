#include "Game_App.hpp"
#include "OffscreenTest_Config.hpp"
#include "Platform_Input.hpp"
#include "Platform_Resource.hpp"
#include "Platform_Window.hpp"
#include "Shared_Log.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <cstdio>
#include <cstring>
#include <map>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

using namespace fc;

namespace {

/**
 * @brief 递归拼接目录下所有文本资产（.fcm / .fmat）为一份文本。
 *
 * 网格按类别分了子目录（Bar / Street / Harbor / Misc / Fixtures），所以必须
 * 递归；排序保证每次运行顺序一致，便于对比截图与审计结果。
 * @param [IN] directory 资产目录（相对项目根目录）。
 * @param [IN] extension 扩展名（含点，例如 ".fcm"）。
 * @param [OUT] text 拼接后的文本。
 * @return 至少成功读取一个文件时返回 true。
 */
bool LoadAssetText(const std::string& directory, const char* extension,
                   std::string& text)
{
    text.clear();
    std::error_code error;
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(
             directory, error)) {
        if (error) {
            return false;
        }
        if (entry.is_regular_file() && entry.path().extension() == extension) {
            files.push_back(entry.path());
        }
    }
    if (files.empty()) {
        return false;
    }
    std::sort(files.begin(), files.end());
    for (const std::filesystem::path& path : files) {
        std::vector<uint8_t> bytes;
        if (!LoadFileBytes(path.string(), bytes)) {
            std::printf("[WARN] Cannot read asset file: %s\n",
                        path.string().c_str());
            continue;
        }
        text.append(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        text.push_back('\n');
    }
    return !text.empty();
}

struct Options {
    std::string scene = "title";
    std::string ui = "none";
    std::string output;
    std::string meshes = offscreen::DEFAULT_MESH_DIR;
    std::string pose = "none";
    std::string openProp;
    int frames = offscreen::DEFAULT_FRAMES;
    bool endingWait = false;
    bool flow = false;
    bool combat = false;
    bool physics = false;
    bool meshAudit = false;
    bool boot = false;
    int stage = -1;
    bool hasPlayer = false;
    float playerX = 0.0f;
    float playerZ = 0.0f;
    bool hasYaw = false;
    float playerYaw = 0.0f;
    bool hasMouse = false;
    int mouseX = 0;
    int mouseY = 0;
    bool fire = false;
};

bool ParseInt(const char* text, int& value)
{
    if (text == nullptr) {
        return false;
    }
    char* end = nullptr;
    const long parsed = std::strtol(text, &end, 10);
    if (end == text || parsed <= 0) {
        return false;
    }
    value = static_cast<int>(parsed);
    return true;
}

Options ParseOptions(int argc, char** argv)
{
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--scene" && i + 1 < argc) {
            options.scene = argv[++i];
        } else if (arg == "--ui" && i + 1 < argc) {
            options.ui = argv[++i];
        } else if (arg == "--out" && i + 1 < argc) {
            options.output = argv[++i];
        } else if (arg == "--meshes" && i + 1 < argc) {
            options.meshes = argv[++i];
        } else if (arg == "--pose" && i + 1 < argc) {
            options.pose = argv[++i];
        } else if (arg == "--open" && i + 1 < argc) {
            options.openProp = argv[++i];
        } else if (arg == "--player" && i + 2 < argc) {
            options.playerX = static_cast<float>(std::atof(argv[++i]));
            options.playerZ = static_cast<float>(std::atof(argv[++i]));
            options.hasPlayer = true;
        } else if (arg == "--yaw" && i + 1 < argc) {
            options.playerYaw = static_cast<float>(std::atof(argv[++i]));
            options.hasYaw = true;
        } else if (arg == "--mouse" && i + 2 < argc) {
            options.mouseX = std::atoi(argv[++i]);
            options.mouseY = std::atoi(argv[++i]);
            options.hasMouse = true;
        } else if (arg == "--fire") {
            options.fire = true;
        } else if (arg == "--frames" && i + 1 < argc) {
            ParseInt(argv[++i], options.frames);
        } else if (arg == "--choice" && i + 1 < argc) {
            options.endingWait = std::string(argv[++i]) == "wait";
        } else if (arg == "--flow") {
            options.flow = true;
        } else if (arg == "--combat") {
            options.combat = true;
        } else if (arg == "--phys") {
            options.physics = true;
        } else if (arg == "--meshaudit") {
            options.meshAudit = true;
        } else if (arg == "--boot") {
            options.boot = true;
        } else if (arg == "--stage" && i + 1 < argc) {
            options.stage = std::atoi(argv[++i]);
        }
    }
    if (options.output.empty()) {
        options.output = std::string(offscreen::DEFAULT_OUTPUT_DIR) + "/" +
                         options.scene + "_" + options.ui + ".bmp";
    }
    return options;
}

int RunFlow(GameApp& app)
{
    int passed = 0;
    int failed = 0;
    auto expect = [&](bool condition, const char* name) {
        if (condition) {
            ++passed;
            std::printf("[PASS] %s\n", name);
        } else {
            ++failed;
            std::printf("[FAIL] %s\n", name);
        }
    };
    auto step = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            app.Update(1.0f / 60.0f);
        }
    };

    app.DebugStartNewGame();
    expect(app.DebugMode() == GameMode::DIALOGUE, "Flow: intro dialogue");
    app.DebugAdvanceDialogue(200);
    step(1);
    expect(app.DebugMode() == GameMode::PLAYING, "Flow: intro finished");

    app.DebugInteract("bar_entrance");
    step(60);
    expect(app.DebugScene() == SceneId::BAR_INTERIOR, "Flow: enter bar");
    expect(app.DebugMainStage() == MainStage::TALK_BARTENDER,
           "Flow: bartender objective");

    app.DebugInteract("bartender");
    app.DebugAdvanceDialogue(200);
    step(1);
    expect(app.DebugMainStage() == MainStage::TALK_BIGSISTER,
           "Flow: bartender briefed");

    app.DebugInteract("bigsister");
    app.DebugAdvanceDialogue(300);
    step(1);
    expect(app.DebugMainStage() == MainStage::GET_GEAR,
           "Flow: main quest accepted");

    app.DebugInteract("bartender");
    app.DebugAdvanceDialogue(300);
    app.DebugChooseDialogue(0);
    app.DebugFinishDialogue();
    step(1);
    expect(app.DebugSideStage() == SideStage::ACCEPTED,
           "Flow: side quest accepted");

    app.DebugInteract("merchant");
    app.DebugAdvanceDialogue(200);
    step(1);
    expect(app.DebugMode() == GameMode::SHOP, "Flow: shop opened");
    app.DebugCloseShop();
    expect(app.DebugHasGear(), "Flow: starter kit granted");
    expect(app.DebugMainStage() == MainStage::GO_WAREHOUSE,
           "Flow: warehouse objective");

    app.DebugInteract("bar_exit");
    step(60);
    expect(app.DebugScene() == SceneId::BAR_EXTERIOR, "Flow: leave bar");

    app.DebugInteract("car");
    step(60);
    expect(app.DebugScene() == SceneId::IRON_HARBOR, "Flow: arrive harbor");
    expect(app.DebugMainStage() == MainStage::FIND_CARGO,
           "Flow: cargo objective");
    expect(app.DebugAliveEnemies() > 0, "Flow: scavengers present");

    app.DebugInteract("part");
    expect(app.DebugSideStage() == SideStage::HAVE_PART,
           "Flow: jukebox part collected");

    app.DebugInteract("cargo");
    app.DebugAdvanceDialogue(50);
    step(1);
    expect(app.DebugMainStage() == MainStage::DEFEAT_AGENTS,
           "Flow: ambush triggered");
    expect(app.DebugAliveEnemies() >= 3, "Flow: agents present");

    app.DebugKillEnemies();
    step(1);
    expect(app.DebugMainStage() == MainStage::RETURN_BAR,
           "Flow: agents cleared");

    app.DebugInteract("warehouse_exit");
    step(60);
    expect(app.DebugScene() == SceneId::BAR_EXTERIOR, "Flow: return outside");

    app.DebugInteract("bar_entrance");
    step(60);
    expect(app.DebugScene() == SceneId::BAR_INTERIOR, "Flow: return bar");

    app.DebugInteract("bartender");
    app.DebugAdvanceDialogue(200);
    step(1);
    expect(app.DebugSideStage() == SideStage::COMPLETED,
           "Flow: side quest completed");

    app.DebugInteract("bigsister");
    app.DebugAdvanceDialogue(300);
    app.DebugChooseDialogue(0);
    app.DebugFinishDialogue();
    step(1);
    expect(app.DebugMode() == GameMode::EPILOGUE, "Flow: epilogue reached");
    expect(app.DebugEndingChoice() == EndingChoice::ACCEPT,
           "Flow: ending choice accepted");
    expect(app.DebugMainStage() == MainStage::COMPLETE,
           "Flow: main quest complete");
    expect(app.DebugMoney() >= 280, "Flow: rewards granted");

    std::printf("Flow summary: PASSED=%d FAILED=%d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

/**
 * @brief 单个网格：一块整体应当连通的最小结构。
 */
struct AuditPrim {
    Vec3 mn;
    Vec3 mx;
    std::string line;
};

struct AuditMesh {
    std::string name;
    std::vector<AuditPrim> prims;
};

/**
 * @brief 解析 `.fcm` 文本里的所有网格与基本体包围盒。
 *
 * 只做结构与包围盒层面的检查，不构建 GPU 网格，因此可以在无 D3D 的前提下
 * 抓出“整体个体散开”的问题。
 */
std::vector<AuditMesh> ParseAuditMeshes(const std::string& text)
{
    std::vector<AuditMesh> meshes;
    std::istringstream stream(text);
    std::string line;
    AuditMesh current;
    bool inMesh = false;
    auto flush = [&]() {
        if (inMesh && !current.prims.empty()) {
            meshes.push_back(current);
        }
        current = AuditMesh();
    };
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        std::istringstream ls(line);
        std::string command;
        if (!(ls >> command)) {
            continue;
        }
        if (!command.empty() && command[0] == '#') {
            continue;
        }
        if (command == "mesh") {
            flush();
            inMesh = true;
            ls >> current.name;
            continue;
        }
        if (command == "endmesh") {
            flush();
            inMesh = false;
            continue;
        }
        if (!inMesh) {
            continue;
        }
        std::vector<float> values;
        float value = 0.0f;
        while (ls >> value) {
            values.push_back(value);
        }
        Vec3 mn;
        Vec3 mx;
        bool hasBox = false;
        const auto get = [&values](size_t index) {
            return index < values.size() ? values[index] : 0.0f;
        };
        if (command == "box" || command == "bevel") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float sx = get(3), sy = get(4), sz = get(5);
            mn = Vec3(cx - sx * 0.5f, cy - sy * 0.5f, cz - sz * 0.5f);
            mx = Vec3(cx + sx * 0.5f, cy + sy * 0.5f, cz + sz * 0.5f);
            hasBox = true;
        } else if (command == "quad" || command == "tri") {
            const int count = command == "quad" ? 4 : 3;
            if (values.size() < static_cast<size_t>(count) * 3) {
                continue;
            }
            mn = Vec3(1.0e9f, 1.0e9f, 1.0e9f);
            mx = Vec3(-1.0e9f, -1.0e9f, -1.0e9f);
            for (int i = 0; i < count; ++i) {
                const Vec3 p(values[i * 3], values[i * 3 + 1],
                             values[i * 3 + 2]);
                mn.x = std::min(mn.x, p.x);
                mn.y = std::min(mn.y, p.y);
                mn.z = std::min(mn.z, p.z);
                mx.x = std::max(mx.x, p.x);
                mx.y = std::max(mx.y, p.y);
                mx.z = std::max(mx.z, p.z);
            }
            hasBox = true;
        } else if (command == "cyl" || command == "cone") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float r = get(3);
            const float height = command == "cyl" ? get(5) : get(4);
            mn = Vec3(cx - r, cy, cz - r);
            mx = Vec3(cx + r, cy + height, cz + r);
            hasBox = true;
        } else if (command == "sphere") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float r = get(3);
            mn = Vec3(cx - r, cy - r, cz - r);
            mx = Vec3(cx + r, cy + r, cz + r);
            hasBox = true;
        } else if (command == "disc") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float r = get(3);
            const float halfWidth = get(4);
            const int axis = static_cast<int>(get(6));
            mn = Vec3(cx - r, cy - r, cz - r);
            mx = Vec3(cx + r, cy + r, cz + r);
            if (axis == 0) {
                mn.x = cx - halfWidth;
                mx.x = cx + halfWidth;
            } else if (axis == 1) {
                mn.y = cy - halfWidth;
                mx.y = cy + halfWidth;
            } else {
                mn.z = cz - halfWidth;
                mx.z = cz + halfWidth;
            }
            hasBox = true;
        } else if (command == "plane") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float hx = get(3), hz = get(4);
            mn = Vec3(cx - hx, cy, cz - hz);
            mx = Vec3(cx + hx, cy, cz + hz);
            hasBox = true;
        } else if (command == "wall") {
            const float cx = get(0), cy = get(1), cz = get(2);
            const float hw = get(3), hh = get(4);
            mn = Vec3(cx - hw, cy - hh, cz - 0.02f);
            mx = Vec3(cx + hw, cy + hh, cz + 0.02f);
            hasBox = true;
        }
        if (!hasBox) {
            continue;
        }
        AuditPrim prim;
        prim.mn = mn;
        prim.mx = mx;
        prim.line = line;
        current.prims.push_back(prim);
    }
    flush();
    return meshes;
}

/**
 * @brief 判断两个包围盒在给定容差内是否相接。
 */
bool BoxesTouch(const AuditPrim& a, const AuditPrim& b, float tolerance)
{
    const bool overlapX =
        a.mn.x <= b.mx.x + tolerance && b.mn.x <= a.mx.x + tolerance;
    const bool overlapY =
        a.mn.y <= b.mx.y + tolerance && b.mn.y <= a.mx.y + tolerance;
    const bool overlapZ =
        a.mn.z <= b.mx.z + tolerance && b.mn.z <= a.mx.z + tolerance;
    return overlapX && overlapY && overlapZ;
}

/**
 * @brief 材质审计：材质描述文件与 `.fcm` 里的 `surface <名称>` 必须对得上。
 *
 * 检查三件事：
 * 1. 0–12 号槽必须都被某个 `.fmat` 定义（否则场景会退化成默认灰泥）；
 * 2. 每个材质的名称非空、高光锐度为正；
 * 3. `.fcm` 里出现的每个 `surface <名称>` 都能在材质表里找到同名项。
 * @param [IN] materialText 拼接后的材质描述文本。
 * @param [IN] meshText 拼接后的网格库文本。
 * @return 失败项数量（0 表示通过）。
 */
int RunMaterialAudit(const std::string& materialText,
                     const std::string& meshText)
{
    int failed = 0;
    int parsed = 0;
    const MaterialTable table = ParseMaterialText(materialText, &parsed);
    std::printf("Material audit: %d materials defined\n", parsed);

    for (int i = 0; i < 13; ++i) {
        const SurfaceMaterialDef& def = table.entries[i];
        if (!def.defined || def.name.empty()) {
            std::printf("[FAIL] material slot %d is undefined\n", i);
            ++failed;
            continue;
        }
        if (def.power <= 0.0f) {
            std::printf("[FAIL] material '%s' has non-positive power\n",
                        def.name.c_str());
            ++failed;
        }
    }

    // 收集 .fcm 里出现的材质名（`surface 3` 这类数字写法跳过）。
    std::vector<std::string> usedNames;
    size_t cursor = 0;
    while (true) {
        const size_t at = meshText.find("surface ", cursor);
        if (at == std::string::npos) {
            break;
        }
        const size_t begin = at + 8;
        const size_t end = meshText.find('\n', begin);
        std::string name =
            meshText.substr(begin, end == std::string::npos ? std::string::npos
                                                            : end - begin);
        while (!name.empty() && (name.back() == '\r' || name.back() == ' ')) {
            name.pop_back();
        }
        cursor = end == std::string::npos ? meshText.size() : end;
        if (name.empty() || (name[0] >= '0' && name[0] <= '9')) {
            continue;
        }
        bool known = false;
        int resolved = -1;
        // 用与 `.fcm` 解析器同一张别名表（Render_Materials），避免审计误报。
        if (ResolveMaterialIndex(name, resolved)) {
            known = true;
        }
        if (!known) {
            usedNames.push_back(name);
        }
    }
    std::sort(usedNames.begin(), usedNames.end());
    usedNames.erase(std::unique(usedNames.begin(), usedNames.end()),
                    usedNames.end());
    for (const std::string& name : usedNames) {
        std::printf("[FAIL] .fcm uses unknown material '%s'\n", name.c_str());
        ++failed;
    }

    std::printf("Material audit summary: %s\n",
                failed == 0 ? "PASS" : "FAILED");
    return failed;
}

/**
 * @brief 网格结构审计：一块整体（车辆/集装箱/纸箱等）不允许散成多块。
 */
int RunMeshAudit(const std::string& meshText)
{
    int failed = 0;
    int checked = 0;
    const float tolerance = 0.035f;
    // 故意分成多块的资产：吊灯、壁灯、墙贴等本身由不相连的装饰片组成。
    const char* multiPartAllowed[] = {
        "PROP_LAMP_HANG", "PROP_PENDANT", "PROP_WALL_LAMP", "PROP_POSTER",
        "PROP_SIGN_PANEL", "PROP_MENU_BOARD", "PROP_NEON_BAR", "PROP_GATE_GLASS",
        "PROP_WINDOW_GLASS", "PROP_WINDOW_FRAME", "PROP_WINDOW_LIT",
        "PROP_DOOR_FRAME", "PROP_ROLLER_DOOR", "PROP_SHOP_SIGN",
    };
    // 允许整体离地（挂在墙/天花板上，原点不在底部）。这类资产也不再做“下沉”检查。
    const char* floatingAllowed[] = {
        "PROP_LAMP_HANG", "PROP_PENDANT", "PROP_WALL_LAMP", "PROP_POSTER",
        "PROP_SIGN_PANEL", "PROP_MENU_BOARD", "PROP_GATE_GLASS",
        "PROP_WINDOW_GLASS", "PROP_WINDOW_FRAME", "PROP_WINDOW_LIT",
        "PROP_NEON_BAR", "PROP_CEILING_FAN", "PROP_CRANE_HOOK",
    };
    auto isAllowed = [](const char* const* list, size_t count,
                        const std::string& name) {
        for (size_t i = 0; i < count; ++i) {
            if (name == list[i]) {
                return true;
            }
        }
        return false;
    };

    const std::vector<AuditMesh> meshes = ParseAuditMeshes(meshText);
    std::printf("Mesh audit: %zu meshes\n", meshes.size());
    for (const AuditMesh& mesh : meshes) {
        ++checked;
        const size_t count = mesh.prims.size();
        std::vector<int> parent(count);
        for (size_t i = 0; i < count; ++i) {
            parent[i] = static_cast<int>(i);
        }
        std::function<int(int)> find = [&](int index) {
            while (parent[static_cast<size_t>(index)] != index) {
                parent[static_cast<size_t>(index)] =
                    parent[static_cast<size_t>(parent[static_cast<size_t>(
                        index)])];
                index = parent[static_cast<size_t>(index)];
            }
            return index;
        };
        for (size_t i = 0; i < count; ++i) {
            for (size_t j = i + 1; j < count; ++j) {
                if (!BoxesTouch(mesh.prims[i], mesh.prims[j], tolerance)) {
                    continue;
                }
                const int a = find(static_cast<int>(i));
                const int b = find(static_cast<int>(j));
                if (a != b) {
                    parent[static_cast<size_t>(b)] = a;
                }
            }
        }
        std::map<int, std::vector<std::string>> components;
        for (size_t i = 0; i < count; ++i) {
            components[find(static_cast<int>(i))].push_back(mesh.prims[i].line);
        }
        float minY = 1.0e9f;
        for (const AuditPrim& prim : mesh.prims) {
            minY = std::min(minY, prim.mn.y);
        }
        const bool multiAllowed =
            isAllowed(multiPartAllowed,
                      sizeof(multiPartAllowed) / sizeof(multiPartAllowed[0]),
                      mesh.name);
        const bool floatAllowed =
            isAllowed(floatingAllowed,
                      sizeof(floatingAllowed) / sizeof(floatingAllowed[0]),
                      mesh.name);
        if (components.size() > 1 && !multiAllowed) {
            ++failed;
            std::printf("[FAIL] %s: %zu disconnected parts (minY %.3f)\n",
                        mesh.name.c_str(), components.size(),
                        static_cast<double>(minY));
            for (const auto& entry : components) {
                if (entry.second.size() > 3) {
                    continue;
                }
                std::printf("        loose: %s\n", entry.second.front().c_str());
            }
        }
        if (!floatAllowed) {
            if (minY < -0.035f) {
                ++failed;
                std::printf("[FAIL] %s: sunk below origin (minY %.3f)\n",
                            mesh.name.c_str(), static_cast<double>(minY));
            } else if (minY > 0.06f) {
                ++failed;
                std::printf("[FAIL] %s: floats above origin (minY %.3f)\n",
                            mesh.name.c_str(), static_cast<double>(minY));
            }
        }
    }
    std::printf("Mesh audit summary: checked=%d failed=%d\n", checked, failed);
    return failed == 0 ? 0 : 1;
}

int RunCombat(GameApp& app){
    int passed = 0;
    int failed = 0;
    auto expect = [&](bool condition, const char* name) {
        if (condition) {
            ++passed;
            std::printf("[PASS] %s\n", name);
        } else {
            ++failed;
            std::printf("[FAIL] %s\n", name);
        }
    };

    app.DebugLoadScene(SceneId::IRON_HARBOR);
    expect(app.DebugAliveEnemies() > 0, "Combat: enemies spawned");

    // 1) 准星压在敌人身上：连续开火必须真的造成伤害。
    const float healthBefore = app.DebugEnemyHealth();
    int shots = 0;
    for (int i = 0; i < 8; ++i) {
        bool aimed = false;
        for (size_t e = 0; e < 16; ++e) {
            if (app.DebugAimAtEnemy(e)) {
                aimed = true;
                break;
            }
        }
        if (!aimed) {
            break;
        }
        app.DebugFireWeapon();
        ++shots;
        for (int frame = 0; frame < 15; ++frame) {
            app.Update(1.0f / 60.0f);
        }
    }
    expect(shots > 0, "Combat: weapon fired");
    expect(app.DebugEnemyHealth() < healthBefore,
           "Combat: aimed shots damage enemies");

    // 2) 鼠标抬向天空时，弹道俯仰必须被限制在很小的角度内，
    //    否则子弹会先撞天花板再消失，看起来像“打不到人”。
    app.DebugAimAtSky(20.0f, 7.0f);
    app.DebugFireWeapon();
    const Vec3 dir = app.DebugLastBulletDirection();
    const float horizontal =
        std::sqrt(dir.x * dir.x + dir.z * dir.z);
    const float pitch = std::atan2(dir.y, horizontal);
    expect(std::fabs(pitch) <= AIM_PITCH_LIMIT + 0.02f,
           "Combat: upward aim is pitch-clamped");
    expect(app.DebugActiveBullets() > 0, "Combat: bullet stays in flight");

    // 3) 天空方向的子弹飞出一段距离后仍应存在：旧实现会在几帧内撞天花板消失。
    for (int frame = 0; frame < 10; ++frame) {
        app.Update(1.0f / 60.0f);
    }
    expect(app.DebugActiveBullets() > 0,
           "Combat: sky-aimed bullet survives 0.17 s");

    std::printf("Combat summary: PASSED=%d FAILED=%d\n", passed, failed);
    return failed == 0 ? 0 : 1;
}

/**
 * @brief 碰撞回归：门扇挡人与车身不再有空气墙。
 * @param [IN/OUT] app 游戏实例。
 * @return 失败项数量。
 */
int RunPhysics(GameApp& app)
{
    int passed = 0;
    int failed = 0;
    auto expect = [&](bool condition, const char* name) {
        if (condition) {
            ++passed;
            std::printf("[PASS] %s\n", name);
        } else {
            ++failed;
            std::printf("[FAIL] %s\n", name);
        }
    };

    // ---- 1. 酒吧内：关着的门挡人，推开后可以走过 ----
    app.DebugLoadScene(SceneId::BAR_INTERIOR);
    app.DebugSetPlayerPosition(0.6f, 3.6f);
    const float closedMove = app.DebugMovePlayer(0.0f, 1.6f);
    expect(closedMove < 0.85f, "Physics: closed door blocks the doorway");

    app.DebugSetAnimPropOpen("bar_door", true, true);
    app.DebugSetPlayerPosition(0.6f, 3.6f);
    const float openMove = app.DebugMovePlayer(0.0f, 1.6f);
    expect(openMove > 1.2f, "Physics: opened door lets the player through");

    // ---- 2. 街道：车身碰撞与模型边界一致（斜向不再有空气墙）----
    app.DebugLoadScene(SceneId::BAR_EXTERIOR);
    expect(app.DebugBlockedAt(-4.6f, 4.3f),
           "Physics: car body still blocks at its centre");
    // 该点位于「旧实现把 OBB 投影成 AABB」的范围内，但在车身实际轮廓之外。
    expect(!app.DebugBlockedAt(-4.6f + 1.3f, 4.3f + 1.6f),
           "Physics: no air wall outside the rotated car body");

    // ---- 3. 相机：角色躲到集装箱后面时要换到能看见角色的角度 ----
    auto settle = [&](int frames) {
        for (int i = 0; i < frames; ++i) {
            app.Update(1.0f / 60.0f);
        }
    };
    app.DebugLoadScene(SceneId::IRON_HARBOR);
    app.DebugSetPlayerPosition(0.6f, 1.2f);
    settle(90);
    expect(app.DebugPlayerOnScreen(),
           "Camera: player on screen in the open harbor");
    expect(app.DebugPlayerVisible(),
           "Camera: player unobstructed in the open harbor");

    app.DebugLoadScene(SceneId::IRON_HARBOR);
    // 集装箱 (8.4,4.6,90°) 的正后方：原固定机位被箱体挡住。
    app.DebugSetPlayerPosition(8.6f, 0.6f);
    settle(90);
    expect(app.DebugPlayerOnScreen(),
           "Camera: player stays on screen behind the container");
    expect(app.DebugPlayerVisible(),
           "Camera: player stays unobstructed behind the container");

    std::printf("Physics summary: PASSED=%d FAILED=%d\n", passed, failed);
    return failed;
}

void ApplyView(GameApp& app, const Options& options)
{
    if (options.scene == "street") {
        app.DebugLoadScene(SceneId::BAR_EXTERIOR);
    } else if (options.scene == "bar") {
        app.DebugLoadScene(SceneId::BAR_INTERIOR);
    } else if (options.scene == "harbor") {
        app.DebugLoadScene(SceneId::IRON_HARBOR);
    }

    if (options.ui == "dialogue") {
        app.DebugShowDialogue();
    } else if (options.ui == "shop") {
        app.DebugShowShop();
    } else if (options.ui == "journal") {
        app.DebugShowJournal();
    } else if (options.ui == "ending") {
        app.DebugShowEnding(!options.endingWait);
    } else if (options.ui == "death") {
        if (options.scene == "title") {
            app.DebugLoadScene(SceneId::IRON_HARBOR);
        }
        app.DebugSetMode(GameMode::DEAD);
    } else if (options.ui == "pause") {
        if (options.scene == "title") {
            app.DebugLoadScene(SceneId::BAR_INTERIOR);
        }
        app.DebugSetMode(GameMode::PAUSED);
    }
}

} // namespace

int main(int argc, char** argv)
{
    SetProcessDPIAware();
    LogInitialize();

    const Options options = ParseOptions(argc, argv);
    std::printf("OffscreenTest: scene=%s ui=%s frames=%d\n",
                options.scene.c_str(), options.ui.c_str(), options.frames);

    Window window;
    if (!window.Create(WINDOW_WIDTH, WINDOW_HEIGHT, L"OffscreenTest", false)) {
        std::printf("[FAIL] Cannot create hidden window\n");
        LogShutdown();
        return 1;
    }

    std::string meshText;
    if (!LoadAssetText(options.meshes, ".fcm", meshText)) {
        std::printf("[FAIL] Cannot load mesh assets: %s\n", options.meshes.c_str());
        LogShutdown();
        return 1;
    }
    std::string materialText;
    if (!LoadAssetText(offscreen::DEFAULT_MATERIAL_DIR, ".fmat", materialText)) {
        std::printf("[WARN] No material assets in %s; using built-in defaults\n",
                    offscreen::DEFAULT_MATERIAL_DIR);
    }

    // 网格与材质审计不需要 D3D，直接跑完就退出。
    if (options.meshAudit) {
        const int meshFailures = RunMeshAudit(meshText);
        const int materialFailures = RunMaterialAudit(materialText, meshText);
        LogShutdown();
        return (meshFailures + materialFailures) == 0 ? 0 : 1;
    }

    GameApp app;
    if (!app.Initialize(window.Handle(), window.ClientWidth(),
                        window.ClientHeight(), meshText, true,
                        options.boot, materialText)) {
        std::printf("[FAIL] Cannot initialize game\n");
        LogShutdown();
        return 1;
    }

    if (options.flow) {
        const int result = RunFlow(app);
        app.Shutdown();
        LogShutdown();
        return result;
    }

    if (options.combat) {
        const int result = RunCombat(app);
        app.Shutdown();
        LogShutdown();
        return result;
    }
    if (options.physics) {
        const int failures = RunPhysics(app);
        app.Shutdown();
        LogShutdown();
        return failures;
    }

    ApplyView(app, options);
    if (options.hasPlayer) {
        app.DebugSetPlayerPosition(options.playerX, options.playerZ);
    }
    if (options.hasYaw) {
        app.DebugSetPlayerYaw(options.playerYaw);
    }
    if (options.hasMouse) {
        // 准星跟着鼠标走，隐藏窗口不会收到 WM_MOUSEMOVE，需要手动定位。
        Input::Get().SetMousePosition(options.mouseX, options.mouseY);
    }
    if (options.fire) {
        // 先走两帧让瞄准状态生效，再开一枪：用来截枪口火焰与抛壳。
        for (int frame = 0; frame < 2; ++frame) {
            app.Update(1.0f / 60.0f);
        }
        app.DebugFireWeapon();
    }
    if (options.stage >= 0) {
        app.DebugSetQuestStage(options.stage, 0);
    }
    if (options.pose == "aim") {
        app.DebugSetAimPose(true);
    } else if (options.pose == "melee") {
        app.DebugSetMeleePose(true);
    } else if (options.pose == "walk") {
        app.DebugSetWalkPose(true);
    }
    if (!options.openProp.empty()) {
        // 门扇/门帘：先开再推进帧，可以拍下开合过程与全开态。
        app.DebugSetAnimPropOpen(options.openProp, true);
    }
    app.SetCaptureMode(true);
    for (int frame = 0; frame < options.frames; ++frame) {
        app.Update(1.0f / 60.0f);
        app.Render();
    }

    try {
        const std::filesystem::path outputPath(options.output);
        if (outputPath.has_parent_path()) {
            std::filesystem::create_directories(outputPath.parent_path());
        }
    } catch (...) {
        // 目录创建失败时由 Capture 报错。
    }

    const bool saved = app.Capture(options.output);
    app.Shutdown();
    LogShutdown();

    if (!saved) {
        std::printf("[FAIL] Screenshot capture failed: %s\n",
                    options.output.c_str());
        return 1;
    }
    std::printf("[PASS] Screenshot saved: %s\n", options.output.c_str());
    return 0;
}
