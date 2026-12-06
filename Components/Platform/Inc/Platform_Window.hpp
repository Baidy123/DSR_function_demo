#ifndef __PLATFORM_WINDOW_HPP__
#define __PLATFORM_WINDOW_HPP__

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace fc {

/**
 * @brief Win32 窗口封装：创建、消息泵、尺寸与全屏切换。
 */
class Window {
public:
    Window() = default;
    ~Window();

    /**
     * @brief 创建窗口。
     * @param [IN] width 客户区宽度。
     * @param [IN] height 客户区高度。
     * @param [IN] title 窗口标题（UTF-16）。
     * @param [IN] visible 是否显示窗口；无头测试传 false。
     * @return 成功返回 true。
     */
    bool Create(int width, int height, const wchar_t* title, bool visible);

    /**
     * @brief 处理消息队列。
     * @return 窗口仍在运行返回 true。
     */
    bool PumpMessages();

    /**
     * @brief 获取窗口句柄。
     * @return HWND。
     */
    HWND Handle() const { return m_handle; }

    /**
     * @brief 获取客户区宽度。
     * @return 像素宽度。
     */
    int ClientWidth() const { return m_clientWidth; }

    /**
     * @brief 获取客户区高度。
     * @return 像素高度。
     */
    int ClientHeight() const { return m_clientHeight; }

    /**
     * @brief 是否处于最小化状态。
     * @return 最小化返回 true。
     */
    bool IsMinimized() const { return m_minimized; }

    /**
     * @brief 切换无边框全屏。
     */
    void ToggleFullscreen();

    /**
     * @brief 查询是否全屏。
     * @return 全屏返回 true。
     */
    bool IsFullscreen() const { return m_fullscreen; }

    /**
     * @brief 请求退出消息循环。
     */
    void RequestClose() { m_running = false; }

    /**
     * @brief 设置窗口标题。
     * @param [IN] title UTF-16 标题。
     */
    void SetTitle(const wchar_t* title);

    /**
     * @brief 显示窗口（创建时传入 `visible=false` 时使用）。
     *
     * 启动流程会先隐藏窗口完成设备与着色器初始化，避免用户看到一块黑底窗口，
     * 初始化完成后再调用本方法并把首帧直接画成加载界面。
     */
    void Show();

    /**
     * @brief 设置是否显示系统鼠标指针。
     *
     * 游戏内模式自己画准星，因此隐藏系统指针；标题菜单、对话与各种面板
     * 没有准星，必须显示系统指针，否则玩家看不到鼠标位置。
     * @param [IN] visible 是否显示。
     */
    void SetCursorVisible(bool visible);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    void UpdateClientSize();
    void ApplyFullscreen(bool enable);

    HWND m_handle = nullptr;
    HINSTANCE m_instance = nullptr;
    int m_clientWidth = 0;
    int m_clientHeight = 0;
    bool m_running = true;
    bool m_minimized = false;
    bool m_fullscreen = false;
    bool m_cursorVisible = false;   ///< 是否显示系统鼠标指针。
    RECT m_savedRect = {0, 0, 0, 0};
    LONG_PTR m_savedStyle = 0;
};

} // namespace fc

#endif // __PLATFORM_WINDOW_HPP__
