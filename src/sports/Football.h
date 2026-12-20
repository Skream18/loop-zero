#pragma once
// Five-a-side football inside a low fence (the ball bounces back into play),
// and the separate penalty shootout.
#include "sports/Sport.h"

class Football : public Sport {
public:
    Football(const TextureBank& t, unsigned seed, float minutes, const std::vector<Recruit>& friends);

    void Update(float dt, const SportInput& in) override;
    void Draw(Renderer& r) const override;
    SportView View() const override;
    SportHud Hud() const override;
    BoundingBox Field() const override;
    Vector3 ExitSpot() const override { return {Centre.x, 0, Centre.z - HalfW - 2.0f}; }

    int Goals(int team) const { return goals_[team]; }
    int Owner() const { return owner_; }
    int Passes() const { return passes_; }
    int Steals() const { return steals_; }

    static constexpr Vector3 Centre{2.0f, 0.0f, 49.0f};
    static constexpr float HalfL = 22.0f, HalfW = 13.0f, GoalHalf = 2.6f, GoalHigh = 2.2f;

private:
    enum class Phase { Kickoff, Play, Goal };
    static int TeamOf(int i) { return i < 5 ? 0 : 1; }
    static bool Keeper(int i) { return i == 4 || i == 9; }
    static float Side(int team) { return team == 0 ? 1.0f : -1.0f; }   // which way they attack (+X / -X)
    Vector3 GoalOf(int team) const { return {Centre.x - Side(team) * HalfL, 0, Centre.z}; }
    void SetUp(int kickoffTeam);
    void You(float dt, const SportInput& in);
    void Think(int i, float dt);
    void KeeperThink(int i, float dt);
    void Kick(int i, Vector3 velocity);
    void PassTo(int from, int to);
    int BestMate(int from, Vector3 towards) const;
    void MoveBall(float dt);
    float Nearest(int team, Vector3 p, int* who, bool countYou) const;

    Phase phase_ = Phase::Kickoff;
    float phaseTime_ = 0.0f, clock_, length_;
    int goals_[2] = {0, 0};
    int owner_ = -1, kicker_ = -1, lastTeam_ = 0, kickoff_ = 0;
    float kickTime_ = 0.0f, ownTime_ = 0.0f, keeperHold_ = 0.0f;
    float think_[10] = {}, steal_[10] = {};
    float power_ = 0.0f;
    bool charging_ = false, callForIt_ = false;
    float shotYaw_ = 0.0f;
    int passes_ = 0, steals_ = 0;
};

class Penalties : public Sport {
public:
    Penalties(const TextureBank& t, unsigned seed);

    void Update(float dt, const SportInput& in) override;
    void Draw(Renderer& r) const override;
    SportView View() const override;
    SportHud Hud() const override;
    BoundingBox Field() const override { return {{Goal.x - 8, 0, Goal.z - 16}, {Goal.x + 8, 3, Goal.z + 3}}; }
    Vector3 ExitSpot() const override { return {Goal.x, 0, Goal.z - 18.0f}; }

    int Scored(int side) const { return scored_[side]; }
    int Taken(int side) const { return taken_[side]; }

    static constexpr Vector3 Goal{46.0f, 0.0f, 62.0f};     // middle of the goal line; shots go towards +Z
    static constexpr float GoalHalf = 3.0f, GoalHigh = 2.3f, Spot = 10.0f;

private:
    enum class Step { Aim, RunUp, Flight, After };
    void NextKick();
    void Shoot(float x, float y, float speed);
    void Judge();

    Step step_ = Step::Aim;
    float stepTime_ = 0.0f;
    bool yourShot_ = true;
    Vector2 aim_{0.0f, 1.1f};                 // on the goal: x sideways, y up
    float power_ = 0.0f;
    bool charging_ = false;
    Vector2 target_{};                        // where this shot will cross the line
    float shotSpeed_ = 0.0f, arrive_ = 0.0f;
    int dive_ = 0;                            // keeper: -1, 0, 1
    float diveAt_ = 0.0f, diveReach_ = 0.0f;
    bool dived_ = false, judged_ = false;
    int scored_[2] = {0, 0}, taken_[2] = {0, 0};
    std::string marks_[2];
};
