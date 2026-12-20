#include "areas/AreaTextures.h"

#include "raymath.h"

#include <cmath>
#include <random>

namespace {

Image NewImage(int w, int h)
{
    Image img{};
    img.data = MemAlloc(static_cast<unsigned int>(w * h * 4));
    img.width = w;
    img.height = h;
    img.mipmaps = 1;
    img.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    return img;
}

Color& Px(Image& img, int x, int y)
{
    x = ((x % img.width) + img.width) % img.width;
    y = ((y % img.height) + img.height) % img.height;
    return static_cast<Color*>(img.data)[y * img.width + x];
}

unsigned char C255(float v) { return static_cast<unsigned char>(Clamp(v, 0.0f, 255.0f)); }

Color Mul(Color c, float k) { return {C255(c.r * k), C255(c.g * k), C255(c.b * k), c.a}; }

Texture2D Finish(Image img, bool repeat)
{
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_ANISOTROPIC_8X);
    SetTextureWrap(t, repeat ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
    return t;
}

Texture2D FromTarget(RenderTexture2D rt, bool repeat = false)
{
    Image img = LoadImageFromTexture(rt.texture);
    ImageFlipVertical(&img);
    UnloadRenderTexture(rt);
    return Finish(img, repeat);
}

// Smooth value noise (tileable over 'period' cells) for natural-looking blotches.
float Hash(int x, int y, int seed)
{
    unsigned int h = static_cast<unsigned int>(x * 374761393 + y * 668265263 + seed * 2147483647);
    h = (h ^ (h >> 13)) * 1274126177u;
    return static_cast<float>(h & 0xffff) / 65535.0f;
}

float ValueNoise(float x, float y, int period, int seed)
{
    const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
    const float fx = x - x0, fy = y - y0;
    auto h = [&](int a, int b) { return Hash(((a % period) + period) % period, ((b % period) + period) % period, seed); };
    const float sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
    return Lerp(Lerp(h(x0, y0), h(x0 + 1, y0), sx), Lerp(h(x0, y0 + 1), h(x0 + 1, y0 + 1), sx), sy);
}

float Fbm(float u, float v, int seed)   // u, v in 0..1 -> tileable
{
    float s = 0, a = 0.5f;
    int f = 4;
    for (int o = 0; o < 4; ++o, a *= 0.5f, f *= 2) s += a * ValueNoise(u * f, v * f, f, seed + o);
    return s;   // ~0..1
}

// A ground texture: base colour + large blotches + fine grain.
Texture2D Ground(Color base, Color blotch, float grain, int seed, int size = 512)
{
    std::mt19937 rng(static_cast<unsigned>(seed));
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    Image img = NewImage(size, size);
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const float n = Fbm(static_cast<float>(x) / size, static_cast<float>(y) / size, seed);
            const float t = Clamp((n - 0.35f) * 2.0f, 0.0f, 1.0f);
            const float g = u(rng) * grain;
            Px(img, x, y) = {C255(Lerp(base.r, blotch.r, t) + g), C255(Lerp(base.g, blotch.g, t) + g),
                             C255(Lerp(base.b, blotch.b, t) + g), 255};
        }
    return Finish(img, true);
}

} // namespace

