#pragma once
// Drivable vehicles. Vehicle is abstract: it owns the driving physics,
// collisions, damage, windows and lights. Each type (Bus, Sedan, Hatchback,
// PickupTruck) brings its own Spec (size and handling) and its own details.
//
// A vehicle points along +X in its own space. yaw turns it like everything
// else (degrees around Y), so forward = (cos yaw, 0, -sin yaw).
#include "areas/Area.h"
#include "raylib.h"

#include <map>
#include <memory>
#include <vector>

struct Throwable;
struct Impact;

struct DriveInput {
    float throttle = 0.0f;   // -1 brake / reverse .. 1 accelerate
    float steer = 0.0f;      // -1 left .. 1 right
    bool handbrake = false;
};

struct VehicleSpec {
    const char* name;
    float halfLength, halfWidth, height;
    float bodyTop;               // where the windows start
    float cabinBack, cabinFront; // x range of the cabin
    float wheelBase, wheelRadius;
    float maxSpeed, reverseSpeed, acceleration, braking;
    float maxSteer;              // degrees
    float weight;                // 1 = a small car
    Vector3 seat;                // the driver's feet, in vehicle space
    float eyeHeight;             // driver's eyes above those feet
    int sidePanes;               // windows on each side
    float cameraDistance;
};

struct Pane {
    enum State { Intact, Cracked, Broken } state = Intact;
    enum Side { Front, Back, Left, Right } side = Front;
    Vector3 centre{};
    Vector3 size{};              // thin in x (front/back) or z (sides)
};

// Things that happened this step, so the game can play sounds and effects.
struct VehicleEvent {
    enum Kind { Crash, Crack, Shatter } kind;
    Vector3 pos;
    Vector3 normal;
    float strength;              // speed of the hit
};

class Vehicle {
public:
    Vehicle(const VehicleSpec& spec, Vector3 pos, float yawDeg, Color color);
    virtual ~Vehicle() = default;

    static std::unique_ptr<Vehicle> Make(const VehicleSpot& spot);

    // ---- driving
    void Step(float dt, const DriveInput& in, const std::vector<BoundingBox>& solid, const BoundingBox& bounds,
              const std::vector<std::unique_ptr<Vehicle>>& all, std::vector<VehicleEvent>& events);
    bool Moving() const;
    float Speed() const { return speed_; }          // m/s, negative = reversing
    float SpeedKmh() const;
    bool Braking() const { return braking_; }
    bool Skidding() const { return skidding_; }
    float Throttle() const { return throttle_; }
    void ToggleLights() { lightsOn_ = !lightsOn_; }
    void SetLights(bool on) { lightsOn_ = on; }
    bool LightsOn() const { return lightsOn_; }
    void AddLights(std::vector<PointLight>& out) const;

    // ---- damage
    float Damage() const;                           // 0 = like new .. 1 = wrecked
    float SideDamage(Pane::Side s) const { return damage_[s]; }
    int BrokenPanes() const;
    const std::vector<Pane>& Panes() const { return panes_; }
    bool NeedsRepair() const;
    void Repair();
    // Bounces a thrown object off the vehicle; hard hits crack and break windows.
    void HitBy(Throwable& t, std::vector<Impact>& impacts, std::vector<VehicleEvent>& events);

    // ---- where things are
    const VehicleSpec& Spec() const { return spec_; }
    Vector3 Position() const { return pos_; }
    float YawDeg() const { return yaw_; }
    Vector3 Forward() const;
    Vector3 ToWorld(Vector3 local) const;
    Vector3 ToLocal(Vector3 world) const;
    float DistanceTo(Vector3 p) const;              // from the edge of the body, on the ground
    bool Covers(Vector3 p, float margin) const;
    Vector3 ExitSpot(int side) const;               // 0 driver's side, 1 other side, 2 behind, 3 in front
    void CollectColliders(std::vector<BoundingBox>& out) const;
    void Park(Vector3 pos, float yawDeg);

    // ---- drawing
    void Draw(AreaKit& kit) const;
    void DrawTransparent(AreaKit& kit) const;

protected:
    virtual void DrawDetails(AreaKit& kit, const Matrix& frame) const = 0;
    Color Paint() const { return color_; }

private:
    void Hit(Vector3 normal, float impact, Vector3 at, std::vector<VehicleEvent>& events);
    void BreakSide(Pane::Side side, int count, std::vector<VehicleEvent>& events);
    Pane::Side SideOf(Vector3 localNormal) const;
    void BuildPanes();
    Matrix Frame() const;
    float TopSpeed() const;

    const VehicleSpec& spec_;
    Vector3 pos_;
    float yaw_;
    Color color_;
    float speed_ = 0.0f;
    float steer_ = 0.0f;             // current wheel angle (degrees, + = right)
    float throttle_ = 0.0f;
    float wheelSpin_ = 0.0f;
    Vector3 push_{0, 0, 0};          // sliding after being rammed
    float rollBody_ = 0.0f, rollVel_ = 0.0f;      // body rocks on its springs
    float pitchBody_ = 0.0f, pitchVel_ = 0.0f;
    bool braking_ = false, skidding_ = false, lightsOn_ = false;
    float damage_[4] = {0, 0, 0, 0};
    std::vector<Pane> panes_;
};

class Bus : public Vehicle {
public:
    Bus(Vector3 pos, float yawDeg, Color color, bool yellow);
protected:
    void DrawDetails(AreaKit& kit, const Matrix& frame) const override;
private:
    bool yellow_;
};

class Sedan : public Vehicle {
public:
    Sedan(Vector3 pos, float yawDeg, Color color);
protected:
    void DrawDetails(AreaKit& kit, const Matrix& frame) const override;
};

class Hatchback : public Vehicle {
public:
    Hatchback(Vector3 pos, float yawDeg, Color color);
protected:
    void DrawDetails(AreaKit& kit, const Matrix& frame) const override;
};

class PickupTruck : public Vehicle {
public:
    PickupTruck(Vector3 pos, float yawDeg, Color color);
protected:
    void DrawDetails(AreaKit& kit, const Matrix& frame) const override;
};

// Every vehicle on campus, kept per area: a broken window is still broken when
// you come back. Reset() puts everything back as new (a new time loop).
class Fleet {
public:
    using List = std::vector<std::unique_ptr<Vehicle>>;
    List& For(int area, const std::vector<VehicleSpot>& spots);
    void Reset() { byArea_.clear(); }

private:
    std::map<int, List> byArea_;
};
