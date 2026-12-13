#include "actors/Students.h"

#include "raymath.h"

#include <array>
#include <cmath>

namespace {

Appearance AbdurLook(bool copy)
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
    if (copy) a.trim = {220, 70, 60, 255};          // the copy's jersey trim is red, not light blue
    return a;
}

Appearance FahadLook(bool copy)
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
    if (copy) a.beltColor = {20, 20, 22, 255};    // the copy wears a black belt
    return a;
}

Appearance SamiLook(bool copy)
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
    if (copy) a.capColor = {40, 52, 90, 255};      // the copy's cap is navy, not olive
    return a;
}

// Right hand resting on the writing pad.
ArmPose HandOnPad() { return {22.0f, 14.0f, 0.0f, 72.0f}; }

} // namespace

// ================================================================== Abdur
AbdurRehman::AbdurRehman(Vector3 seat, const TextureBank& textures, bool copy)
    : NPC("Abdur Rehman", "Can't stay quiet for 10 seconds", AbdurLook(copy), seat, 0.0f, textures, 101)
{
    pose_ = target_ = Pose::Seated();
    StartActivity(Listen, 3.0f);
    BuildDialogue();
    abilities_.push_back(std::make_unique<DistractAbility>());
    abilities_.push_back(std::make_unique<ChatterAbility>());
    abilities_.push_back(std::make_unique<ShoveAbility>());
}

void AbdurRehman::BuildDialogue()
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({"Bro. BRO. Did you see sir's face when I asked that? Legendary. Absolutely legendary.", {}});
    const int kicked = t.Add({"Kicked out? From the best show in the whole university? Never. They'd have to cancel the "
                              "whole season.", {}});
    const int plan = t.Add({"Okay watch this. At eleven-oh-eight I'm asking him what time it is. Timing is everything, "
                            "my friend. Timing. Is. Everything.", {}});
    const int deja = t.Add({"Deja vu? ...Okay, don't laugh. My phone's been saying eleven-oh-something for, like, "
                            "forever. I thought it was broken. I restarted it twice.", {}});
    const int time = t.Add({"Eleven-something. Ask me again in two minutes and it'll still be eleven-something. That's "
                            "the joke. Get it? ...No? Tough crowd.", {}});
    const int scared = t.Add({"...Then what is it? Bro, you're scaring me. Fahad! FAHAD. He's being weird. ...Fahad "
                              "never answers me.", {}});
    const int letGo = t.Add({"...He goes quiet. Then he laughs, softer than usual. Yeah. Yeah, okay. Let it end. I'll study. "
                             "Probably. ...Thanks, bro.", {}});
    dejaVuNode_ = t.Add({"You again! Listen, I had the weirdest dream. Sir dropped his marker, everything went grey, and "
                         "then this huge white light. Then I woke up. In class. Which, okay, happens a lot.", {}});

    auto loop2 = [](const DialogueContext& c) { return c.loop >= 2; };
    t.Edit(root).choices = {
        Go("You're going to get us kicked out.", kicked),
        Learn(Go("Haha. Ask him another one.", plan, 1), "abdur-plan",
              "Abdur plans to ask the professor the time at 11:08. He does it every loop."),
        If(loop2, Learn(Go("Weird question. Does today feel like it already happened?", deja, 1), "abdur-deja",
                        "Asked Abdur about deja vu. He says his phone has said 11-something 'forever'.")),
        If([](const DialogueContext& c) { return c.Knows("secret-abdur-rehman") && c.trust >= 1 && !c.Flag("released-abdur"); },
           Mark(Learn(Go("The exam's going to be fine, Abdur. You can let this lecture end.", letGo, 1), "released-abdur-ever",
                      "I told Abdur he could let the lecture end. He let go of 11:08."),
                "released-abdur")),
        End("Later."),
    };
    t.Edit(letGo).choices = {End("Anytime.")};
    t.Edit(kicked).choices = {End("Fine."), Go("Seriously, what time is it?", time)};
    t.Edit(plan).choices = {End("Classic.", 1)};
    t.Edit(time).choices = {End("...Right.")};
    t.Edit(deja).choices = {
        Learn(Go("It's not your phone.", scared, 1), "abdur-knows",
              "Abdur has noticed the time too. He just doesn't understand it yet."),
        End("Probably just broken."),
    };
    t.Edit(scared).choices = {End("Forget I said anything.")};
    t.Edit(dejaVuNode_).choices = {Go("That wasn't a dream.", scared, 1), End("Weird dream, man.")};
}

