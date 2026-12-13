#pragma once
// Everyone in the room. Owns the NPCs and is the only thing Game talks to.
// It listens to the loop: drops the marker at 11:10 and rebuilds everyone
// fresh at 11:00, so every loop starts exactly the same.
#include "actors/NPC.h"
#include "loop/LoopListener.h"

#include <memory>
#include <string>
#include <vector>

class Professor;
class Playable;

class Cast : public LoopListener {
public:
    explicit Cast(const TextureBank& textures);

    // Mode settings (applied when the cast is (re)built).
    void SetHorror(bool horror) { horror_ = horror; }
    void SetImpostor(int index) { impostor_ = index; }
    int Impostor() const { return impostor_; }
    void Rebuild() { Spawn(); }
    class Echo& GetEcho() { return *echo_; }
    // Horror: classmates freeze while you look at them and turn when you don't.
    void UpdateHorror(float dt, Vector3 playerEye, Vector3 forward);

    void Update(float dt, Vector3 playerEye);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;
    void CollectColliders(std::vector<BoundingBox>& out) const;

    // Who is talking right now (from the lecture script). Empty = nobody.
    void SetSpeaker(const std::string& name);
    // Everyone visible, for sound: who is talking, chattering or walking.
    const std::vector<std::unique_ptr<NPC>>& All() const { return npcs_; }
    void SetLoopMinute(float minute);
    float DoorOpen() const;

    Professor& GetProfessor() { return *professor_; }
    void StartChatter(float seconds);
    // The three switchable students: 0 Abdur, 1 Fahad, 2 Sami.
    NPC* PlayableNpc(int index) const;
    Playable* PlayableAt(int index) const;
    // Nearest visible student to a point (not counting 'exclude').
    NPC* NearestStudent(Vector3 point, float maxDistance, const NPC* exclude);

    // Someone close enough to talk to, under the crosshair (or nullptr).
    NPC* TalkTarget(const Camera3D& camera, float maxDistance);

    // The character the player is looking at (for the name tag), or nullptr.
    const NPC* LookedAt(const Camera3D& camera, float maxDistance) const;

    // LoopListener
    void OnMarkerDropped(int loop) override;
    void OnLoopReset(int newLoop) override;

private:
    void Spawn();

    const TextureBank& textures_;
    std::vector<std::unique_ptr<NPC>> npcs_;
    Professor* professor_ = nullptr;
    class FahadAhmed* fahad_ = nullptr;
    NPC* students_[3] = {nullptr, nullptr, nullptr};
    class Echo* echo_ = nullptr;
    bool horror_ = false;
    int impostor_ = -1;
    Playable* playables_[3] = {nullptr, nullptr, nullptr};
};
