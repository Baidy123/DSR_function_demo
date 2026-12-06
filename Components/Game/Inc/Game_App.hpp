#ifndef __GAME_APP_HPP__
#define __GAME_APP_HPP__

#include "Audio_System.hpp"
#include "Game_Characters.hpp"
#include "Game_Dialogue.hpp"
#include "Game_Inventory.hpp"
#include "Game_Quest.hpp"
#include "Game_Renderer.hpp"
#include "Game_Story.hpp"
#include "Game_Types.hpp"
#include "Game_UI.hpp"
#include "Render_Device.hpp"
#include "Render_Mesh.hpp"
#include "Render_Text.hpp"
#include "Shared_Random.hpp"
#include "World_Collision.hpp"
#include "World_Types.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace fc {

/**
 * @brief 游戏总编排：状态机、输入、场景、实体、剧情与渲染。
 */
class GameApp {
public:
    GameApp() = default;
    ~GameApp();

    /**
     * @brief 初始化全部子系统。
     *
     * `animateBoot` 为 true 时只完成设备与字体初始化，其余重活（解析网格、
     * 构建角色、烘焙头像、载入场景）由 `UpdateBoot` 逐帧推进，
     * 因此窗口显示后立刻就能画出加载界面，不会先黑屏等待。
     * @param [IN] hwnd 窗口句柄。
     * @param [IN] width 客户区宽度。
     * @param [IN] height 客户区高度。
     * @param [IN] meshLibraryText 拼接后的 `.fcm` 文本。
     * @param [IN] muted 是否静音启动。
     * @param [IN] animateBoot 是否分帧执行初始化（无头工具传 false）。
     * @param [IN] materialText 拼接后的 `.fmat` 材质描述文本；为空时用内置默认材质表。
     * @return 成功返回 true。
     */
    bool Initialize(HWND hwnd, int width, int height,
                    const std::string& meshLibraryText, bool muted = false,
                    bool animateBoot = true,
                    const std::string& materialText = std::string());

    /**
     * @brief 是否还处于启动加载阶段。
     * @return 加载中返回 true。
     */
    bool IsBooting() const { return m_booting; }

    /**
     * @brief 是否需要显示系统鼠标指针。
     *
     * 只有真正在场景里操作时才用自绘准星，其余状态（标题、加载、对话、
     * 商店、日志、暂停、死亡、结局、转场）都要有系统指针，否则看不到鼠标。
     * @return 需要显示返回 true。
     */
    bool WantsSystemCursor() const { return m_mode != GameMode::PLAYING; }

    /**
     * @brief 释放资源。
     */
    void Shutdown();

    /**
     * @brief 推进一帧逻辑。
     * @param [IN] dt 帧间隔（秒）。
     */
    void Update(float dt);

    /**
     * @brief 渲染一帧。
     */
    void Render();

    /**
     * @brief 呈现到窗口。
     * @param [IN] vsync 是否垂直同步。
     */
    void Present(bool vsync);

    /**
     * @brief 调整客户区尺寸。
     * @param [IN] width 宽。
     * @param [IN] height 高。
     */
    void Resize(int width, int height);

    /**
     * @brief 是否请求退出。
     * @return 请求退出返回 true。
     */
    bool ShouldQuit() const { return m_quit; }

    /**
     * @brief 将当前画面保存为 BMP。
     * @param [IN] path 输出路径。
     * @return 成功返回 true。
     */
    bool Capture(const std::string& path);

    /**
     * @brief 开启/关闭截图模式。
     *
     * 开启后渲染会进入离屏大尺寸目标（含 UI），因此在隐藏窗口或无窗口焦点
     * 的情况下也能得到完整画面。
     * @param [IN] enabled 是否开启。
     */
    void SetCaptureMode(bool enabled) { m_device.SetCaptureMode(enabled); }

