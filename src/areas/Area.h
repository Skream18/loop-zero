#pragma once
// A campus area you can walk around in (cricket ground, sports complex...).
// Area is abstract: each place overrides Draw() and fills in its own spawn
// point, bounds, walls and lighting. AreaKit holds the reusable models
// (trees, buildings, cars, buses...) every area builds with.
#include "areas/AreaTextures.h"
#include "areas/AreaTypes.h"
#include "core/LightingSystem.h"
#include "core/Renderer.h"
#include "core/TextureBank.h"

#include <string>
#include <vector>

// Reusable models, drawn into a renderer. Positions are feet-on-ground.
class AreaKit {
public:
    AreaKit(Renderer& r, const AreaTextures& t, const TextureBank& tb);
    ~AreaKit();
    AreaKit(const AreaKit&) = delete;
    AreaKit& operator=(const AreaKit&) = delete;

    // Primitives (yaw in degrees around Y).
    void Box(Vector3 centre, Vector3 size, Color c, const Texture2D* tex = nullptr, Vector2 tile = {1, 1}, float yaw = 0);
    void Ground(Vector3 centre, Vector2 size, Color c, const Texture2D* tex, Vector2 tile, float yaw = 0);
    void Wall(Vector3 centre, Vector2 size, float yaw, Color c, const Texture2D* tex, Vector2 tile);   // quad facing +Z
    void Pole(Vector3 base, float radius, float height, Color c);
    void Ball(Vector3 centre, Vector3 radii, Color c, const Texture2D* tex = nullptr);
    void Disc(Vector3 centre, float rx, float rz, Color c, const Texture2D* tex, Vector2 tile);
    void Shadow(Vector3 centre, Vector2 size, unsigned char strength = 120);
    void Glow(Vector3 centre, Vector3 size, Color c, float brightness);

    // Models.
    void Tree(Vector3 base, float height, float spread, int seed, bool bare = false);
    void Hedge(Vector3 centre, Vector3 size);
    void Building(Vector3 base, Vector3 size, float yaw, const Texture2D& facade, int bays, int floors, Color roof);
    void Skeleton(Vector3 base, int baysX, int baysZ, int floors, float yaw);   // unfinished concrete frame
    void Car(Vector3 pos, float yaw, Color body);
    void Pickup(Vector3 pos, float yaw, Color body);
    void Bus(Vector3 pos, float yaw, bool yellow, const Texture2D* dest, const Texture2D* side);
    void Motorbike(Vector3 pos, float yaw, Color body);
    void Mast(Vector3 base, float height);                                     // floodlight tower
    void StreetLamp(Vector3 base, float yaw);
    void Curb(Vector3 a, Vector3 b);                                           // blue/white striped kerb
    void Bench(Vector3 pos, float yaw, Color c, float length = 1.8f);
    void ParkBench(Vector3 pos, float yaw, float length = 2.4f);               // wooden slats on grey legs
    void Fence(Vector3 a, Vector3 b, float height, Color post);
    void Bin(Vector3 pos);
    void Pot(Vector3 pos);
    void AcUnit(Vector3 pos, float yaw);
    void Hoop(Vector3 pos, float yaw);
    void Person(Vector3 pos, float yaw, Color top, Color bottom);
    void Canopy(Vector3 a, Vector3 b, float depth, Color post, Color roof);    // parking shed
    void Sign(Vector3 centre, Vector2 size, float yaw, const Texture2D& tex, float glow = 0.0f);
    void SetNight(float night) { night_ = night; }                              // lamps glow after dark
    void Flagpole(Vector3 base, const Texture2D& flag);

    Renderer& R() { return r_; }
    const AreaTextures& T() const { return t_; }
    const TextureBank& TB() const { return tb_; }

private:
    Renderer& r_;
    const AreaTextures& t_;
    const TextureBank& tb_;
    float night_ = 0.0f;
    Mesh disc_{};   // flat round mesh (ovals: the cricket field)
};

class Area {
public:
    explicit Area(AreaTextures& textures) : textures_(textures) {}
    virtual ~Area() = default;

    virtual const char* Name() const = 0;
    virtual void Draw(AreaKit& kit) const = 0;
    virtual void DrawTransparent(AreaKit& /*kit*/) const {}
    virtual void Update(float dt) { time_ += dt; }

    virtual Environment Light() const = 0;
    virtual bool Outdoor() const { return true; }
    virtual Color SkyTop() const { return {120, 160, 205, 255}; }
    virtual Color SkyHorizon() const { return {214, 222, 230, 255}; }
    virtual BoundingBox Bounds() const = 0;
    virtual std::vector<BoundingBox> Colliders() const { return {}; }
    virtual std::vector<PointLight> Lights() const { return {}; }
    virtual std::vector<PointLight> Lamps() const { return {}; }        // outdoor lamps, lit at night
    virtual std::vector<SitSpot> SitSpots() const { return {}; }
    virtual std::vector<MapShape> MapShapes() const { return {}; }
    virtual std::vector<MapPoi> MapPois() const { return {}; }
    virtual std::vector<PickupZone> PickupZones() const { return {}; }
    virtual std::vector<VehicleSpot> Vehicles() const { return {}; }   // where they start; also parking spaces
    virtual std::vector<ParkingBay> ParkingBays() const { return {}; }
    virtual bool RepairBay(BoundingBox& /*where*/) const { return false; }
    virtual std::vector<NpcSpot> NpcSpots() const { return {}; }

