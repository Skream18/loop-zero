#pragma once
// Builds and draws a stylized human body from simple shapes, using a joint
// hierarchy (pelvis -> spine -> head / arms, pelvis -> legs). Each joint's
// matrix is its parent's matrix plus its own rotation: forward kinematics.
#include "actors/Appearance.h"
#include "actors/Pose.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"

struct BodyFrames {
    Matrix pelvis, spine, head, hand[2];
};

class HumanoidBody {
public:
    HumanoidBody(const Appearance& look, const TextureBank& textures);

    // root = where the character stands and which way it faces.
    BodyFrames Draw(Renderer& r, const Matrix& root, const Pose& pose, HeldItem leftHand, HeldItem rightHand,
                    bool hideHead = false) const;

    // Joint positions without drawing (used for looking at people, labels...).
    BodyFrames Solve(const Matrix& root, const Pose& pose) const;

    const Appearance& Look() const { return look_; }

private:
    void DrawTorso(Renderer& r, const Matrix& pelvis, const Matrix& spine) const;
    void DrawHead(Renderer& r, const Matrix& head, const Pose& pose) const;
    void DrawHair(Renderer& r, const Matrix& head) const;
    void DrawArm(Renderer& r, const Matrix& spine, const ArmPose& arm, int side, HeldItem item, Matrix& handOut) const;
    void DrawLeg(Renderer& r, const Matrix& pelvis, const LegPose& leg, int side) const;
    void DrawItem(Renderer& r, const Matrix& hand, HeldItem item) const;

    Appearance look_;
    const TextureBank& textures_;
};