int AbdurRehman::DialogueStart(const DialogueContext& ctx) const
{
    return (ctx.loop >= 3 && ctx.Knows("abdur-knows")) ? dejaVuNode_ : 0;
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
FahadAhmed::FahadAhmed(Vector3 seat, const TextureBank& textures, bool copy)
    : NPC("Fahad Ahmed", "Composed. Probably thinking about tea", FahadLook(copy), seat, 0.0f, textures, 202), seat_(seat)
{
    pose_ = target_ = Pose::Seated();
    blendSpeed_ = 4.0f;    // calm, unhurried movements
    StartActivity(Composed, 4.0f);
    BuildDialogue();
    abilities_.push_back(std::make_unique<TeaRunAbility>());
    abilities_.push_back(std::make_unique<SwitchboardAbility>());
    abilities_.push_back(std::make_unique<TimeCheckAbility>());
}

void FahadAhmed::BuildDialogue()
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({"Hm?", {}});
    const int quiet = t.Add({"I talk when there's something worth saying.", {}});
    const int tea = t.Add({"Every class. Ten, fifteen minutes in. The canteen chai is the only thing in this university "
                           "that's on time.", {}});
    const int knew = t.Add({"...He raises an eyebrow. How do you know the minute? Fine. Since you're so observant: the "
                            "canteen uncle told me it's been eleven o'clock all morning. I thought he was joking.", {}});
    const int bring = t.Add({"If you're still here when I'm back.", {}});
    walkingNode_ = t.Add({"Not now. Chai waits for no one.", {}});
    afterTeaNode_ = t.Add({"Chai's good today. Same as yesterday. Same as... every day, actually.", {}});
    const int stay = t.Add({"He looks at the door for a long moment. ...One day without chai. For you. He leans back and, "
                            "for the first time, actually listens to the lecture.", {}});
    const int kettle = t.Add({"That he's been pouring from the same kettle since eleven. It never runs out. He laughed. "
                              "I didn't.", {}});

    t.Edit(root).choices = {
        Go("Not much of a talker, huh?", quiet),
        Learn(Go("Going for tea soon?", tea, 1), "fahad-tea-time", "Fahad leaves for chai at about 11:03. Every time."),
        If([](const DialogueContext& c) { return c.Knows("fahad-tea-time") && c.loop >= 2; },
           Learn(Go("You'll leave for chai at 11:03. Right after Abdur's joke.", knew, 2), "fahad-canteen",
                 "Fahad: the canteen uncle says it has been 11 o'clock all morning. It's not just this room.")),
        If([](const DialogueContext& c) { return c.Knows("secret-fahad-ahmed") && !c.Flag("released-fahad"); },
           Mark(Learn(Go("Skip the chai today, Fahad. Stay till the end of the lecture.", stay, 2), "released-fahad-ever",
                      "Fahad skipped his chai and stayed. He let go of 11:03."),
                "released-fahad")),
        End("Nothing."),
    };
    t.Edit(stay).choices = {End("Thanks, Fahad.")};
    t.Edit(quiet).choices = {End("Fair enough.", 1)};
    t.Edit(tea).choices = {Go("Bring me one.", bring), End("Enjoy.")};
    t.Edit(knew).choices = {End("He wasn't joking.", 1)};
    t.Edit(bring).choices = {End("Deal.")};
    t.Edit(walkingNode_).choices = {End("...Okay.")};
    t.Edit(afterTeaNode_).choices = {
        If([](const DialogueContext& c) { return c.Knows("fahad-canteen"); },
           Learn(Go("What exactly did the canteen uncle say?", kettle, 1), "kettle",
                 "The canteen kettle never runs out. Whatever is holding this moment, it isn't only this classroom.")),
        End("Enjoy it."),
    };
    t.Edit(kettle).choices = {End("...Thanks, Fahad.")};
}

