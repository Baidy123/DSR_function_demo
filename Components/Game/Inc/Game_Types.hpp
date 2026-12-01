#ifndef __GAME_TYPES_HPP__
#define __GAME_TYPES_HPP__

#include "Game_Characters.hpp"
#include "Shared_Types.hpp"
#include "World_Types.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace fc {

/** @brief 启动加载的步骤数（解析网格 → 角色 → 渲染器 → 音频 → 头像 → 场景）。 */
constexpr int BOOT_STEP_COUNT = 6;

/** @brief 玩家移动速度（米/秒）。 */
constexpr float PLAYER_SPEED = 3.0f;

/** @brief 玩家奔跑速度（米/秒）。 */
constexpr float PLAYER_RUN_SPEED = 4.4f;

/** @brief 玩家碰撞半径（米）。 */
constexpr float PLAYER_RADIUS = 0.28f;

/** @brief 可以自动迈上的最大台阶高度（米）；超过视为墙。 */
constexpr float STEP_HEIGHT = 0.34f;

/** @brief 玩家生命上限。 */
constexpr int PLAYER_MAX_HP = 100;

/** @brief 玩家子弹速度（米/秒）。 */
constexpr float PLAYER_BULLET_SPEED = 42.0f;

/** @brief 玩家射击间隔（秒）。 */
constexpr float PLAYER_FIRE_INTERVAL = 0.20f;

/** @brief 玩家子弹伤害。 */
constexpr int PLAYER_BULLET_DAMAGE = 28;

/** @brief 装填耗时（秒）。 */
constexpr float RELOAD_TIME = 1.05f;

/** @brief 医疗包使用耗时（秒）。 */
constexpr float MEDKIT_TIME = 0.75f;

/** @brief 医疗包回复量。 */
constexpr int MEDKIT_HEAL = 40;

/** @brief 受伤无敌时间（秒）。 */
constexpr float PLAYER_INVULNERABLE_TIME = 0.45f;

/** @brief 相机跟随玩家的比例（0 为完全固定，1 为完全跟随）。 */
constexpr float CAMERA_FOLLOW_RATIO = 0.42f;

/** @brief 相机跟随位移的上限（米）。 */
constexpr float CAMERA_FOLLOW_LIMIT = 1.7f;

/**
 * @brief 相机注视点向玩家靠拢的比例。
 *
 * 取值不能太大：注视点被强行拉到玩家身上会让预置机位的构图完全失效，
 * 画面会一直“甩”向角色，显得别扭。
 */
constexpr float CAMERA_TARGET_BIAS = 0.22f;

/** @brief 停止射击后仍举枪的时间（秒），让静止姿态自然下垂。 */
constexpr float AIM_HOLD_TIME = 1.35f;

/**
 * @brief 瞄准落点的最大水平距离（米）。
 *
 * 鼠标在大角度下会与地面平面交到很远的地方（甚至因为射线朝天而落到“天上”），
 * 导致弹道被拉成几乎垂直的线。把落点收回这个半径内，才能保证弹道是水平的。
 */
constexpr float AIM_MAX_DISTANCE = 15.0f;

/** @brief 瞄准落点的最小水平距离（米），避免枪口贴脸时方向抖动。 */
constexpr float AIM_MIN_DISTANCE = 1.6f;

/**
 * @brief 弹道允许的最大俯仰角（弧度，约 6°）。
 *
 * 子弹从胸口发出、瞄点在地面以上 0.9 m，如果不过滤就会出现“朝天开枪”。
 * 限制在这个范围内既能打到远处敌人，也不会翻过掩体打到天上。
 */
constexpr float AIM_PITCH_LIMIT = 0.105f;

/** @brief 辅助瞄准的搜索半径（米）。 */
constexpr float AIM_ASSIST_RANGE = 20.0f;

/**
 * @brief 辅助瞄准的最大偏角（弧度，约 7°）。
 *
 * 只吸附“准星已经压在身上”的目标：偏角再大就会变成自动瞄准，
 * 玩家会觉得枪不受控。
 */
constexpr float AIM_ASSIST_ANGLE = 0.12f;

/** @brief 按住 Ctrl 进入对话快进所需的时间（秒）。 */
constexpr float SKIP_HOLD_TIME = 0.4f;

/** @brief 快进时每个对话节点的停留时间（秒）。 */
constexpr float SKIP_STEP_TIME = 0.09f;

/** @brief 徒手近战的出手时间（秒）。 */
constexpr float MELEE_SWING_TIME = 0.30f;

/** @brief 徒手近战的冷却（秒）；连招节奏更紧凑。 */
constexpr float MELEE_COOLDOWN = 0.26f;

/** @brief 连招的有效连接窗口（秒）：超过后从第一段重新开始。 */
constexpr float MELEE_CHAIN_WINDOW = 0.55f;

/** @brief 徒手近战的伤害。 */
constexpr int MELEE_DAMAGE = 24;

/** @brief 徒手近战的有效距离（米）。 */
constexpr float MELEE_RANGE = 1.65f;

/**
 * @brief 玩家武器槽。
 *
 * 通过鼠标滚轮在空手与手枪之间切换；空手可以近战。
 */
enum class WeaponSlot : std::uint8_t {
    FISTS = 0,
    PISTOL = 1
};

/**
 * @brief 游戏模式。
 */
enum class GameMode : std::uint8_t {
    TITLE = 0,
    PLAYING,
    DIALOGUE,
    SHOP,
    JOURNAL,
    PAUSED,
    DEAD,
    EPILOGUE,
    TRANSITION
};

/**
 * @brief 当前对话上下文。
 */
