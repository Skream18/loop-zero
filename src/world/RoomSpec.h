#pragma once
// Size of the classroom in metres and the shared colour palette
// (colours picked from the reference photos).
#include "raylib.h"

namespace room {

constexpr float MinX = -6.0f;    // window wall
constexpr float MaxX = 6.0f;     // door wall
constexpr float MinZ = -4.75f;   // front wall: projector screen + whiteboard
constexpr float MaxZ = 4.75f;    // back wall: blue paint + air conditioners
constexpr float Height = 3.1f;

constexpr Color Cream     {233, 225, 199, 255};
constexpr Color PaleBlue  {150, 180, 214, 255};
constexpr Color CeilingWhite{238, 236, 229, 255};
constexpr Color Skirting  {204, 190, 163, 255};
constexpr Color TrimWhite {236, 233, 224, 255};
constexpr Color FrameBrown{72, 62, 54, 255};
constexpr Color Metal     {36, 34, 36, 255};
constexpr Color PadWood   {84, 58, 46, 255};

constexpr Color SeatGreen {30, 82, 38, 255};
constexpr Color SeatYellow{210, 152, 34, 255};
constexpr Color SeatBlue  {20, 94, 152, 255};

// Seating layout: 7 rows, 3 blocks per row (shared by Classroom and the cast).
struct SeatBlock { float startX; int seats; };
constexpr SeatBlock SeatBlocks[3] = {{-5.3f, 6}, {-1.3f, 6}, {2.7f, 3}};
constexpr int SeatRows = 7;
constexpr float SeatSpacing = 0.62f;
constexpr float FirstRowZ = -1.55f;
constexpr float RowGap = 0.92f;

// Floor position of a seat (row 0 = front, block 0 = window side).
constexpr Vector3 SeatAnchor(int row, int block, int seat)
{
    return {SeatBlocks[block].startX + SeatSpacing * static_cast<float>(seat), 0.0f,
            FirstRowZ + RowGap * static_cast<float>(row)};
}

} // namespace room
