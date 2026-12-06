#include "Game_UI.hpp"

#include "Render_Device.hpp"
#include "Render_Text.hpp"
#include "Shared_Math.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fc {

namespace {

const Color BONE = Rgba(232, 227, 214);
const Color DIM = Rgba(172, 190, 190);
const Color CYAN = Rgba(57, 224, 208);
const Color AMBER = Rgba(255, 179, 71);
const Color MAGENTA = Rgba(255, 61, 139);
const Color RED = Rgba(220, 60, 72);
const Color PANEL_FILL = Rgba(6, 9, 13, 196);
const Color PANEL_BORDER = Rgba(57, 224, 208, 95);

struct ShopRow {
    const char* name;
    const char* description;
    int price;
    int icon;
};

const ShopRow SHOP_ROWS[4] = {
    {"9mm 弹药 ×12", "补充备弹，最多携带 99 发。", 18, 0},
    {"医疗包", "恢复 40 生命，最多携带 3 个。", 35, 1},
    {"能量饮料", "立刻恢复 20 生命。", 12, 2},
    {"思维接入装置", "未登记神经桥。接入自由城网络。", 500, 3}
};

CharacterId PortraitCharacter(const std::string& portrait)
{
    if (portrait == "PORTRAIT_PLAYER") {
        return CharacterId::PLAYER;
    }
    if (portrait == "PORTRAIT_BIGSISTER") {
        return CharacterId::BIGSISTER;
    }
    if (portrait == "PORTRAIT_MERCHANT") {
        return CharacterId::MERCHANT;
    }
    if (portrait == "PORTRAIT_BARTENDER") {
        return CharacterId::BARTENDER;
    }
    return CharacterId::PLAYER;
}

} // namespace

bool GameUI::Initialize(RenderDevice* device, TextRenderer* text,
                        GameRenderer* renderer)
{
    m_device = device;
    m_text = text;
    m_renderer = renderer;
    return m_device != nullptr && m_text != nullptr;
}

void GameUI::Panel(const RectF& rect, Color fill, Color border)
{
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();
    batch.DrawTexture(white, rect.x, rect.y, rect.w, rect.h, fill);
    batch.DrawTexture(white, rect.x, rect.y, rect.w, 1.0f, border);
    batch.DrawTexture(white, rect.x, rect.Bottom() - 1.0f, rect.w, 1.0f, border);
    batch.DrawTexture(white, rect.x, rect.y, 1.0f, rect.h, border);
    batch.DrawTexture(white, rect.Right() - 1.0f, rect.y, 1.0f, rect.h, border);
    // 终端角标
    const Color corner = Color(CYAN.r, CYAN.g, CYAN.b, 0.75f);
    batch.DrawTexture(white, rect.x + 2.0f, rect.y + 2.0f, 7.0f, 1.0f, corner);
    batch.DrawTexture(white, rect.x + 2.0f, rect.y + 2.0f, 1.0f, 7.0f, corner);
    batch.DrawTexture(white, rect.Right() - 9.0f, rect.y + 2.0f, 7.0f, 1.0f,
                      corner);
    batch.DrawTexture(white, rect.Right() - 3.0f, rect.y + 2.0f, 1.0f, 7.0f,
                      corner);
}

void GameUI::Text(const std::string& utf8, float x, float y, int px,
                  int maxWidth, Color color, int visibleUnits)
{
    const TextBlock* block = m_text->Get(utf8, px, maxWidth);
    if (block == nullptr) {
        return;
    }
    m_text->Draw(m_device->Batch(), *block, x, y, color, visibleUnits, true);
}

int GameUI::TextHeight(const std::string& utf8, int px, int maxWidth)
{
    const TextBlock* block = m_text->Get(utf8, px, maxWidth);
    return block != nullptr ? block->height : 0;
}

int GameUI::TextWidth(const std::string& utf8, int px, int maxWidth)
{
    const TextBlock* block = m_text->Get(utf8, px, maxWidth);
    return block != nullptr ? block->width : 0;
}

void GameUI::TextCentered(const std::string& utf8, float centerX, float y,
                          int px, int maxWidth, Color color)
{
    const int width = TextWidth(utf8, px, maxWidth);
    Text(utf8, centerX - static_cast<float>(width) * 0.5f, y, px, maxWidth,
         color);
}

Color GameUI::SpeakerColor(const std::string& speaker) const
{
    if (speaker == "大美") {
        return AMBER;
    }
    if (speaker == "东子") {
        return Rgba(230, 200, 90);
    }
    if (speaker == "小帅") {
        return Rgba(230, 222, 205);
    }
    if (speaker == "特工") {
        return MAGENTA;
    }
    if (speaker == "小明") {
        return Rgba(127, 216, 207);
    }
    return DIM;
}

void GameUI::DrawIcon(int type, float x, float y, float size, Color color)
{
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();
    const float u = size / 12.0f;
    auto rect = [&](float rx, float ry, float rw, float rh) {
        batch.DrawTexture(white, x + rx * u, y + ry * u, rw * u, rh * u, color);
    };
    switch (type) {
    case 0:  // 弹药
        rect(4, 1, 4, 7);
        rect(5, 1, 2, 2);
        rect(3, 8, 6, 2);
        break;
    case 1:  // 医疗包
        rect(2, 3, 8, 7);
        rect(4, 5, 4, 3);
        rect(5, 4, 2, 5);
        break;
    case 2:  // 能量饮料
        rect(4, 1, 4, 2);
        rect(3, 3, 6, 8);
        rect(4, 5, 4, 2);
        break;
    case 3:  // 接入装置
        rect(2, 4, 8, 5);
        rect(5, 1, 2, 2);
        rect(5, 9, 2, 2);
        rect(3, 5, 6, 3);
        break;
    case 4:  // 信用点
        rect(3, 3, 6, 6);
        rect(4, 2, 4, 8);
        break;
    default:
        break;
    }
}

