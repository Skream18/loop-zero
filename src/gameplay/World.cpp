#include "gameplay/World.h"

#include "entities/Player.h"
#include "gameplay/CharacterSwitcher.h"
#include "loop/Journal.h"
#include "loop/LoopManager.h"
#include "ui/Hud.h"

void World::Emit(const GameEvent& e)
{
    for (EventListener* l : listeners_) l->OnEvent(e, *this);
}

float World::Minute() const { return loop.Clock().Elapsed(); }
int World::Loop() const { return loop.Loop(); }
std::string World::Time() const { return loop.Clock().Text().substr(0, 5); }
void World::Toast(const std::string& text) { hud.Toast(text, 4.0f); }

bool World::Learn(const std::string& key, const std::string& journalText)
{
    return journal.AddOnce(key, Loop(), Time(), journalText);
}

bool World::Knows(const std::string& key) const { return journal.Knows(key); }
Vector3 World::ActorFeet() const { return player.GetFeet(); }
Vector3 World::Eye() const { return player.GetEye(); }
Vector3 World::Forward() const { return player.Forward(); }
NPC* World::Controlled() const { return switcher.Current(); }
