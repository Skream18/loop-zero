#include "loop/LoopManager.h"

#include <algorithm>
#include <cmath>

LoopManager::LoopManager(float realSecondsPerMinute, int startLoop) : clock_(realSecondsPerMinute), loop_(startLoop) {}

void LoopManager::Enter(Phase phase)
{
    phase_ = phase;
    phaseTime_ = 0.0f;
}

void LoopManager::Update(float dt, float timeSpeed)
{
    phaseTime_ += dt;
    switch (phase_) {
    case Phase::Running:
        if (!paused_) clock_.Advance(dt, timeSpeed);
        if (clock_.Finished()) {
            Enter(Phase::Dropping);
            for (LoopListener* l : listeners_) l->OnMarkerDropped(loop_);
        }
        break;
    case Phase::Dropping:
        if (phaseTime_ >= DropSeconds) {
            Enter(Phase::Frozen);
            for (LoopListener* l : listeners_) l->OnFreeze(loop_);
        }
        break;
    case Phase::Frozen:
        if (phaseTime_ >= FrozenSeconds) {
            Enter(Phase::Flash);
            resetDone_ = false;
        }
        break;
    case Phase::Flash:
        // Reset at the brightest moment, so the jump is hidden.
        if (!resetDone_ && phaseTime_ >= FlashSeconds * 0.4f) {
            resetDone_ = true;
            ++loop_;
            clock_.Reset();
            for (LoopListener* l : listeners_) l->OnLoopReset(loop_);
        }
        if (phaseTime_ >= FlashSeconds) Enter(Phase::Running);
        break;
    }
}

float LoopManager::FreezeAmount() const
{
    switch (phase_) {
    case Phase::Frozen: return std::min(1.0f, phaseTime_ / 0.35f);
    case Phase::Flash:  return resetDone_ ? 0.0f : 1.0f;
    default:            return 0.0f;
    }
}

float LoopManager::FlashAmount() const
{
    if (phase_ != Phase::Flash) return 0.0f;
    const float peak = FlashSeconds * 0.4f;
    if (phaseTime_ < peak) return phaseTime_ / peak;
    return std::max(0.0f, 1.0f - (phaseTime_ - peak) / (FlashSeconds - peak));
}
