#include "Game_App.hpp"
#include "Platform_Input.hpp"
#include "Platform_Resource.hpp"
#include "Platform_Time.hpp"
#include "Platform_Window.hpp"
#include "Shared_Log.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace fc;

namespace {

struct LaunchOptions {
    bool screenshot = false;
    std::string screenshotPath = "Temp/shot.bmp";
    std::string scene = "title";
    std::string ui = "none";
    int frames = 150;
};

std::string ArgumentValue(const std::string& commandLine, const char* key)
{
    const std::string text = " " + commandLine + " ";
    const std::string needle = std::string(" ") + key + " ";
    const size_t pos = text.find(needle);
    if (pos == std::string::npos) {
        return std::string();
    }
    const size_t begin = pos + needle.size();
    const size_t end = text.find(' ', begin);
    return text.substr(begin, end == std::string::npos ? std::string::npos
                                                      : end - begin);
}

bool HasFlag(const std::string& commandLine, const char* key)
{
    return commandLine.find(key) != std::string::npos;
}

LaunchOptions ParseOptions()
{
    LaunchOptions options;
    const char* raw = GetCommandLineA();
    const std::string commandLine = raw != nullptr ? raw : "";
    options.screenshot = HasFlag(commandLine, "--shot");
    const std::string path = ArgumentValue(commandLine, "--shot");
    if (!path.empty()) {
        options.screenshotPath = path;
    }
    const std::string scene = ArgumentValue(commandLine, "--scene");
    if (!scene.empty()) {
        options.scene = scene;
    }
    const std::string ui = ArgumentValue(commandLine, "--ui");
    if (!ui.empty()) {
        options.ui = ui;
    }
    const std::string frames = ArgumentValue(commandLine, "--frames");
    if (!frames.empty()) {
        options.frames = std::atoi(frames.c_str());
        if (options.frames <= 0) {
            options.frames = 150;
        }
    }
    return options;
}

/**
 * @brief 读取全部内嵌网格资产并拼接为一份网格库文本。
 *
 * `Resources.rc` 把每个模型文件按连续数字 ID 登记（从 1 开始，见该文件头部的
 * ID 分配说明），因此这里按序号逐个读取，遇到第一个缺失的 ID 就停下，
 * 不需要在代码里再维护一份资源名清单。
 * @return 拼接后的文本。
 */
std::string LoadMeshLibrary()
{
    std::string text;
    constexpr int kMeshIdBase = 1;
    constexpr int kMaxMeshes = 512;
    int loaded = 0;
    for (int index = 0; index < kMaxMeshes; ++index) {
        std::vector<uint8_t> data;
        if (!LoadEmbeddedResource(kMeshIdBase + index, data)) {
            break;
        }
        text.append(reinterpret_cast<const char*>(data.data()), data.size());
        text.append("\n");
        ++loaded;
    }
    if (loaded == 0) {
        LogError("No embedded mesh assets found (check Resources/Resources.rc)");
    } else {
        LogInfo("Embedded mesh files: %d", loaded);
    }
    return text;
}

/**
 * @brief 读取全部内嵌材质描述并拼接为一份材质文本。
 *
 * 材质在 `Resources.rc` 里从 1001 开始编号。
 * @return 拼接后的文本；没有材质资源时返回空串（走内置默认表）。
 */
std::string LoadMaterialLibrary()
{
    std::string text;
    constexpr int kMaterialIdBase = 1001;
    constexpr int kMaxMaterials = 64;
    int loaded = 0;
    for (int index = 0; index < kMaxMaterials; ++index) {
        std::vector<uint8_t> data;
        if (!LoadEmbeddedResource(kMaterialIdBase + index, data)) {
            break;
        }
        text.append(reinterpret_cast<const char*>(data.data()), data.size());
        text.append("\n");
        ++loaded;
    }
    if (loaded == 0) {
        LogWarn("No embedded material files found; using built-in defaults");
    } else {
        LogInfo("Embedded material files: %d", loaded);
    }
    return text;
}

void ApplyDebugView(GameApp& app, const LaunchOptions& options)
{
    if (options.scene == "street") {
        app.DebugLoadScene(SceneId::BAR_EXTERIOR);
    } else if (options.scene == "bar") {
        app.DebugLoadScene(SceneId::BAR_INTERIOR);
    } else if (options.scene == "harbor") {
        app.DebugLoadScene(SceneId::IRON_HARBOR);
    } else {
        app.DebugSetTitleMode();
    }

    if (options.ui == "dialogue") {
        app.DebugShowDialogue();
    } else if (options.ui == "shop") {
        app.DebugShowShop();
    } else if (options.ui == "journal") {
        app.DebugShowJournal();
    } else if (options.ui == "ending") {
        app.DebugShowEnding(true);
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
    if (HasFlag(GetCommandLineA(), "--walk")) {
        app.DebugSetWalkPose(true);
    }
    const char* rawCommand = GetCommandLineA();
    const std::string commandLine = rawCommand != nullptr ? rawCommand : "";
    const std::string px = ArgumentValue(commandLine, "--px");
    const std::string pz = ArgumentValue(commandLine, "--pz");
    if (!px.empty() && !pz.empty()) {
        app.DebugSetPlayerPosition(static_cast<float>(std::atof(px.c_str())),
                                   static_cast<float>(std::atof(pz.c_str())));
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int)
{
    SetProcessDPIAware();
    LogInitialize();
    // 启动计时：用来确认“窗口出现→首帧加载界面”的耗时（黑屏时间）。
    Clock bootClock;

    const LaunchOptions options = ParseOptions();
    LogInfo("Ember of Free City (3D) starting (shot=%d, scene=%s, ui=%s)",
            options.screenshot ? 1 : 0, options.scene.c_str(),
            options.ui.c_str());

    const int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    const int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    const int windowWidth =
        std::min(WINDOW_WIDTH, std::max(960, screenWidth - 80));
    const int windowHeight =
        std::min(WINDOW_HEIGHT, std::max(540, screenHeight - 120));

    Window window;
    // 先创建隐藏窗口：设备初始化与着色器编译都在窗口不可见时完成，
    // 否则用户会先看到一块黑底窗口好几秒，本末倒置。
    if (!window.Create(windowWidth, windowHeight, L"Ember of Free City", false)) {
        LogError("Failed to create window");
        LogShutdown();
        return 1;
    }

    const std::string meshText = LoadMeshLibrary();
    const std::string materialText = LoadMaterialLibrary();
    LogInfo("Assets loaded at %.0f ms", bootClock.TotalSeconds() * 1000.0);

    GameApp app;
    if (!app.Initialize(window.Handle(), window.ClientWidth(),
                        window.ClientHeight(), meshText, options.screenshot,
                        !options.screenshot, materialText)) {
        LogError("Failed to initialize game");
        LogShutdown();
        return 1;
    }
    LogInfo("Device ready at %.0f ms", bootClock.TotalSeconds() * 1000.0);

    if (options.screenshot) {
        ApplyDebugView(app, options);
        app.SetCaptureMode(true);
        for (int frame = 0; frame < options.frames; ++frame) {
            app.Update(1.0f / 60.0f);
            app.Render();
        }
        if (!app.Capture(options.screenshotPath)) {
            LogError("Failed to capture screenshot: %s",
                     options.screenshotPath.c_str());
        } else {
            LogInfo("Screenshot saved: %s", options.screenshotPath.c_str());
        }
    } else {
        // 初始化已完成：先显示窗口并立刻画出加载界面（进度 0%），
        // 再进入主循环推进启动分帧，用户看到的第一帧就是加载动画。
        window.Show();
        window.SetCursorVisible(true);
        app.Render();
        app.Present(true);
        LogInfo("Boot screen shown at %.0f ms",
                bootClock.TotalSeconds() * 1000.0);

        Clock clock;
        bool running = true;
        while (running) {
            running = window.PumpMessages();
            if (!running || app.ShouldQuit()) {
                break;
            }
            // 游戏内模式自己画准星，因此隐藏系统指针；其余状态显示指针。
            window.SetCursorVisible(app.WantsSystemCursor());
            if (window.ClientWidth() != 0 && window.ClientHeight() != 0) {
                app.Resize(window.ClientWidth(), window.ClientHeight());
            }
            const float dt = clock.Tick();
            app.Update(dt);
            app.Render();
            app.Present(true);
            Input::Get().EndFrame();
        }
    }

    app.Shutdown();
    LogInfo("Ember of Free City stopped");
    LogShutdown();
    return 0;
}
