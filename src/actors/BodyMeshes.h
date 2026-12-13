#pragma once
// Smooth, human-shaped meshes for one character, built by "lofting":
// a stack of ellipses (cross-sections) joined into one continuous surface.
// This replaces the stacked spheres and cylinders with real anatomy:
// a tapered torso, a shaped head with a jaw and chin, limbs that thin out
// towards the wrists and ankles, hands with fingers, and proper shoes.
#include "actors/Appearance.h"
#include "raylib.h"

#include <vector>

// One cross-section: an ellipse at height y, centred at (0, y, z).
struct LoftRing {
    float y;
    float rx;   // half-width (left/right)
    float rz;   // half-depth (front/back)
    float z = 0.0f;
};

// Builds a closed, smooth-shaded surface through the rings (bottom to top).
Mesh MakeLoft(const std::vector<LoftRing>& rings, int segments = 24);

// A capsule that tapers from radius rTop (at y = 0) to rBottom (at y = -length),
// with rounded ends. Used for arms, legs, fingers and the neck.
Mesh MakeTaperedCapsule(float length, float rTop, float rBottom, float bulgeAt = -1.0f, float bulge = 0.0f);

// All the meshes one body needs. Owns them (RAII) and frees them when destroyed.
class BodyMeshes {
public:
    explicit BodyMeshes(const Appearance& look);
    ~BodyMeshes();
    BodyMeshes(const BodyMeshes&) = delete;
    BodyMeshes& operator=(const BodyMeshes&) = delete;

    Mesh torso, hips, neck, head, hairCap, beard, nose, ear;
    Mesh upperArm, forearm, palm, finger, thumb;
    Mesh thigh, shin, shoe;
    Mesh sleeve, collar;

private:
    std::vector<Mesh*> All();
};
