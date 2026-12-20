#include "areas/NavGrid.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>

void NavGrid::Build(const BoundingBox& b, const std::vector<BoundingBox>& solid, float cell, float r)
{
    min_ = b.min;
    cell_ = cell;
    w_ = std::max(1, static_cast<int>((b.max.x - b.min.x) / cell));
    h_ = std::max(1, static_cast<int>((b.max.z - b.min.z) / cell));
    blocked_.assign(static_cast<size_t>(w_) * static_cast<size_t>(h_), 0);
    for (int x = 0; x < w_; ++x) blocked_[Index(x, 0)] = blocked_[Index(x, h_ - 1)] = 1;
    for (int z = 0; z < h_; ++z) blocked_[Index(0, z)] = blocked_[Index(w_ - 1, z)] = 1;
    for (const BoundingBox& s : solid) {
        if (s.min.y > 1.8f || s.max.y < 0.3f) continue;
        for (int z = 0; z < h_; ++z) {
            const float cz = Centre(0, z).z;
            if (cz < s.min.z - r || cz > s.max.z + r) continue;
            const int x0 = std::max(0, static_cast<int>((s.min.x - r - min_.x) / cell - 1.0f));
            const int x1 = std::min(w_ - 1, static_cast<int>((s.max.x + r - min_.x) / cell + 1.0f));
            for (int x = x0; x <= x1; ++x) {
                const float cx = Centre(x, 0).x;
                if (cx >= s.min.x - r && cx <= s.max.x + r) blocked_[Index(x, z)] = 1;
            }
        }
    }
}

bool NavGrid::Free(Vector3 p) const
{
    if (p.x < min_.x || p.z < min_.z) return false;
    const int x = static_cast<int>((p.x - min_.x) / cell_), z = static_cast<int>((p.z - min_.z) / cell_);
    return x < w_ && z < h_ && !blocked_[Index(x, z)];
}

bool NavGrid::Straight(Vector3 a, Vector3 b) const
{
    const float d = std::hypot(b.x - a.x, b.z - a.z);
    const int n = std::max(1, static_cast<int>(d / (cell_ * 0.4f)));
    for (int i = 0; i <= n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(n);
        if (!Free({a.x + (b.x - a.x) * t, 0, a.z + (b.z - a.z) * t})) return false;
    }
    return true;
}

bool NavGrid::NearestFree(int& x, int& z) const
{
    x = std::clamp(x, 0, w_ - 1);
    z = std::clamp(z, 0, h_ - 1);
    if (!blocked_[Index(x, z)]) return true;
    for (int r = 1; r < 8; ++r) {
        int best = 1 << 30, bx = 0, bz = 0;
        for (int dz = -r; dz <= r; ++dz)
            for (int dx = -r; dx <= r; ++dx) {
                const int nx = x + dx, nz = z + dz, d = dx * dx + dz * dz;
                if (nx < 0 || nz < 0 || nx >= w_ || nz >= h_ || blocked_[Index(nx, nz)] || d >= best) continue;
                best = d;
                bx = nx;
                bz = nz;
            }
        if (best < (1 << 30)) {
            x = bx;
            z = bz;
            return true;
        }
    }
    return false;
}

std::vector<Vector3> NavGrid::Path(Vector3 from, Vector3 to) const
{
    if (!Ready()) return {};
    if (Straight(from, to)) return {to};
    int sx = static_cast<int>((from.x - min_.x) / cell_), sz = static_cast<int>((from.z - min_.z) / cell_);
    int gx = static_cast<int>((to.x - min_.x) / cell_), gz = static_cast<int>((to.z - min_.z) / cell_);
    if (!NearestFree(sx, sz) || !NearestFree(gx, gz)) return {};

    const int start = Index(sx, sz), goal = Index(gx, gz);
    std::vector<float> cost(blocked_.size(), 1e9f);
    std::vector<int> parent(blocked_.size(), -1);
    using Node = std::pair<float, int>;
    std::priority_queue<Node, std::vector<Node>, std::greater<Node>> open;
    auto guess = [&](int i) { return std::hypot(static_cast<float>(i % w_ - gx), static_cast<float>(i / w_ - gz)); };
    cost[start] = 0;
    open.push({guess(start), start});
    while (!open.empty()) {
        const Node top = open.top();
        open.pop();
        const int i = top.second;
        if (i == goal) break;
        if (top.first > cost[i] + guess(i) + 0.01f) continue;   // an old entry
        const int x = i % w_, z = i / w_;
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                const int nx = x + dx, nz = z + dz;
                if ((!dx && !dz) || nx < 0 || nz < 0 || nx >= w_ || nz >= h_ || blocked_[Index(nx, nz)]) continue;
                if (dx && dz && (blocked_[Index(nx, z)] || blocked_[Index(x, nz)])) continue;   // don't cut corners
                const int n = Index(nx, nz);
                const float c = cost[i] + (dx && dz ? 1.414f : 1.0f);
                if (c >= cost[n]) continue;
                cost[n] = c;
                parent[n] = i;
                open.push({c + guess(n), n});
            }
    }
    if (goal != start && parent[goal] < 0) return {};

    std::vector<Vector3> cells;
    for (int i = goal; i >= 0; i = parent[i]) cells.push_back(Centre(i % w_, i / w_));
    std::reverse(cells.begin(), cells.end());
    if (Free(to)) cells.back() = to;
    // Keep only the corners.
    std::vector<Vector3> out;
    size_t at = 0;
    while (at + 1 < cells.size()) {
        size_t next = cells.size() - 1;
        while (next > at + 1 && !Straight(cells[at], cells[next])) --next;
        out.push_back(cells[next]);
        at = next;
    }
    if (out.empty()) out.push_back(cells.back());
    return out;
}
