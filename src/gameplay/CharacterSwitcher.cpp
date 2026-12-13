#include "gameplay/CharacterSwitcher.h"

#include "actors/Cast.h"
#include "actors/NPC.h"
#include "entities/Player.h"
#include "gameplay/Ability.h"
#include "audio/AudioManager.h"
#include "gameplay/World.h"

std::string CharacterSwitcher::Name() const
{
    return npc_ ? npc_->Name() : std::string("You");
}

bool CharacterSwitcher::SwitchTo(int index, World& world)
{
    if (index < 0) {
        Release(world);
        return true;
    }
    NPC* target = world.cast.PlayableNpc(index);
    Playable* playable = world.cast.PlayableAt(index);
    if (!target || !playable) return false;
    if (target == npc_) return true;
    if (!playable->CanPossess()) {
        world.Toast(target->Name() + " isn't here right now.");
        return false;
    }
    if (!npc_) {   // leaving your own body: remember where you stood
        yourFeet_ = world.player.GetFeet();
        yourYaw_ = world.player.GetYawDeg();
    } else {
        npc_->SetPossessed(false);
    }
    npc_ = target;
    playable_ = playable;
    npc_->SetPossessed(true);
    if (world.audio) world.audio->PlayUi(Sfx::FlashRise, 0.35f, 1.8f);
    world.player.Teleport(npc_->GetPosition(), 0.0f);
    world.Toast("You are now " + npc_->Name() + ".");
    return true;
}

void CharacterSwitcher::Release(World& world)
{
    if (!npc_) return;
    npc_->SetPossessed(false);
    npc_ = nullptr;
    playable_ = nullptr;
    world.player.Teleport(yourFeet_, yourYaw_);
    world.Toast("Back in your own seat.");
}

void CharacterSwitcher::Update(float dt, World& world)
{
    // Cooldowns run for everyone, even the ones you are not controlling.
    for (int i = 0; i < 3; ++i) {
        if (Playable* p = world.cast.PlayableAt(i))
            for (auto& a : p->Abilities()) a->Tick(dt);
    }
    // The player's yaw turns right for positive angles, a body's turns left: flip it.
    if (npc_) npc_->DriveTo(world.player.GetFeet(), -world.player.GetYawDeg());
}
