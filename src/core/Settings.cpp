#include "core/Settings.h"

#include "raylib.h"

#include <algorithm>
#include <fstream>
#include <sstream>

Settings::Settings() { ResetDefaults(); }

void Settings::ResetDefaults()
{
    masterVolume = sfxVolume = ambientVolume = 1.0f;
    mouseSensitivity = 1.0f;
    fov = 68.0f;
    dayMinutes = 20.0f;
    invertY = false;
    shadows = true;
    const int defaults[kActionCount] = {KEY_W, KEY_S, KEY_A, KEY_D, KEY_SPACE, KEY_LEFT_SHIFT, KEY_E, KEY_F};
    for (int i = 0; i < kActionCount; ++i) keys[i] = defaults[i];
}

const char* Settings::ActionName(Action a)
{
    switch (a) {
    case Action::Forward: return "Move forward";
    case Action::Back: return "Move back";
    case Action::Left: return "Move left";
    case Action::Right: return "Move right";
    case Action::Jump: return "Jump";
    case Action::Sprint: return "Sprint";
    case Action::Interact: return "Interact";
    case Action::Context: return "Vehicle / action";
    default: return "";
    }
}

std::string Settings::KeyName(int key)
{
    if (key >= KEY_A && key <= KEY_Z) return std::string(1, static_cast<char>('A' + (key - KEY_A)));
    if (key >= KEY_ZERO && key <= KEY_NINE) return std::string(1, static_cast<char>('0' + (key - KEY_ZERO)));
    if (key >= KEY_F1 && key <= KEY_F12) return "F" + std::to_string(key - KEY_F1 + 1);
    switch (key) {
    case KEY_SPACE: return "Space";
    case KEY_LEFT_SHIFT: return "Left Shift";
    case KEY_RIGHT_SHIFT: return "Right Shift";
    case KEY_LEFT_CONTROL: return "Left Ctrl";
    case KEY_RIGHT_CONTROL: return "Right Ctrl";
    case KEY_LEFT_ALT: return "Left Alt";
    case KEY_RIGHT_ALT: return "Right Alt";
    case KEY_TAB: return "Tab";
    case KEY_ENTER: return "Enter";
    case KEY_BACKSPACE: return "Backspace";
    case KEY_UP: return "Up";
    case KEY_DOWN: return "Down";
    case KEY_LEFT: return "Left";
    case KEY_RIGHT: return "Right";
    case KEY_COMMA: return ",";
    case KEY_PERIOD: return ".";
    case KEY_SLASH: return "/";
    case KEY_SEMICOLON: return ";";
    case KEY_APOSTROPHE: return "'";
    case KEY_LEFT_BRACKET: return "[";
    case KEY_RIGHT_BRACKET: return "]";
    default: return "Key " + std::to_string(key);
    }
}

void Settings::Load(const std::string& path)
{
    if (path.empty()) return;
    std::ifstream in(path);
    if (!in) return;
    std::string line;
    while (std::getline(in, line)) {
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        try {
            if (k == "master") masterVolume = std::clamp(std::stof(v), 0.0f, 1.0f);
            else if (k == "sfx") sfxVolume = std::clamp(std::stof(v), 0.0f, 1.0f);
            else if (k == "ambient") ambientVolume = std::clamp(std::stof(v), 0.0f, 1.0f);
            else if (k == "sensitivity") mouseSensitivity = std::clamp(std::stof(v), 0.2f, 3.0f);
            else if (k == "fov") fov = std::clamp(std::stof(v), 45.0f, 110.0f);
            else if (k == "day") dayMinutes = std::clamp(std::stof(v), 1.0f, 120.0f);
            else if (k == "invertY") invertY = v == "1";
            else if (k == "shadows") shadows = v == "1";
            else if (k.rfind("key", 0) == 0) {
                const int i = std::stoi(k.substr(3));
                if (i >= 0 && i < kActionCount) keys[i] = std::stoi(v);
            }
        } catch (...) {
            // a damaged line is simply ignored
        }
    }
}

bool Settings::Save(const std::string& path) const
{
    if (path.empty()) return false;
    std::ofstream out(path);
    if (!out) return false;
    out << "master=" << masterVolume << "\nsfx=" << sfxVolume << "\nambient=" << ambientVolume
        << "\nsensitivity=" << mouseSensitivity << "\nfov=" << fov << "\nday=" << dayMinutes
        << "\ninvertY=" << (invertY ? 1 : 0) << "\nshadows=" << (shadows ? 1 : 0) << '\n';
    for (int i = 0; i < kActionCount; ++i) out << "key" << i << '=' << keys[i] << '\n';
    return true;
}

bool InputMap::Down(Action a) const { return IsKeyDown(s_.keys[static_cast<int>(a)]); }
bool InputMap::Pressed(Action a) const { return IsKeyPressed(s_.keys[static_cast<int>(a)]); }
std::string InputMap::Label(Action a) const { return Settings::KeyName(s_.keys[static_cast<int>(a)]); }
