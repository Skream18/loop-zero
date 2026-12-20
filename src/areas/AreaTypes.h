#pragma once
// Small data types that areas hand to the roaming mode: where you can sit,
// what the mini-map shows, where loose objects lie.
#include "raylib.h"

#include <string>

struct SitSpot {
    Vector3 pos;       // where the hips are (on the seat)
    float yawDeg;      // direction the sitter faces (0 = towards -Z)
};

struct MapShape {
    Vector2 centre;
    Vector2 size;
    Color color;
    bool round = false;
    float yawDeg = 0.0f;
};

struct MapPoi {       // a labelled place of interest (activity areas)
    Vector2 pos;
    const char* label;
    Color color;
};

struct PickupZone {   // a rectangle (x, z) where stones and other objects lie around
    Vector2 min;
    Vector2 max;
    int stones;
    int others;
};

// ------------------------------------------------------ vehicles and parking
enum class VehicleKind { Bus, YellowBus, Sedan, Hatchback, Pickup };

struct VehicleSpot {  // where a vehicle starts; also a parking space
    VehicleKind kind;
    Vector3 pos;
    float yawDeg;      // the vehicle points along +X at 0
    Color color;
};

struct ParkingBay {
    Vector3 pos;
    float yawDeg;
    Vector2 size;      // length, width
};

// ------------------------------------------------------ people's favourite spots
struct NpcSpot {
    enum Kind { Stand, Wait, Door } kind;   // Door: people go in here and come out later
    Vector3 pos;
    float yawDeg;      // direction to face (0 = -Z)
};

// ------------------------------------------------------ things you can use with E
struct AreaAction {
    int id;
    Vector3 pos;
    float reach;
    std::string prompt;
};

// What using one of them did. The Roam mode carries it out.
struct ActionResult {
    enum Kind { Nothing, Switch, DoorMoved, Travel, Shop, Book, Board, Water, Sport } kind = Nothing;
    std::string toast;
    int arg = 0;               // area to travel to, book shelf, or game
    Vector3 at{};              // where you arrive
    float yawDeg = 0.0f;
};
