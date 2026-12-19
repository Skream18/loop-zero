#include "areas/Crowd.h"

#include "raymath.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {

// ------------------------------------------------------------------- looks
template <typename T>
const T& Pick(std::mt19937& rng, const std::vector<T>& v)
{
    return v[std::uniform_int_distribution<size_t>(0, v.size() - 1)(rng)];
}

Color Lighter(Color c)
{
    auto f = [](unsigned char v) { return static_cast<unsigned char>(std::min(255, v + 24)); };
    return {f(c.r), f(c.g), f(c.b), c.a};
}

float Chance(std::mt19937& rng) { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); }

Appearance MakeLook(Kind kind, unsigned seed)
{
    std::mt19937 rng(seed);
    const std::vector<Color> skins{{198, 152, 122, 255}, {186, 140, 110, 255}, {172, 124, 96, 255}, {206, 162, 132, 255}, {158, 112, 86, 255}};
    const std::vector<Color> hairs{{26, 21, 19, 255}, {44, 32, 26, 255}, {70, 50, 34, 255}, {18, 16, 16, 255}};
    const std::vector<Color> shirts{{70, 110, 150, 255}, {176, 60, 60, 255}, {60, 120, 90, 255}, {230, 230, 224, 255},
                                    {44, 44, 52, 255},   {150, 110, 70, 255}, {110, 82, 140, 255}, {214, 186, 96, 255},
                                    {120, 150, 170, 255}, {90, 96, 60, 255}};
    const std::vector<Color> pants{{52, 82, 130, 255}, {30, 30, 34, 255}, {150, 130, 100, 255}, {90, 92, 98, 255}, {60, 70, 100, 255}};
    const std::vector<Color> shoes{{232, 230, 222, 255}, {40, 36, 34, 255}, {96, 60, 38, 255}};
    const std::vector<Color> caps{{92, 98, 76, 255}, {40, 52, 90, 255}, {150, 50, 50, 255}, {60, 60, 64, 255}, {210, 200, 180, 255}};

    Appearance a;
    a.skin = Pick(rng, skins);
    a.hairColor = Pick(rng, hairs);
    a.height = 0.95f + Chance(rng) * 0.11f;
    a.shoulderWidth = 0.96f + Chance(rng) * 0.1f;
    a.shoes = Pick(rng, shoes);
    a.soles = {236, 234, 228, 255};
    const float hair = Chance(rng);
    a.hair = hair < 0.4f ? HairStyle::Curly : hair < 0.6f ? HairStyle::CurlyFull : HairStyle::Cap;
    a.capColor = Pick(rng, caps);
    a.stubble = Chance(rng) < 0.2f;
    a.beard = Chance(rng) < 0.3f;
    a.moustache = Chance(rng) < 0.15f;
    a.glasses = Chance(rng) < 0.15f;

    const float t = Chance(rng);
    a.top = t < 0.45f ? Top::ButtonShirt : Top::Polo;
    a.sleeves = a.top == Top::Polo ? Sleeves::Short : (Chance(rng) < 0.6f ? Sleeves::Rolled : Sleeves::Long);
    a.shirt = Pick(rng, shirts);
    a.trim = Lighter(a.shirt);   // cuffs: a touch lighter
    a.pants = Pick(rng, pants);
    a.belt = a.top == Top::ButtonShirt;
    a.watchLeft = Chance(rng) < 0.3f;

    switch (kind) {
    case Kind::Cricketer:
    case Kind::Basketballer:
    case Kind::Footballer: {
        const std::vector<Color> kit{{200, 50, 50, 255}, {40, 90, 170, 255}, {240, 200, 40, 255}, {40, 150, 90, 255}, {236, 236, 232, 255}};
        a.top = Top::Polo;
        a.sleeves = Sleeves::Short;
        a.shirt = Pick(rng, kit);
        a.trim = a.shirt;
        a.pants = kind == Kind::Cricketer ? Color{236, 236, 232, 255} : Color{30, 30, 36, 255};
        a.belt = false;
        a.shoes = {236, 236, 232, 255};
        break;
    }
    case Kind::Groundskeeper:
        a.top = Top::Polo;
        a.sleeves = Sleeves::Long;
        a.shirt = {120, 130, 86, 255};
        a.pants = {96, 84, 66, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {170, 156, 120, 255};
        a.moustache = true;
        break;
    case Kind::Staff:
        a.top = Top::ButtonShirt;
        a.sleeves = Sleeves::Long;
        a.shirt = {232, 232, 226, 255};
        a.trim = a.shirt;
        a.pants = {40, 42, 52, 255};
        a.belt = true;
        a.hair = HairStyle::Curly;
        break;
    case Kind::Janitor:   // the hi-vis vest and beanie from the basement photo
        a.top = Top::Polo;
        a.sleeves = Sleeves::Long;
        a.shirt = {190, 216, 46, 255};
        a.trim = {120, 100, 80, 255};
        a.pants = {170, 142, 100, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {92, 58, 40, 255};
        a.moustache = true;
        a.beard = false;
        break;
    case Kind::Guard:
        a.top = Top::Polo;
        a.sleeves = Sleeves::Short;
        a.shirt = {42, 52, 74, 255};
        a.pants = {36, 42, 56, 255};
        a.hair = HairStyle::Cap;
        a.capColor = {36, 44, 66, 255};
        a.moustache = true;
        a.shoes = {30, 28, 28, 255};
        break;
    case Kind::Driver:
        a.top = Top::ButtonShirt;
        a.sleeves = Sleeves::Rolled;
        a.shirt = {206, 200, 186, 255};
        a.trim = a.shirt;
        a.pants = {62, 58, 54, 255};
        a.moustache = true;
        a.hair = HairStyle::CurlyFull;
        break;
    case Kind::Elder:
        a.top = Top::Blazer;
        a.sleeves = Sleeves::Long;
        a.shirt = {110, 100, 92, 255};
        a.trim = {236, 236, 232, 255};
        a.pants = {50, 46, 44, 255};
        a.hair = HairStyle::ShortGrey;
        a.hairColor = {186, 184, 178, 255};
        a.glasses = true;
        a.beard = true;
        a.shoes = {32, 27, 25, 255};
        break;
    case Kind::Student:
        break;
    }
    return a;
}

// ---------------------------------------------------------------- personas
using Topic = Pedestrian::Topic;
using Persona = Pedestrian::Persona;

const Persona& PersonaFor(Kind kind)
{
    static const Persona student{
        "Student", "Oh, hey. Are you late for the assignment submission too?",
        {{"Which way is the main gate?", "Past the bus stand, then straight along the road. You can't miss the blue-and-white kerbs.", "", "", false},
         {"Anything good at the cafeteria?", "The samosas run out by noon. The chai never does, obviously.", "", "", false},
         {"Does today feel strange to you?", "Strange? It's eleven-something. It's always eleven-something lately. I've stopped checking my phone.",
          "area-student-time", "A student outside says it's \"always eleven-something lately\". It isn't only the classroom.", true}}};
    static const Persona cricketer{
        "Cricket player", "Watch out, the ball comes flying from nowhere out here!",
        {{"Who's winning?", "Nobody's counting. We've been playing since morning... or was that yesterday?", "", "", false},
         {"Can I join in?", "Come back with your own bat and we'll talk.", "", "", false},
         {"What's the white cover on the pitch?", "The groundsman's pride. He only takes it off if there's no chance of rain, which is never.", "", "", false}}};
    static const Persona groundskeeper{
        "Groundskeeper", "Mind the pitch. Eleven years I've been rolling that strip.",
        {{"Why is the field so dry?", "Winter. It greens up in spring. Every year it's the same, and every year they ask.", "", "", false},
         {"What's under that white sheet?", "The pitch. Please don't step on it.", "", "", false},
         {"Do you ever lose track of time out here?", "Funny you say that. The sun hasn't moved from that spot in what feels like hours.",
          "area-groundskeeper-sun", "The groundskeeper says the sun hasn't moved from the same spot for hours. The loop reaches outside the classroom.", true}}};
    static const Persona basketballer{
        "Basketball player", "Want to shoot some hoops? We need one more.",
        {{"Whose court is this?", "Ours until the next match. The sports office books it.", "", "", false},
         {"What are they building behind the court?", "Another block. They've been \"finishing it next semester\" for three years.", "", "", false},
         {"How's the game going?", "Tied. Again.", "", "", false}}};
    static const Persona footballer{
        "Futsal player", "Futsal is in the cage tonight. Keep clear of the net!",
        {{"Is there a league?", "Inter-department. Computing always loses in the final. We're due.", "", "", false},
         {"Can I book the cage?", "Ask at the sports office, in the cream building. Bring your student card.", "", "", false},
         {"Who's the best player?", "The one who isn't talking right now.", "", "", false}}};
    static const Persona staff{
        "Sports office", "The sports office is open until five. What can I do for you?",
        {{"How do I join a team?", "Register at the desk with your student card. Trials are on Mondays.", "", "", false},
         {"What's the fitness center like?", "Treadmills, weights, and an AC that only works when it feels like it.", "", "", false},
         {"Is anything odd going on today?", "Only that the same notice has been on the board all week. I keep taking it down.", "", "", false}}};
    static const Persona janitor{
        "Janitorial staff", "Careful, the floor's wet. Walk on the dry side, please.",
        {{"Where am I?", "Basement of Block III. Classrooms down this side, labs round the corner, and the art studio below.", "", "", false},
         {"Long shift?", "Since six. Same floor, same mop. A man gets used to it.", "", "", false},
         {"Has anyone been acting strange lately?", "Strange? The professors keep saying the same lines to the same faces. I just mop and don't ask.",
          "area-janitor-loop", "The janitor has noticed the professors repeating themselves. He mops and doesn't ask.", true}}};
    static const Persona guard{
        "Security guard", "Good morning. Please keep to the path.",
        {{"Where do the buses leave from?", "The stand across the road. White buses, blue stripes, you can't miss them.", "", "", false},
         {"Is the gate open?", "Until six. After that you need a pass.", "", "", false},
         {"Seen anything unusual?", "A lot of people walking in circles. Last term it was worse.", "", "", false}}};
    static const Persona driver{
        "Bus driver", "Route twelve leaves when it fills up. Not before.",
        {{"Where does route twelve go?", "Down to the city and back. Same route for nine years.", "", "", false},
         {"What time does it leave?", "When the last student sits down. Not a minute earlier.", "", "", false},
         {"Does it ever feel like the day repeats?", "Every day repeats on this route, my friend. That's the job.", "", "", false}}};
    static const Persona elder{
        "Senior faculty", "Ah, a student. Shouldn't you be in class?",
        {{"Which department is this?", "Block three: Humanities, Management Sciences, Biosciences. And the art studio in the basement.", "", "", false},
         {"Do you know the OOP professor?", "A quiet man. Retiring soon. He's given nearly five thousand lectures and never missed one.",
          "area-elder-lectures", "A senior teacher says the OOP professor has given nearly five thousand lectures. That matches the register in his drawer.", true},
         {"Any advice for exams?", "Read the question. Then read it again. Then, if you still have time, read it once more.", "", "", false}}};
    switch (kind) {
    case Kind::Cricketer: return cricketer;
    case Kind::Groundskeeper: return groundskeeper;
    case Kind::Basketballer: return basketballer;
    case Kind::Footballer: return footballer;
    case Kind::Staff: return staff;
    case Kind::Janitor: return janitor;
    case Kind::Guard: return guard;
    case Kind::Driver: return driver;
    case Kind::Elder: return elder;
    default: return student;
    }
}

const char* kNames[] = {"Ali Hassan", "Hamza Tariq", "Usman Raza", "Bilal Ahmed", "Zain Malik", "Saad Iqbal",
                        "Omar Farooq", "Danish Khan", "Talha Mehmood", "Faisal Nawaz", "Imran Shah", "Rizwan Ali",
                        "Junaid Akhtar", "Kamran Butt", "Waqas Ahmed", "Nabeel Aslam", "Shoaib Khan", "Asad Mirza",
                        "Haris Javed", "Mohsin Rafiq", "Adeel Siddiqui", "Fahim Zaman", "Haroon Sheikh", "Taimoor Gill"};
constexpr int kNameCount = static_cast<int>(sizeof(kNames) / sizeof(kNames[0]));

} // namespace

// ================================================================ Pedestrian
Pedestrian::Pedestrian(std::string name, const Persona& persona, const Appearance& look, std::vector<Vector3> route,
                       float speed, float yawDeg, const TextureBank& textures, unsigned seed)
    : NPC(std::move(name), persona.role, look, route.front(), yawDeg, textures, seed), route_(std::move(route)),
      speed_(speed), faceYaw_(yawDeg)
{
    blendSpeed_ = 7.0f;
    BuildDialogue(persona);
    // Start somewhere in the middle of the day: some walking, some resting.
    if (route_.size() > 1) {
        next_ = 1;
        StartActivity(Walk, 1e6f);
        activityTime_ = Random(0.0f, 1.0f);
    } else {
        StartRest();
        activityTime_ = Random(0.0f, 2.0f);
    }
}

void Pedestrian::BuildDialogue(const Persona& persona)
{
    DialogueTree& t = dialogue_;
    const int root = t.Add({persona.greeting, {}});
    std::vector<int> answers;
    for (const Topic& topic : persona.topics) answers.push_back(t.Add({topic.answer, {}}));

    std::vector<DialogueChoice> choices;
    for (size_t i = 0; i < persona.topics.size(); ++i) {
        const Topic& topic = persona.topics[i];
        DialogueChoice c = Go(topic.question, answers[i], 1);
        if (!topic.key.empty()) c = Learn(c, topic.key, topic.journal);
        if (topic.needsLoop2) c = If([](const DialogueContext& ctx) { return ctx.loop >= 2; }, c);
        choices.push_back(c);
    }
    choices.push_back(End("Never mind."));
    t.Edit(root).choices = choices;
    for (int a : answers) t.Edit(a).choices = {Go("Anything else?", root), End("Thanks, bye.", 1)};
}

void Pedestrian::StartRest()
{
    const float roll = Random(0.0f, 1.0f);
    const bool walker = route_.size() > 1;
    const float length = walker ? Random(1.5f, 5.0f) : Random(5.0f, 11.0f);
    if (roll < 0.45f) {
        StartActivity(Idle, length);
    } else if (roll < 0.7f) {
        StartActivity(Phone, length);
    } else {
        StartActivity(Chat, length);
        Chatter(length);
    }
    faceYaw_ = yawDeg_ + Random(-60.0f, 60.0f);
}

void Pedestrian::Think(float dt)
{
    Pose p = Pose::Standing();

    // Wave hello the first time you come close.
    if (!greeted_ && PlayerNear(5.5f)) {
        greeted_ = true;
        StartActivity(Greet, 2.2f);
    }

    if (activity_ == Walk) {
        if (WalkTowards(route_[next_], speed_, dt, p)) {
            next_ = (next_ + 1) % route_.size();
            StartRest();
        }
        target_ = p;
        return;
    }

    const float t = time_;
    switch (activity_) {
    case Greet:
        TurnTowards(std::atan2(-(playerEye_.x - position_.x), -(playerEye_.z - position_.z)) * RAD2DEG, dt, 4.0f);
        p.arm[1] = {150.0f + std::sin(t * 9.0f) * 14.0f, 14.0f, 0.0f, 24.0f + std::sin(t * 9.0f) * 16.0f};
        p.smile = 1.0f;
        p.browRaise = 0.6f;
        LookAt(p, playerEye_, 60.0f, 0.3f);
        break;
    case Phone:
        p.arm[1] = {52.0f, 8.0f, -24.0f, 118.0f};
        p.headPitch = -26.0f;
        p.spinePitch = 3.0f;
        p.headYaw = std::sin(t * 0.5f) * 6.0f;
        break;
    case Chat:
        TurnTowards(faceYaw_, dt, 1.5f);
        p.arm[0] = {40.0f + std::sin(t * 2.4f) * 16.0f, 16.0f, 12.0f, 72.0f + std::sin(t * 2.0f) * 14.0f};
        p.smile = 0.5f;
        break;
    default:   // Idle: shift weight, look about
        TurnTowards(faceYaw_, dt, 1.2f);
        p.spineRoll = std::sin(t * 0.7f) * 2.0f;
        p.headYaw = std::sin(t * 0.45f + position_.x) * 28.0f;
        p.arm[0].pitch = std::sin(t * 0.8f) * 4.0f;
        break;
    }
    // Notice you when you stand close.
    if (activity_ != Greet && PlayerNear(2.6f)) {
        LookAt(p, playerEye_, 60.0f, 0.25f);
        p.smile = std::max(p.smile, 0.3f);
    }

    if (ActivityFinished()) {
        if (route_.size() > 1) StartActivity(Walk, 1e6f);
        else StartRest();
    }
    target_ = p;
}

void Pedestrian::CollectColliders(std::vector<BoundingBox>& out) const
{
    out.push_back({{position_.x - 0.28f, 0, position_.z - 0.28f}, {position_.x + 0.28f, 1.8f, position_.z + 0.28f}});
}

// ===================================================================== Crowd
void Crowd::Add(Kind kind, std::vector<Vector3> route, float speed, float yawDeg)
{
    const int n = counter_++;
    const unsigned seed = static_cast<unsigned>(1000 + n * 37);
    people_.push_back(std::make_unique<Pedestrian>(kNames[n % kNameCount], PersonaFor(kind), MakeLook(kind, seed),
                                                   std::move(route), speed, yawDeg, textures_, seed));
}

void Crowd::Enter(int area)
{
    people_.clear();
    counter_ = area * 5;   // different names in different places
    using V = Vector3;
    switch (area) {
    case 0:   // cricket ground
        Add(Kind::Cricketer, {V{-8, 0, 30}, V{-2, 0, 26}, V{6, 0, 30}}, 1.1f);
        Add(Kind::Cricketer, {V{-26, 0, -12}, V{-18, 0, -22}, V{-30, 0, -24}}, 2.0f);
        Add(Kind::Cricketer, {V{20, 0, 12}, V{26, 0, 20}, V{14, 0, 22}}, 1.6f);
        Add(Kind::Cricketer, {V{2.0f, 0, -13.5f}}, 1.0f, 180);
        Add(Kind::Groundskeeper, {V{6.0f, 0, -7}, V{6.0f, 0, -1}}, 0.7f);
        Add(Kind::Cricketer, {V{-38, 0, 28}}, 1.0f, 120);
        Add(Kind::Student, {V{-36, 0, 6}, V{-36, 0, -8}}, 1.0f);
        break;
    case 1:   // sports complex
        Add(Kind::Basketballer, {V{-14, 0.1f, 0}, V{-8, 0.1f, 4}, V{-12, 0.1f, 8}}, 1.8f);
        Add(Kind::Basketballer, {V{-2, 0.1f, -2}, V{2, 0.1f, 6}, V{-6, 0.1f, 2}}, 1.6f);
        Add(Kind::Basketballer, {V{6, 0.1f, -3}, V{8, 0.1f, 5}}, 1.4f);
        Add(Kind::Basketballer, {V{-10, 0.1f, -4}, V{-4, 0.1f, 9}}, 1.5f);
        Add(Kind::Student, {V{-20, 0.03f, 14}, V{14, 0.03f, 14}}, 1.0f);
        Add(Kind::Student, {V{10, 0.03f, 13}, V{-18, 0.03f, 15}}, 1.1f);
        Add(Kind::Staff, {V{12, 0.1f, -15.5f}}, 1.0f, 0);
        Add(Kind::Student, {V{-10, 0.1f, -13}}, 1.0f, 90);
        Add(Kind::Student, {V{-8.6f, 0.1f, -13}}, 1.0f, -90);
        Add(Kind::Footballer, {V{30, 0.03f, 6}, V{40, 0.03f, 10}, V{34, 0.03f, 15}}, 2.0f);
        Add(Kind::Footballer, {V{42, 0.03f, 16}, V{28, 0.03f, 12}, V{38, 0.03f, 5}}, 1.9f);
        break;
    case 2:   // basement
        Add(Kind::Janitor, {V{-27.5f, 0, -28}, V{-27.5f, 0, 4}}, 0.6f);
        Add(Kind::Student, {V{-0.7f, 0, 2}, V{-0.4f, 0, -27}}, 1.1f);
        Add(Kind::Student, {V{0.8f, 0, -26}, V{0.7f, 0, 0}}, 1.0f);
        Add(Kind::Student, {V{-0.9f, 0, -10}}, 1.0f, 90);
        Add(Kind::Student, {V{0.0f, 0, -10.8f}}, 1.0f, -90);
        Add(Kind::Student, {V{-20, 0, -31.5f}, V{-6, 0, -31.5f}}, 1.0f);
        Add(Kind::Student, {V{-28.0f, 0, -4}, V{-27.0f, 0, -24}}, 1.1f);
        Add(Kind::Elder, {V{-28.2f, 0, -8}}, 1.0f, 90);
        break;
    case 3:   // Academic Block III
        Add(Kind::Student, {V{-10, 0.03f, 8}, V{30, 0.03f, 9}}, 1.2f);
        Add(Kind::Student, {V{33, 0.03f, 10}, V{-8, 0.03f, 6}}, 1.0f);
        Add(Kind::Student, {V{0, 0.03f, 0}, V{20, 0.03f, -2}}, 0.9f);
        Add(Kind::Student, {V{14, 0.03f, -1.5f}}, 1.0f, 90);
        Add(Kind::Student, {V{15.2f, 0.03f, -1.5f}}, 1.0f, -90);
        Add(Kind::Guard, {V{-36, 0, 30}}, 1.0f, 180);
        Add(Kind::Student, {V{-38, 0, 10}, V{-38, 0, 44}}, 1.1f);
        Add(Kind::Elder, {V{-8, 0.03f, -3}, V{-12, 0.03f, 6}}, 0.7f);
        Add(Kind::Student, {V{-24, 0.03f, 9}}, 1.0f, 200);
        break;
    case 4:   // bus stand
        Add(Kind::Driver, {V{7.0f, 0, -8}}, 1.0f, 90);
        Add(Kind::Driver, {V{7.0f, 0, -0.5f}}, 1.0f, 60);
        Add(Kind::Student, {V{8, 0, -12}, V{20, 0, -4}, V{26, 0, 6}}, 1.1f);
        Add(Kind::Student, {V{22, 0, 2}, V{10, 0, 6}}, 1.0f);
        Add(Kind::Student, {V{9, 0, -2}, V{15, 0, 12}}, 1.2f);
        Add(Kind::Guard, {V{14, 0, 22}}, 1.0f, 180);
        Add(Kind::Student, {V{30, 0, -12}}, 1.0f, 200);
        Add(Kind::Student, {V{26, 0, -14}, V{40, 0, -14}}, 1.0f);
        Add(Kind::Student, {V{-30, 0, 42}, V{40, 0, 42}}, 1.3f);
        Add(Kind::Elder, {V{12, 0, 12}, V{18, 0, 14}}, 0.7f);
        break;
    default:
        break;
    }
}

void Crowd::Update(float dt, Vector3 playerEye)
{
    for (auto& p : people_) {
        p->SetPlayerEye(playerEye);
        p->Update(dt);
    }
}

void Crowd::Draw(Renderer& r) const
{
    for (const auto& p : people_) p->Draw(r);
}

void Crowd::DrawTransparent(Renderer& r) const
{
    for (const auto& p : people_) p->DrawTransparent(r);
}

void Crowd::CollectColliders(std::vector<BoundingBox>& out) const
{
    for (const auto& p : people_) p->CollectColliders(out);
}

const NPC* Crowd::LookedAt(const Camera3D& camera, float maxDistance) const
{
    const Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    const NPC* best = nullptr;
    float bestDot = 0.97f;
    for (const auto& p : people_) {
        const Vector3 chest = Vector3Subtract(p->HeadPosition(), {0, 0.25f, 0});
        const Vector3 to = Vector3Subtract(chest, camera.position);
        const float dist = Vector3Length(to);
        if (dist > maxDistance || dist < 0.05f) continue;
        const float d = Vector3DotProduct(forward, Vector3Scale(to, 1.0f / dist));
        if (d > bestDot) {
            bestDot = d;
            best = p.get();
        }
    }
    return best;
}

NPC* Crowd::TalkTarget(const Camera3D& camera, float maxDistance)
{
    const NPC* seen = LookedAt(camera, maxDistance);
    if (!seen || !seen->CanTalk()) return nullptr;
    for (auto& p : people_)
        if (p.get() == seen) return p.get();
    return nullptr;
}
