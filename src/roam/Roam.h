#pragma once
// Walking around the campus areas in third person. Owns the avatar, camera,
// day/night cycle, shadows, loose objects and the outdoor HUD. Buttons arrive
// as a RoamInput, so the automatic test presses them exactly like a player.
#include "areas/Area.h"
#include "core/Settings.h"
#include "roam/Avatar.h"
#include "roam/RoamHud.h"
#include "roam/ShadowMap.h"
#include "roam/SkyDome.h"
#include "roam/Throwables.h"
#include "roam/TimeOfDay.h"
#include "sports/Sport.h"
#include "vehicles/Vehicle.h"

#include <functional>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

class AudioManager;
class Crowd;
class Hud;
class NPC;
class Pedestrian;
class Reactions;

struct RoamInput {
    Vector2 move{0, 0};
    Vector2 look{0, 0};
    bool jump = false, sprint = false, interact = false, context = false;
    bool throwHeld = false;      // left mouse down: charging
    bool aim = false;            // right mouse
    bool drop = false, map = false;
    bool contextPressed = false;             // F: get in / out, study
    bool brake = false;                      // Space held: handbrake
    bool horn = false, lights = false, view = false;   // H, L, C while driving
    int choice = -1;                         // 1-5 in a menu (0-based)
};

class Roam {
public:
    struct Context {
        Renderer& renderer;
        LightingSystem& lighting;
        const MeshLibrary& meshes;
        const TextureBank& textures;
        AreaKit& kit;
        AudioManager& audio;
        Hud& hud;
        Reactions& reactions;
        Crowd& crowd;
        const Settings& settings;
        const InputMap& keys;
    };
    explicit Roam(const Context& c);

    void Enter(Area& area, int index);
    void Leave();

    RoamInput ReadInput() const;                         // the real keyboard and mouse
    void Update(float dt, const RoamInput& in, bool talking);
    NPC* TakeTalkRequest();                              // someone you pressed E on, once
    bool CloseMap();                                     // true if the big map or a menu was open
    bool TakeTravel(ActionResult& out);                  // you went through a door to another area
    void ResetWorld();                                   // a new loop: repaired vehicles, full wallet

    void RenderShadows();                                // before BeginMode3D
    void DrawScene();                                    // a whole BeginMode3D..EndMode3D pass
    void DrawHud(bool inConversation) const;

    const Avatar& Body() const { return avatar_; }
    const std::vector<Throwable>& Items() const { return items_; }
    int Held() const { return held_; }
    float CamYaw() const { return camera_.Yaw(); }

    bool Parked() const { return parked_; }
    Sport* Playing() const { return sport_.get(); }
    void StartSport(int game, int option);               // 0 cricket, 1 football, 2 penalties, 3 volleyball
    void EndSport();
    Vehicle* Driving() const { return driving_; }
    Fleet::List& Vehicles() { return *cars_; }
    int Rupees() const { return wallet_; }
    float Energy() const { return energy_; }
    bool MenuOpen() const { return panel_.open; }
    const std::string& MenuText() const { return panel_.text; }
    const char* Prompt() const;                          // what E would do now ("" = nothing)
    void EnterVehicle(Vehicle& v);
    bool LeaveVehicle();

    // Testing hooks.
    void SetHour(float h) { clock_.SetHour(h); }
    float Hour() const { return clock_.Hour(); }
    void Place(Vector3 feet, float yawDeg, bool keepHeight = false);   // yaw like the camera: 0 = -Z, + = right
    void SetCockpit(bool on) { cockpit_ = on; }
    void GiveStone();
    void AddItem(ThrowKind kind, Vector3 at);
    void ShowBigMap(bool on) { bigMap_ = on; }
    void ShowStats(bool on) { stats_ = on; }

private:
    struct Target {
        enum Kind { None, Item, Seat, Person, Action, Car } kind = None;
        int index = -1;
        NPC* npc = nullptr;
    };
    struct Menu : PanelView { std::function<void(int)> pick; };
    Target FindTarget() const;
    void Interact(const Target& t);
    void Populate();
    void UpdateItems(float dt);
    void OnImpact(const Impact& i);
    void HitPeople(Throwable& t, Vector3 before);
    void Scare(Vector3 at, float radius);
    void Bark(Pedestrian& who, bool hit);
    void UpdateSound(float dt);

    // Driving (RoamDrive.cpp).
    void UpdateDriving(float dt, const RoamInput& in);
    void UpdateParkedVehicles(float dt);
    void OnVehicleEvents(const std::vector<VehicleEvent>& events);
    void WarnPeople();
    void MakeWay(Pedestrian& p, Vector3 local);
    bool InParkingBay(const Vehicle& v) const;
    void RebuildNav();

    // Using things (RoamPanel.cpp).
    void UseAction(const AreaAction& a);
    void OpenShop();
    void OpenBook(int shelf, int page);
    void OpenBoard(int board);
    void Study();
    void UpdateTravel(float dt);
    void KeepQuiet(bool loud);
    void WarmUpTexts();

    // Games (RoamSport.cpp).
    void OpenSport(int game);
    void UpdateSport(float dt, const RoamInput& in);
    void ShowResult();
    std::vector<Recruit> Recruits() const;               // friends who walk with you

    void UpdateOnFoot(float dt, RoamInput in, bool busy);
    void ApplyLight();
    ThrowWorld Physics() const;
    Vector3 ThrowOrigin() const;
    Vector3 ThrowVelocity(float charge) const;
    void DrawTrajectory() const;
    bool Outdoor() const { return area_ && area_->Outdoor(); }
    float CeilingY() const;

    Context c_;
    Area* area_ = nullptr;
    Fleet fleet_;
    Fleet::List* cars_ = nullptr;         // the vehicles of this area
    Vehicle* driving_ = nullptr;
    bool cockpit_ = false, parked_ = false;
    float lookIdle_ = 0.0f, lastVehicleYaw_ = 0.0f, smokeTimer_ = 0.0f, repair_ = 0.0f;
    std::vector<AreaAction> actions_;
    std::vector<BoundingBox> walls_;      // solid_ plus the parked vehicles
    Menu panel_;
    std::unique_ptr<Sport> sport_;        // the game you are playing, if any
    int sportGame_ = 0, sportOption_ = 0;
    bool resultShown_ = false;
    float resultWait_ = 0.0f, steps_ = 0.0f;
    Vector3 sportFocus_{};
    ActionResult travel_;
    bool travelling_ = false;
    float fade_ = 0.0f;
    int wallet_ = 1000;
    float energy_ = 0.0f;
    float hushTimer_ = 0.0f;
    int studied_ = 0;
    int seat_ = -1;
    Avatar avatar_;
    ThirdPersonCamera camera_;
    TimeOfDay clock_;
    SkyDome sky_;
    ShadowMap shadows_;
    Particles particles_;
    RoamHud roamHud_;

    std::vector<BoundingBox> solid_;      // the area's walls and furniture
    std::vector<SitSpot> seats_;
    std::vector<MapShape> shapes_;
    std::vector<MapPoi> pois_;
    std::vector<PointLight> lamps_;
    std::vector<Throwable> items_;
    std::map<const void*, float> npcSteps_;
    std::mt19937 rng_{4711};
    Target target_;
    NPC* talkRequest_ = nullptr;
    int held_ = -1;
    float charge_ = 0.0f;
    bool charging_ = false;
    bool aiming_ = false;
    bool bigMap_ = false;
    bool stats_ = false;
    bool shadowOn_ = false;
    float barkCooldown_ = 0.0f;
    float time_ = 0.0f;
};
