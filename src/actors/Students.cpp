#include "actors/Students.h"

#include "raymath.h"

#include <cmath>

namespace {

Appearance AbdurLook()
{
    Appearance a;
    a.skin = {198, 152, 122, 255};
    a.hair = HairStyle::Curly;
    a.hairColor = {78, 52, 34, 255};
    a.stubble = true;
    a.top = Top::Jersey;
    a.sleeves = Sleeves::Short;
    a.shirt = {28, 40, 70, 255};
    a.trim = {110, 180, 225, 255};
    a.pants = {38, 36, 34, 255};
    a.cargoPockets = true;
    a.shoes = {228, 222, 206, 255};
    a.soles = {242, 238, 228, 255};
    a.jerseyNumber = true;
    return a;
}

Appearance FahadLook()
{
    Appearance a;
    a.skin = {190, 144, 114, 255};
    a.hair = HairStyle::CurlyFull;
    a.hairColor = {26, 21, 19, 255};
    a.beard = true;
    a.top = Top::ButtonShirt;
    a.sleeves = Sleeves::Rolled;
    a.shirt = {198, 210, 230, 255};
    a.trim = {198, 210, 230, 255};
    a.pants = {30, 30, 33, 255};
    a.belt = true;
    a.beltColor = {98, 60, 34, 255};
    a.shoes = {92, 54, 32, 255};
    a.soles = {58, 38, 26, 255};
    a.watchLeft = true;
    a.watchColor = {112, 72, 42, 255};
    a.shoulderWidth = 1.03f;
    return a;
}

Appearance SamiLook()
{
    Appearance a;
    a.skin = {182, 136, 106, 255};
    a.hair = HairStyle::Cap;
    a.hairColor = {30, 24, 22, 255};
    a.capColor = {92, 98, 76, 255};
    a.beard = true;
    a.top = Top::Polo;
    a.sleeves = Sleeves::Short;
    a.shirt = {26, 26, 28, 255};
    a.trim = {26, 26, 28, 255};
    a.pants = {52, 82, 130, 255};
    a.shoes = {232, 230, 222, 255};
    a.soles = {246, 246, 240, 255};
    a.watchLeft = true;
    a.watchColor = {196, 198, 202, 255};
    a.shoulderWidth = 1.05f;
    return a;
}

// Right hand resting on the writing pad.
ArmPose HandOnPad() { return {22.0f, 14.0f, 0.0f, 72.0f}; }

} // namespace

// ================================================================== Abdur
AbdurRehman::AbdurRehman(Vector3 seat, const TextureBank& textures)
    : NPC("Abdur Rehman", "Can't stay quiet for 10 seconds", AbdurLook(), seat, 0.0f, textures, 101)
{
    pose_ = target_ = Pose::Seated();
    StartActivity(Listen, 3.0f);
}

void AbdurRehman::Think(float)
{
    if (ActivityFinished()) {
        // He never listens for long.
        const float roll = Random(0.0f, 1.0f);
        if (activity_ == TurnBack || activity_ == LeanToNeighbour) StartActivity(Laugh, Random(1.5f, 2.5f));
        else if (roll < 0.3f) StartActivity(TurnBack, Random(4.0f, 6.0f));
        else if (roll < 0.55f) StartActivity(LeanToNeighbour, Random(3.0f, 5.0f));
        else if (roll < 0.68f) StartActivity(RaiseHand, Random(2.5f, 3.5f));
        else if (roll < 0.82f) StartActivity(LeanBack, Random(3.0f, 5.0f));
        else StartActivity(Listen, Random(2.0f, 4.0f));
    }

    const float t = time_;
    Pose p = Pose::Seated();
    p.arm[1] = HandOnPad();
    p.leg[1].abduct = 14.0f;                       // sits a bit sprawled
    p.leg[0].abduct = 12.0f;
    p.smile = 0.4f;

    switch (activity_) {
    case Listen:
        p.spinePitch = 4.0f + std::sin(t * 1.3f) * 2.0f;
        p.headYaw = std::sin(t * 0.9f) * 15.0f;
        p.arm[1].elbow += std::sin(t * 6.0f) * 6.0f;   // drumming fingers
        break;
    case TurnBack:
        // Twists round in his chair to chat with the row behind.
        p.torsoYaw = 55.0f;
        p.headYaw = 50.0f;
        p.spineRoll = 6.0f;
        p.arm[0] = {40.0f + std::sin(t * 5.0f) * 18.0f, 25.0f, 20.0f, 70.0f + std::sin(t * 4.0f) * 15.0f};
        p.mouthOpen = Talk(t);
        p.browRaise = 0.6f;
        p.smile = 0.7f;
        break;
    case LeanToNeighbour:
        p.spineRoll = -12.0f;
        p.torsoYaw = -15.0f;
        p.headYaw = -45.0f;
        p.arm[0] = {35.0f, 10.0f, 0.0f, 60.0f};
        p.arm[1] = {45.0f + std::sin(t * 6.0f) * 15.0f, 20.0f, -20.0f, 80.0f};
        p.mouthOpen = Talk(t * 1.1f);
        p.browRaise = 0.8f;
        p.smile = 0.8f;
        break;
    case RaiseHand:
        // Dramatic hand up to interrupt the professor.
        p.spinePitch = -4.0f;
        p.arm[1] = {168.0f, 8.0f + std::sin(t * 7.0f) * 6.0f, 0.0f, 8.0f};
        p.headPitch = 8.0f;
        p.browRaise = 1.0f;
        p.mouthOpen = activityTime_ > 1.0f ? Talk(t) : 0.2f;
        break;
    case LeanBack:
        p.spinePitch = 18.0f;
        p.pelvisZ = 0.05f;
        p.arm[0] = {150.0f, 55.0f, 0.0f, 135.0f};     // hands behind his head
        p.arm[1] = {150.0f, 55.0f, 0.0f, 135.0f};
        p.headPitch = 6.0f;
        p.leg[0].knee = -70.0f;
        p.leg[1].knee = -70.0f;
        break;
    case Laugh:
        p.spinePitch = 10.0f + std::sin(t * 18.0f) * 5.0f;
        p.headPitch = 14.0f;
        p.mouthOpen = 0.7f + std::sin(t * 20.0f) * 0.3f;
        p.smile = 1.0f;
        p.browRaise = 0.5f;
        p.arm[0] = {50.0f, 10.0f, 0.0f, 100.0f};
        break;
    }

    // Turns towards the player whenever you come close.
    if (PlayerNear(2.6f)) {
        LookAt(p, playerEye_, 70.0f, 0.45f);
        p.smile = 0.9f;
        p.browRaise = 0.7f;
        p.mouthOpen = Talk(t * 0.9f);
    }
    target_ = p;
}