    // ---- 无头测试入口 ----
    /** @brief 无头测试用：设置玩家朝向与瞄准方向（度）。 */
    void DebugSetPlayerYaw(float yawDegrees);

    /**
     * @brief 无头测试用：探测某个地面点是否被碰撞体占据。
     * @param [IN] x 世界 X。
     * @param [IN] z 世界 Z。
     * @return 被阻挡返回 true。
     */
    bool DebugBlockedAt(float x, float z) const;

    /**
     * @brief 无头测试用：让玩家按位移移动（走真实的碰撞逻辑）。
     * @param [IN] dx X 方向位移（米）。
     * @param [IN] dz Z 方向位移（米）。
     * @return 实际发生位移的距离。
     */
    float DebugMovePlayer(float dx, float dz);

    /** @brief 无头测试用：玩家当前水平位置。 */
    Vec3 DebugPlayerPosition() const { return m_player.position; }

    /**
     * @brief 无头测试用：玩家在画面内是否可见（离屏幕边缘至少 8 px）。
     * @return 可见返回 true。
     */
    bool DebugPlayerOnScreen() const;

    /**
     * @brief 无头测试用：玩家是否真的看得见（屏幕内且相机到角色无遮挡）。
     * @return 可见返回 true。
     */
    bool DebugPlayerVisible() const;

    void DebugLoadScene(SceneId scene);
    void DebugSetMode(GameMode mode);
    void DebugSetQuestStage(int main, int side);
    void DebugSetPlayerPosition(float x, float z);
    void DebugShowDialogue();
    void DebugShowShop();
    void DebugShowJournal();
    void DebugShowEnding(bool accept);
    void DebugAdvanceDialogue(int steps);
    void DebugFinishDialogue();
    void DebugChooseDialogue(int option);
    void DebugStartNewGame();
    void DebugInteract(const std::string& id);
    void DebugCloseShop();
    void DebugKillEnemies();
    void DebugSetTitleMode();
    void DebugSetWalkPose(bool enabled) { m_debugWalkPose = enabled; }
    void DebugSetAimPose(bool enabled) { m_debugAimPose = enabled; }
    void DebugSetMeleePose(bool enabled) { m_debugMeleePose = enabled; }

    /**
     * @brief 无头截图用：直接设置门/门帘的开合。
     * @param [IN] id 构件标识（`AnimPropDef::id`）。
     * @param [IN] open 是否打开。
     * @param [IN] instant 是否跳过插值。
     */
    void DebugSetAnimPropOpen(const std::string& id, bool open,
                              bool instant = false)
    {
        m_renderer.SetAnimPropOpen(id, open, instant);
    }

    /**
     * @brief 无头测试用：把准星对准第 index 个存活敌人。
     * @param [IN] index 敌人下标。
     * @return 对上了返回 true。
     */
    bool DebugAimAtEnemy(size_t index);

    /**
     * @brief 无头测试用：把准星对准一个远处的上方点（模拟“鼠标抬向天空”）。
     * @param [IN] distance 水平距离（米）。
     * @param [IN] height 目标点高度（米）；高于枪口即会出现上抛弹道。
     */
    void DebugAimAtSky(float distance, float height);

    /** @brief 无头测试用：走一次真实开火逻辑（含弹药、冷却检查）。 */
    void DebugFireWeapon() { FirePlayerWeapon(); }

    /** @brief 无头测试用：存活敌人的血量之和。 */
    float DebugEnemyHealth() const;

    /** @brief 无头测试用：当前在飞的子弹数。 */
    int DebugActiveBullets() const;

    /**
     * @brief 无头测试用：最近一次发射的子弹方向。
     * @return 归一化方向；尚未开火时为零向量。
     */
    Vec3 DebugLastBulletDirection() const { return m_lastBulletDirection; }

