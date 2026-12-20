#pragma once
// Loose objects you can pick up and throw (stones, bottles, cans, balls) with
// their physics, and the little particle puffs they make when they hit things.
#include "areas/AreaTypes.h"
#include "core/Renderer.h"
#include "raylib.h"
#include "raymath.h"

#include <functional>
#include <vector>

enum class ThrowKind { Stone, Bottle, Can, Ball };

struct Throwable {
    ThrowKind kind = ThrowKind::Stone;
    Vector3 pos{};
    Vector3 vel{};
    Vector3 home{};                 // where it goes back to
    Quaternion rot{0, 0, 0, 1};
    Vector3 spin{};                 // angular velocity
    float radius = 0.08f;
    float bounce = 0.35f;           // energy kept when bouncing
    float rollDrag = 4.5f;          // how quickly it stops rolling
    Color color{150, 146, 138, 255};
    bool held = false;
    bool resting = true;
    bool thrown = false;            // moved by the player since it last was home
    float still = 0.0f;             // time spent almost motionless
    float lying = 0.0f;             // time lying away from home

    const char* Name() const;
    static Throwable Make(ThrowKind kind, Vector3 at, float variation);
};

// Something got hit this step.
struct Impact {
    Vector3 pos;
    Vector3 normal;
    float speed;
    ThrowKind kind;
    bool ground;                    // false = a wall, vehicle or other solid thing
};

struct ThrowWorld {
    const std::vector<BoundingBox>* solid = nullptr;
    BoundingBox bounds{};
    std::function<float(float, float)> ground;
};

// Advances one object (gravity, bouncing, rolling, coming to rest).
// Pure maths with no drawing, so the self-test can check it.
void StepThrowable(Throwable& t, float dt, const ThrowWorld& world, std::vector<Impact>& impacts);

void DrawThrowable(Renderer& r, const Throwable& t);

class Particles {
public:
    void Puff(Vector3 pos, Vector3 normal, Color color, int count, float speed);
    void Shards(Vector3 pos, Vector3 normal, int count);   // broken glass
    void Update(float dt);
    void Draw(Renderer& r) const;
    void Clear() { list_.clear(); }

private:
    struct P { Vector3 pos, vel; float life, maxLife, size; Color color; bool glass = false; };
    std::vector<P> list_;
};
