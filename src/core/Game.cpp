#include "core/Game.h"

#include "core/LightingSystem.h"
#include "core/MeshLibrary.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"
#include "actors/Cast.h"
#include "entities/Player.h"
#include "raylib.h"
#include "rlgl.h"
#include "world/Classroom.h"

namespace {
// Camera views matching the three reference photos.
struct Preset { Vector3 eye; Vector3 target; };
const Preset kPresets[] = {
    {{5.4f, 1.55f, 3.6f}, {-6.0f, 1.25f, -1.6f}},   // photo 3: wide view, screen on the right
    {{2.2f, 1.25f, -2.6f}, {-6.0f, 1.0f, 3.2f}},    // photo 1: blue wall + windows corner
    {{-0.5f, 1.45f, -3.9f}, {-1.5f, 0.9f, 4.75f}},  // photo 2: looking at the blue back wall
    {{0.9f, 1.45f, -2.35f}, {0.0f, 1.0f, -0.6f}},   // 3: Abdur (and Sami in front)
    {{2.1f, 1.35f, -2.6f}, {1.15f, 1.0f, -1.5f}},   // 4: Sami close-up
    {{4.9f, 1.4f, -0.9f}, {3.94f, 1.05f, 0.25f}},   // 5: Fahad close-up
    {{1.3f, 1.6f, -1.2f}, {3.0f, 1.4f, -4.3f}},     // 6: the professor at the board
};
} // namespace

Game::Game(int shotPreset) : shotPreset_(shotPreset)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(1600, 900, "PERIOD ZERO");
    SetTargetFPS(144);

    meshes_    = std::make_unique<MeshLibrary>();
    lighting_  = std::make_unique<LightingSystem>();
    textures_  = std::make_unique<TextureBank>();
    renderer_  = std::make_unique<Renderer>(*meshes_, *lighting_);
    classroom_ = std::make_unique<Classroom>(*textures_);
    cast_      = std::make_unique<Cast>(*textures_);
    player_    = std::make_unique<Player>(Vector3{4.6f, 0.0f, 4.0f}, -60.0f);

    const BoundingBox bounds = classroom_->Bounds();
    lighting_->SetRoomBounds(bounds.min, bounds.max);

    if (shotPreset_ >= 0) {
        ApplyCameraPreset(shotPreset_);
    } else {
        ApplyCameraPreset(0);
        DisableCursor();
    }
}

Game::~Game()
{
    // Free GPU resources before the window (and its OpenGL context) goes away.
    player_.reset();
    cast_.reset();
    classroom_.reset();
    renderer_.reset();
    textures_.reset();
    lighting_.reset();
    meshes_.reset();
    CloseWindow();
}

void Game::ApplyCameraPreset(int index)
{
    const int count = static_cast<int>(sizeof(kPresets) / sizeof(kPresets[0]));
    const Preset& p = kPresets[((index % count) + count) % count];
    player_->LookAt(p.eye, p.target);
}

void Game::Run()
{
    while (!WindowShouldClose()) {
        if (shotPreset_ >= 0 && frame_ == 150) {
            TakeScreenshot(TextFormat("shot_%d.png", shotPreset_));
            break;
        }
        Update(GetFrameTime());
        Draw();
        ++frame_;
    }
}

void Game::Update(float dt)
{
    if (IsKeyPressed(KEY_TAB)) {
        if (IsCursorHidden()) EnableCursor(); else DisableCursor();
    }
    if (IsKeyPressed(KEY_ONE)) ApplyCameraPreset(0);
    if (IsKeyPressed(KEY_TWO)) ApplyCameraPreset(1);
    if (IsKeyPressed(KEY_THREE)) ApplyCameraPreset(2);
    if (IsKeyPressed(KEY_P)) TakeScreenshot("classroom.png");

    classroom_->Update(dt);
    cast_->Update(dt, player_->GetEye());
    if (shotPreset_ < 0) {
        std::vector<BoundingBox> colliders = classroom_->Colliders();
        cast_->CollectColliders(colliders);
        player_->Update(dt, colliders, classroom_->Bounds());
    }

    lighting_->SetLights(classroom_->Lights());
    lighting_->SetViewPosition(player_->GetEye());
}

void Game::Draw() const
{
    BeginDrawing();
    ClearBackground({20, 19, 18, 255});

    BeginMode3D(player_->GetCamera());
    rlDisableBackfaceCulling();       // the shader lights both sides of thin panels
    classroom_->Draw(*renderer_);
    cast_->Draw(*renderer_);
    rlDisableDepthMask();             // soft shadows blend over the floor
    classroom_->DrawTransparent(*renderer_);
    cast_->DrawTransparent(*renderer_);
    rlEnableDepthMask();
    rlEnableBackfaceCulling();
    EndMode3D();

    if (shotPreset_ < 0) DrawHud();
    EndDrawing();
}

void Game::DrawHud() const
{
    const int w = GetScreenWidth(), h = GetScreenHeight();
    // Crosshair.
    DrawCircle(w / 2, h / 2, 2.5f, {255, 255, 255, 170});

    DrawRectangle(14, 14, 330, 54, {0, 0, 0, 120});
    DrawText("PERIOD ZERO", 26, 20, 24, {240, 232, 210, 255});
    DrawText("Object-Oriented Programming  -  11:00 AM", 26, 46, 14, {200, 200, 200, 255});

    // Name tag of whoever you are looking at.
    if (const NPC* npc = cast_->LookedAt(player_->GetCamera(), 7.0f)) {
        const char* name = npc->Name().c_str();
        const char* role = npc->Role().c_str();
        const int nw = MeasureText(name, 24), rw = MeasureText(role, 16);
        const int bw = (nw > rw ? nw : rw) + 30;
        DrawRectangle(w / 2 - bw / 2, h / 2 + 40, bw, 58, {0, 0, 0, 140});
        DrawText(name, w / 2 - nw / 2, h / 2 + 46, 24, {255, 236, 190, 255});
        DrawText(role, w / 2 - rw / 2, h / 2 + 74, 16, {215, 215, 215, 255});
    }

    const char* help = "WASD move   Shift run   Mouse look   Tab free mouse   1/2/3 photo views   P screenshot";
    DrawRectangle(14, h - 40, MeasureText(help, 16) + 24, 28, {0, 0, 0, 120});
    DrawText(help, 26, h - 34, 16, {225, 225, 225, 255});
    DrawFPS(w - 90, 16);
}
