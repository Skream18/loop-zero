#pragma once
// A Pose is a snapshot of every joint angle of a humanoid (in degrees),
// plus a few face controls. Animation = changing the target pose over time
// and blending smoothly towards it.
//
// Conventions (the character faces -Z in its own space):
//   arm/leg "pitch" > 0  swings the limb forward/up
//   "abduct" > 0         moves the limb outwards, away from the body
//   "elbow" > 0          bends the forearm forward;  "knee" < 0 bends the shin back
//   spinePitch > 0 leans back, headPitch > 0 looks up, yaw > 0 turns to the left
#include <cmath>

struct ArmPose {
    float pitch = 0.0f, abduct = 6.0f, twist = 0.0f, elbow = 8.0f;
};

struct LegPose {
    float hip = 0.0f, abduct = 2.0f, knee = 0.0f;
};

struct Pose {
    static constexpr float StandingPelvisY = 0.95f;
    static constexpr float SeatedPelvisY = 0.56f;

    float pelvisY = StandingPelvisY;   // height of the hip joints above the feet/floor
    float pelvisZ = 0.0f;              // shift forward (-) / back (+)
    float spinePitch = 0.0f, spineRoll = 0.0f, torsoYaw = 0.0f;
    float headPitch = 0.0f, headYaw = 0.0f, headRoll = 0.0f;
    ArmPose arm[2];                    // [0] left, [1] right
    LegPose leg[2];
    float mouthOpen = 0.0f;            // 0..1
    float browRaise = 0.0f;            // -1 frown .. 1 surprised
    float smile = 0.0f;                // 0..1

    // Smoothly move every value from a towards b (t = 0..1).
    static Pose Lerp(const Pose& a, const Pose& b, float t)
    {
        auto L = [t](float x, float y) { return x + (y - x) * t; };
        Pose p;
        p.pelvisY = L(a.pelvisY, b.pelvisY);
        p.pelvisZ = L(a.pelvisZ, b.pelvisZ);
        p.spinePitch = L(a.spinePitch, b.spinePitch);
        p.spineRoll = L(a.spineRoll, b.spineRoll);
        p.torsoYaw = L(a.torsoYaw, b.torsoYaw);
        p.headPitch = L(a.headPitch, b.headPitch);
        p.headYaw = L(a.headYaw, b.headYaw);
        p.headRoll = L(a.headRoll, b.headRoll);
        for (int i = 0; i < 2; ++i) {
            p.arm[i].pitch = L(a.arm[i].pitch, b.arm[i].pitch);
            p.arm[i].abduct = L(a.arm[i].abduct, b.arm[i].abduct);
            p.arm[i].twist = L(a.arm[i].twist, b.arm[i].twist);
            p.arm[i].elbow = L(a.arm[i].elbow, b.arm[i].elbow);
            p.leg[i].hip = L(a.leg[i].hip, b.leg[i].hip);
            p.leg[i].abduct = L(a.leg[i].abduct, b.leg[i].abduct);
            p.leg[i].knee = L(a.leg[i].knee, b.leg[i].knee);
        }
        p.mouthOpen = L(a.mouthOpen, b.mouthOpen);
        p.browRaise = L(a.browRaise, b.browRaise);
        p.smile = L(a.smile, b.smile);
        return p;
    }

    // Ready-made starting points that behaviours then tweak.
    static Pose Standing() { return Pose{}; }

    static Pose Seated()
    {
        Pose p;
        p.pelvisY = SeatedPelvisY;
        p.pelvisZ = 0.12f;
        p.spinePitch = 6.0f;
        for (int i = 0; i < 2; ++i) {
            p.leg[i] = {88.0f, 7.0f, -84.0f};
            p.arm[i] = {28.0f, 4.0f, 0.0f, 58.0f};   // hands resting on the thighs
        }
        return p;
    }
};