int FahadAhmed::DialogueStart(const DialogueContext&) const
{
    if (tea_ == Tea::Leaving || tea_ == Tea::Returning) return walkingNode_;
    if (tea_ == Tea::Back) return afterTeaNode_;
    return 0;
}

void FahadAhmed::OnLoopFlag(const std::string& flag)
{
    if (flag == "released-fahad") skipTea_ = true;
}

void FahadAhmed::CompleteTeaRun()
{
    tea_ = Tea::Back;
    visible_ = true;
}

float FahadAhmed::DoorOpen() const
{
    if (!visible_) return 0.0f;
    const float d = Vector2Distance({position_.x, position_.z}, {6.0f, 3.4f});
    return Clamp(1.0f - (d - 0.7f) / 0.9f, 0.0f, 1.0f);
}

// The chai routine: stand up, walk out of the door, come back with tea.
bool FahadAhmed::TeaRun(float dt)
{
    const std::array<Vector3, 4> path{{{4.75f, 0, seat_.z}, {4.75f, 0, 3.4f}, {5.6f, 0, 3.4f}, {6.8f, 0, 3.4f}}};

    if (tea_ == Tea::Waiting && minute_ >= LeaveAt && !skipTea_) {
        tea_ = Tea::Leaving;
        pathIndex_ = 0;
    }
    Pose p = Pose::Standing();
    p.smile = 0.15f;
    switch (tea_) {
    case Tea::Waiting:
    case Tea::Back:
        return false;
    case Tea::Leaving:
        if (WalkTowards(path[pathIndex_], 0.9f, dt, p) && ++pathIndex_ == path.size()) {
            tea_ = Tea::Away;
            visible_ = false;
        }
        break;
    case Tea::Away:
        if (minute_ >= BackAt) {
            tea_ = Tea::Returning;
            visible_ = true;
            pathIndex_ = path.size() - 1;
            rightItem_ = HeldItem::TeaCup;
        }
        return true;
    case Tea::Returning: {
        rightItem_ = HeldItem::TeaCup;
        const Vector3 goal = (pathIndex_ == static_cast<size_t>(-1)) ? seat_ : path[pathIndex_];
        if (WalkTowards(goal, 0.8f, dt, p)) {
            if (pathIndex_ == static_cast<size_t>(-1)) tea_ = Tea::Back;
            else --pathIndex_;   // wraps to "seat" after index 0
        }
        p.arm[1] = {38.0f, 6.0f, 0.0f, 82.0f};   // carefully carrying the cup
        break;
    }
    }
    target_ = p;
    return true;
}

