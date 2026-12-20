#pragma once
// The people around campus. Each Pedestrian has a name, a job, a personality
// and a routine. Some follow a fixed route (players, guards, staff); the rest
// decide for themselves: stroll, sit on a free bench, chat with a friend, wait
// for the bus, go inside and come out again. You can talk to all of them and
// ask them to walk with you. Crowd owns them and hands out places to go.
#include "actors/NPC.h"
#include "areas/Area.h"
#include "areas/NavGrid.h"

#include <memory>
#include <random>
#include <string>
#include <vector>

enum class Trait { Friendly, Shy, Joker, Studious, Sporty, Grumpy };

class Pedestrian : public NPC {
public:
    struct Topic {              // one question you can ask, with its answer
        std::string question;
        std::string answer;
        std::string key;        // fact remembered in the journal (optional)
        std::string journal;
        bool needsLoop2 = false;   // only offered once you have been through a reset
    };
    struct Persona {            // who they are and what they talk about
        std::string role;
        std::string greeting;
        std::vector<Topic> topics;
    };
    enum Activity { Walk, Idle, Phone, Greet, Sit, Inside, Wait, Partner, Follow, Teach };

    // What to do next: walk along 'path', then do 'then' for a while.
    struct Plan {
        std::vector<Vector3> path;
        Activity then = Idle;
        float seconds = 4.0f;
        float yawDeg = 0.0f;
        int seat = -1;
        Vector3 place{};        // exact spot for sitting
    };

    Pedestrian(std::string name, const Persona& persona, const Appearance& look, std::vector<Vector3> route, float speed,
               float yawDeg, Trait trait, bool free, const TextureBank& textures, unsigned seed);

    void CollectColliders(std::vector<BoundingBox>& out) const override;
    void Update(float dt) override;
    bool CanTalk() const override { return visible_ && activity_ != Inside; }
    void OnLoopFlag(const std::string& flag) override;

    // Something landed nearby (or hit them): jump, back away, then carry on.
    void React(Vector3 from, bool hit);
    void Dodge(Vector3 direction);                 // get out of a vehicle's way
    bool Reacting() const { return surprise_ > 0.0f; }
    bool Dodging() const { return dodge_ > 0.0f; }
    void Speak(float seconds) { speakFor_ = seconds; }
    void Say(const std::string& text, float seconds = 3.0f);   // a speech bubble
    const std::string& Bubble() const { return bubble_; }
    bool HasBubble() const { return bubbleTime_ > 0.0f; }
    void PrepareTalk() { BuildDialogue(); }        // fresh lines for a new conversation

    Trait Personality() const { return trait_; }
    const char* PersonalityName() const;
    const char* LineWhen(const char* what);        // "hit", "near", "car", "pass"
    bool Free() const { return free_; }
    int SeatTaken() const { return seat_; }
    int Doing() const { return activity_; }
    bool Following() const { return following_; }
    void SetFollowPath(std::vector<Vector3> path, bool hurry);
    bool ReadyForPlan() const;
    void Begin(const Plan& plan);
    void SetPartner(Vector3 where, float seconds); // stand and talk to somebody there
    void SetPartnerPoint(Vector3 where) { partner_ = where; }
    void StartTeaching() { StartActivity(Teach, 6.0f); }
    void Nudge(Vector3 by) { position_.x += by.x; position_.z += by.z; }
    void SetGround(float y) { position_.y = y; }

protected:
    void Think(float dt) override;

private:
    void BuildDialogue();
    void StartRest();
    bool WalkPath(float dt, float speed, Pose& p);

    const Persona& persona_;
    Trait trait_;
    bool free_;
    std::vector<Vector3> route_;
    size_t next_ = 0;
    std::vector<Vector3> path_;
    size_t pathAt_ = 0;
    Plan plan_;
    bool travelling_ = false;
    bool following_ = false;
    bool hurry_ = false;
    int seat_ = -1;
    float speed_;
    bool greeted_ = false;
    float faceYaw_;
    float surprise_ = 0.0f;
    float stepBack_ = 0.0f;
    float dodge_ = 0.0f;
    Vector3 dodgeDir_{};
    float speakFor_ = 0.0f;
    Vector3 scare_{};
    Vector3 partner_{};
    std::string bubble_;
    float bubbleTime_ = 0.0f;
};

// Which kind of person to build.
enum class Kind { Student, Cricketer, Groundskeeper, Basketballer, Footballer, Staff, Janitor, Guard, Driver, Elder,
                  Teacher, Librarian, CanteenStaff };

class Crowd {
public:
    explicit Crowd(const TextureBank& textures) : textures_(textures) {}

    void Enter(int area, const Area* place);        // the people of that area (nullptr = nobody)
    void Update(float dt, Vector3 playerEye);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;
    void CollectColliders(std::vector<BoundingBox>& out) const;

    // The world they live in.
    void SetObstacles(const std::vector<BoundingBox>& solid);   // rebuild the walking map
    void SetNight(float night) { night_ = night; }
    void SetPlayerSeat(int seat) { playerSeat_ = seat; }
    void SetPlayerBusy(bool busy) { playerBusy_ = busy; }       // driving: nobody can follow
    // A match starts (or ends): players and friends who take part leave the crowd.
    void ClearField(const BoundingBox& field, bool playing);
    bool SeatTaken(int seat) const;
    const NavGrid& Nav() const { return nav_; }

    // Third person: the closest person in front of someone standing at 'feet'.
    NPC* InFront(Vector3 feet, Vector3 forward, float maxDistance);
    const std::vector<std::unique_ptr<NPC>>& All() const { return people_; }
    const std::vector<Pedestrian*>& Walkers() const { return walkers_; }

private:
    Pedestrian& Create(Kind kind, std::vector<Vector3> route, float speed, float yawDeg, bool free);
    void Add(Kind kind, std::vector<Vector3> route, float speed = 1.0f, float yawDeg = 0.0f);
    void AddFree(Kind kind, int count);
    void GivePlan(Pedestrian& p);
    void PairUp();
    void UpdateFollowers(float dt);
    float Rand(float lo, float hi);

    const TextureBank& textures_;
    const Area* place_ = nullptr;
    NavGrid nav_;
    std::vector<std::unique_ptr<NPC>> people_;
    std::vector<Pedestrian*> walkers_;      // the same people, as Pedestrians
    std::vector<SitSpot> seats_;
    std::vector<NpcSpot> spots_;
    int men_ = 0, women_ = 0, staff_ = 0, faculty_ = 0;   // next name on each list
    int counter_ = 0;
    int playerSeat_ = -1;
    bool playerBusy_ = false;
    float night_ = 0.0f;
    float pairTimer_ = 2.0f, chatTimer_ = 0.0f, followTimer_ = 0.0f, passTimer_ = 3.0f;
    int chatLine_ = 0, chatTopic_ = 0;
    Pedestrian* chatA_ = nullptr;
    Pedestrian* chatB_ = nullptr;
    float chatLeft_ = 0.0f;
    Vector3 playerEye_{0, -100, 0};
    std::mt19937 rng_{99};
};
