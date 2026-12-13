#pragma once
// Runs the loop: counts down to 11:10, drops the marker, freezes the world,
// flashes white and resets to 11:00. Tells every LoopListener what happens.
#include "loop/LoopClock.h"
#include "loop/LoopListener.h"

#include <vector>

class LoopManager {
public:
    enum class Phase { Running, Dropping, Frozen, Flash };

    LoopManager(float realSecondsPerMinute, int startLoop);

    void AddListener(LoopListener* listener) { listeners_.push_back(listener); }
    void Update(float dt, float timeSpeed);
    void StartAt(float minute) { clock_.Reset(minute); }
    void Skip(float minutes) { if (phase_ == Phase::Running) clock_.Skip(minutes); }
    void Extend(float minutes) { clock_.SetLoopLength(clock_.LoopLength() + minutes); }
    void SetLoopLength(float minutes) { clock_.SetLoopLength(minutes); }
    void ForceReset() { if (phase_ == Phase::Running) clock_.Skip(1000.0f), clock_.Advance(10.0f, 1.0f); }
    void SetPaused(bool paused) { paused_ = paused; }   // Chaos Sandbox: time never runs out

    Phase GetPhase() const { return phase_; }
    bool WorldRuns() const { return phase_ == Phase::Running || phase_ == Phase::Dropping; }
    int Loop() const { return loop_; }
    const LoopClock& Clock() const { return clock_; }
    float FreezeAmount() const;   // 0..1, used to drain colour from the screen
    float FlashAmount() const;    // 0..1, white flash

private:
    void Enter(Phase phase);

    static constexpr float DropSeconds = 0.55f;    // marker falls...
    static constexpr float FrozenSeconds = 2.6f;   // ...stops in mid-air...
    static constexpr float FlashSeconds = 1.6f;    // ...and everything goes white

    LoopClock clock_;
    Phase phase_ = Phase::Running;
    float phaseTime_ = 0.0f;
    bool resetDone_ = false;
    bool paused_ = false;
    int loop_;
    std::vector<LoopListener*> listeners_;
};
