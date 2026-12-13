#pragma once
// Generates every texture in the room with code (no image files needed):
// terrazzo floor, painted plaster, wood, window grilles, the projector slide,
// the whiteboard notes and the clock face. Loads once, frees in the destructor.
#include "raylib.h"

#include <map>
#include <string>

class TextureBank {
public:
    TextureBank();
    ~TextureBank();
    TextureBank(const TextureBank&) = delete;
    TextureBank& operator=(const TextureBank&) = delete;

    const Texture2D& Plaster() const    { return plaster_; }
    const Texture2D& Fabric() const     { return fabric_; }
    const Texture2D& Terrazzo() const   { return terrazzo_; }
    const Texture2D& Wood() const       { return wood_; }
    const Texture2D& Grille() const     { return grille_; }
    const Texture2D& Blob() const       { return blob_; }
    const Texture2D& Slide() const      { return slide_; }
    const Texture2D& Whiteboard() const { return whiteboard_; }
    const Texture2D& ClockFace() const  { return clockFace_; }
    const Texture2D& Jersey10() const   { return jersey10_; }
    const Texture2D& Notebook() const   { return notebook_; }

    // Handwritten text on a transparent background (made once, then cached).
    const Texture2D& Label(const std::string& text) const;

private:
    static Texture2D Finish(Image image, bool repeat, bool anisotropic = false);
    static Texture2D FromRenderTexture(RenderTexture2D target);

    Texture2D MakePlaster();
    Texture2D MakeFabric();
    Texture2D MakeTerrazzo();
    Texture2D MakeWood();
    Texture2D MakeGrille();
    Texture2D MakeBlob();
    Texture2D MakeSlide();
    Texture2D MakeWhiteboard();
    Texture2D MakeClockFace();
    Texture2D MakeJerseyNumber();
    Texture2D MakeNotebookPage();

    Font uiFont_{};
    Font handFont_{};
    bool ownsUiFont_ = false;
    bool ownsHandFont_ = false;

    Texture2D plaster_{}, fabric_{}, terrazzo_{}, wood_{}, grille_{}, blob_{};
    Texture2D slide_{}, whiteboard_{}, clockFace_{}, jersey10_{}, notebook_{};
    mutable std::map<std::string, Texture2D> labels_;
};