AreaTextures::AreaTextures()
{
    if (FileExists("C:/Windows/Fonts/segoeuib.ttf")) {
        font_ = LoadFontEx("C:/Windows/Fonts/segoeuib.ttf", 96, nullptr, 0);
        GenTextureMipmaps(&font_.texture);
        SetTextureFilter(font_.texture, TEXTURE_FILTER_TRILINEAR);
        ownsFont_ = true;
    } else {
        font_ = GetFontDefault();
    }

    grass_ = Ground({92, 128, 58, 255}, {120, 140, 70, 255}, 14.0f, 11);
    dryGrass_ = Ground({150, 136, 98, 255}, {118, 112, 78, 255}, 14.0f, 12);   // winter-brown lawns
    dirt_ = Ground({158, 120, 86, 255}, {124, 92, 66, 255}, 18.0f, 13);
    concrete_ = Ground({176, 172, 164, 255}, {148, 144, 138, 255}, 10.0f, 14);
    gravel_ = Ground({150, 146, 140, 255}, {126, 122, 116, 255}, 12.0f, 15);

    // Stamped concrete pavers: interlocking circular fans in pinkish grey.
    {
        const int s = 256;
        Image img = NewImage(s, s);
        std::mt19937 rng(16);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        for (int y = 0; y < s; ++y)
            for (int x = 0; x < s; ++x) {
                const float cx = std::fmod(static_cast<float>(x), 128.0f) - 64.0f, cy = static_cast<float>(y % 128);
                const float r = std::sqrt(cx * cx + cy * cy);
                const float ring = std::fmod(r, 18.0f);
                const float ang = std::atan2(cy, cx) * r / 14.0f;
                const bool joint = ring < 1.6f || std::fmod(ang, 1.0f) < 0.05f;
                const float v = (joint ? 0.78f : 1.0f) + u(rng) * 0.05f;
                Px(img, x, y) = {C255(168 * v), C255(150 * v), C255(146 * v), 255};
            }
        pavers_ = Finish(img, true);
    }
    // Rubble stone wall: irregular dark blocks with lighter mortar.
    {
        const int s = 256;
        Image img = NewImage(s, s);
        std::mt19937 rng(17);
        std::uniform_real_distribution<float> u(0.0f, 1.0f);
        for (int y = 0; y < s; ++y)
            for (int x = 0; x < s; ++x) {
                const int row = y / 28;
                const int off = (row % 2) * 23;
                const int bx = (x + off) / 46;
                const float shade = 0.55f + 0.35f * Hash(bx, row, 3);
                const bool mortar = (y % 28) < 3 || ((x + off) % 46) < 3;
                const float n = u(rng) * 0.12f;
                const float v = mortar ? 0.82f : shade + n;
                Px(img, x, y) = {C255(96 * v + 20), C255(94 * v + 18), C255(90 * v + 16), 255};
            }
        stone_ = Finish(img, true);
    }
    // Suspended ceiling tile with a grey T-bar edge.
    {
        Image img = NewImage(128, 128);
        std::mt19937 rng(18);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) {
                const bool bar = x < 3 || y < 3;
                const float v = bar ? 170.0f : 236.0f + u(rng) * 8.0f;
                Px(img, x, y) = {C255(v), C255(v), C255(v * 0.98f), 255};
            }
        ceiling_ = Finish(img, true);
    }
    // Chain-link fence: diamond wire, transparent holes.
    {
        Image img = NewImage(64, 64);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                const int a = (x + y) % 32, b = (x - y + 64) % 32;
                const bool wire = a < 2 || b < 2;
                Px(img, x, y) = wire ? Color{70, 110, 70, 255} : Color{0, 0, 0, 0};
            }
        chainLink_ = Finish(img, true);
    }
    // Leaves: clumps of light and dark green; bark: vertical streaks.
    {
        Image img = NewImage(128, 128);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x) {
                const float n = Fbm(x / 128.0f, y / 128.0f, 19) + 0.3f * Hash(x, y, 4);
                const float v = 0.55f + 0.6f * n;
                Px(img, x, y) = {C255(200 * v), C255(220 * v), C255(190 * v), 255};
            }
        leaves_ = Finish(img, true);
        Image b = NewImage(64, 128);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 64; ++x) {
                const float v = 0.7f + 0.3f * ValueNoise(x / 4.0f, y / 32.0f, 16, 20);
                Px(b, x, y) = {C255(200 * v), C255(190 * v), C255(176 * v), 255};
            }
        bark_ = Finish(b, true);
    }
    // Corrugated metal roof sheet.
    {
        Image img = NewImage(64, 64);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                const float v = 0.8f + 0.2f * std::sin(x * 0.785f);
                Px(img, x, y) = {C255(230 * v), C255(230 * v), C255(230 * v), 255};
            }
        roof_ = Finish(img, true);
    }
}

AreaTextures::~AreaTextures()
{
    for (Texture2D* t : {&grass_, &dryGrass_, &dirt_, &concrete_, &gravel_, &pavers_, &stone_, &ceiling_, &chainLink_,
                         &leaves_, &bark_, &roof_})
        UnloadTexture(*t);
    for (auto& kv : cache_) UnloadTexture(kv.second);
    for (auto& kv : litWindows_) UnloadTexture(kv.second);
    if (ownsFont_) UnloadFont(font_);
}

