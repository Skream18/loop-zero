#pragma once
// The player's journal: the only thing that survives a reset.
// It is also saved to disk, so the game remembers you between sessions.
#include "loop/LoopListener.h"

#include <string>
#include <vector>

struct JournalEntry {
    int loop;
    std::string time;   // "11:04"
    std::string text;
    bool written;       // true = typed by the player, false = automatic
};

class Journal : public LoopListener {
public:
    explicit Journal(std::string savePath);

    void Load();
    void Save() const;
    void Wipe();

    void Add(int loop, const std::string& time, const std::string& text, bool written = false);
    bool AddOnce(const std::string& key, int loop, const std::string& time, const std::string& text);

    // Facts you have learned (they survive every reset).
    bool Knows(const std::string& key) const;

    // Flags that only last for the current loop (who you released, etc.).
    void SetLoopFlag(const std::string& flag) { if (!HasLoopFlag(flag)) loopFlags_.push_back(flag); }
    bool HasLoopFlag(const std::string& flag) const;
    void ClearLoopFlags() { loopFlags_.clear(); }

    // LoopListener
    void OnLoopReset(int newLoop) override;

    const std::vector<JournalEntry>& Entries() const { return entries_; }
    bool Unlocked() const { return loopsSurvived_ > 0; }
    int LoopsSurvived() const { return loopsSurvived_; }
    bool HasUnread() const { return unread_; }
    void MarkRead() { unread_ = false; }

private:
    std::string path_;
    std::vector<JournalEntry> entries_;
    std::vector<std::string> onceKeys_;   // facts already noted
    std::vector<std::string> loopFlags_;
    int loopsSurvived_ = 0;
    bool unread_ = false;
};
