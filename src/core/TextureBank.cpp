#include "core/TextureBank.h"

#include "raymath.h"

#include <cmath>
#include <random>

namespace {

// A blank image we can write pixels into directly (much faster than ImageDrawPixel).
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
    x = ((x % img.width) + img.width) % img.width;      // wrap so textures tile
    y = ((y % img.height) + img.height) % img.height;
    return static_cast<Color*>(img.data)[y * img.width + x];
}

unsigned char Clamp255(float v) { return static_cast<unsigned char>(Clamp(v, 0.0f, 255.0f)); }

Font LoadSystemFont(const char* path, int size, bool& owned)
{
    if (FileExists(path)) {
        Font f = LoadFontEx(path, size, nullptr, 0);
        if (f.texture.id != 0) {
            GenTextureMipmaps(&f.texture);
            SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
            owned = true;
            return f;
        }
    }
    owned = false;
    return GetFontDefault();
}

void DrawArrow(Vector2 from, Vector2 to, float thick, Color c)
{
    DrawLineEx(from, to, thick, c);
    const Vector2 dir = Vector2Normalize(Vector2Subtract(to, from));
    const Vector2 side{-dir.y, dir.x};
    const Vector2 back = Vector2Subtract(to, Vector2Scale(dir, 14.0f));
    DrawLineEx(to, Vector2Add(back, Vector2Scale(side, 8.0f)), thick, c);
    DrawLineEx(to, Vector2Subtract(back, Vector2Scale(side, 8.0f)), thick, c);
}

} // namespace

TextureBank::TextureBank()
{
    uiFont_   = LoadSystemFont("C:/Windows/Fonts/segoeuib.ttf", 128, ownsUiFont_);
    handFont_ = LoadSystemFont("C:/Windows/Fonts/segoepr.ttf", 64, ownsHandFont_);

    plaster_    = MakePlaster();
    fabric_     = MakeFabric();
    terrazzo_   = MakeTerrazzo();
    wood_       = MakeWood();
    grille_     = MakeGrille();
    blob_       = MakeBlob();
    slide_      = MakeSlide();
    whiteboard_ = MakeWhiteboard();
    clockFace_  = MakeClockFace();
    jersey10_   = MakeJerseyNumber();
    notebook_   = MakeNotebookPage();
}

TextureBank::~TextureBank()
{
    for (Texture2D* t : {&plaster_, &fabric_, &terrazzo_, &wood_, &grille_, &blob_,
                         &slide_, &whiteboard_, &clockFace_, &jersey10_, &notebook_}) {
        UnloadTexture(*t);
    }
    for (auto& kv : labels_) UnloadTexture(kv.second);
    if (ownsUiFont_) UnloadFont(uiFont_);
    if (ownsHandFont_) UnloadFont(handFont_);
}

Texture2D TextureBank::Finish(Image image, bool repeat, bool anisotropic)
{
    Texture2D tex = LoadTextureFromImage(image);
    UnloadImage(image);
    GenTextureMipmaps(&tex);
    SetTextureFilter(tex, anisotropic ? TEXTURE_FILTER_ANISOTROPIC_8X : TEXTURE_FILTER_TRILINEAR);
    SetTextureWrap(tex, repeat ? TEXTURE_WRAP_REPEAT : TEXTURE_WRAP_CLAMP);
    return tex;
}

// Render textures are stored upside down, so copy into an image and flip it.
Texture2D TextureBank::FromRenderTexture(RenderTexture2D target)
{
    Image img = LoadImageFromTexture(target.texture);
    ImageFlipVertical(&img);
    UnloadRenderTexture(target);
    return Finish(img, false);
}

// Slightly uneven painted wall.
Texture2D TextureBank::MakePlaster()
{
    std::mt19937 rng(7);
    std::uniform_real_distribution<float> n(-1.0f, 1.0f);
    Image img = NewImage(256, 256);
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            const float blotch = 6.0f * std::sin(x * 0.05f + std::sin(y * 0.031f) * 2.0f) *
                                 std::cos(y * 0.043f + std::sin(x * 0.02f));
            const float v = 244.0f + blotch * 0.6f + n(rng) * 5.0f;
            Px(img, x, y) = {Clamp255(v), Clamp255(v), Clamp255(v), 255};
        }
    }
    return Finish(img, true);
}

// Woven upholstery fabric (tinted green / yellow / blue per seat).
Texture2D TextureBank::MakeFabric()
{
    std::mt19937 rng(11);
    std::uniform_real_distribution<float> n(-1.0f, 1.0f);
    Image img = NewImage(128, 128);
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const float weave = ((x + y) % 4 < 2 ? 8.0f : -8.0f) + ((x / 2 + y / 2) % 2 ? 4.0f : -4.0f);
            const float v = 228.0f + weave + n(rng) * 10.0f;
            Px(img, x, y) = {Clamp255(v), Clamp255(v), Clamp255(v), 255};
        }
    }
    return Finish(img, true);
}