const Texture2D& AreaTextures::Facade(FacadeStyle style, Color wall, Color glass) const
{
    const std::string key = TextFormat("facade%d_%d_%d_%d_%d_%d_%d", static_cast<int>(style), wall.r, wall.g, wall.b,
                                       glass.r, glass.g, glass.b);
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;

    const int s = 128;
    Image img = NewImage(s, s);
    std::mt19937 rng(21);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    // Window rectangle inside one cell (x0, y0, x1, y1), depending on style.
    int x0 = 30, y0 = 34, x1 = 98, y1 = 96;
    if (style == FacadeStyle::Tall) { x0 = 44; x1 = 84; y0 = 6; y1 = 122; }
    if (style == FacadeStyle::Strip) { x0 = 4; x1 = 124; y0 = 40; y1 = 92; }
    if (style == FacadeStyle::Residential) { x0 = 38; x1 = 90; y0 = 40; y1 = 98; }
    for (int y = 0; y < s; ++y)
        for (int x = 0; x < s; ++x) {
            Color c = Mul(wall, 1.0f + u(rng) * 0.03f);
            if (y >= s - 8) c = Mul(wall, 0.88f);                  // floor slab band
            const bool frame = x >= x0 - 4 && x <= x1 + 4 && y >= y0 - 4 && y <= y1 + 4;
            const bool glassPx = x >= x0 && x <= x1 && y >= y0 && y <= y1;
            if (frame) c = Mul(wall, style == FacadeStyle::Residential ? 1.06f : 0.78f);
            if (glassPx) {
                const float refl = 0.75f + 0.45f * static_cast<float>(y - y0) / static_cast<float>(y1 - y0 + 1);
                c = Mul(glass, refl);
                const int mid = (x0 + x1) / 2;
                if (std::abs(x - mid) < 2 || (style != FacadeStyle::Tall && std::abs(y - (y0 + y1) / 2) < 2))
                    c = Mul(wall, 0.7f);                           // mullions
            }
            if (style == FacadeStyle::Residential && y > y1 + 6 && y < y1 + 12 && x > x0 - 8 && x < x1 + 8)
                c = Mul(wall, 0.8f);                               // window ledge
            Px(img, x, y) = c;
        }
    const Texture2D& facade = cache_.emplace(key, Finish(img, true)).first->second;

    // 8 x 8 windows, about a third of them with the light on.
    constexpr int cells = 8, px = 32;
    Image lit = GenImageColor(cells * px, cells * px, {255, 206, 130, 0});
    for (int cy = 0; cy < cells; ++cy)
        for (int cx = 0; cx < cells; ++cx) {
            if (u(rng) > -0.3f) continue;
            const float bright = 0.85f + 0.15f * u(rng);
            const int mid = (x0 + x1) / 2;
            for (int y = y0 * px / s + 1; y < y1 * px / s; ++y)
                for (int x = x0 * px / s + 1; x < x1 * px / s; ++x)
                    if (x != mid * px / s) Px(lit, cx * px + x, cy * px + y) = Mul({255, 206, 130, 255}, bright);
        }
    litWindows_[facade.id] = Finish(lit, true);
    return facade;
}

const Texture2D* AreaTextures::LitWindows(const Texture2D& facade) const
{
    const auto it = litWindows_.find(facade.id);
    return it == litWindows_.end() ? nullptr : &it->second;
}

const Texture2D& AreaTextures::Sign(const std::string& text, Color board, Color ink, int w, int h) const
{
    const std::string key = "sign" + text + TextFormat("%d%d%d", board.r, ink.r, w);
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    RenderTexture2D rt = LoadRenderTexture(w, h);
    BeginTextureMode(rt);
    ClearBackground(board);
    float size = h * 0.62f;
    Vector2 m = MeasureTextEx(font_, text.c_str(), size, 2);
    if (m.x > w * 0.92f) {
        size *= w * 0.92f / m.x;
        m = MeasureTextEx(font_, text.c_str(), size, 2);
    }
    DrawTextEx(font_, text.c_str(), {(w - m.x) / 2, (h - m.y) / 2}, size, 2, ink);
    EndTextureMode();
    return cache_.emplace(key, FromTarget(rt)).first->second;
}

