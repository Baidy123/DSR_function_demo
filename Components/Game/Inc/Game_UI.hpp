#ifndef __GAME_UI_HPP__
#define __GAME_UI_HPP__

#include "Game_Dialogue.hpp"
#include "Game_Inventory.hpp"
#include "Game_Quest.hpp"
#include "Game_Renderer.hpp"
#include "Game_Types.hpp"
#include "Shared_Types.hpp"

#include <string>
#include <vector>

namespace fc {

class RenderDevice;
class TextRenderer;

/**
 * @brief 低分辨率终端风 UI：HUD、对话、商店、日志、标题与结局。
 *
 * 所有图形由矩形与文字拼装，不依赖任何图片资产；角色头像由 3D 胸像
 * 渲染到纹理后复用。
 */
class GameUI {
public:
    /**
     * @brief 初始化。
     * @param [IN] device 渲染设备。
     * @param [IN] text 文字渲染器。
     * @param [IN] renderer 场景渲染器（用于头像）。
     * @return 成功返回 true。
     */
    bool Initialize(RenderDevice* device, TextRenderer* text,
                    GameRenderer* renderer);

    /** @brief 绘制 HUD。 */
    void DrawHUD(const Player& player, const Inventory& inventory,
                 const QuestState& quest, const std::string& prompt,
                 Vec2 promptScreen, Vec2 mouse,
                 const std::vector<Enemy>& enemies,
                 const CameraRuntime& camera, const GameRenderer& renderer);

    /**
     * @brief 绘制对话框。
     * @param [IN] dialogue 对话控制器。
     * @param [IN] cinematic 是否显示上下黑边。
     * @param [IN] time 累计时间。
     * @param [IN] renderer 场景渲染器（头像）。
     * @param [IN] skipProgress 按住 Ctrl 的进度（0–1）。
     * @param [IN] skipping 是否已经处于快进状态。
     */
    void DrawDialogue(const DialogueController& dialogue, bool cinematic,
                      float time, const GameRenderer& renderer,
                      float skipProgress = 0.0f, bool skipping = false);

    /** @brief 绘制商店。 */
    void DrawShop(const Inventory& inventory, const ShopState& shop,
                  float time, const GameRenderer& renderer);

    /** @brief 绘制任务日志。 */
    void DrawJournal(const Player& player, const Inventory& inventory,
                     const QuestState& quest);

    /** @brief 绘制标题。 */
    void DrawTitle(float time, bool muted);

    /**
     * @brief 绘制启动加载界面（主菜单之前的过渡）。
     * @param [IN] progress 进度 0–1。
     * @param [IN] label 当前步骤说明。
     * @param [IN] time 累计时间（秒）。
     */
    void DrawLoading(float progress, const std::string& label, float time);

    /** @brief 绘制结局。 */
    void DrawEpilogue(EndingChoice choice, float time);

    /** @brief 绘制死亡界面。 */
    void DrawDeath(float time);

    /** @brief 绘制暂停界面。 */
    void DrawPause(const Inventory& inventory, const QuestState& quest);

    /** @brief 绘制提示队列。 */
    void DrawToasts(const std::vector<Toast>& toasts);

    /** @brief 绘制淡入淡出。 */
    void DrawFade(float alpha);

    /** @brief 绘制准星。 */
    void DrawCrosshair(Vec2 mouse, bool highlight);

    /** @brief 绘制地点卡片。 */
    void DrawLocationCard(const std::string& name, float alpha);

    /** @brief 绘制雨幕（屏幕空间）。 */
    void DrawRain(const std::vector<RainDrop>& drops);

    /**
     * @brief 绘制目标标记。
     * @param [IN] screen UI 逻辑坐标。
     * @param [IN] time 累计时间（呼吸与闪烁）。
     * @param [IN] label 可选文字（目标名）。
     * @param [IN] edgeDir 非零表示目标在画面外：下标方向画箭头；零向量画尖帽。
     */
    void DrawObjectiveMarker(Vec2 screen, float time, const std::string& label,
                             Vec2 edgeDir = Vec2());

    /** @brief 绘制受击红闪与暗角（后处理之外的低频叠加）。 */
    void DrawDamageOverlay(float damage, float lowHealth);

private:
    void Panel(const RectF& rect, Color fill, Color border);
    void Text(const std::string& utf8, float x, float y, int px, int maxWidth,
              Color color, int visibleUnits = 0x7FFFFFFF);
    int TextHeight(const std::string& utf8, int px, int maxWidth);
    int TextWidth(const std::string& utf8, int px, int maxWidth);
    void TextCentered(const std::string& utf8, float centerX, float y, int px,
                      int maxWidth, Color color);
    Color SpeakerColor(const std::string& speaker) const;
    void DrawIcon(int type, float x, float y, float size, Color color);
    void DrawPortrait(const std::string& portrait, float x, float y, float size,
                      const GameRenderer& renderer);

    /**
     * @brief 量出「图标 + 文本」标签的宽度（不含内边距）。
     * @param [IN] iconSize 图标尺寸。
     * @param [IN] text 文本。
     * @param [IN] px 文本像素高度。
     * @return 内容宽度。
     */
    float TagContentWidth(float iconSize, const std::string& text, int px);

    /**
     * @brief 在矩形内水平、垂直居中绘制「图标 + 文本」。
     *
     * HUD 上的小面板必须用这个函数画内容：面板尺寸按内容算出后，
     * 内容居中，才不会出现「图标贴左、数字贴右」或数字压到边框的情况。
     * @param [IN] rect 面板矩形。
     * @param [IN] icon 图标类型（见 `DrawIcon`）。
     * @param [IN] text 文本。
     * @param [IN] px 文本像素高度。
     * @param [IN] iconColor 图标颜色。
     * @param [IN] textColor 文本颜色。
     */
    void DrawTag(const RectF& rect, int icon, const std::string& text, int px,
                 Color iconColor, Color textColor);

    RenderDevice* m_device = nullptr;
    TextRenderer* m_text = nullptr;
    GameRenderer* m_renderer = nullptr;
};

} // namespace fc

#endif // __GAME_UI_HPP__
