// Roam, part three: using things (doors, switches, counters, books, boards)
// and the small menus some of them open.
#include "roam/Roam.h"

#include "areas/Crowd.h"
#include "audio/AudioManager.h"
#include "raymath.h"
#include "ui/Hud.h"

#include <algorithm>
#include <cmath>

namespace {
struct Food { const char* name; int price; float energy; const char* line; };
const Food kMenu[4] = {{"Chai", 50, 45.0f, "Hot, sweet chai. The exam can wait."},
                       {"Samosa", 40, 40.0f, "Crispy samosa with imli chutney."},
                       {"Biryani", 250, 120.0f, "A full plate of biryani. You feel unstoppable."},
                       {"Cold drink", 80, 50.0f, "Ice cold. The empty can is still in your hand."}};

struct BookText { const char* title; std::vector<std::string> pages; };
const BookText kBooks[5] = {
    {"Objects and Classes", {"A class is a plan; an object is the thing built from it. One plan, many houses, and each house has its own furniture.",
                             "Inheritance lets a Bus be a Vehicle. Write the driving once, and every kind of vehicle can drive.",
                             "Polymorphism: call Draw() without asking what it is. The right version answers by itself."}},
    {"A Short History of the Land", {"Five thousand years ago, Mohenjo-daro had straight streets, covered drains and a great public bath.",
                                     "Taxila, a short drive from Islamabad, was a place of learning long before anyone wrote an exam timetable.",
                                     "The Grand Trunk Road has carried travellers for centuries. The chai stops came later, and improved it."}},
    {"Poets of the Subcontinent", {"Allama Iqbal wrote in Urdu and Persian, and asked his readers to rise higher than they thought they could.",
                                   "Faiz Ahmed Faiz wrote about love and justice, often in the same line.",
                                   "A ghazal is made of couplets. Each one can stand alone, like students at a bus stop."}},
    {"Everyday Science", {"A thrown stone falls the same way whether you throw it at a tree or straight ahead: gravity does not care.",
                          "Islamabad's fault lines are why its buildings are designed to sway a little. Let them.",
                          "Dr. Abdus Salam shared the 1979 Nobel Prize in Physics for helping to unite two forces of nature."}},
    {"The Spirit of Cricket", {"1992, Melbourne: Pakistan, nearly out of the tournament, come back to win the World Cup.",
                               "Reverse swing: one side of an old ball is kept shiny, the other goes rough, and the ball bends the wrong way.",
                               "Squash deserves a chapter too: Jahangir Khan once went unbeaten for more than five years."}}};
const char* kBoardTexts[4] = {"Assalam-o-Alaikum!", "Quiz on Monday!", "Pakistan Zindabad!", "OOP is fun (sometimes)"};
const char* kStudyFacts[4] = {"You read about encapsulation: keep the data private, and offer only what others need.",
                              "You solve three past-paper questions. Two of them are even right.",
                              "You summarise the whole chapter on one page. Future you will be grateful.",
                              "You finally understand virtual functions. The lamp seems brighter."};
} // namespace

void Roam::WarmUpTexts()
{
    for (const char* t : kBoardTexts) c_.textures.Label(t);
    for (const char* t : {"OOP: Inheritance", "Physics lab report due"}) c_.textures.Label(t);   // what is on the boards at first
}

void Roam::UseAction(const AreaAction& a)
{
    const ActionResult r = area_->Use(a.id);
    if (!r.toast.empty()) c_.hud.Toast(r.toast, 2.5f);
    switch (r.kind) {
    case ActionResult::Switch: c_.audio.PlayUi(Sfx::SwitchClick, 0.9f); break;
    case ActionResult::DoorMoved: c_.audio.Play(Sfx::DoorCreak, a.pos, 0.6f, 1.1f); break;
    case ActionResult::Travel:
        c_.audio.Play(Sfx::DoorCreak, a.pos, 0.7f);
        travel_ = r;
        travelling_ = true;
        break;
    case ActionResult::Water:
        c_.audio.PlayUi(Sfx::Sip, 0.7f);
        energy_ = std::max(energy_, 20.0f);
        break;
    case ActionResult::Shop: OpenShop(); break;
    case ActionResult::Book: OpenBook(r.arg, 0); break;
    case ActionResult::Board: OpenBoard(r.arg); break;
    case ActionResult::Sport: OpenSport(r.arg); break;
    default: break;
    }
}

