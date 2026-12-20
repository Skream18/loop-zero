#include "roam/RoamHud.h"

#include "raymath.h"
#include "ui/Hud.h"

#include <algorithm>
#include <cmath>

void RoamHud::Map(const MiniMapData& m, Rectangle view, float scale, float turn, Vector2 centre, bool labels) const
{
    const float c = std::cos(turn), s = std::sin(turn);
    const Vector2 mid{view.x + view.width / 2, view.y + view.height / 2};
    auto at = [&](Vector2 p) {
        const float x = p.x - centre.x, z = p.y - centre.y;
        return Vector2{mid.x + (x * c + z * s) * scale, mid.y + (-x * s + z * c) * scale};
    };
    auto box = [&](Vector2 p, Vector2 size, float yawDeg, Color col) {
        const Vector2 q = at(p);
        const float w = size.x * scale, h = size.y * scale;
        DrawRectanglePro({q.x, q.y, w, h}, {w / 2, h / 2}, -yawDeg - turn * RAD2DEG, col);
    };

    BeginScissorMode(static_cast<int>(view.x), static_cast<int>(view.y), static_cast<int>(view.width), static_cast<int>(view.height));
    DrawRectangleRec(view, {46, 54, 44, 235});
    box({(m.bounds.min.x + m.bounds.max.x) / 2, (m.bounds.min.z + m.bounds.max.z) / 2},
        {m.bounds.max.x - m.bounds.min.x, m.bounds.max.z - m.bounds.min.z}, 0, m.ground);
    for (const MapShape& sh : *m.shapes) {
        if (!sh.round) {
            box(sh.centre, sh.size, sh.yawDeg, sh.color);
            continue;
        }
        Vector2 fan[42];
        fan[0] = at(sh.centre);
        for (int i = 0; i <= 40; ++i) {   // counter-clockwise on screen
            const float a = -static_cast<float>(i) / 40.0f * 2.0f * PI;
            fan[i + 1] = at({sh.centre.x + std::cos(a) * sh.size.x / 2, sh.centre.y + std::sin(a) * sh.size.y / 2});
        }
        DrawTriangleFan(fan, 42, sh.color);
    }
    for (size_t i = 0; i < m.vehicles.size(); ++i)
        box({m.vehicles[i].x, m.vehicles[i].z}, {m.lengths[i], m.lengths[i] > 8 ? 2.5f : 1.8f}, m.vehicles[i].y, {250, 250, 246, 255});
    for (const Vector2& p : m.people) {
        DrawCircleV(at(p), 3.6f, {30, 30, 40, 200});
        DrawCircleV(at(p), 2.6f, {110, 200, 255, 255});
    }
    for (const MapPoi& p : *m.pois) {
        Vector2 q = at(p.pos);
        q.x = Clamp(q.x, view.x + 8, view.x + view.width - 8);   // far places stay on the edge
        q.y = Clamp(q.y, view.y + 8, view.y + view.height - 8);
        DrawPoly(q, 4, 8, 0, {30, 26, 20, 255});
        DrawPoly(q, 4, 6, 0, p.color);
        if (labels) {
            const float tw = hud_.Measure(p.label, 18);
            const float x = Clamp(q.x - tw / 2, view.x + 6, view.x + view.width - tw - 6);
            const float y = q.y + 34 > view.y + view.height ? q.y - 30 : q.y + 10;
            DrawRectangleRounded({x - 6, y - 1, tw + 12, 22}, 0.4f, 4, {20, 22, 26, 190});
            hud_.Text(p.label, x, y, 18, WHITE);
        }
    }
    // You: an arrow pointing where the avatar faces.
    const Vector2 q = at(m.player);
    const float a = -m.bodyYawDeg * DEG2RAD - turn;   // clockwise from screen-up
    auto tip = [&](float ang, float len) { return Vector2{q.x + std::sin(ang) * len, q.y - std::cos(ang) * len}; };
    DrawTriangle(tip(a, 12), tip(a - 2.5f, 10), tip(a + 2.5f, 10), {20, 20, 20, 255});
    DrawTriangle(tip(a, 9), tip(a - 2.5f, 7), tip(a + 2.5f, 7), {255, 92, 70, 255});
    EndScissorMode();
    DrawRectangleLinesEx(view, 2, {240, 236, 220, 200});

    // North marker.
    const Vector2 n{mid.x - std::sin(turn) * (view.width / 2 - 12), mid.y - std::cos(turn) * (view.height / 2 - 12)};
    DrawCircleV(n, 10, {20, 22, 26, 220});
    hud_.Text("N", n.x - hud_.Measure("N", 16) / 2, n.y - 8, 16, {255, 220, 150, 255});
}

