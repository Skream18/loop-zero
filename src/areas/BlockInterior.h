#pragma once
// Inside Academic Block III: a hallway with four classrooms, the canteen and
// the library. Every door opens, every switch works, and things stay the way
// you left them.
#include "areas/Area.h"

#include <string>
#include <vector>

class BlockInterior : public Area {
public:
    explicit BlockInterior(AreaTextures& t);

    const char* Name() const override { return "Inside Academic Block III"; }
    void Draw(AreaKit& kit) const override;
    void DrawTransparent(AreaKit& kit) const override;
    void Update(float dt) override;
    Environment Light() const override;
    bool Outdoor() const override { return false; }
    BoundingBox Bounds() const override { return {{-26.2f, 0, -12.2f}, {26.2f, 3.2f, 12.2f}}; }
    std::vector<BoundingBox> Colliders() const override;
    std::vector<BoundingBox> FixedColliders() const override;   // without the doors
    bool Changes() const override { return true; }
    std::vector<PointLight> Lights() const override;
    std::vector<SitSpot> SitSpots() const override;
    std::vector<MapShape> MapShapes() const override;
    std::vector<MapPoi> MapPois() const override;
    std::vector<PickupZone> PickupZones() const override;
    std::vector<NpcSpot> NpcSpots() const override;
    std::vector<AreaAction> Actions() const override;
    ActionResult Use(int id) override;
    void PersonNear(Vector3 p) override;
    void WriteOnBoard(int board, const std::string& text) override;
    void Reset() override;
    bool QuietZone(Vector3 p) const override;
    Vector3 SpawnEye() const override { return {-24.6f, 1.62f, 0}; }
    Vector3 SpawnTarget() const override { return {10, 1.5f, 0}; }

    const std::string& BoardText(int room) const { return rooms_[static_cast<size_t>(room)].board; }
    bool DoorOpen(int room) const { return rooms_[static_cast<size_t>(room)].wantOpen; }
    bool LightOn(int room) const { return room < 0 ? hallLight_ : rooms_[static_cast<size_t>(room)].light; }

    static constexpr int RoomCount = 6;
    static constexpr int Library = 2, Canteen = 3;

private:
    enum Device { DoorDev, LightDev, FanDev, ProjectorDev, BoardDev };   // action id = room * 10 + device
    static constexpr int HallLightId = 100, ExitId = 101, RoofId = 102, WaterId = 103, CounterId = 104, ShelfId = 110;

    struct Room {
        const char* name;
        float x0, x1;          // along the hallway
        bool north;            // which side of the hallway
        float doorX;
        bool classroom;
        bool light = true, fan = true, projector = false;
        bool wantOpen = false;
        bool byPerson = false; // opened by somebody walking through: closes again
        float open = 0.0f;     // 0 closed .. 1 open
        float idle = 0.0f;
        std::string board;
    };
    float Side(const Room& r) const { return r.north ? -1.0f : 1.0f; }
    bool Inside(const Room& r, Vector3 p, float margin) const;
    Vector3 Centre(const Room& r) const { return {(r.x0 + r.x1) / 2, 0, Side(r) * 7.0f}; }
    std::vector<PointLight> LightsOf(const Room& r) const;
    std::vector<PointLight> HallLights() const;
    std::vector<SitSpot> SeatsOf(const Room& r) const;
    void DrawHall(AreaKit& k) const;
    void DrawRoom(AreaKit& k, const Room& r) const;
    void DrawClassroom(AreaKit& k, const Room& r) const;
    void DrawCanteen(AreaKit& k, const Room& r) const;
    void DrawLibrary(AreaKit& k, const Room& r) const;
    void DrawDoor(AreaKit& k, const Room& r) const;

    std::vector<Room> rooms_;
    bool hallLight_ = true;
    float fanAngle_ = 0.0f;
};
