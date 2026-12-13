#pragma once
// The World is a facade: one object that gives abilities, props and puzzles
// access to the systems they need (room, people, journal, loop, chaos...),
// plus a tiny event bus so systems can react to each other without knowing
// each other (Observer pattern).
#include "raylib.h"

#include <string>
#include <vector>

class Classroom;
class Cast;
class Sandbox;
class Journal;
class Hud;
class LoopManager;
class Player;
class Reactions;
class CharacterSwitcher;
class NPC;
class GameMode;
class AudioManager;

enum class EventType {
    PowerChanged, ClueDecoded, ClockBroken, Distraction, Chatter, Shove, Wrestle, Throw, HitPerson,
    BoardWritten, Sleep, TeaRun, AskedQuestion, ChaosPeak, PlaneThroughWall
};

struct GameEvent {
    EventType type;
    std::string id;        // which clue / switch / person
    const NPC* who = nullptr;
};

class EventListener {
public:
    virtual ~EventListener() = default;
    virtual void OnEvent(const GameEvent& e, class World& world) = 0;
};

// 0..100. Wild actions fill it; calm time drains it. Full = the room glitches.
class ChaosMeter {
public:
    void Add(float amount) { value_ = value_ + amount > 100.0f ? 100.0f : value_ + amount; }
    void Update(float dt) { value_ = value_ - dt * 0.6f < 0.0f ? 0.0f : value_ - dt * 0.6f; }
    void Set(float v) { value_ = v; }
    float Value() const { return value_; }
    bool Full() const { return value_ >= 100.0f; }

private:
    float value_ = 0.0f;
};

class World {
public:
    World(Classroom& c, Cast& cast, Sandbox& s, Journal& j, Hud& h, LoopManager& l, Player& p, Reactions& r,
          CharacterSwitcher& sw)
        : classroom(c), cast(cast), sandbox(s), journal(j), hud(h), loop(l), player(p), reactions(r), switcher(sw) {}

    Classroom& classroom;
    Cast& cast;
    Sandbox& sandbox;
    Journal& journal;
    Hud& hud;
    LoopManager& loop;
    Player& player;
    Reactions& reactions;
    CharacterSwitcher& switcher;
    ChaosMeter chaos;

    // Timed effects and requests to the game (read by Game each frame).
    float chatterSeconds = 0.0f;     // class noise covers what you do
    float fadeSeconds = 0.0f;        // black fade (tea run, sleep)
    bool wantSwitchMenu = false;
    bool wantDrawing = false;
    std::string lastLecture;         // last thing the professor said (for Sami's notes)
    float xraySeconds = 0.0f;        // Encapsulation power
    GameMode* mode = nullptr;        // the current game mode (Strategy)
    AudioManager* audio = nullptr;   // sound effects (may be null)

    void AddListener(EventListener* l) { listeners_.push_back(l); }
    void Emit(const GameEvent& e);

    // Shortcuts.
    float Minute() const;
    int Loop() const;
    std::string Time() const;                       // "11:04"
    void Toast(const std::string& text);
    bool Learn(const std::string& key, const std::string& journalText);   // false if already known
    bool Knows(const std::string& key) const;
    Vector3 ActorFeet() const;                      // you, or whoever you control
    Vector3 Eye() const;
    Vector3 Forward() const;
    NPC* Controlled() const;                        // nullptr = you

private:
    std::vector<EventListener*> listeners_;
};