enum class DialogueContext : std::uint8_t {
    NONE = 0,
    INTRO,
    BARTENDER_FIRST,
    BARTENDER_SIDE_OFFER,
    BARTENDER_SIDE_COMPLETE,
    BARTENDER_IDLE,
    BIGSISTER_FIRST,
    BIGSISTER_RETURN,
    BIGSISTER_IDLE,
    MERCHANT_FIRST,
    MERCHANT_SHOP,
    CAR_LOCKED,
    BAR_EXIT_LOCKED,
    JUKEBOX,
    TERMINAL,
    STREET_SIGN,
    AMBUSH_WARNING
};

/**
 * @brief 结局选择。
 */
enum class EndingChoice : std::uint8_t {
    NONE = 0,
    ACCEPT,
    WAIT
};

/**
 * @brief 玩家状态。
 */
struct Player {
    Vec3 position;
    float yaw = 0.0f;         ///< 瞄准方向（朝鼠标）。
    float facing = 0.0f;      ///< 身体朝向（跟移动方向）。
    float aimYaw = 0.0f;
    float aimPitch = 0.0f;
    Vec3 aimPoint;            ///< 鼠标在地面上的落点（用于弹道与射击方向）。
    int hp = PLAYER_MAX_HP;
    float fireCooldown = 0.0f;
    float reloadTimer = 0.0f;
    float medkitTimer = 0.0f;
    float invulnerableTimer = 0.0f;
    float hitFlash = 0.0f;
    float walkPhase = 0.0f;
    float walkAmp = 0.0f;     ///< 步幅强度（0 站立，1 全速）。
    float time = 0.0f;
    float recoil = 0.0f;
    float aimTimer = 0.0f;    ///< 举枪保持时间（秒）。
    float meleeTimer = 0.0f;  ///< 近战挥击剩余时间（秒）。
    float meleeCooldown = 0.0f; ///< 近战冷却（秒）。
    int meleeCombo = 0;         ///< 当前连招段数（0 直拳 / 1 摆拳 / 2 上勾拳）。
    float meleeChainTimer = 0.0f; ///< 连招连接窗口剩余时间（秒）。
    WeaponSlot slot = WeaponSlot::PISTOL; ///< 当前武器槽。
    bool reloading = false;
    bool usingMedkit = false;
    bool moving = false;
    bool running = false;
    bool aiming = true;
};

/**
 * @brief 敌人状态。
 */
struct Enemy {
    EnemyType type = EnemyType::SCAVENGER;
    CharacterId character = CharacterId::SCAVENGER;
    Vec3 position;
    float yaw = 0.0f;
    float hp = 45.0f;
    float maxHp = 45.0f;
    float speed = 2.1f;
    float radius = 0.3f;
    float shootTimer = 0.0f;
    float hitFlash = 0.0f;
    float walkPhase = 0.0f;
    float walkAmp = 0.0f;
    float time = 0.0f;
    float deathTimer = 0.0f;
    float muzzleTimer = 0.0f;
    float aimPitch = 0.0f;
    float meleeTimer = 0.0f;     ///< 近战挥击剩余时间（秒）。
    float meleeCooldown = 0.0f;  ///< 近战冷却（秒）。
    int burst = 0;               ///< 剩余连发次数（特工三连点射）。
    float repositionTimer = 0.0f;///< 换位/撤退剩余时间（秒）。
    bool melee = false;          ///< 是否为近战单位。
    bool meleeHit = false;       ///< 本次挥击是否已结算伤害。
    bool alerted = false;
    bool dead = false;
    bool moving = false;
    bool aiming = false;
};

/**
 * @brief 子弹。
 */
struct Bullet {
    Vec3 position;
    Vec3 direction{0.0f, 0.0f, 1.0f};
    float speed = PLAYER_BULLET_SPEED;
    float damage = 0.0f;
    float life = 0.0f;
    float radius = 0.03f;   ///< 碰撞用半径，让子弹更容易被细小障碍拦住。
    bool hostile = false;
    bool active = true;
};

/**
 * @brief 粒子。
 */
struct Particle {
    Vec3 position;
    Vec3 velocity;
    float life = 0.0f;
    float maxLife = 0.0f;
    float size = 0.05f;
    Color color;
    bool additive = false;
};

/**
 * @brief 掉落物类型。
 */
enum class PickupType : std::uint8_t {
    AMMO = 0,
    MEDKIT,
    MONEY,
    PART
};

/**
 * @brief 掉落物。
 */
struct Pickup {
    PickupType type = PickupType::AMMO;
    Vec3 position;
    int amount = 0;
    float bob = 0.0f;
    bool active = true;
};

/**
 * @brief 界面提示。
 */
struct Toast {
    std::string text;
    float remaining = 0.0f;
    Color color;
};

/**
 * @brief 雨滴（屏幕空间）。
 */
struct RainDrop {
    float x = 0.0f;
    float y = 0.0f;
    float speed = 0.0f;
    float length = 0.0f;
    float alpha = 0.0f;
};

/**
 * @brief 商店商品索引。
 */
enum class ShopItem : std::uint8_t {
    AMMO = 0,
    MEDKIT,
    ENERGY,
    JACK,
    COUNT
};

/**
 * @brief 商店界面状态。
 */
struct ShopState {
    int selected = 0;
    int purchaseCount = 0;
    bool browseOnly = false;
    std::string message;
    float messageTimer = 0.0f;
};

/**
 * @brief 摄像机运行时状态（支持区域平滑切换）。
 */
struct CameraRuntime {
    CameraPose current;
    CameraPose target;
    float blend = 1.0f;
    int zoneIndex = -1;
    float shakeTime = 0.0f;
    float shakeDuration = 0.0f;
    float shakeIntensity = 0.0f;
    Vec3 shakeOffset;
    Mat4 view;
    Mat4 projection;
    Mat4 viewProjection;
};

} // namespace fc

#endif // __GAME_TYPES_HPP__