// Beige speckled terrazzo tiles (2x2 tiles per texture).
Texture2D TextureBank::MakeTerrazzo()
{
    const int size = 512;
    std::mt19937 rng(42);
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    Image img = NewImage(size, size);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            const float v = u(rng) * 14.0f;
            Px(img, x, y) = {Clamp255(226 + v), Clamp255(216 + v), Clamp255(196 + v), 255};
        }
    }
    // Stone chips.
    const Color chips[] = {{176, 162, 142, 255}, {196, 182, 160, 255}, {250, 246, 238, 255},
                           {160, 148, 132, 255}, {205, 185, 160, 255}};
    for (int i = 0; i < 4500; ++i) {
        const int cx = static_cast<int>(u(rng) * size), cy = static_cast<int>(u(rng) * size);
        const int r = u(rng) < 0.85f ? 1 : 2;
        const Color c = chips[static_cast<int>(u(rng) * 5) % 5];
        for (int dy = -r; dy <= r; ++dy)
            for (int dx = -r; dx <= r; ++dx)
                if (dx * dx + dy * dy <= r * r + (u(rng) < 0.5f ? 1 : 0)) Px(img, cx + dx, cy + dy) = c;
    }
    // Grout lines between tiles.
    for (int i = 0; i < size; ++i) {
        for (int k = 0; k < 2; ++k) {
            for (int line : {0, size / 2}) {
                Color& a = Px(img, i, line + k);
                Color& b = Px(img, line + k, i);
                a = {static_cast<unsigned char>(a.r * 0.86f), static_cast<unsigned char>(a.g * 0.86f),
                     static_cast<unsigned char>(a.b * 0.86f), 255};
                b = {static_cast<unsigned char>(b.r * 0.86f), static_cast<unsigned char>(b.g * 0.86f),
                     static_cast<unsigned char>(b.b * 0.86f), 255};
            }
        }
    }
    return Finish(img, true, true);
}

// Dark varnished wood grain (writing pads, door, podium).
Texture2D TextureBank::MakeWood()
{
    std::mt19937 rng(3);
    std::uniform_real_distribution<float> n(-1.0f, 1.0f);
    Image img = NewImage(256, 256);
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            const float grain = std::sin(y * 0.18f + std::sin(x * 0.021f) * 3.0f + std::sin(x * 0.007f) * 6.0f);
            const float v = 200.0f + grain * 22.0f + n(rng) * 8.0f;
            Px(img, x, y) = {Clamp255(v), Clamp255(v * 0.93f), Clamp255(v * 0.88f), 255};
        }
    }
    return Finish(img, true);
}

// One window pane: blue film over a wire grille with tree shadows outside.
Texture2D TextureBank::MakeGrille()
{
    std::mt19937 rng(5);
    std::uniform_real_distribution<float> u(0.0f, 1.0f);
    Image img = NewImage(256, 256);
    for (int y = 0; y < 256; ++y) {
        for (int x = 0; x < 256; ++x) {
            const float t = y / 255.0f;
            const float leaves = 0.5f + 0.5f * std::sin(x * 0.045f + std::sin(y * 0.06f) * 2.5f) *
                                            std::cos(y * 0.037f - x * 0.012f);
            float r = 30 + 40 * leaves + 10 * t;
            float g = 120 + 70 * leaves - 20 * t;
            float b = 175 + 60 * leaves - 10 * t;
            const bool bar = (x % 21) < 3 || (y % 13) < 2;     // wire grille
            if (bar) { r *= 0.45f; g *= 0.5f; b *= 0.6f; }
            const float noise = u(rng) * 10.0f;
            Px(img, x, y) = {Clamp255(r + noise), Clamp255(g + noise), Clamp255(b + noise), 255};
        }
    }
    // A thin crack in the glass, like in the photos.
    float cx = 40, cy = 20;
    for (int i = 0; i < 260; ++i) {
        cx += 0.7f + std::sin(i * 0.11f) * 0.9f;
        cy += 0.8f;
        Px(img, static_cast<int>(cx), static_cast<int>(cy)) = {225, 240, 250, 255};
    }
    return Finish(img, true);
}

// Soft round shadow drawn under furniture.
Texture2D TextureBank::MakeBlob()
{
    Image img = NewImage(128, 128);
    for (int y = 0; y < 128; ++y) {
        for (int x = 0; x < 128; ++x) {
            const float dx = (x - 63.5f) / 64.0f, dy = (y - 63.5f) / 64.0f;
            const float d = std::sqrt(dx * dx + dy * dy);
            const float a = std::pow(Clamp(1.0f - d, 0.0f, 1.0f), 1.6f);
            Px(img, x, y) = {0, 0, 0, Clamp255(a * 255.0f)};
        }
    }
    return Finish(img, false);
}

