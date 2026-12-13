#include "world/Classroom.h"

#include "world/Fixtures.h"
#include "world/Furniture.h"
#include "world/Room.h"
#include "world/RoomSpec.h"
#include "world/SeatRow.h"

#include <algorithm>
#include <cmath>
#include <random>

Classroom::Classroom(const TextureBank& textures)
{
    auto room = std::make_unique<Room>(textures);
    room_ = room.get();
    objects_.push_back(std::move(room));
    BuildSeating(textures);
    BuildFixtures(textures);

}

// Seven rows split into three blocks with aisles, like the photos:
// a wide block by the windows, a middle block, and a short block by the walkway.
void Classroom::BuildSeating(const TextureBank& textures)
{

    std::mt19937 rng(2026);
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    Fabric current = Fabric::Green;

    for (int row = 0; row < room::SeatRows; ++row) {
        for (int block = 0; block < 3; ++block) {
            const room::SeatBlock& b = room::SeatBlocks[block];
            std::vector<Fabric> fabrics;
            std::vector<float> wear;
            for (int s = 0; s < b.seats; ++s) {
                // Colours come in small runs, the way the university replaced them.
                if (u(rng) < 0.55f) current = static_cast<Fabric>(static_cast<int>(u(rng) * 3.0f) % 3);
                fabrics.push_back(current);
                wear.push_back(u(rng) * 0.6f);
            }
            auto bench = std::make_unique<SeatRow>(room::SeatAnchor(row, block, 0), fabrics, wear, textures);
            rows_.push_back(bench.get());
            objects_.push_back(std::move(bench));
        }
    }

    // Duplicated desks for when the loop starts breaking (hidden at first).
    const Vector3 ghostSpots[] = {{-4.6f, 0, -2.75f}, {3.0f, 0, -2.9f}, {4.7f, 0, 4.1f}};
    for (int i = 0; i < 3; ++i) {
        std::vector<Fabric> f(3, static_cast<Fabric>(i % 3));
        auto g = std::make_unique<GhostRow>(ghostSpots[i], f, std::vector<float>(3, 0.2f), textures);
        ghosts_.push_back(g.get());
        objects_.push_back(std::move(g));
    }

    objects_.push_back(std::make_unique<PlasticChair>(Vector3{-5.55f, 0, 4.35f}, 35.0f, textures));
}

void Classroom::BuildFixtures(const TextureBank& textures)
{
    using namespace room;
    const float front = MinZ;

    // Front wall: projector screen, whiteboard, clock, socket, lectern.
    auto screen = std::make_unique<ProjectorScreen>(Vector3{0.2f, 1.85f, front}, 0.0f, textures);
    projector_ = screen.get();
    objects_.push_back(std::move(screen));
    objects_.push_back(std::make_unique<Whiteboard>(Vector3{3.75f, 1.55f, front}, 0.0f, textures));
    auto clock = std::make_unique<WallClock>(Vector3{4.55f, 2.52f, front}, 0.0f, textures);
    clock_ = clock.get();
    objects_.push_back(std::move(clock));
    objects_.push_back(std::make_unique<SmallDetail>(SmallDetail::Kind::Socket, Vector3{5.3f, 2.45f, front}, 0.0f,
                                                     textures));
    objects_.push_back(std::make_unique<Podium>(Vector3{-2.1f, 0, front + 0.55f}, 180.0f, textures));

    // Ceiling: six LED panels (one flickers...), two fans, a fire alarm.
    for (float x : {-3.8f, 0.0f, 3.8f}) {
        for (float z : {-2.3f, 2.1f}) {
            const bool flicker = (x > 3.0f && z > 0.0f);
            objects_.push_back(std::make_unique<LightPanel>(Vector3{x, Height, z}, flicker, textures));
        }
    }
    auto fanA = std::make_unique<CeilingFan>(Vector3{-1.9f, Height, 0.0f}, 55.0f, textures, "07");
    auto fanB = std::make_unique<CeilingFan>(Vector3{2.4f, Height, 0.2f}, 48.0f, textures);
    fans_ = {fanA.get(), fanB.get()};
    objects_.push_back(std::move(fanA));
    objects_.push_back(std::move(fanB));
    objects_.push_back(std::make_unique<SmallDetail>(SmallDetail::Kind::FireAlarm, Vector3{-2.6f, Height, -1.2f},
                                                     0.0f, textures));

    // Air conditioners: two on the blue back wall, one high on the front wall.
    objects_.push_back(std::make_unique<AirConditioner>(Vector3{-2.8f, 2.68f, MaxZ}, 180.0f, textures));
    objects_.push_back(std::make_unique<AirConditioner>(Vector3{3.2f, 2.68f, MaxZ}, 180.0f, textures));
    objects_.push_back(std::make_unique<AirConditioner>(Vector3{-4.4f, 2.62f, front}, 0.0f, textures));
}