void GameUI::DrawPortrait(const std::string& portrait, float x, float y,
                          float size, const GameRenderer& renderer)
{
    const CharacterId id = PortraitCharacter(portrait);
    const Texture* texture = renderer.Portrait(id);
    SpriteBatch& batch = m_device->Batch();
    if (texture != nullptr && texture->IsValid()) {
        batch.DrawTexture(*texture, x, y, size, size,
                          Color(1.0f, 1.0f, 1.0f, 1.0f), false, false);
    } else {
        batch.DrawTexture(m_device->White(), x, y, size, size,
                          Color(0.15f, 0.16f, 0.18f, 1.0f));
    }
    batch.DrawTexture(m_device->White(), x, y + size, size, 1.0f,
                      Color(CYAN.r, CYAN.g, CYAN.b, 0.6f));
}

void GameUI::DrawHUD(const Player& player, const Inventory& inventory,
                     const QuestState& quest, const std::string& prompt,
                     Vec2 promptScreen, Vec2 mouse,
                     const std::vector<Enemy>& enemies,
                     const CameraRuntime& camera, const GameRenderer& renderer)
{
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();

    // ---- 左上：目标条（细长，不遮挡画面）----
    const std::string mainObjective = MainObjective(quest);
    const std::string sideObjective = SideObjective(quest);
    const int mainHeight = TextHeight(mainObjective, 10, 250);
    const int sideHeight =
        sideObjective.empty() ? 0 : TextHeight(sideObjective, 8, 250);
    const int mainWidth = TextWidth(mainObjective, 10, 250);
    const int sideWidth =
        sideObjective.empty() ? 0 : TextWidth(sideObjective, 8, 250);
    const float panelHeight = 10.0f + static_cast<float>(mainHeight) +
                              (sideHeight > 0 ? 11.0f + sideHeight : 0.0f) +
                              5.0f;
    const float panelWidth =
        static_cast<float>(std::max(mainWidth, sideWidth)) + 16.0f;
    Panel(RectF(6.0f, 6.0f, panelWidth, panelHeight),
          Color(0.02f, 0.04f, 0.055f, 0.62f),
          Color(CYAN.r, CYAN.g, CYAN.b, 0.42f));
    // 左侧竖条表示这是主线目标
    batch.DrawTexture(white, 8.0f, 9.0f, 2.0f, panelHeight - 6.0f,
                      Color(AMBER.r, AMBER.g, AMBER.b, 0.9f));
    Text(mainObjective, 15.0f, 8.0f, 10, 240, BONE);
    if (!sideObjective.empty()) {
        const float sideY = 11.0f + static_cast<float>(mainHeight);
        batch.DrawTexture(white, 8.0f, sideY + 2.0f, 2.0f,
                          static_cast<float>(sideHeight) , 
                          Color(CYAN.r, CYAN.g, CYAN.b, 0.7f));
        Text(sideObjective, 15.0f, sideY, 8, 240, Rgba(150, 214, 208));
    }

    // ---- 右上：信用点 ----
    // 面板尺寸由内容决定，内容水平/垂直居中：不会出现图标贴左、数字压边框。
    const std::string money = std::to_string(inventory.money);
    constexpr float kTagPadX = 7.0f;
    constexpr float kTagPadY = 4.0f;
    constexpr float kIconSize = 12.0f;
    const int moneyTextHeight = TextHeight(money, 11, 200);
    const float moneyWidth =
        TagContentWidth(kIconSize, money, 11) + kTagPadX * 2.0f;
    const float moneyHeight =
        std::max(kIconSize, static_cast<float>(moneyTextHeight)) +
        kTagPadY * 2.0f;
    const RectF moneyPanel(474.0f - moneyWidth, 6.0f, moneyWidth, moneyHeight);
    Panel(moneyPanel, Color(0.02f, 0.04f, 0.055f, 0.62f),
          Color(CYAN.r, CYAN.g, CYAN.b, 0.42f));
    DrawTag(moneyPanel, 4, money, 11, Rgba(240, 205, 120),
            Rgba(240, 205, 120));

    // ---- 敌人血条（只在视野内、且已受伤/警戒时出现）----
    for (const Enemy& enemy : enemies) {
        if (enemy.dead || (!enemy.alerted && enemy.hp >= enemy.maxHp)) {
            continue;
        }
        Vec2 screen;
        if (!renderer.WorldToScreen(camera,
                                    enemy.position + Vec3(0.0f, 1.95f, 0.0f),
                                    screen)) {
            continue;
        }
        const float ratio = Clamp(enemy.hp / std::max(1.0f, enemy.maxHp), 0.0f,
                                  1.0f);
        batch.DrawTexture(white, screen.x - 11.0f, screen.y, 22.0f, 2.0f,
                          Color(0.03f, 0.03f, 0.04f, 0.85f));
        const Color barColor = enemy.type == EnemyType::AGENT
                                   ? Color(CYAN.r, CYAN.g, CYAN.b, 0.95f)
                                   : (enemy.melee
                                          ? Color(0.92f, 0.62f, 0.25f, 0.95f)
                                          : Color(0.85f, 0.4f, 0.25f, 0.95f));
        batch.DrawTexture(white, screen.x - 10.0f, screen.y + 0.5f,
                          20.0f * ratio, 1.0f, barColor);
    }

    // ---- 左下：头像 + 生命 ----
    const float cardX = 6.0f;
    const float cardY = 232.0f;
    Panel(RectF(cardX, cardY, 152.0f, 32.0f),
          Color(0.02f, 0.04f, 0.055f, 0.70f),
          Color(CYAN.r, CYAN.g, CYAN.b, 0.42f));
    DrawPortrait("PORTRAIT_PLAYER", cardX + 4.0f, cardY + 4.0f, 24.0f,
                 renderer);
    Text("小明", cardX + 33.0f, cardY + 2.0f, 9, 60, Rgba(127, 216, 207));
    const float hpRatio = Clamp(static_cast<float>(player.hp) /
                                    static_cast<float>(PLAYER_MAX_HP),
                                0.0f, 1.0f);
    const float hpBarX = cardX + 33.0f;
    const float hpBarW = 112.0f;
    batch.DrawTexture(white, hpBarX, cardY + 15.0f, hpBarW, 5.0f,
                      Rgba(18, 24, 30, 225));
    const Color hpColor = hpRatio < 0.3f ? RED : Rgba(70, 200, 160);
    batch.DrawTexture(white, hpBarX + 0.5f, cardY + 15.5f,
                      (hpBarW - 1.0f) * hpRatio, 4.0f, hpColor);
    // 生命条上的百分比刻度
    for (int i = 1; i < 4; ++i) {
        batch.DrawTexture(white, hpBarX + hpBarW * (static_cast<float>(i) / 4.0f),
                          cardY + 15.0f, 1.0f, 5.0f,
                          Color(0.02f, 0.04f, 0.06f, 0.55f));
    }
    Text(std::to_string(player.hp) + " / " +
             std::to_string(PLAYER_MAX_HP),
         hpBarX, cardY + 21.0f, 8, 120, DIM);

    // ---- 左下（右）：弹药与医疗包 ----
    // 两行各自按内容量宽，面板取较宽那一行，两行都在面板内居中。
    const std::string ammoText = std::to_string(inventory.ammoMag) + " / " +
                                 std::to_string(inventory.ammoReserve);
    const std::string medkitText = "×" + std::to_string(inventory.medkits);
    const float ammoRowWidth = TagContentWidth(kIconSize, ammoText, 10);
    const float medkitRowWidth = TagContentWidth(kIconSize, medkitText, 10);
    const float slotWidth = std::max(ammoRowWidth, medkitRowWidth) +
                            kTagPadX * 2.0f;
    const RectF slotPanel(162.0f, cardY, slotWidth, 32.0f);
    Panel(slotPanel, Color(0.02f, 0.04f, 0.055f, 0.70f),
          Color(CYAN.r, CYAN.g, CYAN.b, 0.42f));
    DrawTag(RectF(slotPanel.x, cardY + 2.0f, slotWidth, 14.0f), 0, ammoText, 10,
            Rgba(230, 190, 100), BONE);
    DrawTag(RectF(slotPanel.x, cardY + 16.0f, slotWidth, 14.0f), 1,
            medkitText, 10, Rgba(230, 235, 220), BONE);

    // ---- 右下：武器槽 ----
    const bool armed = player.slot == WeaponSlot::PISTOL;
    const std::string weaponText = armed ? "手枪" : "空手";
    const float weaponWidth =
        TagContentWidth(kIconSize, weaponText, 10) + kTagPadX * 2.0f;
    const RectF weaponPanel(474.0f - weaponWidth, cardY + 8.0f, weaponWidth,
                            24.0f);
    Panel(weaponPanel,
          Color(0.02f, 0.04f, 0.055f, 0.70f),
          armed ? Color(CYAN.r, CYAN.g, CYAN.b, 0.55f)
                : Color(0.42f, 0.46f, 0.50f, 0.35f));
    DrawTag(weaponPanel, 0, weaponText, 10,
            armed ? Rgba(230, 190, 100) : Rgba(120, 130, 140),
            armed ? BONE : DIM);

    // ---- 状态提示（单行，放在卡片上方）----
    std::string status;
    Color statusColor = AMBER;
    if (player.reloading) {
        status = "装填中……";
    } else if (player.usingMedkit) {
        status = "使用医疗包……";
    } else if (hpRatio < 0.3f) {
        status = "生命危险";
        statusColor = RED;
    } else if (!inventory.hasGear) {
        status = "尚未装备武器";
        statusColor = DIM;
    }
    if (!status.empty()) {
        Text(status, 8.0f, cardY - 11.0f, 9, 300, statusColor);
    }
    if (player.reloading) {
        const float progress = 1.0f - Clamp(player.reloadTimer / RELOAD_TIME,
                                            0.0f, 1.0f);
        batch.DrawTexture(white, cardX, cardY - 2.0f, 152.0f, 1.5f,
                          Rgba(255, 179, 71, 120));
        batch.DrawTexture(white, cardX, cardY - 2.0f, 152.0f * progress, 1.5f,
                          AMBER);
    }

    // ---- 交互提示 ----
    if (!prompt.empty()) {
        const int width = TextWidth(prompt, 9, 200) + 14;
        float x = promptScreen.x - static_cast<float>(width) * 0.5f;
        x = Clamp(x, 4.0f, 476.0f - static_cast<float>(width));
        const float y = Clamp(promptScreen.y - 24.0f, 6.0f, 220.0f);
        batch.DrawTexture(white, x, y, static_cast<float>(width), 17.0f,
                          Rgba(5, 9, 12, 200));
        batch.DrawTexture(white, x, y, 2.0f, 17.0f, AMBER);
        Text(prompt, x + 7.0f, y + 3.0f, 9, 200, AMBER);
    }

    DrawCrosshair(mouse, !prompt.empty());
}

