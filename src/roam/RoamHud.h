#pragma once
// What you see on screen while walking around outdoors: the mini-map, campus
// clock, prompts, name tags, throw-power bar and the big map.
#include "areas/AreaTypes.h"
#include "loop/LectureScript.h"
#include "raylib.h"
#include "sports/Sport.h"

#include <string>
#include <vector>

class Hud;

struct MiniMapData {
    const std::vector<MapShape>* shapes = nullptr;
    const std::vector<MapPoi>* pois = nullptr;
    BoundingBox bounds{};
    Color ground{118, 138, 84, 255};
    Vector2 player{};
    float camYaw = 0.0f;       // radians, the map turns with the camera
    float bodyYawDeg = 0.0f;   // where the avatar faces (0 = -Z, + = left)
    std::vector<Vector2> people;
    std::vector<Vector3> vehicles;   // x, yaw in degrees, z
    std::vector<float> lengths;
};

struct SpeechBubble { Vector2 screen; std::string name, text; };

struct DriveView {
    bool on = false;
    std::string name, status;       // "Parked", "Repairing..."
    float kmh = 0.0f, damage = 0.0f, repair = 0.0f;
    int broken = 0;
    char gear = 'P';
    bool lights = false;
};

// A small menu: canteen, book, whiteboard.
struct PanelView {
    bool open = false;
    std::string title, text;
    std::vector<std::string> choices;
};

struct RoamHudState {
    bool playing = false;           // a game is on
    SportHud sport;
    DriveView drive;
    PanelView panel;
    std::vector<SpeechBubble> bubbles;
    int rupees = 0;
    float energy = 0.0f;            // seconds left
    float fade = 0.0f;
    std::string area, clock;
    MiniMapData map;
    bool bigMap = false;
    std::string prompt;              // full text including the key, "" = none
    std::string name, role;          // person in front of you
    std::string held;
    float charge = 0.0f;
    bool aiming = false;
    const ScriptLine* line = nullptr;
    std::string help;
    std::string debug;
    bool inConversation = false;
};

class RoamHud {
public:
    explicit RoamHud(const Hud& hud) : hud_(hud) {}
    void Draw(const RoamHudState& s) const;

private:
    void Drive(const DriveView& d) const;
    void Panel(const PanelView& p) const;
    void Game(const SportHud& g) const;
    void Map(const MiniMapData& m, Rectangle view, float scale, float turn, Vector2 centre, bool labels) const;
    const Hud& hud_;
};
