#pragma once
// Moves "you" between your own body and Abdur, Fahad or Sami.
// While you control a student, the camera is their eyes and they walk
// where you walk. When you leave, they go back to their seat.
#include "raylib.h"

#include <string>

class NPC;
class Playable;
class World;

class CharacterSwitcher {
public:
    // index: 0 Abdur, 1 Fahad, 2 Sami, -1 yourself.
    bool SwitchTo(int index, World& world);
    void Release(World& world);
    void Forget() { npc_ = nullptr; playable_ = nullptr; }   // the cast was rebuilt
    void Update(float dt, World& world);                       // drives the body, ticks cooldowns

    NPC* Current() const { return npc_; }
    Playable* CurrentPlayable() const { return playable_; }
    std::string Name() const;

private:
    NPC* npc_ = nullptr;
    Playable* playable_ = nullptr;
    Vector3 yourFeet_{};
    float yourYaw_ = 0.0f;
};