void GameUI::DrawDialogue(const DialogueController& dialogue, bool cinematic,
                          float time, const GameRenderer& renderer,
                          float skipProgress, bool skipping)
{
    const DialogueNode* node = dialogue.Current();
    if (node == nullptr) {
        return;
    }
    if (cinematic) {
        SpriteBatch& batch = m_device->Batch();
        batch.DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 14.0f,
                          Rgba(0, 0, 0, 200));
        batch.DrawTexture(m_device->White(), 0.0f, 256.0f, 480.0f, 14.0f,
                          Rgba(0, 0, 0, 200));
    }

    const bool hasPortrait = !node->portrait.empty();
    const float textX = hasPortrait ? 76.0f : 20.0f;
    const int maxWidth = static_cast<int>(472.0f - textX);
    const int textHeight = TextHeight(node->text, 12, maxWidth);
    const int optionCount = static_cast<int>(node->options.size());
    const int optionsHeight = optionCount > 0 ? 6 + optionCount * 16 : 0;
    float boxHeight = 34.0f + static_cast<float>(textHeight) +
                      static_cast<float>(optionsHeight) + 10.0f;
    // 没有选项时不必为选项区留白；有头像时至少要容纳 56px 头像 + 内边距。
    const float minHeight = hasPortrait ? 78.0f : 46.0f;
    boxHeight = Clamp(boxHeight, minHeight, 172.0f);
    const float boxBottom = cinematic ? 254.0f : 264.0f;
    const float boxY = boxBottom - boxHeight;
    const float boxX = 6.0f;
    const float boxW = 468.0f;

    Panel(RectF(boxX, boxY, boxW, boxHeight), Rgba(5, 8, 12, 236),
          Rgba(57, 224, 208, 130));

    if (hasPortrait) {
        DrawPortrait(node->portrait, boxX + 10.0f, boxY + 10.0f, 56.0f,
                     renderer);
    }

    float textY = boxY + 8.0f;
    if (!node->speaker.empty()) {
        Text(node->speaker, textX, boxY + 7.0f, 12, maxWidth,
             SpeakerColor(node->speaker));
        textY = boxY + 24.0f;
    }
    Text(node->text, textX, textY, 12, maxWidth, BONE,
         dialogue.VisibleUnits());

    if (dialogue.IsTextComplete() && optionCount > 0) {
        const float optionY = textY + static_cast<float>(textHeight) + 4.0f;
        for (int i = 0; i < optionCount; ++i) {
            const float rowY = optionY + static_cast<float>(i) * 16.0f;
            const bool selected = i == dialogue.SelectedOption();
            if (selected) {
                m_device->Batch().DrawTexture(
                    m_device->White(), boxX + 12.0f, rowY - 2.0f, boxW - 24.0f,
                    15.0f, Rgba(255, 179, 71, 36));
                Text(">", boxX + 14.0f, rowY, 11, 10, AMBER);
            }
            Text(node->options[static_cast<size_t>(i)].text, boxX + 26.0f,
                 rowY, 11, static_cast<int>(boxW - 44.0f),
                 selected ? AMBER : BONE);
        }
        Text("W/S 选择   E 确认", boxX + 14.0f,
             boxY + boxHeight - 14.0f, 9, 130, DIM);
    } else if (dialogue.IsTextComplete()) {
        const float blink = 0.60f + 0.40f * std::sin(time * 6.0f);
        Text("▼", boxX + boxW - 24.0f, boxY + 6.0f, 12, 20,
             Color(1.0f, 0.75f, 0.35f, blink));
    }

    // 快进提示：按住 Ctrl 时进度条逐渐填满，满格后进入快进。
    {
        const float labelX = boxX + boxW - 152.0f;
        const float labelY = boxY + boxHeight - 15.0f;
        const float barX = labelX + 78.0f;
        const float barY = labelY + 3.0f;
        const float barW = 58.0f;
        const float barH = 5.0f;
        SpriteBatch& batch = m_device->Batch();
        const Color label = skipping ? AMBER : DIM;
        Text(skipping ? "快进中" : "按住 Ctrl 快进", labelX, labelY, 9, 90, label);
        batch.DrawTexture(m_device->White(), barX, barY, barW, barH,
                          Rgba(16, 20, 24, 220));
        const float filled = Clamp(skipProgress, 0.0f, 1.0f) * barW;
        if (filled > 0.0f) {
            batch.DrawTexture(m_device->White(), barX, barY, filled, barH,
                              skipping ? AMBER : Rgba(120, 190, 205, 230));
        }
        batch.DrawTexture(m_device->White(), barX, barY, barW, 1.0f,
                          Rgba(90, 120, 130, 160));
        batch.DrawTexture(m_device->White(), barX, barY + barH - 1.0f, barW,
                          1.0f, Rgba(90, 120, 130, 160));
    }
}

