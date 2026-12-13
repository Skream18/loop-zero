#pragma once
// Lecture powers: understanding a topic of the OOP lecture (hearing it a
// second time, in a later loop) unlocks an ability that bends the room.
// Keys 5 / 6 / 7 / 8. LecturePower is abstract; each power overrides Use().
#include "gameplay/World.h"

#include <memory>
#include <string>
#include <vector>

class LecturePower {
public:
    LecturePower(std::string name, std::string topic, std::string description, int usesPerLoop)
        : name_(std::move(name)), topic_(std::move(topic)), description_(std::move(description)), usesPerLoop_(usesPerLoop) {}
    virtual ~LecturePower() = default;

    bool Unlocked(const World& w) const { return w.Knows("power-" + topic_); }
    bool TryUse(World& w);
    void NewLoop() { used_ = 0; }

    const std::string& Name() const { return name_; }
    const std::string& Topic() const { return topic_; }
    const std::string& Description() const { return description_; }
    int UsesLeft() const { return usesPerLoop_ - used_; }

protected:
    virtual bool Use(World& w) = 0;

private:
    std::string name_, topic_, description_;
    int usesPerLoop_;
    int used_ = 0;
};

// See inside locked things: drawers, pockets, the clock.
class EncapsulationPower : public LecturePower {
public:
    EncapsulationPower() : LecturePower("Encapsulation", "encapsulation", "See inside locked things for 10 seconds", 3) {}
protected:
    bool Use(World& w) override;
};

// Copy what an NPC knows: learn what they are holding on to.
class InheritancePower : public LecturePower {
public:
    InheritancePower() : LecturePower("Inheritance", "inheritance", "Copy the knowledge of the person you look at", 2) {}
protected:
    bool Use(World& w) override;
};

// Make one object behave differently: clock, projector or fan.
class PolymorphismPower : public LecturePower {
public:
    PolymorphismPower() : LecturePower("Polymorphism", "polymorphism", "Make the clock, projector or fan behave differently", 2) {}
protected:
    bool Use(World& w) override;
};

// Keep the object in your hand through the reset.
class ConstructorPower : public LecturePower {
public:
    ConstructorPower() : LecturePower("Constructor", "constructor", "Keep the object in your hand through the next reset", 1) {}
protected:
    bool Use(World& w) override;
};

class PowerSet {
public:
    PowerSet();
    void NewLoop();
    std::vector<std::unique_ptr<LecturePower>>& All() { return powers_; }
    const std::vector<std::unique_ptr<LecturePower>>& All() const { return powers_; }

    // When a lecture line plays, see if it teaches a topic you now understand.
    void HearLecture(const std::string& line, World& w);

private:
    std::vector<std::unique_ptr<LecturePower>> powers_;
};

// What each character is secretly holding on to (their "reference").
std::string SecretOf(const std::string& npcName);