const Texture2D& AreaTextures::BlockDirectory() const
{
    const std::string key = "directory";
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    const int w = 320, h = 560;
    RenderTexture2D rt = LoadRenderTexture(w, h);
    BeginTextureMode(rt);
    ClearBackground({40, 60, 150, 255});
    DrawRectangle(14, 70, w - 28, h - 84, {48, 30, 72, 255});
    DrawCircle(w / 2, 40, 26, {220, 220, 235, 255});
    DrawCircleLines(w / 2, 40, 22, {40, 60, 150, 255});
    DrawTextEx(font_, "Academic Block - III", {28, 92}, 30, 1, {235, 235, 240, 255});
    const char* floors[5][2] = {{"3", "Department of Humanities"}, {"2", "Department of Management Sciences"},
                                {"1", "Department of Biosciences"}, {"G", "Department of Biosciences"},
                                {"B", "Art & Design Studio"}};
    for (int i = 0; i < 5; ++i) {
        const float y = 160.0f + i * 76.0f;
        DrawCircle(54, static_cast<int>(y), 24, {230, 190, 70, 255});
        const Vector2 m = MeasureTextEx(font_, floors[i][0], 30, 0);
        DrawTextEx(font_, floors[i][0], {54 - m.x / 2, y - m.y / 2}, 30, 0, {30, 20, 40, 255});
        DrawTextEx(font_, floors[i][1], {88, y - 9}, 16, 0, {225, 225, 230, 255});
    }
    EndTextureMode();
    return cache_.emplace(key, FromTarget(rt)).first->second;
}

const Texture2D& AreaTextures::Flag(bool turkey) const
{
    const std::string key = turkey ? "flagTR" : "flagPK";
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    RenderTexture2D rt = LoadRenderTexture(192, 128);
    BeginTextureMode(rt);
    if (turkey) {
        ClearBackground({220, 30, 40, 255});
        DrawCircle(80, 64, 34, WHITE);
        DrawCircle(90, 64, 27, {220, 30, 40, 255});
        DrawPoly({122, 64}, 5, 11, 0, WHITE);
    } else {
        ClearBackground({1, 102, 51, 255});
        DrawRectangle(0, 0, 48, 128, WHITE);
        DrawCircle(122, 66, 34, WHITE);
        DrawCircle(132, 58, 30, {1, 102, 51, 255});
        DrawPoly({140, 44}, 5, 9, 20, WHITE);
    }
    EndTextureMode();
    return cache_.emplace(key, FromTarget(rt)).first->second;
}

const Texture2D& AreaTextures::Sky(Color top, Color horizon) const
{
    const std::string key = TextFormat("sky%d_%d_%d_%d", top.r, top.g, top.b, horizon.r);
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    const int w = 256, h = 256;
    Image img = NewImage(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float t = std::pow(static_cast<float>(y) / (h - 1), 0.6f);   // 0 at the top
            // Soft clouds in the upper sky, like the overcast reference photos.
            const float cloud = Clamp((Fbm(x / 256.0f, y / 128.0f, 30) - 0.5f) * 2.2f, 0.0f, 1.0f) * (1.0f - t) * 0.6f;
            Color c{C255(Lerp(top.r, horizon.r, t)), C255(Lerp(top.g, horizon.g, t)), C255(Lerp(top.b, horizon.b, t)), 255};
            c = {C255(Lerp(c.r, 238, cloud)), C255(Lerp(c.g, 238, cloud)), C255(Lerp(c.b, 240, cloud)), 255};
            Px(img, x, y) = c;
        }
    Texture2D t = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(t, TEXTURE_WRAP_REPEAT);
    return cache_.emplace(key, t).first->second;
}

const Texture2D& AreaTextures::SpeedSign() const
{
    const std::string key = "speed10";
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    RenderTexture2D rt = LoadRenderTexture(128, 128);
    BeginTextureMode(rt);
    ClearBackground(WHITE);
    DrawRing({64, 64}, 44, 54, 0, 360, 48, {210, 30, 40, 255});
    const Vector2 m = MeasureTextEx(font_, "10", 56, 0);
    DrawTextEx(font_, "10", {64 - m.x / 2, 64 - m.y / 2}, 56, 0, BLACK);
    EndTextureMode();
    return cache_.emplace(key, FromTarget(rt)).first->second;
}