    MainStage DebugMainStage() const { return m_quest.main; }
    SideStage DebugSideStage() const { return m_quest.side; }
    GameMode DebugMode() const { return m_mode; }
    SceneId DebugScene() const { return m_scene.id; }
    EndingChoice DebugEndingChoice() const { return m_endingChoice; }
    int DebugAliveEnemies() const;
    int DebugMoney() const { return m_inventory.money; }
    bool DebugHasGear() const { return m_inventory.hasGear; }
    bool DebugHasPart() const { return m_inventory.hasPart; }
    bool DebugHasCargo() const { return m_inventory.hasCargo; }

private:
    void StartNewGame();
    void UpdateBoot(float dt);
    void FinishBoot();
    void RenderBoot();
    void LoadScene(SceneId id, Vec3 spawn, float yawDegrees);
    void StartTransition(SceneId id, Vec3 spawn, float yawDegrees);
    void StartDialogue(const Dialogue& dialogue, DialogueContext context);
    void HandleDialogueEvent(DialogueEvent event);
    void HandleDialogueFinished();
    void HandleInteraction(const std::string& id);
    void CloseShop();
    void BuildNpcs();
    void RefreshLights();

    /**
     * @brief 解析材质描述文本并上传给渲染设备。
     *
     * 文本为空时退回 `DefaultMaterialTable()`，避免缺文件时整场变黑。
     */
    void ApplyMaterialText();

    void UpdatePlaying(float dt);
    void UpdateDialogue(float dt);
    void UpdateShop(float dt);
    void UpdateTransition(float dt);
    void UpdateTitle(float dt);
    void UpdateEnemies(float dt);
    void UpdateBullets(float dt);
    void UpdateParticles(float dt);
    void UpdatePickups(float dt);
    void UpdateRain(float dt);
    void UpdateToasts(float dt);
    void UpdateCamera(float dt);
    void UpdatePrompt();

    void FirePlayerWeapon();
    void MeleeAttack();
    void FireEnemyWeapon(Enemy& enemy);
    void StartReload();
    void StartMedkit();
    void WakeEnemies(float radius);
    void DamagePlayer(int amount);
    void DamageEnemy(size_t index, int amount);
    void CheckCombatProgress();

    void SpawnEnemy(EnemyType type, Vec3 position, float yawDegrees, bool alerted);
    void SpawnAmbush();
    void SpawnBlood(Vec3 position);
    void SpawnSparks(Vec3 position, Color color);

    /**
     * @brief 生成枪口火焰与硝烟。
     * @param [IN] muzzle 枪口世界坐标。
     * @param [IN] direction 弹道方向（用于拉长火焰）。
     * @param [IN] hostile 是否敌方子弹（换一套配色）。
     */
    void SpawnMuzzleFlash(const Vec3& muzzle, const Vec3& direction,
                          bool hostile);

    /**
     * @brief 抛出一枚弹壳。
     * @param [IN] muzzle 枪口世界坐标。
     * @param [IN] forward 开火方向（用于确定弹出到右手侧）。
     */
    void SpawnShellCasing(const Vec3& muzzle, const Vec3& forward);
    void SpawnPickup(PickupType type, Vec3 position, int amount);
    void AddToast(const std::string& text, Color color);
    void TriggerShake(float intensity, float duration);
    void InitRain();
    void RespawnAfterDeath();

    Vec3 ScreenRayDirection(Vec2 screen) const;
    Vec3 AimPointFromMouse(Vec2 mouse) const;

    /**
     * @brief 查询某点可站立的表面高度（用于楼梯、人行道等高低落差）。
     * @param [IN] position 世界坐标（只看 XZ）。
     * @param [IN] currentY 当前脚底高度，用于限制可迈上的台阶。
     * @return 可站立高度；没有可用表面时返回 0。
     */
    float GroundHeightAt(const Vec3& position, float currentY) const;
    bool HasLineOfSight(const Vec3& from, const Vec3& to) const;
    const InteractDef* NearestInteract(float& outDistance) const;
    bool ObjectiveWorldPosition(Vec3& out) const;

