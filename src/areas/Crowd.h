#pragma once
// The people who live in each campus area. A Pedestrian is an NPC that walks
// a route, rests (stands, checks a phone, chats), waves when you come near,
// and has its own conversation topics. Crowd builds the right people when you
// enter an area and updates / draws them.
#include "actors/NPC.h"

#include <memory>
#include <string>
#include <vector>

class Pedestrian : public NPC {
public:
    struct Topic {
        std::string question;
        std::string answer;
        std::string key;       // fact remembered in the journal (optional)
        std::string journal;
        bool needsLoop2 = false;   // only offered once you have been through a reset
    };
    struct Persona {
        std::string role;
        std::string greeting;
        std::vector<Topic> topics;
    };

    Pedestrian(std::string name, const Persona& persona, const Appearance& look, std::vector<Vector3> route, float speed,
               float yawDeg, const TextureBank& textures, unsigned seed);

    void CollectColliders(std::vector<BoundingBox>& out) const override;

protected:
    void Think(float dt) override;

private:
    enum Activity { Walk, Idle, Phone, Chat, Greet };
    void BuildDialogue(const Persona& persona);
    void StartRest();

    std::vector<Vector3> route_;
    size_t next_ = 0;
    float speed_;
    bool greeted_ = false;
    float faceYaw_;
};

// Which kind of person to build.
enum class Kind { Student, Cricketer, Groundskeeper, Basketballer, Footballer, Staff, Janitor, Guard, Driver, Elder };

class Crowd {
public:
    explicit Crowd(const TextureBank& textures) : textures_(textures) {}

    void Enter(int area);   // -1 = nobody (the classroom has its own cast)
    void Update(float dt, Vector3 playerEye);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;
    void CollectColliders(std::vector<BoundingBox>& out) const;

    // Whoever you are looking at, and who you can talk to.
    const NPC* LookedAt(const Camera3D& camera, float maxDistance) const;
    NPC* TalkTarget(const Camera3D& camera, float maxDistance);
    const std::vector<std::unique_ptr<NPC>>& All() const { return people_; }

private:
    void Add(Kind kind, std::vector<Vector3> route, float speed = 1.0f, float yawDeg = 0.0f);

    const TextureBank& textures_;
    std::vector<std::unique_ptr<NPC>> people_;
    int counter_ = 0;
};