void FahadAhmed::Think(float dt)
{
    if (TeaRun(dt)) return;
    if (tea_ == Tea::Back) TurnTowards(0.0f, dt);
    const bool hasTea = (tea_ == Tea::Back);

    if (ActivityFinished()) {
        const float roll = Random(0.0f, 1.0f);
        if (activity_ != Composed) StartActivity(Composed, Random(5.0f, 9.0f));
        else if (roll < 0.4f) StartActivity(CheckWatch, Random(2.5f, 3.5f));
        else if (roll < 0.7f) StartActivity(hasTea ? SipTea : CheckWatch, Random(3.5f, 4.5f));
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
    // After his tea run, the chai cup waits on the writing pad between sips.
    if (tea_ == Tea::Back && rightItem_ != HeldItem::TeaCup) {
        const Vector3 c{seat_.x + 0.3f, 0.762f, seat_.z - 0.14f};
        r.Draw(Shape::Cylinder, xf::Compose(c, {0.038f, 0.085f, 0.038f}), {246, 244, 238, 255});
        r.Draw(Shape::Cylinder, xf::Compose({c.x, c.y + 0.08f, c.z}, {0.034f, 0.004f, 0.034f}), {150, 98, 60, 255});
    }
}

// =================================================================== Sami
SamiMunir::SamiMunir(Vector3 seat, const TextureBank& textures, bool copy)
    : NPC("Sami Munir", "Writing down every word", SamiLook(copy), seat, 0.0f, textures, 303), seat_(seat)
{
    pose_ = target_ = Pose::Seated();
    rightItem_ = HeldItem::Pen;
    StartActivity(Write, 5.0f);
    BuildDialogue();
    abilities_.push_back(std::make_unique<NotesAbility>());
    abilities_.push_back(std::make_unique<DecodeAbility>());
    abilities_.push_back(std::make_unique<AskQuestionAbility>());
}

void SamiMunir::BuildDialogue()
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({"Sorry, I'm trying to get this down. Constructor, encapsulation, inheritance...", {}});
    const int later = t.Add({"Maybe after class. No offence. Things get lost if I stop writing.", {}});
    const int notes = t.Add({"Fine, quickly. ...Wait. Who wrote this? 'loop #?' ... 'who holds the ref?' That's my "
                             "handwriting. I don't remember writing it.", {}});
    const int topic = t.Add({"Object lifetime. Constructors first, destructors last. He keeps saying the destructor part "
                             "is the important one. I'm underlining it.", {}});
    const int bet = t.Add({"References? He hasn't even put the slide up. ...He flips back through his pages, frowning. "
                           "Okay. If you're right, I'll show you my notes.", {}});
    const int done = t.Add({"Sami writes one last line, underlines it twice... and closes the notebook. Complete. "
                            "He looks lighter somehow.", {}});
    wonBetNode_ = t.Add({"You were right. References, exactly when you said. ...How? Here. Look at my notes. Tell me I'm "
                         "not losing it.", {}});

    t.Edit(root).choices = {
        If([](const DialogueContext& c) { return c.trust < 1; }, Go("Can I see your notes?", later)),
        If([](const DialogueContext& c) { return c.trust >= 1; },
           Learn(Go("Can I see your notes?", notes, 1), "sami-notes",
                 "Sami's notebook has notes he doesn't remember writing: 'loop #?' and 'who holds the ref?'")),
        Go("What's the lecture about?", topic, 1),
        If([](const DialogueContext& c) { return c.loop >= 2 && c.minute < 5.4f; },
           Learn(Go("Sir is going to start talking about references at 11:05.", bet, 1), "sami-bet",
                 "Told Sami the lecture reaches references at 11:05. He'll show me his notes if I'm right.")),
        If([](const DialogueContext& c) {
               return c.Knows("secret-sami-munir") && c.Knows("secret-the-professor") && !c.Flag("released-sami");
           },
           Mark(Learn(Go("The answer for your notes: the professor holds the reference. You can close the notebook.", done, 2),
                      "released-sami-ever", "I gave Sami the answer for his notes. He closed the notebook."),
                "released-sami")),
        End("Never mind."),
    };
    t.Edit(done).choices = {End("Good notes, Sami.")};
    t.Edit(later).choices = {End("Okay.")};
    t.Edit(notes).choices = {End("Maybe you've written it before.", 1)};
    t.Edit(topic).choices = {End("Thanks, Sami.")};
    t.Edit(bet).choices = {End("Deal.")};
    t.Edit(wonBetNode_).choices = {
        Learn(Go("Show me.", notes, 2), "sami-notes",
              "Sami's notebook has notes he doesn't remember writing: 'loop #?' and 'who holds the ref?'"),
    };
}

int SamiMunir::DialogueStart(const DialogueContext& ctx) const
{
    return (ctx.Knows("sami-bet") && ctx.minute >= 5.4f) ? wonBetNode_ : 0;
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

    if (closed_ && activity_ == Write) activity_ = LookUp;   // the notes are complete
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

void SamiMunir::OnLoopFlag(const std::string& flag)
{
    if (flag == "released-sami") closed_ = true;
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