// ================================================================== Fahad
FahadAhmed::FahadAhmed(Vector3 seat, const TextureBank& textures)
    : NPC("Fahad Ahmed", "Composed. Probably thinking about tea", FahadLook(), seat, 0.0f, textures, 202), seat_(seat)
{
    pose_ = target_ = Pose::Seated();
    blendSpeed_ = 4.0f;    // calm, unhurried movements
    StartActivity(Composed, 4.0f);
}

void FahadAhmed::Think(float)
{
    if (ActivityFinished()) {
        const float roll = Random(0.0f, 1.0f);
        if (activity_ != Composed) StartActivity(Composed, Random(5.0f, 9.0f));
        else if (roll < 0.4f) StartActivity(CheckWatch, Random(2.5f, 3.5f));
        else if (roll < 0.7f) StartActivity(SipTea, Random(3.5f, 4.5f));
        else StartActivity(LookAround, Random(4.0f, 6.0f));
    }

    const float t = time_;
    Pose p = Pose::Seated();
    p.spinePitch = 2.0f;                                    // upright, confident
    p.leg[0] = {84.0f, 4.0f, -88.0f};
    p.leg[1] = {84.0f, 4.0f, -88.0f};
    p.smile = 0.12f;
    rightItem_ = HeldItem::None;

    // Arms crossed: forearms folded across the chest.
    const ArmPose crossedL{24.0f, 10.0f, 72.0f, 108.0f};
    const ArmPose crossedR{20.0f, 12.0f, 78.0f, 112.0f};

    switch (activity_) {
    case Composed:
        p.arm[0] = crossedL;
        p.arm[1] = crossedR;
        p.headYaw = std::sin(t * 0.4f) * 8.0f;
        break;
    case CheckWatch:
        p.arm[0] = {48.0f, -12.0f, 40.0f, 112.0f};
        p.arm[1] = crossedR;
        p.headPitch = -32.0f;
        p.headYaw = 18.0f;
        break;
    case SipTea: {
        rightItem_ = HeldItem::TeaCup;
        const float lift = Clamp(std::sin(activityTime_ / activityLength_ * PI) * 1.6f, 0.0f, 1.0f);
        p.arm[1] = {25.0f + 45.0f * lift, -4.0f - 10.0f * lift, -10.0f, 75.0f + 62.0f * lift};
        p.arm[0] = crossedL;
        p.headPitch = 4.0f * lift;
        p.smile = 0.35f;
        break;
    }
    case LookAround:
        p.arm[0] = crossedL;
        p.arm[1] = crossedR;
        p.headYaw = std::sin(t * 0.7f) * 38.0f;
        p.headPitch = 3.0f;
        break;
    }

    if (PlayerNear(2.2f)) {
        LookAt(p, playerEye_, 55.0f, 0.1f);    // only a glance, no big gesture
        p.smile = 0.25f;
    }
    target_ = p;
}

