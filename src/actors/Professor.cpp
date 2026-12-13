#include "actors/Professor.h"

#include "raymath.h"

#include <cmath>

namespace {

Appearance ProfessorLook(bool faceless)
{
    Appearance a;
    a.skin = {186, 140, 112, 255};
    a.hair = HairStyle::ShortGrey;
    a.hairColor = {176, 174, 168, 255};
    a.moustache = true;
    a.glasses = true;
    a.top = Top::Blazer;
    a.sleeves = Sleeves::Long;
    a.shirt = {164, 134, 96, 255};      // tan blazer
    a.trim = {236, 236, 232, 255};      // white shirt underneath
    a.pants = {72, 58, 48, 255};
    a.shoes = {32, 27, 25, 255};
    a.soles = {20, 20, 20, 255};
    a.height = 1.02f;
    a.faceless = faceless;
    if (faceless) a.glasses = false;
    return a;
}

} // namespace

Professor::Professor(const TextureBank& textures, bool faceless)
    : NPC("The Professor", "Object-Oriented Programming, 11:00", ProfessorLook(faceless), {3.1f, 0, -4.15f}, 0.0f, textures, 404)
{
    route_ = {
        {{3.1f, 0, -4.15f}, 0.0f, WriteOnBoard, 9.0f},     // at the whiteboard, back to the class
        {{0.9f, 0, -3.35f}, 180.0f, Explain, 8.0f},        // middle of the room, facing everyone
        {{-1.45f, 0, -3.75f}, 160.0f, CheckLaptop, 5.0f},  // beside the lectern
        {{1.6f, 0, -3.5f}, 200.0f, Explain, 6.0f},
    };
    rightItem_ = HeldItem::Marker;
    blendSpeed_ = 7.0f;
    StartActivity(WriteOnBoard, route_[0].seconds);
    BuildDialogue();
}

void Professor::BuildDialogue()
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({"Yes? Shouldn't you be in your seat? We're in the middle of something.", {}});
    const int leak = t.Add({"Then the object lives forever. Stuck in memory, the same state, over and over. We call that a "
                            "leak. Every leak has a cause... and someone has to go and find it.", {}});
    const int marker = t.Add({"I have not dropped a marker in twenty-two years of teaching. ...He looks at the marker for a "
                              "long moment. ...Now sit down.", {}});
    const int notReady = t.Add({"...He stops. Who told you that? ...It's my last lecture, that's all. Sit down. Please.", {}});
    const int finale = t.Add({"He looks at the class: Abdur, quiet; Fahad, still here; Sami, notebook closed. He looks at the "
                              "marker in his hand for a long time. ...Alright. Then let's finish it properly.", {}});
    const int destroy = t.Add({"The first sentence? Every object that is created must one day be destroyed. Why do you "
                               "ask? You look like you've heard it a hundred times.", {}});

    t.Edit(root).choices = {
        End("Sorry, sir."),
        Go("Sir, what was the first thing you said today?", destroy),
        If([](const DialogueContext& c) { return c.Knows("reference"); },
           Learn(Go("Sir, what happens if nothing ever lets go of a reference?", leak, 1), "prof-leak",
                 "The professor: \"Every leak has a cause, and someone has to go and find it.\"")),
        If([](const DialogueContext& c) {
               return c.Knows("secret-the-professor") &&
                      !(c.Flag("released-abdur") && c.Flag("released-fahad") && c.Flag("released-sami"));
           },
           Go("Sir... is this your last lecture?", notReady)),
        If([](const DialogueContext& c) {
               return c.Knows("secret-the-professor") && c.Flag("released-abdur") && c.Flag("released-fahad") &&
                      c.Flag("released-sami");
           },
           Go("Sir, everyone has let go. It's okay to finish the sentence. Call the destructor.", finale, 3)),
        If([](const DialogueContext& c) { return c.loop >= 3; },
           Learn(Go("Sir... you're going to drop your marker at 11:10.", marker), "prof-marker",
                 "Warned the professor about the marker. He didn't believe me, but he stared at it for a long time.")),
    };
    t.Edit(leak).choices = {End("Thank you, sir.", 1)};
    t.Edit(marker).choices = {End("...Yes, sir.")};
    t.Edit(destroy).choices = {End("Just checking.")};
    t.Edit(notReady).choices = {End("...Yes, sir.")};
    t.Edit(finale).choices = {Mark(End("Thank you, sir."), "destructor")};
}

void Professor::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.3f, 0, position_.z - 0.3f}, {position_.x + 0.3f, 1.8f, position_.z + 0.3f}});
}