// Speed, gear, damage and lights, bottom left.
void RoamHud::Drive(const DriveView& d) const
{
    const float h = static_cast<float>(GetScreenHeight());
    const Rectangle b{20, h - 204, 270, 160};
    DrawRectangleRounded(b, 0.1f, 8, {12, 14, 20, 190});
    hud_.Text(TextFormat("%.0f", d.kmh), b.x + 20, b.y + 10, 66, {255, 240, 210, 255});
    hud_.Text("km/h", b.x + 30 + hud_.Measure(TextFormat("%.0f", d.kmh), 66), b.y + 46, 22, {200, 204, 214, 255});
    DrawRectangleRounded({b.x + 210, b.y + 18, 42, 46}, 0.25f, 6, {255, 220, 150, 235});
    const char gear[2] = {d.gear, 0};
    hud_.Plain(gear, b.x + 231 - hud_.Measure(gear, 34) / 2, b.y + 24, 34, {30, 25, 20, 255});
    hud_.Text("Damage", b.x + 20, b.y + 84, 18, {210, 212, 220, 255});
    DrawRectangleRounded({b.x + 92, b.y + 90, 160, 9}, 1, 6, {70, 74, 88, 255});
    const Color c = d.damage < 0.35f ? Color{120, 210, 130, 255} : d.damage < 0.7f ? Color{250, 190, 80, 255} : Color{240, 90, 70, 255};
    if (d.damage > 0.01f) DrawRectangleRounded({b.x + 92, b.y + 90, std::max(9.0f, 160 * d.damage), 9}, 1, 6, c);
    const std::string info = std::string(d.lights ? "Lights on" : "Lights off") + (d.broken ? "   Broken windows: " + std::to_string(d.broken) : "");
    hud_.Text(info.c_str(), b.x + 20, b.y + 106, 18, d.lights ? Color{255, 236, 160, 255} : Color{180, 184, 194, 255});
    hud_.Text((d.status.empty() ? d.name : d.name + "   " + d.status).c_str(), b.x + 20, b.y + 130, 19, {150, 226, 170, 255});
    if (d.repair > 0.0f) DrawRectangleRounded({b.x, b.y - 16, b.width * d.repair, 8}, 1, 6, {250, 200, 80, 255});
}

// The scoreboard, the power bar and what to do next.
void RoamHud::Game(const SportHud& g) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float sw = hud_.Measure(g.score.c_str(), 34), cw = g.clock.empty() ? 0.0f : hud_.Measure(g.clock.c_str(), 30) + 34;
    const float bw = std::max({sw + cw + 56, hud_.Measure(g.title.c_str(), 17) + 48, hud_.Measure(g.detail.c_str(), 20) + 48});
    const Rectangle b{w / 2 - bw / 2, 12, bw, g.detail.empty() ? 70.0f : 98.0f};
    DrawRectangleRounded(b, 0.18f, 8, {12, 16, 24, 205});
    DrawRectangle(static_cast<int>(b.x + 20), static_cast<int>(b.y + 25), static_cast<int>(bw - 40), 2, {120, 220, 140, 160});
    hud_.Text(g.title.c_str(), w / 2 - hud_.Measure(g.title.c_str(), 17) / 2, b.y + 5, 17, {150, 226, 170, 255});
    hud_.Text(g.score.c_str(), w / 2 - (sw + cw) / 2, b.y + 30, 34, WHITE);
    if (!g.clock.empty()) hud_.Text(g.clock.c_str(), w / 2 - (sw + cw) / 2 + sw + 34, b.y + 33, 30, {255, 220, 140, 255});
    if (!g.detail.empty()) hud_.Text(g.detail.c_str(), w / 2 - hud_.Measure(g.detail.c_str(), 20) / 2, b.y + 70, 20, {220, 222, 230, 255});
    if (!g.message.empty()) {
        const float mw = hud_.Measure(g.message.c_str(), 52);
        hud_.Text(g.message.c_str(), w / 2 - mw / 2, h * 0.2f, 52, {255, 236, 170, 255});
    }
    if (g.meter >= 0.0f) {
        const Rectangle m{w / 2 - 170, h - 118, 340, 20};
        DrawRectangleRounded({m.x - 5, m.y - 5, m.width + 10, m.height + 10}, 0.5f, 6, {0, 0, 0, 170});
        if (g.sweetTo > 0) DrawRectangleRec({m.x + m.width * g.sweetFrom, m.y, m.width * (g.sweetTo - g.sweetFrom), m.height}, {70, 150, 90, 255});
        DrawRectangleRec({m.x, m.y + 5, m.width * g.meter, 10}, g.meter > 0.9f ? Color{240, 90, 70, 255} : Color{255, 220, 120, 255});
    }
    const float iw = hud_.Measure(g.hint.c_str(), 20);
    DrawRectangleRounded({w / 2 - iw / 2 - 16, h - 82, iw + 32, 32}, 0.4f, 6, {0, 0, 0, 150});
    hud_.Text(g.hint.c_str(), w / 2 - iw / 2, h - 77, 20, {240, 240, 244, 255});
    hud_.Text("Q  Leave the game     Esc  Pause", 20, h - 32, 17, {220, 220, 224, 210});
}