void FahadAhmed::DrawProps(Renderer& r) const
{
    // His chai cup waits on the writing pad when it isn't in his hand.
    if (rightItem_ != HeldItem::TeaCup) {
        const Vector3 c{seat_.x + 0.3f, 0.762f, seat_.z - 0.14f};
        r.Draw(Shape::Cylinder, xf::Compose(c, {0.038f, 0.085f, 0.038f}), {246, 244, 238, 255});
        r.Draw(Shape::Cylinder, xf::Compose({c.x, c.y + 0.08f, c.z}, {0.034f, 0.004f, 0.034f}), {150, 98, 60, 255});
    }
}

// =================================================================== Sami
SamiMunir::SamiMunir(Vector3 seat, const TextureBank& textures)
    : NPC("Sami Munir", "Writing down every word", SamiLook(), seat, 0.0f, textures, 303), seat_(seat)
{
    pose_ = target_ = Pose::Seated();
    rightItem_ = HeldItem::Pen;
    StartActivity(Write, 5.0f);
}

void SamiMunir::Think(float dt)
{
    if (ActivityFinished()) {
        const float roll = Random(0.0f, 1.0f);
        if (activity_ != Write) StartActivity(Write, Random(4.0f, 8.0f));
        else if (roll < 0.5f) StartActivity(LookUp, Random(1.5f, 3.0f));
        else if (roll < 0.7f) StartActivity(FlipPage, 1.2f);
        else if (roll < 0.88f) StartActivity(AdjustCap, 1.6f);
        else StartActivity(RaiseHand, Random(3.0f, 4.0f));
    }

    const float t = time_;
    Pose p = Pose::Seated();
    p.spinePitch = -10.0f;                                  // leaning in to write
    p.pelvisZ = 0.1f;
    p.arm[1] = {12.0f, 12.0f, -14.0f, 84.0f};
    p.arm[0] = {25.0f, 4.0f, 55.0f, 88.0f};               // left hand steadies the notebook
    p.headPitch = -34.0f;
    p.headYaw = -12.0f;
    p.browRaise = -0.5f;                                    // focused frown
    pageFlip_ = std::max(0.0f, pageFlip_ - dt);

    switch (activity_) {
    case Write:
        // Small fast pen strokes, moving along the line.
        p.arm[1].elbow += std::sin(t * 17.0f) * 2.5f;
        p.arm[1].abduct += std::sin(t * 2.3f) * 5.0f + std::sin(t * 23.0f) * 1.5f;
        p.headRoll = std::sin(t * 0.8f) * 3.0f;
        break;
    case LookUp:
        LookAt(p, focus_, 60.0f, 0.0f);
        p.spinePitch = -4.0f;
        p.browRaise = 0.4f;                                 // curious
        break;
    case FlipPage:
        p.arm[0] = {40.0f + std::sin(activityTime_ * 5.0f) * 15.0f, 15.0f, -30.0f, 70.0f};
        if (activityTime_ > 0.5f && pageFlip_ <= 0.0f) pageFlip_ = 0.6f;
        break;
    case AdjustCap:
        p.arm[1] = {150.0f, 18.0f, -20.0f, 120.0f};
        p.headPitch = -5.0f;
        break;
    case RaiseHand:
        p.spinePitch = 0.0f;
        p.arm[1] = {150.0f, 5.0f, 0.0f, 25.0f};             // polite, not dramatic
        LookAt(p, focus_, 60.0f, 0.0f);
        p.browRaise = 0.6f;
        break;
    }

    if (PlayerNear(1.8f)) {
        // Distracted by you: looks up, slightly annoyed.
        LookAt(p, playerEye_, 60.0f, 0.15f);
        p.browRaise = -0.3f;
        p.spinePitch = -2.0f;
    }
    target_ = p;
}

void SamiMunir::DrawProps(Renderer& r) const
{
    // Open notebook on the writing pad: two pages, one lifting while he flips.
    const Vector3 c{seat_.x + 0.27f, 0.762f, seat_.z - 0.06f};
    const Surface page{&textures_.Notebook()};
    r.Draw(Shape::Cube, xf::Compose({c.x, c.y - 0.004f, c.z}, {0.25f, 0.008f, 0.2f}, {0, 90, 0}), {40, 60, 110, 255});
    r.Draw(Shape::Quad, xf::Compose({c.x, c.y + 0.001f, c.z - 0.05f}, {0.18f, 0.095f, 1}, {-90, 0, 0}), WHITE, page);
    const float lift = pageFlip_ > 0.0f ? std::sin(pageFlip_ / 0.6f * PI) * 120.0f : 0.0f;
    r.Draw(Shape::Quad, xf::Compose({c.x, c.y + 0.002f + lift * 0.0004f, c.z + 0.05f}, {0.18f, 0.095f, 1},
                                    {-90 + lift * 0.6f, 0, 0}),
           WHITE, page);
}
