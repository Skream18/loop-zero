#pragma once
// Three-a-side volleyball: serve, pass, set, spike; three touches; rotation;
// first to 11 by two points. Practice mode throws you ball after ball.
#include "sports/Sport.h"

class Volleyball : public Sport {
public:
    Volleyball(const TextureBank& t, unsigned seed, bool practice, const std::vector<Recruit>& friends);

    void Update(float dt, const SportInput& in) override;
    void Draw(Renderer& r) const override;
    SportView View() const override;
    SportHud Hud() const override;
    BoundingBox Field() const override { return {{Centre.x - 12, 0, Centre.z - 6.5f}, {Centre.x + 12, 3, Centre.z + 6.5f}}; }
    Vector3 ExitSpot() const override { return {Centre.x, 0, Centre.z - 7.5f}; }

    int Points(int team) const { return points_[team]; }
    int LongestRally() const { return longest_; }
    int Spikes() const { return spikes_; }
    int PracticeHits() const { return hits_; }

    static constexpr Vector3 Centre{-42.0f, 0.0f, 43.0f};
    static constexpr float HalfL = 9.0f, HalfW = 4.5f, NetHigh = 2.3f;
    static constexpr int Target = 11;

private:
    enum class Phase { Serve, Rally, Point };
    static int TeamOf(int i) { return i < 3 ? 0 : 1; }
    static float Side(int team) { return team == 0 ? -1.0f : 1.0f; }    // your half is at -X
    Vector3 Home(int i) const;
    void StartServe(int team);
    void Touch(int i, Vector3 velocity, Sfx sound);
    void PlayBall(int i, bool human, float quality);
    void Spike(int i, Vector3 target, float quality);
    void Assign();
    void Computer(int i, float dt);
    void You(float dt, const SportInput& in);
    void MoveBall(float dt);
    void Point(int team, const std::string& why);

    bool practice_;
    Phase phase_ = Phase::Serve;
    float phaseTime_ = 0.0f;
    int points_[2] = {0, 0};
    int serving_ = 0;                // team
    int turn_[2] = {0, 0};           // rotation
    int touches_ = 0, side_ = 0;     // which team has the ball on its side
    int last_ = -1;                  // player who touched it last
    int assigned_ = -1;              // player who should take it
    Vector3 landing_{};
    float power_ = 0.0f, serveAim_ = 0.0f;
    bool charging_ = false;
    float swing_ = 0.0f;             // you pressed the hit button a moment ago
    int rally_ = 0, longest_ = 0, spikes_ = 0;
    int hits_ = 0, balls_ = 0;
};
