#pragma once
// Everything that makes one character look different from another:
// skin, hair, face details and clothes. Filled in from the reference photos.
#include "raylib.h"

enum class HairStyle { Curly, CurlyFull, Cap, ShortGrey, Scarf };
enum class Top { Jersey, ButtonShirt, Polo, Blazer };
enum class Sleeves { Short, Rolled, Long };
enum class HeldItem { None, Marker, Pen, TeaCup };

struct Appearance {
    // Body
    Color skin{196, 150, 120, 255};
    float shoulderWidth = 1.0f;   // multiplier
    float height = 1.0f;          // multiplier (whole body)

    // Head
    HairStyle hair = HairStyle::Curly;
    Color hairColor{60, 42, 30, 255};
    Color capColor{95, 100, 78, 255};
    bool beard = false;
    bool moustache = false;
    bool stubble = false;
    bool glasses = false;
    bool faceless = false;    // Horror mode

    // Clothes
    Top top = Top::Jersey;
    Sleeves sleeves = Sleeves::Short;
    Color shirt{30, 44, 74, 255};
    Color trim{110, 180, 225, 255};      // jersey cuffs / collar, blazer shirt
    Color pants{34, 33, 32, 255};
    bool cargoPockets = false;
    bool belt = false;
    Color beltColor{92, 58, 36, 255};
    Color shoes{226, 220, 204, 255};
    Color soles{240, 238, 232, 255};
    bool watchLeft = false;
    Color watchColor{180, 182, 186, 255};
    bool jerseyNumber = false;
};
