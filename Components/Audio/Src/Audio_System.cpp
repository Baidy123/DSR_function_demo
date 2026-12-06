#include "Audio_System.hpp"

#include "Shared_Log.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace fc {

namespace {

constexpr float PI = 3.14159265358979323846f;

float ClampF(float value, float lo, float hi)
{
    return value < lo ? lo : (value > hi ? hi : value);
}

float Sine(float frequency, float time)
{
    return std::sin(2.0f * PI * frequency * time);
}

float Square(float frequency, float time)
{
    return Sine(frequency, time) >= 0.0f ? 1.0f : -1.0f;
}

float Triangle(float frequency, float time)
{
    const float phase = frequency * time;
    const float f = phase - std::floor(phase);
    return 4.0f * std::fabs(f - 0.5f) - 1.0f;
}

float HashNoise(float time)
{
    const float x = std::sin(time * 12345.678f) * 43758.5453f;
    return (x - std::floor(x)) * 2.0f - 1.0f;
}

float VoiceDuration(SfxId id)
{
    switch (id) {
    case SfxId::SHOOT: return 0.20f;
    case SfxId::HIT: return 0.12f;
    case SfxId::PICKUP: return 0.28f;
    case SfxId::RELOAD: return 0.70f;
    case SfxId::BUY: return 0.30f;
    case SfxId::DENY: return 0.24f;
    case SfxId::DOOR: return 0.45f;
    case SfxId::ALARM: return 0.70f;
    case SfxId::UI: return 0.08f;
    case SfxId::MEDKIT: return 0.35f;
    case SfxId::DEATH: return 1.20f;
    case SfxId::DOOR_OPEN: return 0.55f;
    case SfxId::CURTAIN: return 0.42f;
    case SfxId::ROLLER: return 0.90f;
    default: return 0.20f;
    }
}

} // namespace

AudioSystem::~AudioSystem()
{
    Shutdown();
}

bool AudioSystem::Initialize()
{
    if (m_waveOut != nullptr) {
        return true;
    }

    m_format.wFormatTag = WAVE_FORMAT_PCM;
    m_format.nChannels = CHANNELS;
    m_format.nSamplesPerSec = SAMPLE_RATE;
    m_format.wBitsPerSample = 16;
    m_format.nBlockAlign = static_cast<WORD>(CHANNELS * 2);
    m_format.nAvgBytesPerSec = SAMPLE_RATE * m_format.nBlockAlign;
    m_format.cbSize = 0;

    m_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (m_event == nullptr) {
        LogWarn("Audio: CreateEvent failed, running silent");
        return false;
    }

    const MMRESULT openResult = waveOutOpen(
        &m_waveOut, WAVE_MAPPER, &m_format,
        reinterpret_cast<DWORD_PTR>(m_event), 0, CALLBACK_EVENT);
    if (openResult != MMSYSERR_NOERROR) {
        LogWarn("Audio: waveOutOpen failed (%u), running silent",
                static_cast<unsigned int>(openResult));
        CloseHandle(m_event);
        m_event = nullptr;
        m_waveOut = nullptr;
        return false;
    }

    m_buffers.resize(BUFFER_COUNT);
    for (int i = 0; i < BUFFER_COUNT; ++i) {
        Buffer& buffer = m_buffers[static_cast<size_t>(i)];
        buffer.samples.assign(FRAMES_PER_BUFFER * CHANNELS, 0);
        buffer.header.lpData = reinterpret_cast<LPSTR>(buffer.samples.data());
        buffer.header.dwBufferLength =
            static_cast<DWORD>(buffer.samples.size() * sizeof(std::int16_t));
        buffer.header.dwFlags = 0;
        if (waveOutPrepareHeader(m_waveOut, &buffer.header,
                                 sizeof(WAVEHDR)) != MMSYSERR_NOERROR) {
            LogWarn("Audio: waveOutPrepareHeader failed");
            Shutdown();
            return false;
        }
        RenderBuffer(i);
        if (waveOutWrite(m_waveOut, &buffer.header, sizeof(WAVEHDR)) !=
            MMSYSERR_NOERROR) {
            LogWarn("Audio: waveOutWrite failed");
            Shutdown();
            return false;
        }
    }

    ResetVoices();
    m_running = true;
    m_thread = std::thread(&AudioSystem::MixerThread, this);
    LogInfo("Audio system initialized");
    return true;
}

