#pragma once
// Finds walking routes around walls, furniture and parked vehicles:
// a grid of free and blocked cells, searched with A* and then straightened.
#include "raylib.h"

#include <vector>

class NavGrid {
public:
    void Build(const BoundingBox& bounds, const std::vector<BoundingBox>& solid, float cell, float bodyRadius);
    // Points to walk through (the last one is 'to', or the nearest free place). Empty = no way.
    std::vector<Vector3> Path(Vector3 from, Vector3 to) const;
    bool Free(Vector3 p) const;
    bool Straight(Vector3 a, Vector3 b) const;   // nothing in between
    bool Ready() const { return w_ > 0; }

private:
    int Index(int x, int z) const { return z * w_ + x; }
    bool NearestFree(int& x, int& z) const;
    Vector3 Centre(int x, int z) const { return {min_.x + (x + 0.5f) * cell_, 0, min_.z + (z + 0.5f) * cell_}; }

    Vector3 min_{};
    float cell_ = 1.0f;
    int w_ = 0, h_ = 0;
    std::vector<unsigned char> blocked_;
};