void Professor::DropMarker()
{
    if (dropped_) return;
    dropped_ = true;
    rightItem_ = HeldItem::None;
    const BodyFrames f = body_.Solve(Root(), pose_);
    markerPos_ = Vector3Transform({0, -0.06f, -0.08f}, f.hand[1]);
    markerVel_ = {0.25f, 0.9f, 0.35f};
}

void Professor::Distract(Vector3 lookAt, float seconds)
{
    distract_ = seconds;
    distractAt_ = lookAt;
}

void Professor::DrawProps(Renderer& r) const
{
    if (!dropped_) return;
    const Vector3 rot{markerSpin_, markerSpin_ * 0.7f, 30.0f};
    r.Draw(Shape::Cylinder, xf::Compose(markerPos_, {0.011f, 0.13f, 0.011f}, rot), {245, 245, 245, 255});
}

void Professor::Think(float dt)
{
    const float t = time_;
    Pose p = Pose::Standing();

    if (dropped_) {
        // The marker tumbles; he freezes mid-gesture, staring at his hand.
        markerVel_.y -= 9.81f * dt;
        markerPos_ = Vector3Add(markerPos_, Vector3Scale(markerVel_, dt));
        if (markerPos_.y < 0.02f) {
            markerPos_.y = 0.02f;
            markerVel_ = {0, 0, 0};
        }
        markerSpin_ += 720.0f * dt;
        p.arm[1] = {55.0f, 20.0f, 0.0f, 50.0f};
        p.headPitch = -25.0f;
        p.browRaise = 1.0f;
        p.mouthOpen = 0.5f;
        target_ = p;
        return;
    }

    if (distract_ > 0.0f) {
        // Hands on hips, facing whoever interrupted him.
        distract_ -= dt;
        const Vector3 d = Vector3Subtract(distractAt_, position_);
        TurnTowards(std::atan2(-d.x, -d.z) * RAD2DEG, dt, 3.0f);
        p.arm[0] = p.arm[1] = {20.0f, 40.0f, 0.0f, 100.0f};
        LookAt(p, distractAt_, 50.0f, 0.2f);
        p.browRaise = -0.4f;
        target_ = p;
        return;
    }

    if (walking_) {
        if (WalkTowards(route_[stop_].position, 0.95f, dt, p)) {
            walking_ = false;
            StartActivity(route_[stop_].activity, route_[stop_].seconds);
        }
        target_ = p;
        return;
    }

    TurnTowards(route_[stop_].faceYawDeg, dt, 3.0f);

    switch (activity_) {
    case WriteOnBoard:
        // Right arm up at the board, the marker making small loops.
        p.arm[1] = {112.0f + std::sin(t * 5.0f) * 7.0f, 14.0f + std::cos(t * 5.0f) * 6.0f, 0.0f, 28.0f};
        p.arm[0] = {8.0f, 8.0f, 0.0f, 20.0f};
        p.headPitch = 10.0f;
        p.headYaw = std::sin(t * 0.6f) * 6.0f;
        // Every few seconds he glances back over his shoulder at the class.
        if (std::fmod(t, 4.5f) > 3.6f) {
            p.headYaw = -60.0f;
            p.torsoYaw = -20.0f;
        }
        break;
    case Explain:
        p.arm[0] = {35.0f + std::sin(t * 2.2f) * 14.0f, 18.0f, 10.0f, 70.0f + std::sin(t * 1.7f) * 15.0f};
        p.arm[1] = {42.0f + std::sin(t * 2.6f + 1.0f) * 18.0f, 16.0f, -10.0f, 78.0f + std::sin(t * 2.0f) * 12.0f};
        p.headYaw = std::sin(t * 0.5f) * 30.0f;
        p.headPitch = -4.0f;
        p.browRaise = 0.2f + std::sin(t * 0.9f) * 0.3f;
        break;
    case CheckLaptop:
        p.spinePitch = -14.0f;
        p.headPitch = -30.0f;
        p.headYaw = 20.0f;
        p.arm[0] = {45.0f, 10.0f, 0.0f, 50.0f};
        p.arm[1] = {20.0f, 10.0f, 0.0f, 40.0f};
        break;
    }

    if (PlayerNear(2.0f)) {
        LookAt(p, playerEye_, 60.0f, 0.3f);
        p.browRaise = -0.2f;   // "Shouldn't you be in your seat?"
    }

    if (ActivityFinished()) {
        stop_ = (stop_ + 1) % route_.size();
        walking_ = true;
    }
    target_ = p;
}