    // Things that move or can be used (doors, switches, gates, counters...).
    virtual std::vector<AreaAction> Actions() const { return {}; }
    virtual ActionResult Use(int /*id*/) { return {}; }
    virtual bool Changes() const { return false; }                      // Colliders() may differ each frame
    virtual std::vector<BoundingBox> FixedColliders() const { return Colliders(); }   // what people walk around
    virtual void PersonNear(Vector3 /*p*/) {}
    virtual void WriteOnBoard(int /*board*/, const std::string& /*text*/) {}
    virtual bool QuietZone(Vector3 /*p*/) const { return false; }
    virtual void Reset() {}                                             // a new time loop

    virtual float GroundY(float /*x*/, float /*z*/) const { return 0.0f; }
    virtual Vector3 SpawnEye() const = 0;
    virtual Vector3 SpawnTarget() const = 0;

    void DrawSky(AreaKit& kit, Vector3 eye) const;

protected:
    AreaTextures& textures_;
    float time_ = 0.0f;
};

// The five areas built from the reference photos.
class CricketGround : public Area {
public:
    explicit CricketGround(AreaTextures& t);
    const char* Name() const override { return "Cricket Ground"; }
    void Draw(AreaKit& kit) const override;
    Environment Light() const override;
    Color SkyTop() const override { return {104, 156, 214, 255}; }
    Color SkyHorizon() const override { return {214, 226, 236, 255}; }
    BoundingBox Bounds() const override { return {{-60.5f, 0, -48.5f}, {60.5f, 10, 48.5f}}; }
    std::vector<PointLight> Lamps() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    std::vector<AreaAction> Actions() const override;
    ActionResult Use(int id) override;
    Vector3 SpawnEye() const override { return {-10, 1.62f, 38}; }
    Vector3 SpawnTarget() const override { return {-5, 3.0f, -40}; }
};

class SportsComplex : public Area {
public:
    explicit SportsComplex(AreaTextures& t);
    const char* Name() const override { return "Sports Complex"; }
    void Draw(AreaKit& kit) const override;
    Environment Light() const override;
    BoundingBox Bounds() const override { return {{-58, 0, -30}, {58, 10, 68}}; }
    std::vector<PointLight> Lamps() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    float GroundY(float x, float z) const override;
    std::vector<VehicleSpot> Vehicles() const override;
    std::vector<NpcSpot> NpcSpots() const override;
    std::vector<AreaAction> Actions() const override;
    ActionResult Use(int id) override;
    std::vector<BoundingBox> Colliders() const override;
    Vector3 SpawnEye() const override { return {-6, 1.62f, 16.6f}; }
    Vector3 SpawnTarget() const override { return {8, 3.0f, -18}; }
};

class Basement : public Area {
public:
    explicit Basement(AreaTextures& t);
    const char* Name() const override { return "Basement"; }
    void Draw(AreaKit& kit) const override;
    Environment Light() const override;
    bool Outdoor() const override { return false; }
    BoundingBox Bounds() const override { return {{-30, 0, -36}, {3, 2.9f, 8}}; }
    std::vector<PointLight> Lamps() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    std::vector<BoundingBox> Colliders() const override;
    std::vector<PointLight> Lights() const override;
    Vector3 SpawnEye() const override { return {0, 1.62f, 4}; }
    Vector3 SpawnTarget() const override { return {0, 1.4f, -20}; }
};

class AcademicBlock : public Area {
public:
    explicit AcademicBlock(AreaTextures& t);
    const char* Name() const override { return "Outside Academic Block III"; }
    void Draw(AreaKit& kit) const override;
    Environment Light() const override;
    Color SkyTop() const override { return {150, 170, 196, 255}; }
    Color SkyHorizon() const override { return {222, 224, 228, 255}; }
    BoundingBox Bounds() const override { return {{-60, 0, -25}, {60, 10, 50}}; }
    std::vector<PointLight> Lamps() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    std::vector<BoundingBox> Colliders() const override;
    std::vector<VehicleSpot> Vehicles() const override;
    std::vector<NpcSpot> NpcSpots() const override;
    std::vector<AreaAction> Actions() const override;
    ActionResult Use(int id) override;
    Vector3 SpawnEye() const override { return {-30, 1.62f, 26}; }
    Vector3 SpawnTarget() const override { return {10, 8.0f, -14}; }
};

class BusStand : public Area {
public:
    explicit BusStand(AreaTextures& t);
    const char* Name() const override { return "Bus Stand & Parking"; }
    void Draw(AreaKit& kit) const override;
    Environment Light() const override;
    Color SkyTop() const override { return {112, 140, 190, 255}; }
    Color SkyHorizon() const override { return {236, 206, 170, 255}; }   // the sunset in the bus photo
    BoundingBox Bounds() const override { return {{-75, 0, -55}, {75, 10, 60}}; }
    std::vector<PointLight> Lamps() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    std::vector<BoundingBox> Colliders() const override;
    std::vector<BoundingBox> FixedColliders() const override;   // without the gate
    std::vector<VehicleSpot> Vehicles() const override;
    std::vector<ParkingBay> ParkingBays() const override;
    bool RepairBay(BoundingBox& where) const override;
    std::vector<NpcSpot> NpcSpots() const override;
    std::vector<AreaAction> Actions() const override;
    ActionResult Use(int id) override;
    bool Changes() const override { return true; }
    void Update(float dt) override;
    void Reset() override { gateOpen_ = false; }
    Vector3 SpawnEye() const override { return {17, 1.62f, 16}; }
    Vector3 SpawnTarget() const override { return {0, 2.2f, -8}; }

private:
    bool gateOpen_ = false;    // the barrier on the road to the main gate
    float gate_ = 0.0f;        // 0 down .. 1 up
};
