#pragma once
// Character abilities. Ability is abstract; every concrete ability overrides
// Use(). Each playable student owns three of them (keys Z / X / C).
#include "gameplay/World.h"

#include <memory>
#include <string>
#include <vector>

class NPC;

class Ability {
public:
    Ability(std::string name, std::string description, float cooldownSeconds)
        : name_(std::move(name)), description_(std::move(description)), cooldown_(cooldownSeconds) {}
    virtual ~Ability() = default;

    // Template method: checks the cooldown, then lets the subclass act.
    bool TryUse(World& world, NPC& user)
    {
        if (left_ > 0.0f) {
            world.Toast(name_ + " is not ready yet.");
            return false;
        }
        if (!Use(world, user)) return false;
        left_ = cooldown_;
        return true;
    }
    void Tick(float dt) { left_ = left_ - dt < 0.0f ? 0.0f : left_ - dt; }
    void ResetCooldown() { left_ = 0.0f; }

    const std::string& Name() const { return name_; }
    const std::string& Description() const { return description_; }
    float CooldownFraction() const { return cooldown_ > 0.0f ? left_ / cooldown_ : 0.0f; }

protected:
    virtual bool Use(World& world, NPC& user) = 0;   // false = could not be used here

private:
    std::string name_;
    std::string description_;
    float cooldown_;
    float left_ = 0.0f;
};

using AbilityList = std::vector<std::unique_ptr<Ability>>;

// Interface for characters you can switch into (the three students).
class Playable {
public:
    virtual ~Playable() = default;
    virtual AbilityList& Abilities() = 0;
    virtual bool CanPossess() const { return true; }
};

// ---- Abdur ------------------------------------------------------------------
class DistractAbility : public Ability {
public:
    DistractAbility() : Ability("Distract", "Interrupt: the professor turns to you for a while", 20.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class ChatterAbility : public Ability {
public:
    ChatterAbility() : Ability("Chatter", "Get the class talking: the noise covers what you do", 25.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class ShoveAbility : public Ability {
public:
    ShoveAbility() : Ability("Shove", "Push the nearest bench across the floor", 4.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

// ---- Fahad ------------------------------------------------------------------
class TeaRunAbility : public Ability {
public:
    TeaRunAbility() : Ability("Tea run", "At the door: step out to the canteen, come back with something", 5.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class SwitchboardAbility : public Ability {
public:
    SwitchboardAbility() : Ability("Switch off", "At the switchboard: lights, fans, projector, AC", 1.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class TimeCheckAbility : public Ability {
public:
    TimeCheckAbility() : Ability("Time check", "Read the exact time from his watch", 2.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

// ---- Sami -------------------------------------------------------------------
class NotesAbility : public Ability {
public:
    NotesAbility() : Ability("Take notes", "Write down what the professor just said", 3.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class DecodeAbility : public Ability {
public:
    DecodeAbility() : Ability("Decode", "Read tiny or faded writing you are looking at", 1.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};

class AskQuestionAbility : public Ability {
public:
    AskQuestionAbility() : Ability("Ask question", "The professor jumps ahead to the next topic", 30.0f) {}
protected:
    bool Use(World& world, NPC& user) override;
};