void GameUI::DrawShop(const Inventory& inventory, const ShopState& shop,
                      float time, const GameRenderer& renderer)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(0, 0, 0, 150));
    Panel(RectF(18.0f, 12.0f, 444.0f, 246.0f), PANEL_FILL, PANEL_BORDER);

    DrawPortrait("PORTRAIT_MERCHANT", 28.0f, 22.0f, 56.0f, renderer);
    Text("东子", 94.0f, 26.0f, 14, 120, Rgba(230, 200, 90));
    Text("地下商人 · 旧城区", 94.0f, 46.0f, 9, 200, DIM);
    // 余额：图标与数字作为一个整体居中，标签在正下方居中。
    const std::string shopMoney = std::to_string(inventory.money);
    const float shopMoneyWidth = TagContentWidth(12.0f, shopMoney, 12);
    const float shopMoneyX = 434.0f - shopMoneyWidth;
    DrawTag(RectF(shopMoneyX, 22.0f, shopMoneyWidth, 16.0f), 4, shopMoney, 12,
            Rgba(240, 205, 120), Rgba(240, 205, 120));
    TextCentered("信用点", shopMoneyX + shopMoneyWidth * 0.5f, 40.0f, 9, 90,
                 DIM);
    if (shop.browseOnly) {
        Text("首次交易：仅可浏览", 300.0f, 58.0f, 9, 160, AMBER);
    }

    m_device->Batch().DrawTexture(m_device->White(), 28.0f, 82.0f, 424.0f, 1.0f,
                                  Rgba(57, 224, 208, 70));

    const int selected = ClampInt(shop.selected, 0, 3);
    for (int i = 0; i < 4; ++i) {
        const float rowY = 88.0f + static_cast<float>(i) * 34.0f;
        if (i == selected) {
            m_device->Batch().DrawTexture(m_device->White(), 26.0f,
                                          rowY - 2.0f, 428.0f, 32.0f,
                                          Rgba(255, 179, 71, 28));
            m_device->Batch().DrawTexture(m_device->White(), 26.0f,
                                          rowY - 2.0f, 3.0f, 32.0f, AMBER);
        }
        DrawIcon(SHOP_ROWS[i].icon, 38.0f, rowY + 1.0f, 14.0f,
                 i == selected ? BONE : Rgba(190, 190, 180));
        Text(SHOP_ROWS[i].name, 60.0f, rowY, 12, 250,
             i == selected ? BONE : Rgba(190, 190, 180));
        Text(SHOP_ROWS[i].description, 60.0f, rowY + 15.0f, 9, 280, DIM);
        const std::string price = "₡ " + std::to_string(SHOP_ROWS[i].price);
        const bool affordable =
            inventory.CanAfford(SHOP_ROWS[i].price) && i != 3;
        Text(price, 424.0f - static_cast<float>(TextWidth(price, 11, 80)),
             rowY + 2.0f, 11, 80,
             affordable ? Rgba(240, 205, 120) : Rgba(210, 90, 90));
    }

    if (!shop.message.empty()) {
        const bool bad = shop.message.find("不足") != std::string::npos ||
                         shop.message.find("满") != std::string::npos ||
                         shop.message.find("不是") != std::string::npos;
        const Color color = bad ? RED : Rgba(90, 220, 160);
        const int width = TextWidth(shop.message, 10, 400);
        Text(shop.message, 240.0f - static_cast<float>(width) * 0.5f, 228.0f,
             10, 400, color);
    }

    Text("W/S 选择   E 购买   Esc 离开", 28.0f, 244.0f, 9, 300, DIM);
    const float pulse = 0.7f + 0.3f * std::sin(time * 4.0f);
    Text("东子：钱到位，什么都好说。", 300.0f, 244.0f, 9, 180,
         Color(0.9f, 0.8f, 0.4f, pulse));
}

