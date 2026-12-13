#pragma once
// Everything in the room you can mess with: props to pick up and throw,
// fixed interactables (paper stack, switchboard, clock, whiteboard), hidden
// clues, and the board you can write on (your writing survives the reset).
#include "core/TextureBank.h"
#include "gameplay/World.h"
#include "loop/LoopListener.h"
#include "world/SceneObject.h"

#include <memory>
#include <string>
#include <vector>

// ----------------------------------------------------------------- base types
class Interactable : public SceneObject {
public:
    virtual Vector3 Anchor() const = 0;                       // where you aim
    virtual float Reach() const { return 2.0f; }
    virtual std::string Prompt(const World& world) const = 0;  // "" = nothing to do right now
    virtual void Interact(World& world) = 0;
    void Draw(Renderer&) const override {}
};

// Tiny or hidden writing that only Sami can read, and only when conditions allow.
class Clue : public Interactable {
public:
    Clue(std::string id, std::string where, std::string text, std::string hint, Vector3 anchor, float reach)
        : id_(std::move(id)), where_(std::move(where)), text_(std::move(text)), hint_(std::move(hint)),
          anchor_(anchor), reach_(reach) {}

    virtual bool Readable(const World& world) const = 0;
    const std::string& Id() const { return id_; }
    const std::string& Where() const { return where_; }
    const std::string& Text() const { return text_; }
    const std::string& Hint() const { return hint_; }

    Vector3 Anchor() const override { return anchor_; }
    float Reach() const override { return reach_; }
    std::string Prompt(const World& world) const override;
    void Interact(World& world) override;

protected:
    std::string id_, where_, text_, hint_;
    Vector3 anchor_;
    float reach_;
};

// Something you can pick up, carry and throw.
class Prop : public Interactable {
public:
    Prop(std::string name, Vector3 position) : name_(std::move(name)), pos_(position) {}

    Vector3 Anchor() const override { return pos_; }
    std::string Prompt(const World& world) const override;
    void Interact(World& world) override;

    void Step(float dt, World& world);                // physics while flying
    void Launch(Vector3 from, Vector3 velocity);
    void SetScale(float s) { scale_ = s; }
    void Kick(Vector3 velocity) { flying_ = true; held_ = false; vel_ = Vector3Add(vel_, velocity); }
    void SetHeld(bool held) { held_ = held; flying_ = false; }
    void PlaceInHand(Vector3 at, float yawDeg) { pos_ = at; yaw_ = yawDeg; }

    const std::string& Name() const { return name_; }
    bool Held() const { return held_; }
    bool Gone() const { return gone_; }
    virtual bool WritesOnBoard() const { return false; }
    virtual bool CanCarry() const { return true; }

protected:
    virtual float Gravity() const { return 9.81f; }
    virtual float Drag() const { return 0.1f; }
    virtual float Radius() const { return 0.05f; }
    virtual void OnHitWall(World&) {}

    std::string name_;
    Vector3 pos_;
    Vector3 vel_{0, 0, 0};
    float yaw_ = 0.0f;
    float spin_ = 0.0f;
    bool held_ = false;
    bool flying_ = false;
    bool gone_ = false;
    float scale_ = 1.0f;
};

// ---------------------------------------------------------------- board canvas
class BoardCanvas {
public:
    BoardCanvas();
    ~BoardCanvas();
    BoardCanvas(const BoardCanvas&) = delete;
    BoardCanvas& operator=(const BoardCanvas&) = delete;

    bool RayToBoard(Ray ray, Vector2& uv) const;   // where on the board (0..1) a ray hits
    void BeginStroke();
    void AddPoint(Vector2 uv);
    void Redraw();                                 // call outside BeginDrawing
    void DrawOnBoard(Renderer& r) const;
    void OnLoopReset();                            // today's ink becomes yesterday's faint ink
    bool HasInk() const { return !strokes_.empty(); }
    bool HasOldInk() const;

private:
    struct Stroke { std::vector<Vector2> points; bool old; };
    std::vector<Stroke> strokes_;
    RenderTexture2D target_{};
    bool dirty_ = true;
};

// ---------------------------------------------------------------------- sandbox
class Sandbox : public LoopListener {
public:
    explicit Sandbox(const TextureBank& textures);
    ~Sandbox() override;

    void Update(float dt, World& world);
    void Draw(Renderer& r) const;
    void DrawTransparent(Renderer& r) const;

    Interactable* Target(const World& world);       // what you are looking at (with something to do)
    Clue* ClueInView(const World& world);

    Prop* Held() const { return held_; }
    void Hold(Prop* prop);
    void Drop(World& world);
    void Throw(World& world);
    void Give(std::unique_ptr<Prop> prop);          // add a new prop straight into your hand
    void Spawn(std::unique_ptr<Prop> prop);
    void AddDust(Vector3 at, float seconds);
    void Whirl();                                   // everything loose flies up
    void KeepHeld();                                // Constructor power
    void SetPropScale(float scale) { propScale_ = scale; }
    float PropScale() const { return propScale_; }
    void SetGravityScale(float g) { gravityScale_ = g; }
    float GravityScale() const { return gravityScale_; }

    BoardCanvas& Board() { return *board_; }
    const TextureBank& Textures() const { return textures_; }

    void OnLoopReset(int newLoop) override;

private:
    void Build();

    const TextureBank& textures_;
    std::vector<std::unique_ptr<Interactable>> fixed_;
    std::vector<std::unique_ptr<Prop>> props_;
    Prop* held_ = nullptr;
    std::unique_ptr<BoardCanvas> board_;
    struct Dust { Vector3 at; float time; };
    std::vector<Dust> dust_;
    float clock_ = 0.0f;
    std::vector<std::unique_ptr<Prop>> kept_;      // survive the reset
    float propScale_ = 1.0f;
    float gravityScale_ = 1.0f;
};

// Factory functions for props other systems hand out.
std::unique_ptr<Prop> MakeSpareMarker();
std::unique_ptr<Prop> MakeBrassKey(Vector3 at);
std::unique_ptr<Prop> MakePocketNote(Vector3 at, const std::string& key, const std::string& text);
std::unique_ptr<Prop> MakePaperPlane(Vector3 at);