// The "Synthetic Biology" lecture slide on the projector screen.
Texture2D TextureBank::MakeSlide()
{
    const int w = 1280, h = 720;
    RenderTexture2D rt = LoadRenderTexture(w, h);
    BeginTextureMode(rt);
    ClearBackground({238, 244, 251, 255});
    DrawCircle(90, 640, 170, {205, 228, 242, 255});
    DrawCircle(1220, 640, 150, {214, 236, 226, 255});
    DrawCircle(1240, 110, 90, {220, 232, 246, 255});
    DrawCircle(160, 150, 70, {222, 238, 232, 255});

    // DNA double helix.
    const Color strandA{110, 140, 215, 255}, strandB{150, 175, 232, 255};
    for (int y = 110; y < 600; y += 4) {
        const float s0 = std::sin(y * 0.022f), s1 = std::sin((y + 4) * 0.022f);
        DrawLineEx({300 + 80 * s0, (float)y}, {300 + 80 * s1, (float)y + 4}, 12, strandA);
        DrawLineEx({300 - 80 * s0, (float)y}, {300 - 80 * s1, (float)y + 4}, 12, strandB);
        if (y % 24 == 0) DrawLineEx({300 + 80 * s0, (float)y}, {300 - 80 * s0, (float)y}, 5, {170, 190, 235, 255});
    }

    const Color title{52, 72, 128, 255};
    DrawTextEx(uiFont_, "Synthetic", {470, 210}, 120, 2, title);
    DrawTextEx(uiFont_, "Biology", {510, 330}, 120, 2, title);
    DrawTextEx(uiFont_, "Design. Engineer. Innovate.", {470, 490}, 48, 1, {70, 90, 140, 255});
    EndTextureMode();
    return FromRenderTexture(rt);
}

// Handwritten membrane-fluidity table on the whiteboard.
Texture2D TextureBank::MakeWhiteboard()
{
    const int w = 1280, h = 640;
    RenderTexture2D rt = LoadRenderTexture(w, h);
    BeginTextureMode(rt);
    ClearBackground({246, 247, 248, 255});
    // Faint smudges from earlier lessons.
    for (int i = 0; i < 9; ++i)
        DrawEllipse(120 + i * 140, 120 + (i % 3) * 170, 110, 40, {232, 234, 238, 255});

    const Color ink{38, 42, 58, 255};
    const float t = 4.0f;
    // Table grid.
    const float x0 = 330, x1 = 1220, y0 = 40, y1 = 600;
    const float cols[] = {x0, 520, 760, 980, x1};
    const float rows[] = {y0, 130, 270, 400, 520, y1};
    for (float x : cols) DrawLineEx({x, y0}, {x + 4, y1}, t, ink);
    for (float y : rows) DrawLineEx({x0, y}, {x1, y + 3}, t, ink);

    DrawTextEx(handFont_, "Factor", {345, 60}, 40, 1, ink);
    DrawTextEx(handFont_, "increase or", {530, 50}, 30, 1, ink);
    DrawTextEx(handFont_, "decrease", {545, 85}, 30, 1, ink);
    DrawTextEx(handFont_, "Fluidity", {790, 60}, 40, 1, ink);
    DrawTextEx(handFont_, "Permeability", {990, 62}, 36, 1, ink);
    DrawTextEx(handFont_, "Cholesterol", {340, 180}, 36, 1, ink);
    DrawTextEx(handFont_, "Temp", {360, 300}, 44, 1, ink);
    DrawTextEx(handFont_, "Tail length", {340, 420}, 32, 1, ink);
    DrawTextEx(handFont_, "(# C=C)", {360, 460}, 30, 1, ink);
    DrawTextEx(handFont_, "# = bonds", {340, 540}, 34, 1, ink);

    // Up / down arrows in the cells.
    const struct { float x, y; bool up; } arrows[] = {
        {620, 150, true}, {870, 150, false}, {1100, 150, false},
        {620, 290, true}, {870, 290, true},  {1100, 290, true},
        {620, 420, true}, {870, 420, false}, {1100, 420, false},
        {620, 535, true}, {870, 535, true},  {1100, 535, true}};
    for (const auto& a : arrows) {
        const Vector2 top{a.x, a.y}, bottom{a.x + 3, a.y + 80};
        DrawArrow(a.up ? bottom : top, a.up ? top : bottom, t, ink);
    }

    // Phospholipid doodles on the left.
    for (int i = 0; i < 4; ++i) {
        const float x = 70 + i * 55.0f;
        DrawCircleLines(static_cast<int>(x), 200, 18, ink);
        DrawCircleLines(static_cast<int>(x), 201, 17, ink);
        DrawLineEx({x - 6, 218}, {x - 8, 330}, 3, ink);
        DrawLineEx({x + 6, 218}, {x + 4, 330}, 3, ink);
        DrawCircleLines(static_cast<int>(x), 400, 16, ink);
        DrawLineEx({x - 5, 416}, {x - 6, 470}, 3, ink);
        DrawLineEx({x + 5, 416}, {x + 4, 470}, 3, ink);
    }
    EndTextureMode();
    return FromRenderTexture(rt);
}

