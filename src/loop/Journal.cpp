#include "loop/Journal.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>

// Save format (plain text, one record per line):
//   LOOPS <n>
//   ONCE <key>
//   E <loop>|<time>|<written 0/1>|<text>

Journal::Journal(std::string savePath) : path_(std::move(savePath)) {}

void Journal::Load()
{
    std::ifstream in(path_);
    if (!in) return;
    entries_.clear();
    onceKeys_.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (line.rfind("LOOPS ", 0) == 0) {
            loopsSurvived_ = std::stoi(line.substr(6));
        } else if (line.rfind("ONCE ", 0) == 0) {
            onceKeys_.push_back(line.substr(5));
        } else if (line.rfind("E ", 0) == 0) {
            std::stringstream ss(line.substr(2));
            std::string loop, time, written, text;
            std::getline(ss, loop, '|');
            std::getline(ss, time, '|');
            std::getline(ss, written, '|');
            std::getline(ss, text);
            entries_.push_back({std::stoi(loop), time, text, written == "1"});
        }
    }
}

void Journal::Save() const
{
    std::ofstream out(path_);
    if (!out) return;
    out << "LOOPS " << loopsSurvived_ << '\n';
    for (const std::string& k : onceKeys_) out << "ONCE " << k << '\n';
    for (const JournalEntry& e : entries_) {
        std::string text = e.text;
        std::replace(text.begin(), text.end(), '\n', ' ');
        out << "E " << e.loop << '|' << e.time << '|' << (e.written ? 1 : 0) << '|' << text << '\n';
    }
}

void Journal::Wipe()
{
    entries_.clear();
    onceKeys_.clear();
    loopsSurvived_ = 0;
    unread_ = false;
    Save();
}

void Journal::Add(int loop, const std::string& time, const std::string& text, bool written)
{
    entries_.push_back({loop, time, text, written});
    unread_ = !written;
    Save();
}

bool Journal::AddOnce(const std::string& key, int loop, const std::string& time, const std::string& text)
{
    if (std::find(onceKeys_.begin(), onceKeys_.end(), key) != onceKeys_.end()) return false;
    onceKeys_.push_back(key);
    Add(loop, time, text);
    return true;
}

bool Journal::Knows(const std::string& key) const
{
    return std::find(onceKeys_.begin(), onceKeys_.end(), key) != onceKeys_.end();
}

bool Journal::HasLoopFlag(const std::string& flag) const
{
    return std::find(loopFlags_.begin(), loopFlags_.end(), flag) != loopFlags_.end();
}

void Journal::OnLoopReset(int newLoop)
{
    loopFlags_.clear();
    ++loopsSurvived_;
    const int previous = newLoop - 1;
    if (loopsSurvived_ == 1) {
        AddOnce("first-reset", previous, "11:10",
                "The marker slipped out of his hand. Everything stopped. Then a white light... and it was 11:00 "
                "again. Nobody else noticed. Only I remember.");
    } else if (loopsSurvived_ == 2) {
        AddOnce("second-reset", previous, "11:10",
                "It happened again. Same sentence, same marker, same 11:10. This is a loop.");
    } else if (loopsSurvived_ == 5) {
        AddOnce("fifth-reset", previous, "11:10", "Five times now. Something in this room is holding on to this moment.");
    } else {
        Add(previous, "11:10", "Reset. Back to 11:00.");
    }
}