void GameUI::DrawJournal(const Player& player, const Inventory& inventory,
                         const QuestState& quest)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(0, 0, 0, 165));
    Panel(RectF(26.0f, 12.0f, 428.0f, 246.0f), PANEL_FILL, PANEL_BORDER);
    Text("任务日志", 42.0f, 22.0f, 14, 200, CYAN);

    Text("主线", 42.0f, 44.0f, 9, 100, AMBER);
    Text(MainObjective(quest), 42.0f, 55.0f, 11, 396, BONE);
    if (IsSideQuestVisible(quest)) {
        Text("支线", 42.0f, 76.0f, 9, 100, CYAN);
        Text(SideObjective(quest), 42.0f, 87.0f, 11, 396, Rgba(150, 210, 205));
    }

    m_device->Batch().DrawTexture(m_device->White(), 42.0f, 110.0f, 388.0f, 1.0f,
                                  Rgba(57, 224, 208, 60));
    Text("随身物品", 42.0f, 117.0f, 11, 160, AMBER);
    Text("信用点：" + std::to_string(inventory.money), 42.0f, 134.0f, 10, 200,
         Rgba(240, 205, 120));
    Text("9mm 弹药：" + std::to_string(inventory.ammoMag) + " / " +
             std::to_string(inventory.ammoReserve),
         42.0f, 148.0f, 10, 240, BONE);
    Text("医疗包：" + std::to_string(inventory.medkits), 42.0f, 162.0f, 10, 200,
         BONE);
    Text(inventory.hasCargo ? "货物：大姐头的箱子（已携带）" : "货物：尚未取得",
         42.0f, 176.0f, 10, 320,
         inventory.hasCargo ? Rgba(150, 210, 205) : DIM);
    Text(inventory.hasPart ? "旧零件：点唱机唱针组件" : "旧零件：未找到",
         42.0f, 190.0f, 10, 320,
         inventory.hasPart ? Rgba(150, 210, 205) : DIM);

    m_device->Batch().DrawTexture(m_device->White(), 42.0f, 208.0f, 388.0f, 1.0f,
                                  Rgba(57, 224, 208, 60));
    Text("操作", 42.0f, 214.0f, 9, 100, DIM);
    Text("WASD 移动   Shift 奔跑   鼠标瞄准   左键射击", 42.0f, 226.0f, 9, 396,
         BONE);
    Text("R 装填   E 交互   F 医疗包   Tab 日志   M 静音", 42.0f, 238.0f, 9,
         396, BONE);
    Text("生命 " + std::to_string(player.hp) + " / " +
             std::to_string(PLAYER_MAX_HP),
         360.0f, 117.0f, 10, 80, DIM);
}