    RenderDevice m_device;
    TextRenderer m_text;
    AudioSystem m_audio;
    MeshLibrary m_meshes;
    CharacterLibrary m_characters;
    GameRenderer m_renderer;
    GameUI m_ui;
    Story m_story;
    CollisionWorld m_collision;

    SceneDef m_scene;
    std::vector<LightDef> m_lights;
    std::vector<NpcInstance> m_npcs;
    std::vector<InteractDef> m_interactions;

    Player m_player;
    std::vector<Enemy> m_enemies;
    std::vector<Bullet> m_bullets;
    std::vector<Particle> m_particles;
    std::vector<Pickup> m_pickups;
    std::vector<RainDrop> m_rain;
    std::vector<Toast> m_toasts;

    Inventory m_inventory;
    QuestState m_quest;
    ShopState m_shop;
    EndingChoice m_endingChoice = EndingChoice::NONE;

    DialogueController m_dialogue;
    DialogueContext m_dialogueContext = DialogueContext::NONE;
    bool m_dialogueCinematic = true;
    float m_skipHold = 0.0f;       ///< Ctrl 按住累计时间。
    float m_skipTick = 0.0f;       ///< 快进推进间隔计时。
    bool m_skipActive = false;     ///< 是否已进入快进。

    CameraRuntime m_camera;
    CameraPose m_cameraStart;
    CameraPose m_cameraTarget;
    Vec3 m_cameraFollow;
    float m_cameraBlend = 1.0f;
    /** @brief 视线遮挡修正量：叠加在机位上，使角色始终可见（平滑过渡）。 */
    Vec3 m_cameraCorrection;
    /** @brief 视线遮挡时的注视点修正量（与机位修正同步）。 */
    Vec3 m_cameraTargetCorrection;
    int m_cameraZone = -1;

    GameMode m_mode = GameMode::TITLE;
    GameMode m_modeAfterTransition = GameMode::PLAYING;
    bool m_transitionActive = false;
    bool m_transitionLoaded = false;
    float m_transitionTimer = 0.0f;
    float m_fadeAlpha = 0.0f;
    SceneId m_transitionScene = SceneId::BAR_EXTERIOR;
    Vec3 m_transitionSpawn;
    float m_transitionYaw = 180.0f;

    Vec3 m_checkpointSpawn;
    float m_checkpointYaw = 180.0f;

    std::string m_prompt;
    Vec2 m_promptScreen;
    bool m_hasPrompt = false;

    std::string m_locationName;
    float m_locationTimer = 0.0f;

    float m_time = 0.0f;
    float m_damageFlash = 0.0f;
    bool m_alarm = false;
    bool m_quit = false;
    bool m_muted = false;
    bool m_titleScene = false;
    bool m_hasScene = false;
    bool m_hidePlayer = false;
    bool m_debugWalkPose = false;
    bool m_debugAimPose = false;
    bool m_debugMeleePose = false;
    float m_debugFacing = 0.0f;      ///< 无头截图用的固定朝向（弧度）。
    bool m_debugFacingSet = false;

    int m_noGearToastCooldown = 0;
    Vec3 m_lastBulletDirection;   ///< 最近一次发射方向（无头测试断言用）。

    // ---- 启动加载 ----
    std::string m_pendingMeshText;   ///< 待解析的网格库文本。
    std::string m_pendingMaterialText;  ///< 待解析的材质描述文本。
    bool m_booting = false;
    bool m_bootAnimated = false;
    int m_bootStep = 0;              ///< 已完成的初始化步骤数。
    float m_bootStepTimer = 0.0f;    ///< 当前步骤已展示的时间。
    float m_bootProgress = 0.0f;     ///< 平滑推进的进度（0–1）。
    float m_bootFade = 0.0f;         ///< 加载完成后的淡出。
    Rng m_rng{0x51EEDu};
};

} // namespace fc

#endif // __GAME_APP_HPP__
