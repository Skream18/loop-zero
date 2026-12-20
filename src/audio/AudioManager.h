#pragma once
// All the game's sound. Effects are generated once at start-up (see Synth),
// played in 3D (quieter when far, panned left/right), and triggered by game
// events and the loop. Speech is "mumble": short vowel blips in each
// character's own voice, like many classic games use instead of voice acting.
// The room tone (fans, AC) is streamed continuously so it never clicks.
#include "gameplay/World.h"
#include "loop/LoopListener.h"
#include "raylib.h"

#include <map>
#include <random>
#include <string>
#include <vector>

enum class Sfx {
    Footstep, DoorCreak, SwitchClick, Whoosh, Thud, Smash, MarkerClink, FreezeBoom, FlashRise, Chime, PowerUp,
    Glitch, Crowd, Scrape, Paper, Squeak, Sleep, UiClick,
    StoneHit, BottleHit, CanHit, BallBounce, Pickup, Bird, Insect,
    Horn, Crash, VehicleDoor, Skid, Repair, Sip, Coins, Count
};

class AudioManager : public EventListener, public LoopListener {
public:
    AudioManager();
    ~AudioManager() override;
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    void SetListener(Vector3 eye, Vector3 forward) { eye_ = eye; forward_ = forward; }
    // Room tone: fan whoosh, AC hum, and (in Horror) a low drone.
    void UpdateAmbience(float fanLevel, bool acOn, bool horror, bool frozen);
    // Outdoors: wind and far traffic, birds by day, insects by night.
    void UpdateOutdoors(float dt, float night);
    // The engine of the vehicle you drive: rpm 0..1, load 0..1. level 0 = off.
    void SetEngine(float level, float rpm, float load, bool heavy) { engineWant_ = level; engineRpm_ = rpm; engineLoad_ = load; engineHeavy_ = heavy; }
    void SetVolumes(float sfx, float ambient) { sfxVolume_ = sfx; ambientVolume_ = ambient; }

    // Call every frame while someone is talking: plays their mumble syllables.
    void Voice(const std::string& who, Vector3 at, float dt, float volume = 1.0f);

    void Play(Sfx sfx, Vector3 at, float volume = 1.0f, float pitch = 1.0f);
    void PlayUi(Sfx sfx, float volume = 1.0f, float pitch = 1.0f);

    // EventListener / LoopListener
    void OnEvent(const GameEvent& e, World& world) override;
    void OnMarkerDropped(int loop) override;
    void OnFreeze(int loop) override;
    void OnLoopReset(int newLoop) override;

private:
    struct Pool {                      // several copies so the same sound can overlap
        Sound source{};
        std::vector<Sound> aliases;
        size_t next = 0;
        Sound& Take() { Sound& s = aliases[next]; next = (next + 1) % aliases.size(); return s; }
    };
    void Load(Pool& pool, Wave wave, int copies);
    void PlayFrom(Pool& pool, Vector3 at, float volume, float pitch, bool spatial);
    float Rand(float lo, float hi);

    bool ready_ = false;
    float sfxVolume_ = 1.0f, ambientVolume_ = 1.0f;
    float EngineSample();
    float engineWant_ = 0.0f, engineLevel_ = 0.0f, engineRpm_ = 0.0f, engineHz_ = 20.0f, engineLoad_ = 0.0f, enginePhase_ = 0.0f, engineNoise_ = 0.0f;
    bool engineHeavy_ = false;
    float birdTimer_ = 1.0f, insectTimer_ = 0.5f;
    float wind_ = 0.0f, rumble_ = 0.0f, gust_ = 0.0f;
    Pool sfx_[static_cast<int>(Sfx::Count)];
    Pool syllables_[5];                // a e i o u
    std::map<std::string, float> voiceTimers_;
    AudioStream room_{};
    float roomPhase_[4] = {0, 0, 0, 0};
    float roomNoise_ = 0.0f;
    Vector3 eye_{0, 1.6f, 0};
    Vector3 forward_{0, 0, -1};
    std::mt19937 rng_{99};
};