void Roam::OpenShop()
{
    panel_ = {};
    panel_.open = true;
    panel_.title = "Canteen";
    panel_.text = "Chacha Rafiq's counter. You have Rs " + std::to_string(wallet_) + ".";
    for (const Food& f : kMenu) panel_.choices.push_back(std::string(f.name) + "   Rs " + std::to_string(f.price));
    panel_.choices.push_back("Nothing, thanks");
    panel_.pick = [this](int i) {
        panel_.open = false;
        if (i < 0 || i >= 4) return;
        const Food& f = kMenu[i];
        if (wallet_ < f.price) {
            c_.hud.Toast("You don't have enough money for that.");
            return;
        }
        wallet_ -= f.price;
        energy_ = std::max(energy_, f.energy);
        c_.audio.PlayUi(Sfx::Coins, 0.5f);
        c_.audio.PlayUi(Sfx::Sip, 0.6f, 0.8f);
        c_.hud.Toast(std::string(f.line) + "  (Energy: you sprint faster)", 4.0f);
        if (i == 3 && held_ < 0) {   // the empty can can be thrown
            AddItem(ThrowKind::Can, avatar_.Feet());
            held_ = static_cast<int>(items_.size()) - 1;
            items_.back().held = true;
        }
    };
}

void Roam::OpenBook(int shelf, int page)
{
    const BookText& b = kBooks[std::clamp(shelf, 0, 4)];
    panel_ = {};
    panel_.open = true;
    panel_.title = b.title;
    const int count = static_cast<int>(b.pages.size());
    panel_.text = b.pages[static_cast<size_t>(page)] + "   (page " + std::to_string(page + 1) + " of " + std::to_string(count) + ")";
    panel_.choices = {page + 1 < count ? "Next page" : "Back to page 1", "Put the book back"};
    c_.audio.PlayUi(Sfx::Paper, 0.6f);
    panel_.pick = [this, shelf, page, count](int i) {
        if (i == 0) OpenBook(shelf, (page + 1) % count);
        else panel_.open = false;
    };
}

void Roam::OpenBoard(int board)
{
    panel_ = {};
    panel_.open = true;
    panel_.title = "Whiteboard";
    panel_.text = "What do you want to write?";
    for (const char* t : kBoardTexts) panel_.choices.push_back(t);
    panel_.choices.push_back("Wipe the board clean");
    panel_.pick = [this, board](int i) {
        panel_.open = false;
        if (i < 0) return;
        area_->WriteOnBoard(board, i < 4 ? kBoardTexts[i] : "");
        c_.audio.PlayUi(i < 4 ? Sfx::Squeak : Sfx::Paper, 0.7f);
    };
}

void Roam::Study()
{
    clock_.SetHour(std::fmod(clock_.Hour() + 0.5f, 24.0f));
    c_.audio.PlayUi(Sfx::Paper, 0.6f);
    c_.hud.Toast(std::string(kStudyFacts[studied_++ % 4]) + "  (half an hour passes)", 5.0f);
}

void Roam::UpdateTravel(float dt)
{
    if (travelling_) {
        fade_ = std::min(1.0f, fade_ + dt * 3.5f);
    } else {
        fade_ = std::max(0.0f, fade_ - dt * 2.5f);
    }
}

bool Roam::TakeTravel(ActionResult& out)
{
    if (!travelling_ || fade_ < 1.0f) return false;
    travelling_ = false;
    out = travel_;
    return true;
}

// The librarian does not like noise.
void Roam::KeepQuiet(bool loud)
{
    if (hushTimer_ > 0.0f || !area_->QuietZone(avatar_.Feet())) return;
    if (!loud && avatar_.Speed() < 3.4f) return;
    for (Pedestrian* p : c_.crowd.Walkers())
        if (p->Role() == "Librarian") {
            p->Say(loud ? "Shhh! This is a library, not a cricket ground!" : "Shhh! Please walk, don't run.", 3.0f);
            hushTimer_ = 7.0f;
        }
}
