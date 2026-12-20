#include "audio/AudioManager.h"

#include "actors/NPC.h"
#include "audio/Synth.h"
#include "raymath.h"

#include <cmath>

using synth::Buffer;

namespace {

constexpr float Tau = 6.2831853f;
constexpr int RoomChunk = 2048;

// ---------------------------------------------------------- sound recipes
// One "mumble" syllable: a buzzing voice through two vowel formants.
Wave Syllable(float f1, float f2)
{
    Buffer b(0.12f);
    b.Add([](float t) { return synth::Saw(t * 150.0f * (1.0f + 0.03f * std::sin(t * 30.0f))) * 0.6f + synth::Noise() * 0.05f; });
    Buffer a = b, c = b;
    a.BandPass(f1, 4.0f, 1.0f);
    c.BandPass(f2, 6.0f, 0.6f);
    Buffer out(0.12f);
    for (size_t i = 0; i < out.Size(); ++i) out[i] = a[i] + c[i];
    out.Envelope(0.012f, 0.07f);
    out.Normalize(0.8f);
    return out.ToWave();
}

Wave Footstep()
{
    Buffer b(0.13f);
    b.Add([](float t) { return synth::Noise() * std::exp(-t * 45.0f) + std::sin(Tau * 90.0f * t) * std::exp(-t * 30.0f) * 0.8f; });
    b.LowPass(1400.0f);
    b.Normalize(0.7f);
    return b.ToWave();
}

Wave DoorCreak()
{
    Buffer b(1.1f);
    b.Add([](float t) {
        const float f = 180.0f + 120.0f * std::sin(t * 3.0f) + 40.0f * std::sin(t * 17.0f);
        return synth::Saw(t * f) * (0.5f + 0.5f * std::sin(t * 60.0f));
    });
    b.BandPass(900.0f, 3.0f, 1.0f);
    b.Envelope(0.08f, 0.3f);
    b.Normalize(0.5f);
    return b.ToWave();
}

Wave Click()
{
    Buffer b(0.06f);
    b.Add([](float t) { return (synth::Noise() * 0.5f + std::sin(Tau * 2400.0f * t)) * std::exp(-t * 120.0f); });
    b.Normalize(0.7f);
    return b.ToWave();
}

Wave Whoosh()
{
    Buffer b(0.45f);
    b.Add([](float) { return synth::Noise(); });
    b.BandPass(1200.0f, 0.8f, 1.0f);
    b.Add([](float) { return 0.0f; });
    for (size_t i = 0; i < b.Size(); ++i) {
        const float t = b.Time(i) / 0.45f;
        b[i] *= std::sin(t * 3.14159f);
    }
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave Thud()
{
    Buffer b(0.3f);
    b.Add([](float t) { return std::sin(Tau * (110.0f - 60.0f * t) * t) * std::exp(-t * 14.0f) + synth::Noise() * std::exp(-t * 60.0f) * 0.4f; });
    b.LowPass(900.0f);
    b.Normalize(0.9f);
    return b.ToWave();
}

Wave Smash()
{
    Buffer b(1.0f);
    // Glass: bright noise burst plus several ringing partials that decay at different speeds.
    b.Add([](float t) {
        float s = synth::Noise() * std::exp(-t * 18.0f);
        const float partials[5] = {2100.0f, 3300.0f, 4700.0f, 5900.0f, 7400.0f};
        for (int i = 0; i < 5; ++i) s += std::sin(Tau * partials[i] * t) * std::exp(-t * (5.0f + i * 3.0f)) * 0.25f;
        return s;
    });
    b.HighPass(600.0f);
    b.Normalize(0.8f);
    return b.ToWave();
}

Wave MarkerClink()
{
    Buffer b(0.5f);
    b.Add([](float t) {
        float s = 0.0f;
        for (float k : {0.0f, 0.13f, 0.21f})   // a few small bounces
            if (t >= k) s += std::sin(Tau * 1800.0f * (t - k)) * std::exp(-(t - k) * 40.0f) * (1.0f - k * 2.0f);
        return s;
    });
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave FreezeBoom()
{
    Buffer b(2.6f);
    b.Add([](float t) {
        const float f = 55.0f * std::exp(-t * 0.25f);
        return std::sin(Tau * f * t) * 0.8f + std::sin(Tau * f * 1.5f * t) * 0.3f + synth::Noise() * 0.15f * std::exp(-t * 2.0f);
    });
    b.LowPass(500.0f);
    b.Envelope(0.02f, 1.6f);
    b.Normalize(0.9f);
    return b.ToWave();
}

Wave FlashRise()
{
    Buffer b(1.6f);
    b.Add([](float t) {
        const float f = 300.0f + 900.0f * t;
        return std::sin(Tau * f * t) * 0.4f + std::sin(Tau * f * 2.01f * t) * 0.2f + synth::Noise() * 0.25f * t;
    });
    b.Envelope(0.6f, 0.7f);
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave Chime(float base)
{
    Buffer b(1.2f);
    b.Add([base](float t) {
        const float n2 = t > 0.12f ? std::sin(Tau * base * 1.5f * (t - 0.12f)) * std::exp(-(t - 0.12f) * 4.0f) : 0.0f;
        return std::sin(Tau * base * t) * std::exp(-t * 4.0f) + n2 + std::sin(Tau * base * 3.0f * t) * std::exp(-t * 9.0f) * 0.2f;
    });
    b.Normalize(0.55f);
    return b.ToWave();
}

Wave Glitch()
{
    Buffer b(0.9f);
    b.Add([](float t) {
        const float gate = std::sin(t * 90.0f) * std::sin(t * 23.0f) > 0.0f ? 1.0f : 0.15f;
        return (synth::Square(t * (200.0f + 600.0f * std::fabs(std::sin(t * 7.0f)))) * 0.4f + synth::Noise() * 0.6f) * gate;
    });
    b.Envelope(0.01f, 0.2f);
    b.Normalize(0.55f);
    return b.ToWave();
}

Wave Crowd()
{
    Buffer b(2.2f);
    // Many voices: noise shaped by moving vowel formants and bursts of "cheering".
    b.Add([](float t) { return synth::Noise() * (0.6f + 0.4f * std::sin(t * 9.0f) * std::sin(t * 2.3f)); });
    Buffer v = b;
    v.BandPass(700.0f, 1.5f, 1.0f);
    b.BandPass(1700.0f, 2.0f, 0.5f);
    for (size_t i = 0; i < b.Size(); ++i) b[i] += v[i];
    b.Envelope(0.15f, 0.8f);
    b.Normalize(0.55f);
    return b.ToWave();
}

Wave Scrape()
{
    Buffer b(0.6f);
    b.Add([](float t) { return synth::Saw(t * (85.0f + 25.0f * std::sin(t * 40.0f))) * 0.6f + synth::Noise() * 0.5f; });
    b.BandPass(600.0f, 1.2f, 1.0f);
    b.Envelope(0.03f, 0.2f);
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave Paper()
{
    Buffer b(0.35f);
    b.Add([](float t) { return synth::Noise() * (std::sin(t * 70.0f) > 0.2f ? 1.0f : 0.3f); });
    b.HighPass(2000.0f);
    b.Envelope(0.01f, 0.15f);
    b.Normalize(0.4f);
    return b.ToWave();
}

Wave Squeak()
{
    Buffer b(0.18f);
    b.Add([](float t) { return std::sin(Tau * (2600.0f + 400.0f * std::sin(t * 60.0f)) * t) * 0.5f + synth::Noise() * 0.2f; });
    b.Envelope(0.02f, 0.08f);
    b.Normalize(0.25f);
    return b.ToWave();
}

Wave SleepTone()
{
    Buffer b(2.0f);
    b.Add([](float t) { return std::sin(Tau * (440.0f - 180.0f * t) * t) * 0.5f + std::sin(Tau * (660.0f - 260.0f * t) * t) * 0.3f; });
    b.Envelope(0.3f, 1.2f);
    b.Normalize(0.4f);
    return b.ToWave();
}

// A short knock: a noise click plus a ringing tone.
Wave Knock(float tone, float ring, float noise, float length)
{
    Buffer b(length);
    b.Add([=](float t) {
        return synth::Noise() * std::exp(-t * 90.0f) * noise + std::sin(Tau * tone * t) * std::exp(-t * ring) +
               std::sin(Tau * tone * 2.7f * t) * std::exp(-t * ring * 1.6f) * 0.4f;
    });
    b.Normalize(0.8f);
    return b.ToWave();
}

// Two notes at once, like a real car horn.
Wave Horn()
{
    Buffer b(0.55f);
    b.Add([](float t) { return synth::Square(t * 392.0f) * 0.5f + synth::Square(t * 494.0f) * 0.5f; });
    b.LowPass(2200.0f);
    b.Envelope(0.02f, 0.08f);
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave Crash()
{
    Buffer b(0.8f);
    b.Add([](float t) {
        return synth::Noise() * std::exp(-t * 9.0f) + std::sin(Tau * 70.0f * t) * std::exp(-t * 7.0f) * 1.2f +
               std::sin(Tau * 611.0f * t) * std::exp(-t * 11.0f) * 0.3f + std::sin(Tau * 943.0f * t) * std::exp(-t * 14.0f) * 0.2f;
    });
    b.LowPass(3000.0f);
    b.Normalize(0.95f);
    return b.ToWave();
}

Wave Skid()
{
    Buffer b(0.5f);
    b.Add([](float t) { return synth::Noise() * 0.6f + synth::Saw(t * (720.0f + 60.0f * std::sin(t * 50.0f))) * 0.3f; });
    b.BandPass(1300.0f, 2.0f, 1.0f);
    b.Envelope(0.05f, 0.2f);
    b.Normalize(0.5f);
    return b.ToWave();
}

Wave Ratchet()   // the mechanic's wrench
{
    Buffer b(0.9f);
    b.Add([](float t) {
        const float u = std::fmod(t, 0.09f);
        return synth::Noise() * std::exp(-u * 160.0f) + std::sin(Tau * 1800.0f * u) * std::exp(-u * 90.0f) * 0.6f;
    });
    b.Envelope(0.01f, 0.2f);
    b.Normalize(0.6f);
    return b.ToWave();
}

Wave BirdSong()
{
    Buffer b(0.75f);
    b.Add([](float t) {
        float s = 0.0f;
        for (int i = 0; i < 4; ++i) {   // four quick rising notes
            const float u = t - i * 0.17f;
            if (u < 0.0f || u > 0.11f) continue;
            const float f = 2500.0f + 300.0f * (i % 2) + 9000.0f * u;
            s += std::sin(Tau * f * u) * std::sin(u / 0.11f * 3.14159f);
        }
        return s;
    });
    b.Normalize(0.5f);
    return b.ToWave();
}

Wave InsectTrill()
{
    Buffer b(0.6f);
    b.Add([](float t) { return std::sin(Tau * 4300.0f * t) * (std::sin(Tau * 28.0f * t) > 0.0f ? 1.0f : 0.0f); });
    b.Envelope(0.05f, 0.15f);
    b.Normalize(0.35f);
    return b.ToWave();
}

// Each character's voice: pitch and how fast they talk.
struct VoiceStyle { float pitch; float rate; };
VoiceStyle StyleFor(const std::string& who)
{
    if (who == "The Professor") return {0.78f, 0.15f};   // deep, measured
    if (who == "Abdur Rehman") return {1.18f, 0.095f};   // high, fast, excitable
    if (who == "Fahad Ahmed") return {0.9f, 0.16f};      // calm, unhurried
    if (who == "Sami Munir") return {1.04f, 0.12f};
    if (who == "???") return {0.55f, 0.2f};
    // Anyone else (the people around campus): a pitch and pace from their name.
    unsigned h = 2166136261u;
    for (char c : who) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    return {0.82f + 0.36f * static_cast<float>(h % 100) / 100.0f, 0.10f + 0.07f * static_cast<float>((h / 100) % 100) / 100.0f};
}

} // namespace

AudioManager::AudioManager()
{
    if (!IsAudioDeviceReady()) return;
    ready_ = true;
    auto L = [this](Sfx s, Wave w, int n) { Load(sfx_[static_cast<int>(s)], w, n); };
    L(Sfx::Footstep, Footstep(), 6);
    L(Sfx::DoorCreak, DoorCreak(), 2);
    L(Sfx::SwitchClick, Click(), 3);
    L(Sfx::Whoosh, Whoosh(), 3);
    L(Sfx::Thud, Thud(), 4);
    L(Sfx::Smash, Smash(), 2);
    L(Sfx::MarkerClink, MarkerClink(), 2);
    L(Sfx::FreezeBoom, FreezeBoom(), 1);
    L(Sfx::FlashRise, FlashRise(), 1);
    L(Sfx::Chime, Chime(880.0f), 3);
    L(Sfx::PowerUp, Chime(523.0f), 2);
    L(Sfx::Glitch, Glitch(), 2);
    L(Sfx::Crowd, Crowd(), 2);
    L(Sfx::Scrape, Scrape(), 2);
    L(Sfx::Paper, Paper(), 3);
    L(Sfx::Squeak, Squeak(), 4);
    L(Sfx::Sleep, SleepTone(), 1);
    L(Sfx::UiClick, Click(), 3);
    L(Sfx::StoneHit, Knock(430.0f, 45.0f, 1.0f, 0.16f), 4);
    L(Sfx::BottleHit, Knock(760.0f, 30.0f, 0.5f, 0.18f), 3);
    L(Sfx::CanHit, Knock(1250.0f, 16.0f, 0.5f, 0.35f), 3);
    L(Sfx::BallBounce, Knock(190.0f, 24.0f, 0.25f, 0.2f), 4);
    L(Sfx::Pickup, Paper(), 2);
    L(Sfx::Bird, BirdSong(), 4);
    L(Sfx::Horn, Horn(), 2);
    L(Sfx::Crash, Crash(), 3);
    L(Sfx::VehicleDoor, Knock(120.0f, 22.0f, 0.8f, 0.25f), 2);
    L(Sfx::Skid, Skid(), 2);
    L(Sfx::Repair, Ratchet(), 1);
    L(Sfx::Sip, Knock(300.0f, 9.0f, 0.15f, 0.3f), 2);
    L(Sfx::Coins, Knock(2600.0f, 12.0f, 0.2f, 0.4f), 2);
    L(Sfx::Insect, InsectTrill(), 4);
    const float formants[5][2] = {{800, 1200}, {500, 1900}, {320, 2300}, {500, 900}, {350, 800}};
    for (int i = 0; i < 5; ++i) Load(syllables_[i], Syllable(formants[i][0], formants[i][1]), 6);

    SetAudioStreamBufferSizeDefault(RoomChunk);
    room_ = LoadAudioStream(synth::SampleRate, 16, 1);
    PlayAudioStream(room_);
}

AudioManager::~AudioManager()
{
    if (!ready_) return;
    UnloadAudioStream(room_);
    auto unload = [](Pool& p) {
        for (Sound& a : p.aliases) UnloadSoundAlias(a);
        UnloadSound(p.source);
    };
    for (Pool& p : sfx_) unload(p);
    for (Pool& p : syllables_) unload(p);
}

void AudioManager::Load(Pool& pool, Wave wave, int copies)
{
    pool.source = LoadSoundFromWave(wave);
    UnloadWave(wave);
    for (int i = 0; i < copies; ++i) pool.aliases.push_back(LoadSoundAlias(pool.source));
}

float AudioManager::Rand(float lo, float hi)
{
    return std::uniform_real_distribution<float>(lo, hi)(rng_);
}

void AudioManager::PlayFrom(Pool& pool, Vector3 at, float volume, float pitch, bool spatial)
{
    if (!ready_ || pool.aliases.empty()) return;
    Sound& s = pool.Take();
    float pan = 0.5f;
    if (spatial) {
        const Vector3 to = Vector3Subtract(at, eye_);
        const float d = Vector3Length(to);
        volume *= 1.0f / (1.0f + 0.12f * d * d);     // quieter with distance
        const Vector3 right = Vector3Normalize(Vector3CrossProduct(forward_, {0, 1, 0}));
        const float side = d > 0.01f ? Vector3DotProduct(right, Vector3Scale(to, 1.0f / d)) : 0.0f;
        pan = 0.5f - 0.4f * side;                     // raylib: 1 = left, 0 = right
    }
    SetSoundVolume(s, Clamp(volume * sfxVolume_, 0.0f, 1.0f));
    SetSoundPitch(s, pitch);
    SetSoundPan(s, pan);
    PlaySound(s);
}

void AudioManager::Play(Sfx sfx, Vector3 at, float volume, float pitch)
{
    PlayFrom(sfx_[static_cast<int>(sfx)], at, volume, pitch, true);
}

void AudioManager::PlayUi(Sfx sfx, float volume, float pitch)
{
    PlayFrom(sfx_[static_cast<int>(sfx)], eye_, volume, pitch, false);
}

void AudioManager::Voice(const std::string& who, Vector3 at, float dt, float volume)
{
    float& timer = voiceTimers_[who];
    timer -= dt;
    if (timer > 0.0f) return;
    const VoiceStyle v = StyleFor(who);
    timer = v.rate * Rand(0.75f, 1.35f);
    if (Rand(0, 1) < 0.12f) timer += 0.18f;           // little pauses between "words"
    const int vowel = static_cast<int>(Rand(0, 4.999f));
    PlayFrom(syllables_[vowel], at, 0.55f * volume, v.pitch * Rand(0.9f, 1.12f), true);
}

void AudioManager::UpdateAmbience(float fanLevel, bool acOn, bool horror, bool frozen)
{
    if (!ready_) return;
    while (IsAudioStreamProcessed(room_)) {
        short buf[RoomChunk];
        for (int i = 0; i < RoomChunk; ++i) {
            const float dt = 1.0f / synth::SampleRate;
            float s = 0.0f;
            // Fan: soft filtered whoosh that pulses with the blades.
            roomNoise_ += 0.02f * (synth::Noise() - roomNoise_);
            roomPhase_[0] += dt * 2.6f;
            s += roomNoise_ * fanLevel * (0.8f + 0.2f * std::sin(roomPhase_[0] * Tau)) * 1.6f;
            // AC: mains hum and its harmonic.
            roomPhase_[1] += dt * 50.0f;
            if (acOn) s += (std::sin(roomPhase_[1] * Tau) * 0.012f + std::sin(roomPhase_[1] * 2.0f * Tau) * 0.006f);
            // Horror: a slow, uneasy drone.
            roomPhase_[2] += dt * 41.0f;
            roomPhase_[3] += dt * 0.13f;
            if (horror) s += std::sin(roomPhase_[2] * Tau) * 0.05f * (0.6f + 0.4f * std::sin(roomPhase_[3] * Tau));
            if (frozen) s *= 0.15f;                     // time stops: the room goes quiet
            buf[i] = static_cast<short>(Clamp(s * ambientVolume_, -1.0f, 1.0f) * 32000.0f);
        }
        for (float& p : roomPhase_) p -= std::floor(p);
        UpdateAudioStream(room_, buf, RoomChunk);
    }
}

// A pulsing low tone whose speed follows the engine.
float AudioManager::EngineSample()
{
    engineLevel_ += (engineWant_ - engineLevel_) * 0.0004f;
    if (engineLevel_ < 0.002f) return 0.0f;
    const float want = engineHeavy_ ? 22.0f + 48.0f * engineRpm_ : 30.0f + 95.0f * engineRpm_;
    engineHz_ += (want - engineHz_) * 0.0006f;
    enginePhase_ += engineHz_ / synth::SampleRate;
    enginePhase_ -= std::floor(enginePhase_);
    engineNoise_ += 0.12f * (synth::Noise() - engineNoise_);
    const float p = enginePhase_ * Tau;
    const float tone = std::sin(p) * 0.5f + std::sin(p * 2.0f + 0.4f) * 0.35f + std::sin(p * 3.0f) * 0.18f + std::sin(p * 0.5f) * 0.25f;
    return (tone * (0.75f + 0.25f * engineLoad_) + engineNoise_ * (0.35f + 0.5f * engineLoad_)) * 0.22f * engineLevel_;
}

void AudioManager::UpdateOutdoors(float dt, float night)
{
    if (!ready_) return;
    while (IsAudioStreamProcessed(room_)) {
        short buf[RoomChunk];
        for (int i = 0; i < RoomChunk; ++i) {
            wind_ += 0.035f * (synth::Noise() - wind_);          // airy noise
            rumble_ += 0.006f * (synth::Noise() - rumble_);      // far-away engines
            gust_ += 0.11f / synth::SampleRate;
            gust_ -= std::floor(gust_);
            const float gusts = 0.5f + 0.35f * std::sin(gust_ * Tau) + 0.15f * std::sin(gust_ * 3.0f * Tau);
            const float s = wind_ * 0.5f * gusts + rumble_ * 1.1f * (1.0f - 0.6f * night);
            buf[i] = static_cast<short>(Clamp(s * ambientVolume_ + EngineSample() * sfxVolume_, -1.0f, 1.0f) * 32000.0f);
        }
        UpdateAudioStream(room_, buf, RoomChunk);
    }
    // Somewhere around you, never right on top of you.
    auto around = [this](float nearest, float farthest, float height) {
        const float a = Rand(0.0f, Tau), d = Rand(nearest, farthest);
        return Vector3{eye_.x + std::cos(a) * d, eye_.y + height, eye_.z + std::sin(a) * d};
    };
    birdTimer_ -= dt;
    if (birdTimer_ <= 0.0f) {
        birdTimer_ = Rand(1.5f, 6.0f);
        if (night < 0.5f) Play(Sfx::Bird, around(3.0f, 8.0f, 2.5f), 0.9f * ambientVolume_, Rand(0.8f, 1.25f));
    }
    insectTimer_ -= dt;
    if (insectTimer_ <= 0.0f) {
        insectTimer_ = Rand(0.5f, 1.4f);
        if (night > 0.5f) Play(Sfx::Insect, around(2.5f, 7.0f, -1.2f), 0.7f * ambientVolume_, Rand(0.92f, 1.08f));
    }
}

// ------------------------------------------------------------ game events
void AudioManager::OnEvent(const GameEvent& e, World& w)
{
    const Vector3 at = e.who ? e.who->HeadPosition() : w.Eye();
    switch (e.type) {
    case EventType::Throw:          PlayUi(Sfx::Whoosh, 0.7f, Rand(0.9f, 1.1f)); break;
    case EventType::HitPerson:      Play(Sfx::Thud, at, 1.0f); break;
    case EventType::ClockBroken:    Play(Sfx::Smash, {4.55f, 2.52f, -4.7f}, 1.0f); break;
    case EventType::PowerChanged:   PlayUi(Sfx::SwitchClick, 0.9f); break;
    case EventType::Shove:          Play(Sfx::Scrape, w.Eye(), 1.0f, Rand(0.9f, 1.1f)); break;
    case EventType::Wrestle:        Play(Sfx::Crowd, at, 1.0f); Play(Sfx::Thud, at, 0.9f, 0.8f); break;
    case EventType::Chatter:        Play(Sfx::Crowd, at, 0.6f, 0.9f); break;
    case EventType::ClueDecoded:    PlayUi(Sfx::Chime, 0.8f, 1.2f); break;
    case EventType::Sleep:          PlayUi(Sfx::Sleep, 0.8f); break;
    case EventType::TeaRun:         Play(Sfx::DoorCreak, {6.0f, 1.0f, 3.4f}, 0.9f); break;
    case EventType::ChaosPeak:      PlayUi(Sfx::Glitch, 0.9f); break;
    case EventType::PlaneThroughWall: PlayUi(Sfx::FlashRise, 0.6f, 1.5f); break;
    case EventType::BoardWritten:   PlayUi(Sfx::Squeak, 0.5f); break;
    case EventType::Distraction:
    case EventType::AskedQuestion:  break;
    }
}

void AudioManager::OnMarkerDropped(int)
{
    Play(Sfx::MarkerClink, {3.1f, 0.2f, -4.0f}, 1.0f);
}

void AudioManager::OnFreeze(int)
{
    PlayUi(Sfx::FreezeBoom, 1.0f);
}

void AudioManager::OnLoopReset(int)
{
    PlayUi(Sfx::FlashRise, 0.8f);
}
