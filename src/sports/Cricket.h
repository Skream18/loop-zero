#pragma once
// Cricket on the real ground: batting with timing and shot choice, bowling
// with line, length and style, fielding, running between the wickets, and a
// full match of two overs a side. Each part can also be practised alone.
#include "sports/Sport.h"

class Cricket : public Sport {
public:
    enum class Mode { Match, Batting, Bowling, Fielding };
    enum class Style { Fast, Swing, OffSpin, LegSpin };
    enum class Shot { None, Straight, Leg, Off, Block };

    Cricket(const TextureBank& t, unsigned seed, Mode mode, const std::vector<Recruit>& friends);

    void Update(float dt, const SportInput& in) override;
    void Draw(Renderer& r) const override;
    SportView View() const override;
    SportHud Hud() const override;
    BoundingBox Field() const override { return {{-32, 0, -32}, {32, 3, 32}}; }
    Vector3 ExitSpot() const override { return {-6, 0, 12}; }

    struct Innings { int runs = 0, wickets = 0, balls = 0, extras = 0, fours = 0, sixes = 0; };
    const Innings& Score(int team) const { return innings_[team]; }
    int Catches() const { return catches_; }
    int Returned() const { return returned_; }
    const std::string& LastWicket() const { return lastWicket_; }

    static constexpr int Overs = 2, Wickets = 5;
    static constexpr float StrikeZ = 5.8f, BowlZ = -9.8f, StumpS = 7.0f, StumpN = -11.0f;   // creases and stumps
    static constexpr float RopeX = 48.0f, RopeZ = 40.0f;

private:
    enum class Phase { Ready, RunUp, Flight, Live, Dead, Break };
    static constexpr int Bowler = 0, Keeper = 1, FirstFielder = 2, Fielders = 7, Striker = 7, NonStriker = 8, Umpire = 9;

    Athlete& P(int i) { return *players_[static_cast<size_t>(i)]; }
    const Athlete& P(int i) const { return *players_[static_cast<size_t>(i)]; }
    bool YouBat() const { return batting_ == 0; }
    void Teams();                          // fresh players for this innings
    void NextBall();
    void Release();
    void Swing(Shot shot, bool loft);
    void Contact();
    void Hit(Shot shot, float error, bool loft);
    void ReachedBat();
    void Live(float dt, const SportInput& in);
    void FieldBall(float dt, const SportInput& in);
    void ThrowIn(int from, bool keeperEnd);
    void Running(float dt, const SportInput& in);
    void StumpsHit(bool keeperEnd);
    void Boundary(int runs);
    void Out(const std::string& how);
    void EndBall(const std::string& text);
    void AfterBall();
    float SecondsToField(int* who) const;
    Vector3 Place(int fielder) const;
    std::string OversText(const Innings& i) const;

    Mode mode_;
    Phase phase_ = Phase::Ready;
    float phaseTime_ = 0.0f;
    int batting_ = 0;                      // 0 = your team
    int inningsNo_ = 0;
    Innings innings_[2];
    std::vector<Recruit> friends_;

    // The delivery.
    Style style_ = Style::Fast;
    Vector2 aim_{0.0f, 2.0f};              // where it pitches (x, z)
    float power_ = 0.0f;
    bool charging_ = false, noBall_ = false, wide_ = false;
    float speed_ = 17.0f, line_ = 0.0f, stumpHeight_ = 0.5f;
    bool pitched_ = false;
    float flight_ = 0.0f, arrive_ = 0.0f;  // time since release, time it reaches the bat

    // The bat.
    bool swung_ = false, judged_ = false, loft_ = false;
    Shot shot_ = Shot::None;
    float swingAt_ = 0.0f;                 // when the bat meets the ball's line

    // After the hit.
    bool bounced_ = false, hitBall_ = false;
    int chaser_ = -1, holder_ = -1, catcher_ = -1;
    float holdTime_ = 0.0f, liveTime_ = 0.0f, catchWindow_ = 0.0f;
    bool thrown_ = false, throwToKeeper_ = true, fireWas_ = false;
    bool running_ = false;
    int runs_ = 0;                         // completed this ball
    bool strikerEnd_ = true;               // true = player 7 is at the batting end
    std::string lastWicket_, ballText_;
    bool isOut_ = false, counted_ = false;
    int practiceBall_ = 0, catches_ = 0, returned_ = 0;
};