void GameUI::DrawTitle(float time, bool muted)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(2, 3, 5, 120));
    TextCentered("余烬自由城", 240.0f, 62.0f, 26, 420, BONE);
    TextCentered("EMBER OF FREE CITY", 240.0f, 100.0f, 11, 420,
                 Rgba(150, 200, 200));
    m_device->Batch().DrawTexture(m_device->White(), 150.0f, 118.0f, 180.0f, 1.0f,
                                  Rgba(57, 224, 208, 90));
    TextCentered("A LOW-POLY TALE OF THE FREE CITY", 240.0f, 126.0f, 8, 420,
                 DIM);
    const float blink = 0.72f + 0.28f * std::sin(time * 3.4f);
    TextCentered("按 Enter 开始", 240.0f, 196.0f, 13, 300,
                 Color(1.0f, 0.75f, 0.35f, blink));
    TextCentered("WASD 移动 · 鼠标瞄准 · E 交互 · M 静音", 240.0f, 226.0f, 9,
                 420, DIM);
    if (muted) {
        Text("静音", 434.0f, 8.0f, 9, 40, MAGENTA);
    }
}

void GameUI::DrawLoading(float progress, const std::string& label, float time)
{
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();
    progress = Clamp(progress, 0.0f, 1.0f);

    // 底色：近黑 + 两条极淡的横向光带，避免纯黑显得像卡死。
    batch.DrawTexture(white, 0.0f, 0.0f, 480.0f, 270.0f, Rgba(4, 6, 9, 255));
    batch.DrawTexture(white, 0.0f, 96.0f, 480.0f, 1.0f, Rgba(18, 30, 34, 60));
    batch.DrawTexture(white, 0.0f, 176.0f, 480.0f, 1.0f, Rgba(18, 30, 34, 60));

    // 四角终端括号
    const Color frame = Rgba(57, 224, 208, 110);
    const float inset = 12.0f;
    const float len = 14.0f;
    batch.DrawTexture(white, inset, inset, len, 1.0f, frame);
    batch.DrawTexture(white, inset, inset, 1.0f, len, frame);
    batch.DrawTexture(white, 480.0f - inset - len, inset, len, 1.0f, frame);
    batch.DrawTexture(white, 480.0f - inset - 1.0f, inset, 1.0f, len, frame);
    batch.DrawTexture(white, inset, 270.0f - inset - 1.0f, len, 1.0f, frame);
    batch.DrawTexture(white, inset, 270.0f - inset - len, 1.0f, len, frame);
    batch.DrawTexture(white, 480.0f - inset - len, 270.0f - inset - 1.0f, len,
                      1.0f, frame);
    batch.DrawTexture(white, 480.0f - inset - 1.0f, 270.0f - inset - len, 1.0f,
                      len, frame);

    // 标题
    TextCentered("余烬自由城", 240.0f, 92.0f, 20, 400, BONE);
    TextCentered("EMBER OF FREE CITY", 240.0f, 118.0f, 9, 400,
                 Rgba(140, 186, 190));
    batch.DrawTexture(white, 168.0f, 134.0f, 144.0f, 1.0f, Rgba(57, 224, 208, 80));

    // 进度条：底槽 + 填充 + 前沿亮块
    const float barX = 110.0f;
    const float barY = 178.0f;
    const float barW = 260.0f;
    batch.DrawTexture(white, barX, barY, barW, 3.0f, Rgba(20, 32, 36, 220));
    batch.DrawTexture(white, barX, barY, barW * progress, 3.0f,
                      Rgba(57, 224, 208, 235));
    const float headX = barX + barW * progress;
    batch.DrawTexture(white, std::max(barX, headX - 10.0f), barY - 1.0f, 10.0f,
                      5.0f, Rgba(255, 179, 71, 210));
    // 端点刻度
    for (int i = 0; i <= 10; ++i) {
        const float x = barX + barW * (static_cast<float>(i) / 10.0f);
        batch.DrawTexture(white, x, barY + 4.0f, 1.0f, 3.0f,
                          Rgba(40, 70, 74, 190));
    }

    // 百分比 + 步骤说明
    const int percent = static_cast<int>(progress * 100.0f + 0.5f);
    char percentText[8];
    std::snprintf(percentText, sizeof(percentText), "%3d%%", percent);
    Text(percentText, barX + barW + 8.0f, barY - 4.0f, 9, 60,
         Rgba(150, 200, 200));
    Text(label, barX, barY + 12.0f, 8, 260, Rgba(120, 146, 148));

    // 底部提示与扫描线
    const float blink = 0.55f + 0.45f * std::sin(time * 4.2f);
    Text("SYSTEM BOOT · ACCESSING FREE CITY NETWORK", 28.0f, 246.0f, 7, 300,
         Color(70, 100, 104, blink));
    const float scan = std::fmod(time * 26.0f, 270.0f);
    batch.DrawTexture(white, 0.0f, scan, 480.0f, 1.0f, Rgba(90, 200, 200, 12));
}

