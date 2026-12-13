#include "gameplay/Powers.h"

#include "actors/Cast.h"
#include "audio/AudioManager.h"
#include "entities/Player.h"
#include "gameplay/Sandbox.h"
#include "loop/LoopManager.h"
#include "modes/GameMode.h"
#include "raymath.h"
#include "world/Classroom.h"
#include "world/Fixtures.h"

#include <cctype>

std::string SecretOf(const std::string& name)
{
    if (name == "Abdur Rehman")
        return "Abdur is terrified of the exam that comes after this lecture. If the lecture never ends, the exam never "
               "comes. He holds on to 11:08, his joke, his favourite minute.";
    if (name == "Fahad Ahmed")
        return "Fahad holds on to his chai at 11:03, the one calm moment in his day. He walks out of that door every "
               "loop, and the canteen kettle never empties.";
    if (name == "Sami Munir")
        return "Sami holds on to his notes. He writes 'who holds the ref?' in every loop and can't close the notebook "
               "until the notes are complete.";
    if (name == "The Professor")
        return "This is the professor's last lecture before he retires. If he finishes the sentence about the "
               "destructor, it's over. He drops the marker so he never has to.";
    return "Nothing. They are only an echo.";
}

bool LecturePower::TryUse(World& w)
{
    if (!Unlocked(w)) {
        w.Toast(name_ + " is locked. Understand that part of the lecture first (hear it again in a later loop).");
        return false;
    }
    if (used_ >= usesPerLoop_) {
        w.Toast(name_ + " is spent for this loop.");
        return false;
    }
    if (!Use(w)) return false;
    ++used_;
    if (w.audio) w.audio->PlayUi(Sfx::PowerUp, 0.8f, 0.8f);
    return true;
}

// ---------------------------------------------------------------- powers
bool EncapsulationPower::Use(World& w)
{
    w.xraySeconds = 10.0f;
    w.Toast("Encapsulation: private things are visible for 10 seconds.");
    return true;
}

bool InheritancePower::Use(World& w)
{
    const NPC* npc = w.cast.LookedAt(w.player.GetCamera(), 6.0f);
    if (!npc) {
        w.Toast("Look at someone to inherit what they know.");
        return false;
    }
    std::string secret = SecretOf(npc->Name());
    if (w.mode) secret = w.mode->InheritanceReveal(*npc, secret, w);
    std::string key = npc->Name();
    for (char& c : key) c = static_cast<char>(c == ' ' ? '-' : std::tolower(static_cast<unsigned char>(c)));
    w.Learn("secret-" + key, "Inherited from " + npc->Name() + ": " + secret);
    w.Toast("You inherit what " + npc->Name() + " knows. (Journal updated.)");
    return true;
}

bool PolymorphismPower::Use(World& w)
{
    const Vector3 eye = w.Eye(), f = w.Forward();
    struct Target { const char* id; Vector3 at; };
    const Target targets[] = {{"clock", w.classroom.Clock().Centre()}, {"projector", {0.2f, 1.85f, -4.7f}},
                              {"fan", {-1.9f, 2.67f, 0.0f}}};
    const Target* best = nullptr;
    float bestDot = 0.93f;
    for (const Target& t : targets) {
        const float d = Vector3DotProduct(f, Vector3Normalize(Vector3Subtract(t.at, eye)));
        if (d > bestDot) { bestDot = d; best = &t; }
    }
    if (!best) {
        w.Toast("Polymorphism: look at the clock, the projector or a fan.");
        return false;
    }
    const std::string id = best->id;
    if (id == "clock") {
        w.loop.Skip(-1.0f);
        w.Toast("The clock runs BACKWARDS. You get a minute back.");
        w.Learn("poly-clock", "Polymorphism on the clock: it runs backwards and gives back a minute.");
    } else if (id == "projector") {
        w.classroom.SetPower(Power::Projector, true);
        w.classroom.ProjectorMessage("~Lecture() { release(everything); }");
        w.Toast("The projector shows a slide nobody made.");
        w.Learn("poly-projector", "Polymorphism on the projector. It showed: \"~Lecture() { release(everything); }\". The "
                                  "destructor. Someone has to call it.");
    } else {
        w.sandbox.Whirl();
        w.Toast("The fan spins backwards and everything loose flies up!");
        w.chaos.Add(15.0f);
    }
    return true;
}

bool ConstructorPower::Use(World& w)
{
    if (!w.sandbox.Held()) {
        w.Toast("Hold something first. The constructor will keep it alive through the reset.");
        return false;
    }
    w.sandbox.KeepHeld();
    w.Toast("Constructor: the " + w.sandbox.Held()->Name() + " will survive the next reset.");
    return true;
}

// --------------------------------------------------------------- power set
PowerSet::PowerSet()
{
    powers_.push_back(std::make_unique<EncapsulationPower>());
    powers_.push_back(std::make_unique<InheritancePower>());
    powers_.push_back(std::make_unique<PolymorphismPower>());
    powers_.push_back(std::make_unique<ConstructorPower>());
}

void PowerSet::NewLoop()
{
    for (auto& p : powers_) p->NewLoop();
}

void PowerSet::HearLecture(const std::string& line, World& w)
{
    if (w.Loop() < 2) return;   // you only understand it the second time round
    struct Teach { const char* word; const char* topic; const char* name; int key; };
    const Teach teach[] = {{"Encapsulation.", "encapsulation", "Encapsulation", 5},
                           {"Inheritance.", "inheritance", "Inheritance", 6},
                           {"Polymorphism.", "polymorphism", "Polymorphism", 7},
                           {"begins with a constructor", "constructor", "Constructor", 8}};
    for (const Teach& t : teach) {
        if (line.find(t.word) == std::string::npos) continue;
        if (w.Learn(std::string("power-") + t.topic,
                    std::string("I finally understood ") + t.name + ". It's not just theory in here; it works on the room. "
                    "(Power: key " + std::to_string(t.key) + ")"))
            w.Toast(std::string("POWER UNLOCKED: ") + t.name + "  (press " + std::to_string(t.key) + ")");
    }
}