void AudioSystem::Shutdown()
{
    const bool wasRunning = m_running.exchange(false);
    if (m_event != nullptr) {
        SetEvent(m_event);
    }
    if (m_thread.joinable()) {
        m_thread.join();
    }
    if (m_waveOut != nullptr) {
        waveOutReset(m_waveOut);
        for (Buffer& buffer : m_buffers) {
            waveOutUnprepareHeader(m_waveOut, &buffer.header, sizeof(WAVEHDR));
        }
        waveOutClose(m_waveOut);
        m_waveOut = nullptr;
    }
    if (m_event != nullptr) {
        CloseHandle(m_event);
        m_event = nullptr;
    }
    m_buffers.clear();
    if (wasRunning) {
        LogInfo("Audio system stopped");
    }
}

void AudioSystem::SetMuted(bool muted)
{
    m_muted = muted;
}

void AudioSystem::SetScene(int scene, bool rain)
{
    m_scene = scene;
    m_rain = rain;
}

void AudioSystem::SetCombat(bool combat)
{
    m_combat = combat;
}

void AudioSystem::PlaySfx(SfxId id)
{
    if (m_waveOut == nullptr) {
        return;
    }
    std::lock_guard<std::mutex> lock(m_voiceMutex);
    for (Voice& voice : m_voices) {
        if (!voice.active) {
            voice.active = true;
            voice.id = id;
            voice.time = 0.0f;
            voice.duration = VoiceDuration(id);
            voice.phase = 0.0f;
            return;
        }
    }
}

void AudioSystem::ResetVoices()
{
    std::lock_guard<std::mutex> lock(m_voiceMutex);
    for (Voice& voice : m_voices) {
        voice = Voice();
    }
}

void AudioSystem::MixerThread()
{
    while (m_running.load()) {
        const DWORD result = WaitForSingleObject(m_event, 50);
        if (!m_running.load()) {
            break;
        }
        if (result == WAIT_TIMEOUT && m_waveOut == nullptr) {
            break;
        }
        for (int i = 0; i < static_cast<int>(m_buffers.size()); ++i) {
            Buffer& buffer = m_buffers[static_cast<size_t>(i)];
            if ((buffer.header.dwFlags & WHDR_DONE) != 0) {
                RenderBuffer(i);
                waveOutWrite(m_waveOut, &buffer.header, sizeof(WAVEHDR));
            }
        }
    }
}

float AudioSystem::RenderVoice(const Voice& voice) const
{
    const float t = voice.time;
    const float env = ClampF(1.0f - t / std::max(0.001f, voice.duration), 0.0f, 1.0f);
    switch (voice.id) {
    case SfxId::SHOOT: {
        const float noise = HashNoise(t * 3.0f) * std::exp(-t * 26.0f);
        const float body = Sine(95.0f, t) * std::exp(-t * 16.0f);
        return (noise * 0.55f + body * 0.45f) * 0.55f;
    }
    case SfxId::HIT:
        return HashNoise(t * 4.0f) * std::exp(-t * 38.0f) * 0.45f;
    case SfxId::PICKUP: {
        const float first = Sine(880.0f, t) * (t < 0.10f ? 1.0f : 0.0f);
        const float second = Sine(1320.0f, t) * (t >= 0.10f ? 1.0f : 0.0f);
        return (first + second) * env * 0.28f;
    }
    case SfxId::RELOAD: {
        float clicks = 0.0f;
        const float times[3] = {0.05f, 0.34f, 0.62f};
        for (float clickTime : times) {
            if (t >= clickTime && t < clickTime + 0.05f) {
                clicks += HashNoise((t - clickTime) * 8.0f) *
                          (1.0f - (t - clickTime) / 0.05f);
            }
        }
        return clicks * 0.35f + Sine(140.0f, t) * 0.08f * env;
    }
    case SfxId::BUY:
        return (Sine(660.0f, t) + Sine(990.0f, t)) * env * 0.18f;
    case SfxId::DENY:
        return Square(110.0f, t) * env * 0.16f;
    case SfxId::DOOR:
        return (Sine(70.0f, t) * 0.5f + HashNoise(t * 2.0f) * 0.3f) *
               std::exp(-t * 5.0f) * 0.5f;
    case SfxId::ALARM: {
        const float warble = 620.0f + 90.0f * Sine(4.0f, t);
        return Sine(warble, t) * env * 0.20f;
    }
    case SfxId::UI:
        return Sine(1200.0f, t) * env * 0.12f;
    case SfxId::MEDKIT: {
        const float frequency = 500.0f + 500.0f * (t / std::max(0.001f, voice.duration));
        return Sine(frequency, t) * env * 0.18f;
    }
    case SfxId::DEATH: {
        const float frequency = 220.0f - 150.0f * (t / std::max(0.001f, voice.duration));
        return Sine(frequency, t) * env * 0.30f;
    }
    case SfxId::DOOR_OPEN: {
        // 木门：低频闷响 + 上升的摩擦吱呀。
        const float thump = Sine(88.0f, t) * std::exp(-t * 9.0f) * 0.40f;
        const float creakEnv = std::exp(-t * 2.2f) *
                               (0.55f + 0.45f * Sine(7.0f, t));
        const float creak = HashNoise(t * 11.0f) * creakEnv * 0.28f;
        return thump + creak;
    }
    case SfxId::CURTAIN: {
        // 门帘：一段柔和的布料摩擦，两端渐入渐出。
        const float shape = std::sin(PI * ClampF(t / std::max(0.001f, voice.duration),
                                                 0.0f, 1.0f));
        const float swish = HashNoise(t * 5.5f) * shape * 0.30f;
        return swish + Sine(190.0f, t) * shape * 0.05f;
    }
    case SfxId::ROLLER: {
        // 卷帘门/铁门：几下错开的金属哐当，尾音拖一点。
        const float times[4] = {0.0f, 0.17f, 0.35f, 0.58f};
        float value = 0.0f;
        for (int i = 0; i < 4; ++i) {
            const float local = t - times[i];
            if (local < 0.0f || local > 0.30f) {
                continue;
            }
            const float decay = std::exp(-local * 16.0f);
            value += (Sine(430.0f, local) + Sine(1180.0f, local) * 0.6f) *
                     decay * 0.16f;
        }
        return value;
    }
    default:
        return 0.0f;
    }
}