void GameUI::DrawEpilogue(EndingChoice choice, float time)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(4, 3, 4, 150));
    TextCentered("DEMO 结束", 240.0f, 40.0f, 18, 360, BONE);
    TextCentered("余烬自由城", 240.0f, 66.0f, 13, 300, AMBER);
    m_device->Batch().DrawTexture(m_device->White(), 140.0f, 86.0f, 200.0f, 1.0f,
                                  Rgba(255, 179, 71, 90));

    const char* lines =
        (choice == EndingChoice::ACCEPT)
            ? "我把那枚东西攥在手里，很轻，像一枚硬币。\n从明天起，自由城会看见我。\n我只希望，它看见的仍然是我。"
            : "我把手收了回来。\n不是不想要。只是还没想好，要用什么来换。\n雨还在下。至少今晚，我还知道自己是谁。";
    Text(lines, 66.0f, 106.0f, 11, 348, BONE);
    const float blink = 0.72f + 0.28f * std::sin(time * 3.4f);
    TextCentered("Enter 重新开始　·　Esc 返回标题", 240.0f, 216.0f, 10, 420,
                 Color(1.0f, 0.75f, 0.35f, blink));
    TextCentered("感谢游玩", 240.0f, 238.0f, 9, 200, DIM);
}

void GameUI::DrawDeath(float time)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(20, 2, 4, 170));
    TextCentered("连接中断", 240.0f, 74.0f, 22, 300, RED);
    TextCentered("你倒在了铁港的雨里。", 240.0f, 110.0f, 11, 400, BONE);
    const float blink = 0.72f + 0.28f * std::sin(time * 3.4f);
    TextCentered("Enter 从检查点重试", 240.0f, 164.0f, 11, 400,
                 Color(1.0f, 0.75f, 0.35f, blink));
    TextCentered("Esc 返回标题", 240.0f, 184.0f, 10, 300, DIM);
}

void GameUI::DrawPause(const Inventory& inventory, const QuestState& quest)
{
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                                  Rgba(0, 0, 0, 160));
    Panel(RectF(88.0f, 40.0f, 304.0f, 190.0f), PANEL_FILL, PANEL_BORDER);
    TextCentered("暂停", 240.0f, 52.0f, 16, 200, BONE);
    Text("目标：" + MainObjective(quest), 106.0f, 82.0f, 10, 268, AMBER);
    Text("信用点：" + std::to_string(inventory.money), 106.0f, 100.0f, 10, 200,
         Rgba(240, 205, 120));
    Text("WASD 移动　Shift 奔跑　鼠标瞄准", 106.0f, 124.0f, 9, 268, BONE);
    Text("左键射击　R 装填　F 医疗包", 106.0f, 138.0f, 9, 268, BONE);
    Text("E 交互　Tab 日志　M 静音", 106.0f, 152.0f, 9, 268, BONE);
    TextCentered("Esc 继续　·　Q 返回标题", 240.0f, 196.0f, 10, 260, AMBER);
}

void GameUI::DrawToasts(const std::vector<Toast>& toasts)
{
    int drawn = 0;
    for (size_t i = 0; i < toasts.size() && drawn < 3; ++i, ++drawn) {
        const Toast& toast = toasts[i];
        float alpha = 1.0f;
        if (toast.remaining < 0.4f) {
            alpha = Clamp(toast.remaining / 0.4f, 0.0f, 1.0f);
        }
        Color color = toast.color;
        color.a *= alpha;
        const int width = TextWidth(toast.text, 10, 420) + 20;
        const float x = 240.0f - static_cast<float>(width) * 0.5f;
        const float y = 34.0f + static_cast<float>(drawn) * 20.0f;
        Panel(RectF(x, y, static_cast<float>(width), 18.0f),
              Color(0.03f, 0.05f, 0.07f, 0.86f * alpha),
              Color(0.22f, 0.85f, 0.78f, 0.55f * alpha));
        Text(toast.text, x + 10.0f, y + 3.0f, 10, 420, color);
    }
}

void GameUI::DrawFade(float alpha)
{
    if (alpha <= 0.0f) {
        return;
    }
    m_device->Batch().DrawTexture(
        m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
        Rgba(0, 0, 0, static_cast<int>(Clamp(alpha, 0.0f, 1.0f) * 255.0f)));
}

void GameUI::DrawCrosshair(Vec2 mouse, bool highlight)
{
    const Color color = highlight ? AMBER : Rgba(127, 216, 207, 220);
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();

    // 全部用整数像素格描述，对称中心是“中心格” [px,px+1)×[py,py+1)。
    // 中心格 + 上下左右各留 2 格空隙 + 4 格长的臂：
    //   左臂 [px-6,px-2)、右臂 [px+3,px+7)、上臂 [py-6,py-2)、下臂 [py+3,py+7)
    // 关于中心格严格镜像；整数坐标在任意整数倍缩放（1x/2x/3x）下都不会
    // 出现半像素错位，避免再次出现“中间的点歪了”的观感。
    const float px = std::floor(mouse.x);
    const float py = std::floor(mouse.y);
    constexpr float kArmLength = 4.0f;
    constexpr float kArmGap = 2.0f;
    constexpr float kThickness = 1.0f;
    batch.DrawTexture(white, px - kArmGap - kArmLength, py, kArmLength,
                      kThickness, color);
    batch.DrawTexture(white, px + kThickness + kArmGap, py, kArmLength,
                      kThickness, color);
    batch.DrawTexture(white, px, py - kArmGap - kArmLength, kThickness,
                      kArmLength, color);
    batch.DrawTexture(white, px, py + kThickness + kArmGap, kThickness,
                      kArmLength, color);
    batch.DrawTexture(white, px, py, kThickness, kThickness, color);
}