// Classic white wall clock face (the hands are separate 3D parts).
Texture2D TextureBank::MakeClockFace()
{
    const int s = 512;
    const Vector2 c{s / 2.0f, s / 2.0f};
    RenderTexture2D rt = LoadRenderTexture(s, s);
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    DrawCircleV(c, 250, {250, 250, 246, 255});
    for (int i = 0; i < 60; ++i) {
        const float a = i * 6.0f * DEG2RAD;
        const Vector2 dir{std::sin(a), -std::cos(a)};
        const float inner = (i % 5 == 0) ? 205.0f : 222.0f;
        DrawLineEx(Vector2Add(c, Vector2Scale(dir, inner)), Vector2Add(c, Vector2Scale(dir, 236.0f)),
                   (i % 5 == 0) ? 7.0f : 3.0f, {30, 30, 30, 255});
    }
    for (int h = 1; h <= 12; ++h) {
        const float a = h * 30.0f * DEG2RAD;
        const Vector2 pos = Vector2Add(c, {std::sin(a) * 170.0f, -std::cos(a) * 170.0f});
        const char* txt = TextFormat("%d", h);
        const Vector2 size = MeasureTextEx(uiFont_, txt, 64, 0);
        DrawTextEx(uiFont_, txt, {pos.x - size.x / 2, pos.y - size.y / 2}, 64, 0, {25, 25, 25, 255});
    }
    const Vector2 brand = MeasureTextEx(uiFont_, "QUARTZ", 24, 2);
    DrawTextEx(uiFont_, "QUARTZ", {c.x - brand.x / 2, c.y + 70}, 24, 2, {90, 90, 90, 255});
    EndTextureMode();
    return FromRenderTexture(rt);
}

// Light-blue "10" printed on Abdur's football jersey (transparent background).
Texture2D TextureBank::MakeJerseyNumber()
{
    RenderTexture2D rt = LoadRenderTexture(256, 256);
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    const Vector2 size = MeasureTextEx(uiFont_, "10", 200, 0);
    DrawTextEx(uiFont_, "10", {128 - size.x / 2, 128 - size.y / 2}, 200, 0, {120, 190, 235, 255});
    EndTextureMode();
    return FromRenderTexture(rt);
}

// Sami's notebook: ruled page full of tiny handwriting.
Texture2D TextureBank::MakeNotebookPage()
{
    RenderTexture2D rt = LoadRenderTexture(256, 320);
    BeginTextureMode(rt);
    ClearBackground({248, 246, 238, 255});
    for (int y = 30; y < 320; y += 16) DrawLine(0, y, 256, y, {170, 195, 225, 255});
    DrawLine(28, 0, 28, 320, {225, 120, 120, 255});
    const char* lines[] = {"class Lecture {", "  ~Lecture();", "every object...", "  must be destroyed",
                           "encapsulation =", "  hide state", "inheritance:", "  is-a", "11:10 ??", "who holds the ref?",
                           "constructor ->", "destructor <-", "ask prof!", "loop #?"};
    int y = 18;
    for (const char* l : lines) {
        DrawTextEx(handFont_, l, {34, static_cast<float>(y)}, 16, 0, {40, 50, 110, 255});
        y += 16;
        if (y > 300) break;
    }
    EndTextureMode();
    return FromRenderTexture(rt);
}

const Texture2D& TextureBank::Label(const std::string& text) const
{
    auto it = labels_.find(text);
    if (it != labels_.end()) return it->second;
    const float size = 64.0f;
    const Vector2 m = MeasureTextEx(handFont_, text.c_str(), size, 1);
    RenderTexture2D rt = LoadRenderTexture(static_cast<int>(m.x) + 24, static_cast<int>(m.y) + 12);
    BeginTextureMode(rt);
    ClearBackground(BLANK);
    DrawTextEx(handFont_, text.c_str(), {12, 6}, size, 1, WHITE);
    EndTextureMode();
    return labels_.emplace(text, FromRenderTexture(rt)).first->second;
}
