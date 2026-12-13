#pragma once
// Owns the window and every system, and runs the main loop.
#include <memory>

class MeshLibrary;
class LightingSystem;
class TextureBank;
class Renderer;
class Classroom;
class Cast;
class Player;

class Game {
public:
    // shotPreset >= 0: jump to a camera preset, save a screenshot, quit.
    explicit Game(int shotPreset = -1);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void Run();

private:
    void Update(float dt);
    void Draw() const;
    void DrawHud() const;
    void ApplyCameraPreset(int index);

    int shotPreset_;
    int frame_ = 0;

    std::unique_ptr<MeshLibrary> meshes_;
    std::unique_ptr<LightingSystem> lighting_;
    std::unique_ptr<TextureBank> textures_;
    std::unique_ptr<Renderer> renderer_;
    std::unique_ptr<Classroom> classroom_;
    std::unique_ptr<Cast> cast_;
    std::unique_ptr<Player> player_;
};
