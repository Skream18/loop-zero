#pragma once
// What all the games share. Athlete is one player on the field (body,
// running, jumping and the sport movements). SportBall is the flying ball.
// Sport is the abstract game: Cricket, Football, Penalties and Volleyball
// each bring their own rules, computer players and scoreboard.
#include "actors/HumanoidBody.h"
#include "audio/AudioManager.h"
#include "raylib.h"

#include <functional>
#include <memory>
#include <random>
#include <string>
#include <vector>

struct SportInput {
    Vector2 move{0, 0};          // x right, y forward (relative to the camera)
    Vector2 look{0, 0};          // mouse
    bool fire = false;           // left mouse held
    bool action = false;         // E pressed
    bool jump = false;           // Space pressed
    bool sprint = false;         // Shift held
    int choice = -1;             // number keys
    float camYaw = 0.0f;         // radians, 0 = looking along -Z
};

// Where the camera should be.
struct SportView {
    Vector3 focus{};             // what it looks at (on the ground)
    float distance = 8.0f, height = 2.0f;
    bool orbit = true;           // the mouse turns it; otherwise it goes to yaw / pitch
    float yaw = 0.0f, pitch = -0.25f;
};

struct SportHud {
    std::string title, score, detail, clock;
    std::string message;         // big text in the middle for a moment
    std::string hint;            // what you can do right now
    float meter = -1.0f;         // power bar 0..1, -1 = hidden
    float sweetFrom = 0.0f, sweetTo = 0.0f;   // the good part of the bar
};

struct SportEvent { Sfx sfx; Vector3 pos; float volume; float pitch; };

struct Recruit { std::string name; Appearance look; };   // a friend who joins your team

class Athlete {
public:
    enum class Anim { None, Kick, Slide, DiveLeft, DiveRight, Swing, Block, Bowl, Throw, Bump, Set, Spike, Serve, Cheer, Sad, Crouch, Catch };

    Athlete(std::string name, const Appearance& look, const TextureBank& textures);

    // Movement: choose one per frame, then Update.
    void Run(Vector3 velocity, float dt, float grip = 14.0f);       // towards this velocity
    bool GoTo(Vector3 target, float speed, float dt);               // true once there
    void Stop(float dt) { Run({0, 0, 0}, dt); }
    void Face(Vector3 point, float dt, float rate = 10.0f);
    void FaceYaw(float yawDeg, float dt, float rate = 10.0f);
    void Jump(float speed);
    void Play(Anim a, float seconds);
    void Place(Vector3 p, float yawDeg);
    void Update(float dt);

    bool Busy() const { return animTime_ < animLength_; }
    Anim Playing() const { return Busy() ? anim_ : Anim::None; }
    bool InAir() const { return pos.y > ground_ + 0.02f; }
    void SetGround(float y) { ground_ = y; }
    void HoldBat(bool on) { bat_ = on; }
    Vector3 Forward() const;
    float Yaw() const { return yaw_; }
    Vector3 HandPosition() const;

    void Draw(Renderer& r) const;
    void DrawShadow(Renderer& r) const;

    const std::string& Name() const { return name_; }

    Vector3 pos{};
    Vector3 vel{};

private:
    Pose BuildPose() const;
    Matrix Root() const;

    std::string name_;
    HumanoidBody body_;
    const TextureBank& textures_;
    float yaw_ = 0.0f, ground_ = 0.0f, upSpeed_ = 0.0f, phase_ = 0.0f, time_ = 0.0f;
    Anim anim_ = Anim::None;
    float animTime_ = 1.0f, animLength_ = 0.0f;
    bool bat_ = false;
    Pose pose_;
};

struct SportBall {
    Vector3 pos{}, vel{};
    Vector3 curve{};             // sideways pull in the air
    float radius = 0.11f, bounce = 0.6f, roll = 3.0f, drag = 0.02f, ground = 0.0f;
    float turn = 0.0f;           // for drawing the spin
    bool Step(float dt);         // true when it bounces
    // Velocity that carries it from 'from' to 'to' with the given highest point.
    static Vector3 Arc(Vector3 from, Vector3 to, float top);
    // Where (and when) it comes down to this height.
    Vector3 Landing(float height, float* seconds = nullptr) const;
};

class Sport {
public:
    explicit Sport(const TextureBank& textures, unsigned seed) : textures_(textures), rng_(seed) {}
    virtual ~Sport() = default;

    virtual void Update(float dt, const SportInput& in) = 0;
    virtual void Draw(Renderer& r) const;
    virtual void DrawTransparent(Renderer& r) const;
    virtual SportView View() const = 0;
    virtual SportHud Hud() const = 0;
    virtual BoundingBox Field() const = 0;           // everybody else stays off it
    virtual Vector3 ExitSpot() const = 0;

    bool Over() const { return over_; }
    const std::string& Result() const { return result_; }
    std::vector<SportEvent> TakeEvents() { return std::exchange(events_, {}); }
    void SetAuto(bool on) { auto_ = on; }            // the computer plays for you (testing)
    const std::vector<std::unique_ptr<Athlete>>& Players() const { return players_; }
    const SportBall& Ball() const { return ball_; }

protected:
    Athlete& Add(Color kit, Color pants, const Recruit* friendOf = nullptr, bool you = false);
    void Shout(const std::string& text, float seconds = 2.0f) { message_ = text; messageTime_ = seconds; }
    void Sound(Sfx s, Vector3 at, float volume = 1.0f, float pitch = 1.0f) { events_.push_back({s, at, volume, pitch}); }
    void Cheer(float volume = 1.0f) { Sound(Sfx::Crowd, ball_.pos, volume); }
    void Finish(const std::string& result) { over_ = true; result_ = result; }
    void Common(float dt);                           // athletes, message timer
    float Rand(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(rng_); }
    float Gauss(float sigma) { return std::normal_distribution<float>(0.0f, sigma)(rng_); }
    static void Ring(Renderer& r, Vector3 at, float radius, Color c);
    static void Arrow(Renderer& r, Vector3 above, Color c);   // over the player you control
    static Vector3 Steer(const SportInput& in);      // movement in world space, length 0..1
    virtual void DrawBall(Renderer& r) const;

    const TextureBank& textures_;
    std::mt19937 rng_;
    std::vector<std::unique_ptr<Athlete>> players_;
    SportBall ball_;
    bool auto_ = false;
    std::string message_;
    float messageTime_ = 0.0f;
    float time_ = 0.0f;

private:
    std::vector<SportEvent> events_;
    bool over_ = false;
    std::string result_;
    int nextName_ = 0;
};