float AudioSystem::RenderMusic(int scene, bool combat, double absolute,
                              float t) const
{
    float music = 0.0f;

    if (scene == 0) {
        // ---- 酒吧：慢速贝斯 + 慵懒琶音 + 玻璃杯轻响 ----
        const double barLength = 4.0;
        const int chordIndex = static_cast<int>(absolute / barLength) % 4;
        const double roots[4] = {55.0, 49.0, 65.406, 58.270};
        const double root = roots[chordIndex];
        const float beat = static_cast<float>(std::fmod(absolute, 0.62));
        music += Sine(static_cast<float>(root), t) * 0.060f *
                 std::exp(-beat * 4.2f);
        music += Sine(static_cast<float>(root * 1.5), t) * 0.018f *
                 std::exp(-beat * 2.6f);
        const int arpStep = static_cast<int>(absolute / 0.31) % 4;
        const double ratios[4] = {4.0, 5.0, 6.0, 8.0};
        const float arpPhase =
            static_cast<float>(std::fmod(absolute, 0.31) / 0.31);
        music += Triangle(static_cast<float>(root * ratios[arpStep]), t) *
                 0.034f * std::exp(-arpPhase * 3.0f);
        music += (Sine(static_cast<float>(root * 2.0), t) +
                  Sine(static_cast<float>(root * 3.0), t)) * 0.024f;
        // 吧台玻璃杯的一声轻碰，每 7.3 s 一次。
        const float clink = static_cast<float>(std::fmod(absolute, 7.3));
        if (clink < 0.55f) {
            music += (Sine(2650.0f, clink) + Sine(3750.0f, clink) * 0.4f) *
                     std::exp(-clink * 13.0f) * 0.032f;
        }
    } else if (scene == 1) {
        // ---- 街外：更慢更暗，稀疏贝斯 + 远处汽笛 ----
        const double barLength = 6.0;
        const int chordIndex = static_cast<int>(absolute / barLength) % 4;
        const double roots[4] = {43.65, 41.20, 49.00, 38.89};
        const double root = roots[chordIndex];
        const float beat = static_cast<float>(std::fmod(absolute, 0.86));
        music += Sine(static_cast<float>(root), t) * 0.055f *
                 std::exp(-beat * 3.4f);
        music += Sine(static_cast<float>(root * 2.0), t) * 0.016f;
        music += Sine(static_cast<float>(root * 0.5), t) * 0.020f;
        // 每 19 s 一声远处的汽笛扫频。
        const float horn = static_cast<float>(std::fmod(absolute, 19.0));
        if (horn < 1.6f) {
            const float shape = std::sin(PI * horn / 1.6f);
            const float sweep = 180.0f - 40.0f * (horn / 1.6f);
            music += Sine(sweep, horn) * shape * 0.030f;
        }
    } else {
        // ---- 铁港：工业嗡鸣 + 不规则金属撞击 ----
        const double barLength = 5.0;
        const int chordIndex = static_cast<int>(absolute / barLength) % 4;
        const double roots[4] = {41.20, 41.20, 36.71, 43.65};
        const double root = roots[chordIndex];
        // 恒定的低频嗡鸣（机器底噪）。
        music += Sine(41.20f, t) * 0.026f;
        music += Sine(82.40f, t) * 0.012f;
        const float pulse = static_cast<float>(std::fmod(absolute, 0.55));
        music += Sine(static_cast<float>(root), t) * 0.048f *
                 std::exp(-pulse * 5.0f);
        const float hum = static_cast<float>(std::fmod(absolute, 2.2));
        music += Sine(100.0f, hum) * 0.010f * (0.5f + 0.5f * Sine(0.7f, t));
        // 金属碰撞：每 5.3 s 一次，用两个错开的高频泛音。
        const float clang = static_cast<float>(std::fmod(absolute, 5.3));
        if (clang < 1.0f) {
            music += (Sine(660.0f, clang) + Sine(990.0f, clang) * 0.6f +
                      Sine(1520.0f, clang) * 0.3f) *
                     std::exp(-clang * 5.5f) * 0.030f;
        }
    }

    if (combat) {
        // 战斗：所有场景共用一层心跳式底鼓，但速度按场景略作区分。
        const double kickInterval = scene == 2 ? 0.42 : 0.5;
        const float kickPhase =
            static_cast<float>(std::fmod(absolute, kickInterval));
        music += Sine(55.0f, kickPhase) * std::exp(-kickPhase * 16.0f) * 0.13f;
    }
    return music;
}

