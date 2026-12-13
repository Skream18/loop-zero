#include "actors/Echo.h"

#include "raymath.h"

#include <cmath>

namespace {
Appearance EchoLook(bool dark)
{
    Appearance a;
    a.skin = dark ? Color{40, 38, 44, 255} : Color{176, 168, 166, 255};
    a.hair = HairStyle::Curly;
    a.hairColor = dark ? Color{10, 10, 12, 255} : Color{70, 66, 66, 255};
    a.top = Top::Polo;
    a.sleeves = Sleeves::Long;
    a.shirt = dark ? Color{15, 15, 18, 255} : Color{120, 124, 130, 255};   // a washed-out grey, like an old photo
    a.trim = a.shirt;
    a.pants = dark ? Color{12, 12, 14, 255} : Color{80, 86, 100, 255};
    a.shoes = dark ? Color{8, 8, 8, 255} : Color{150, 150, 150, 255};
    a.soles = a.shoes;
    a.faceless = dark;
    return a;
}
} // namespace

Echo::Echo(Vector3 seat, const TextureBank& textures, bool dark)
    : NPC(dark ? "???" : "You?", dark ? "Don't let it reach you" : "Sitting in the back row. Watching you.", EchoLook(dark),
          seat, 0.0f, textures, 505)
{
    pose_ = target_ = Pose::Seated();
    visible_ = false;
    BuildDialogue();
}

void Echo::BuildDialogue()
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({"You're late. You're always late. ...Four thousand eight hundred and twelve times, actually.", {}});
    const int who = t.Add({"I'm the part of you that stayed. Every time the marker falls, a little more of you stays behind "
                           "in this room. Look around. The desks are doubling. The professor is skipping lines. It's all "
                           "coming apart.", {}});
    const int how = t.Add({"Everyone in here is holding on to something. Abdur, Fahad, Sami... him. Let them all go in one "
                           "loop, then ask him to finish the sentence. Call the destructor. Then I can leave too.", {}});
    t.Edit(root).choices = {
        Learn(Go("Who are you?", who), "second-you", "There's a second me in the back row. It says a part of me stays "
                                                     "behind every time the loop resets."),
        End("...I'm leaving."),
    };
    t.Edit(who).choices = {
        Learn(Go("How do I stop it?", how), "destructor-plan",
              "The echo's plan: release everyone's reference in ONE loop (Abdur, Fahad, Sami), then ask the professor to "
              "finish the sentence and call the destructor."),
        End("This isn't real."),
    };
    t.Edit(how).choices = {End("...Okay.")};
}

void Echo::StartHunt()
{
    hunting_ = true;
    visible_ = true;
}

bool Echo::Caught() const
{
    return hunting_ && Vector2Distance({position_.x, position_.z}, {playerEye_.x, playerEye_.z}) < 0.75f;
}

void Echo::Think(float dt)
{
    if (hunting_) {
        Pose p = Pose::Standing();
        WalkTowards({playerEye_.x, 0.0f, playerEye_.z}, 1.25f, dt, p);
        p.arm[0].pitch = p.arm[1].pitch = 80.0f;   // reaching
        target_ = p;
        return;
    }
    Pose p = Pose::Seated();
    p.arm[0] = p.arm[1] = {30.0f, 4.0f, 0.0f, 60.0f};
    LookAt(p, playerEye_, 80.0f, 0.5f);           // it never stops watching you
    p.headRoll = std::sin(time_ * 0.3f) * 6.0f;
    target_ = p;
}
