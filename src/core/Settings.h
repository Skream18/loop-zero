#pragma once
// Player-adjustable settings (volumes, mouse, field of view, shadows, day
// length) and the rebindable keys. Saved to a small text file next to the game.
#include <string>

enum class Action { Forward, Back, Left, Right, Jump, Sprint, Interact, Context, Count };
constexpr int kActionCount = static_cast<int>(Action::Count);

struct Settings {
    float masterVolume = 1.0f;
    float sfxVolume = 1.0f;
    float ambientVolume = 1.0f;
    float mouseSensitivity = 1.0f;
    float fov = 68.0f;
    float dayMinutes = 20.0f;    // real minutes for one 24-hour campus day
    bool invertY = false;
    bool shadows = true;
    int keys[kActionCount];

    Settings();
    void ResetDefaults();
    void Load(const std::string& path);          // "" = do nothing (screenshot / test runs)
    bool Save(const std::string& path) const;

    static const char* ActionName(Action a);
    static std::string KeyName(int key);
};

// Reads the keys through the Settings, so rebinding takes effect at once.
class InputMap {
public:
    explicit InputMap(const Settings& s) : s_(s) {}
    bool Down(Action a) const;
    bool Pressed(Action a) const;
    std::string Label(Action a) const;           // e.g. "E"

private:
    const Settings& s_;
};