float GameUI::TagContentWidth(float iconSize, const std::string& text, int px)
{
    constexpr float kGap = 4.0f;
    return iconSize + kGap + static_cast<float>(TextWidth(text, px, 400));
}

void GameUI::DrawTag(const RectF& rect, int icon, const std::string& text,
                     int px, Color iconColor, Color textColor)
{
    constexpr float kGap = 4.0f;
    constexpr float kIconSize = 12.0f;
    const int textWidth = TextWidth(text, px, 400);
    const int textHeight = TextHeight(text, px, 400);
    const float contentWidth =
        kIconSize + kGap + static_cast<float>(textWidth);
    const float contentHeight =
        std::max(kIconSize, static_cast<float>(textHeight));
    const float x = rect.x + (rect.w - contentWidth) * 0.5f;
    const float y = rect.y + (rect.h - contentHeight) * 0.5f;
    DrawIcon(icon, x, y + (contentHeight - kIconSize) * 0.5f, kIconSize,
             iconColor);
    Text(text, x + kIconSize + kGap,
         y + (contentHeight - static_cast<float>(textHeight)) * 0.5f, px, 400,
         textColor);
}

void GameUI::DrawLocationCard(const std::string& name, float alpha)
{
    if (alpha <= 0.0f || name.empty()) {
        return;
    }
    Color color = BONE;
    color.a = alpha;
    const int width = TextWidth(name, 15, 400);
    m_device->Batch().DrawTexture(m_device->White(), 0.0f, 60.0f, 480.0f, 26.0f,
                                  Color(0.0f, 0.0f, 0.0f, 0.35f * alpha));
    Text(name, 240.0f - static_cast<float>(width) * 0.5f, 63.0f, 15, 400,
         color);
}

void GameUI::DrawRain(const std::vector<RainDrop>& drops)
{
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();
    for (const RainDrop& drop : drops) {
        batch.DrawTexture(white, drop.x, drop.y, 1.0f, drop.length,
                          Color(0.62f, 0.80f, 0.86f, drop.alpha));
        if (drop.alpha > 0.24f) {
            batch.DrawTexture(white, drop.x + 1.0f, drop.y + 1.0f, 1.0f,
                              drop.length * 0.7f,
                              Color(0.35f, 0.55f, 0.62f, drop.alpha * 0.4f));
        }
    }
}

void GameUI::DrawObjectiveMarker(Vec2 screen, float time,
                                 const std::string& label, Vec2 edgeDir)
{
    const float bob = std::sin(time * 2.6f) * 2.0f;
    SpriteBatch& batch = m_device->Batch();
    const Texture& white = m_device->White();
    const Color color = Color(AMBER.r, AMBER.g, AMBER.b,
                              0.65f + 0.35f * std::sin(time * 3.0f));

    // 所有图形用整数像素格，避免在 3× 缩放上出现半像素抖动。
    const float px = std::floor(screen.x);
    const float py = std::floor(screen.y) + bob;

    const bool offScreen =
        std::fabs(edgeDir.x) > 0.001f || std::fabs(edgeDir.y) > 0.001f;
    if (offScreen) {
        // 目标在画面外：按主导轴画一个朝外的实心三角，一眼看出往哪走。
        constexpr int kLength = 10;   // 箭头长度
        constexpr int kHalfBase = 7;  // 底边半宽
        const bool horizontal =
            std::fabs(edgeDir.x) >= std::fabs(edgeDir.y);
        const float sign = horizontal
                               ? (edgeDir.x >= 0.0f ? 1.0f : -1.0f)
                               : (edgeDir.y >= 0.0f ? 1.0f : -1.0f);
        for (int step = 0; step < kLength; ++step) {
            // 尖端在 step = kLength-1（朝外），底边在 step = 0。
            const float taper = 1.0f -
                                (static_cast<float>(step) + 1.0f) / kLength;
            const float thickness =
                std::max(2.0f, 2.0f * kHalfBase * taper);
            const float along = sign * static_cast<float>(step);
            if (horizontal) {
                batch.DrawTexture(white, px + along, py - thickness * 0.5f,
                                  1.0f, thickness, color);
            } else {
                batch.DrawTexture(white, px - thickness * 0.5f, py + along,
                                  thickness, 1.0f, color);
            }
        }
        return;
    }

    // 目标在画面内：8×8 的开口尖帽（chevron），中心对准目标点上方。
    batch.DrawTexture(white, px - 4.0f, py - 12.0f, 8.0f, 1.0f, color);
    batch.DrawTexture(white, px - 3.0f, py - 11.0f, 1.0f, 7.0f, color);
    batch.DrawTexture(white, px + 2.0f, py - 11.0f, 1.0f, 7.0f, color);
    if (!label.empty()) {
        const int width = TextWidth(label, 9, 200);
        Text(label, screen.x - static_cast<float>(width) * 0.5f,
             screen.y - 24.0f + bob, 9, 200, color);
    }
}

void GameUI::DrawDamageOverlay(float damage, float lowHealth)
{
    SpriteBatch& batch = m_device->Batch();
    if (damage > 0.001f) {
        batch.DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 270.0f,
                          Color(0.6f, 0.04f, 0.06f, damage * 0.35f));
    }
    if (lowHealth > 0.001f) {
        const Color color(0.5f, 0.0f, 0.02f, lowHealth * 0.22f);
        batch.DrawTexture(m_device->White(), 0.0f, 0.0f, 480.0f, 18.0f, color);
        batch.DrawTexture(m_device->White(), 0.0f, 252.0f, 480.0f, 18.0f, color);
    }
}

} // namespace fc