void Classroom::Update(float dt)
{
    if (glitch_ > 0.0f) {
        glitch_ -= dt;
        if (glitch_ <= 0.0f)
            for (auto& obj : objects_) obj->SetGlitch(false);
    }
    for (auto& obj : objects_) obj->Update(dt);
}

std::vector<BoundingBox> Classroom::Colliders() const
{
    std::vector<BoundingBox> out;
    for (const auto& obj : objects_) obj->CollectColliders(out);
    return out;
}

void Classroom::OnLoopReset(int)
{
    for (Power p : {Power::Lights, Power::Fans, Power::Projector, Power::AC}) SetPower(p, true);
    for (SeatRow* row : rows_) row->ResetPlace();
    clock_->Repair();
    projector_->SetMessage(nullptr);
    glitch_ = 0.0f;
    for (auto& obj : objects_) obj->SetGlitch(false);
}

void Classroom::SetGhostDesks(bool on)
{
    for (GhostRow* g : ghosts_) g->SetActive(on);
}

void Classroom::ProjectorMessage(const char* text)
{
    projector_->SetMessage(text);
}

void Classroom::SetPower(Power line, bool on)
{
    power_[static_cast<int>(line)] = on;
    for (auto& obj : objects_) obj->SetPowered(line, on);
}

bool Classroom::FansStopped() const
{
    for (const CeilingFan* f : fans_)
        if (!f->Stopped()) return false;
    return true;
}

void Classroom::Glitch(float seconds)
{
    glitch_ = seconds;
    for (auto& obj : objects_) obj->SetGlitch(true);
}

SeatRow* Classroom::NearestRow(Vector3 point, float maxDistance) const
{
    SeatRow* best = nullptr;
    float bestD = maxDistance;
    for (SeatRow* row : rows_) {
        std::vector<BoundingBox> box;
        row->CollectColliders(box);
        // Distance from the point to the bench's footprint.
        const float dx = std::max({box[0].min.x - point.x, 0.0f, point.x - box[0].max.x});
        const float dz = std::max({box[0].min.z - point.z, 0.0f, point.z - box[0].max.z});
        const float d = std::sqrt(dx * dx + dz * dz);
        if (d < bestD) {
            bestD = d;
            best = row;
        }
    }
    return best;
}

bool Classroom::RowMoved(int row, int block) const
{
    return rows_[static_cast<size_t>(row * 3 + block)]->Moved();
}

void Classroom::Draw(Renderer& r) const
{
    for (const auto& obj : objects_) obj->Draw(r);
}

void Classroom::DrawTransparent(Renderer& r) const
{
    for (const auto& obj : objects_) obj->DrawTransparent(r);
}

std::vector<PointLight> Classroom::Lights() const
{
    std::vector<PointLight> lights;
    for (const auto& obj : objects_) obj->CollectLights(lights);
    return lights;
}

void Classroom::SetClockTime(float minutesSinceMidnight)
{
    clock_->SetTime(minutesSinceMidnight);
}

void Classroom::SetDoorOpen(float amount)
{
    room_->SetDoorOpen(amount);
}

BoundingBox Classroom::Bounds() const
{
    return {{room::MinX, 0.0f, room::MinZ}, {room::MaxX, room::Height, room::MaxZ}};
}