void RoamHud::Panel(const PanelView& p) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const std::vector<std::string> lines = hud_.WrapText(p.text, 640, 23);
    const float bh = 104 + lines.size() * 30.0f + p.choices.size() * 40.0f;
    const Rectangle b{w / 2 - 360, h / 2 - bh / 2, 720, bh};
    DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {0, 0, 0, 110});
    DrawRectangleRounded(b, 0.05f, 8, {20, 22, 30, 240});
    hud_.Text(p.title.c_str(), b.x + 34, b.y + 18, 32, {255, 226, 170, 255});
    float y = b.y + 62;
    for (const std::string& l : lines) {
        hud_.Text(l.c_str(), b.x + 34, y, 23, {236, 236, 240, 255});
        y += 30;
    }
    y += 12;
    for (size_t i = 0; i < p.choices.size(); ++i) {
        hud_.Text(TextFormat("%d", static_cast<int>(i) + 1), b.x + 36, y, 23, {255, 210, 130, 255});
        hud_.Text(p.choices[i].c_str(), b.x + 66, y, 23, {216, 218, 226, 255});
        y += 40;
    }
}

void RoamHud::Draw(const RoamHudState& s) const
{
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());

    if (s.bigMap) {
        DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {0, 0, 0, 150});
        const float bw = s.map.bounds.max.x - s.map.bounds.min.x, bh = s.map.bounds.max.z - s.map.bounds.min.z;
        const float scale = std::min(w * 0.8f / bw, h * 0.74f / bh);
        const Rectangle v{w / 2 - bw * scale / 2, h / 2 - bh * scale / 2 + 14, bw * scale, bh * scale};
        hud_.Text(s.area.c_str(), w / 2 - hud_.Measure(s.area.c_str(), 32) / 2, v.y - 46, 32, {255, 230, 180, 255});
        Map(s.map, v, scale, 0.0f, {(s.map.bounds.min.x + s.map.bounds.max.x) / 2, (s.map.bounds.min.z + s.map.bounds.max.z) / 2}, true);
        hud_.Text("M  Close map", w / 2 - 50, v.y + v.height + 10, 18, {220, 220, 220, 255});
        hud_.DrawToast();
        return;
    }

    // Place and time, top left.
    const float tw = std::max(hud_.Measure(s.area.c_str(), 22), hud_.Measure(s.clock.c_str(), 32));
    DrawRectangleRounded({16, 14, tw + 32, 74}, 0.2f, 6, {0, 0, 0, 120});
    hud_.Text(s.clock.c_str(), 32, 18, 32, {255, 236, 190, 255});
    hud_.Text(s.area.c_str(), 32, 54, 22, {226, 228, 232, 255});
    if (!s.debug.empty()) hud_.Text(s.debug.c_str(), 32, 118, 17, {160, 255, 170, 255});

    const std::string money = "Rs " + std::to_string(s.rupees) + (s.energy > 0 ? "    Energy " + std::to_string(static_cast<int>(s.energy) + 1) + " s" : "");
    hud_.Text(money.c_str(), 32, 92, 19, s.energy > 0 ? Color{160, 240, 160, 255} : Color{226, 214, 170, 255});

    // What people around you are saying.
    for (const SpeechBubble& b : s.bubbles) {
        const std::vector<std::string> lines = hud_.WrapText(b.text, 300, 19);
        float bw = hud_.Measure(b.name.c_str(), 15);
        for (const std::string& l : lines) bw = std::max(bw, hud_.Measure(l.c_str(), 19));
        const float bh = 26 + lines.size() * 23.0f, x = Clamp(b.screen.x - bw / 2 - 12, 6, w - bw - 30), y = std::max(6.0f, b.screen.y - bh - 14);
        DrawRectangleRounded({x, y, bw + 24, bh}, 0.25f, 6, {250, 248, 240, 235});
        DrawTriangle({b.screen.x - 7, y + bh - 1}, {b.screen.x, y + bh + 11}, {b.screen.x + 7, y + bh - 1}, {250, 248, 240, 235});
        hud_.Plain(b.name.c_str(), x + 12, y + 4, 15, {150, 96, 40, 255});
        for (size_t i = 0; i < lines.size(); ++i) hud_.Plain(lines[i].c_str(), x + 12, y + 20 + i * 23.0f, 19, {34, 34, 42, 255});
    }
    if (s.drive.on) Drive(s.drive);
    if (s.playing) Game(s.sport);

    if (!s.inConversation) {
        // Mini-map, bottom right: turns with the camera.
        const float size = 210;
        Map(s.map, {w - size - 20, h - size - 46, size, size}, 2.6f, s.map.camYaw, s.map.player, false);

        const float y = h * 0.62f;
        if (!s.name.empty()) {
            const float nw = hud_.Measure(s.name.c_str(), 26), rw = hud_.Measure(s.role.c_str(), 18), bw = std::max(nw, rw) + 32;
            DrawRectangleRounded({w / 2 - bw / 2, y - 68, bw, 60}, 0.3f, 6, {0, 0, 0, 140});
            hud_.Text(s.name.c_str(), w / 2 - nw / 2, y - 66, 26, {255, 236, 190, 255});
            hud_.Text(s.role.c_str(), w / 2 - rw / 2, y - 36, 18, {215, 215, 215, 255});
        }
        if (!s.prompt.empty()) {
            const float pw = hud_.Measure(s.prompt.c_str(), 22);
            DrawRectangleRounded({w / 2 - pw / 2 - 14, y, pw + 28, 34}, 0.4f, 6, {255, 220, 150, 225});
            hud_.Plain(s.prompt.c_str(), w / 2 - pw / 2, y + 5, 22, {30, 25, 20, 255});
        }
        if (!s.held.empty()) {
            const std::string t = "Holding: " + s.held + "    hold left mouse to throw, right mouse to aim, Q to drop";
            hud_.Text(t.c_str(), w / 2 - hud_.Measure(t.c_str(), 18) / 2, h - 66, 18, {236, 236, 236, 230});
        }
        if (s.aiming || s.charge > 0.0f) {
            DrawCircleLines(static_cast<int>(w / 2), static_cast<int>(h / 2), 9, {255, 255, 255, 200});
            DrawCircle(static_cast<int>(w / 2), static_cast<int>(h / 2), 2, WHITE);
        }
        if (s.charge > 0.0f) {
            const Rectangle b{w / 2 - 110, h / 2 + 34, 220, 12};
            DrawRectangleRounded(b, 0.6f, 6, {0, 0, 0, 160});
            const Color c = s.charge < 0.6f ? Color{150, 220, 120, 255} : s.charge < 0.9f ? Color{250, 200, 90, 255} : Color{245, 110, 80, 255};
            DrawRectangleRounded({b.x, b.y, b.width * s.charge, b.height}, 0.6f, 6, c);
        }
        if (s.line) hud_.DrawSubtitle(*s.line);
        if (!s.playing) hud_.Text(s.help.c_str(), 20, h - 32, 17, {225, 225, 225, 215});
    }
    if (s.panel.open) Panel(s.panel);
    hud_.DrawToast();
    if (s.fade > 0.0f) DrawRectangle(0, 0, static_cast<int>(w), static_cast<int>(h), {0, 0, 0, static_cast<unsigned char>(255 * s.fade)});
}
