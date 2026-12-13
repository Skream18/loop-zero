#pragma once
// Short spoken reactions ("barks"): the professor scolding, classmates
// cheering or gossiping. They are subtitles that interrupt the lecture.
#include "gameplay/World.h"
#include "loop/LectureScript.h"

#include <random>
#include <string>

class Reactions : public EventListener {
public:
    Reactions() : rng_(77) {}

    void Say(const std::string& speaker, const std::string& text, float seconds = 3.5f, bool force = false);
    void Update(float dt);
    const ScriptLine* Current() const { return time_ > 0.0f ? &line_ : nullptr; }

    void OnEvent(const GameEvent& e, World& world) override;

private:
    const char* Pick(std::initializer_list<const char*> options);

    ScriptLine line_{};
    float time_ = 0.0f;
    float cooldown_ = 0.0f;
    std::mt19937 rng_;
};