void AudioSystem::RenderBuffer(int index)
{
    if (index < 0 || index >= static_cast<int>(m_buffers.size())) {
        return;
    }
    Buffer& buffer = m_buffers[static_cast<size_t>(index)];
    const int scene = m_scene.load();
    const bool rain = m_rain.load();
    const bool combat = m_combat.load();
    const bool muted = m_muted.load();
    const float invRate = 1.0f / static_cast<float>(SAMPLE_RATE);

    std::lock_guard<std::mutex> lock(m_voiceMutex);
    for (int frame = 0; frame < FRAMES_PER_BUFFER; ++frame) {
        const double absolute = m_sampleTime + frame * invRate;
        const float t = static_cast<float>(absolute);

        // 每个场景一套独立的和声/节奏/音色，见 RenderMusic。
        float music = RenderMusic(scene, combat, absolute, t);

        const float white = HashNoise(t * 1.7f);
        m_noiseFilter = m_noiseFilter * 0.985f + white * 0.015f;
        m_noiseFilter2 = m_noiseFilter2 * 0.995f + white * 0.005f;
        if (rain && scene != 0) {
            music += m_noiseFilter * 0.07f;
        } else if (scene == 0) {
            music += m_noiseFilter2 * 0.025f;
        }

        float fx = 0.0f;
        for (Voice& voice : m_voices) {
            if (!voice.active) {
                continue;
            }
            fx += RenderVoice(voice);
            voice.time += invRate;
            if (voice.time >= voice.duration) {
                voice.active = false;
            }
        }

        float left = music + fx;
        float right = music + fx;
        left *= 0.95f + 0.05f * Sine(0.31f, t);
        right *= 0.95f - 0.05f * Sine(0.31f, t);
        if (muted) {
            left = 0.0f;
            right = 0.0f;
        }
        left = ClampF(left, -0.95f, 0.95f);
        right = ClampF(right, -0.95f, 0.95f);
        buffer.samples[static_cast<size_t>(frame) * 2 + 0] =
            static_cast<std::int16_t>(left * 32767.0f);
        buffer.samples[static_cast<size_t>(frame) * 2 + 1] =
            static_cast<std::int16_t>(right * 32767.0f);
    }
    m_sampleTime += static_cast<double>(FRAMES_PER_BUFFER) * invRate;
}

} // namespace fc
