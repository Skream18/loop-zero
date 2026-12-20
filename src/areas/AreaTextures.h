#pragma once
// Textures for the campus areas, all generated in code: grass, dirt, asphalt,
// pavers, stone walls, ceiling tiles, building facades, signs, flags and sky.
// Textures made on demand are cached and freed in the destructor (RAII).
#include "raylib.h"

#include <map>
#include <string>

class AreaTextures {
public:
    AreaTextures();
    ~AreaTextures();
    AreaTextures(const AreaTextures&) = delete;
    AreaTextures& operator=(const AreaTextures&) = delete;

    const Texture2D& Grass() const { return grass_; }
    const Texture2D& DryGrass() const { return dryGrass_; }
    const Texture2D& Dirt() const { return dirt_; }
    const Texture2D& Concrete() const { return concrete_; }
    const Texture2D& Gravel() const { return gravel_; }
    const Texture2D& Pavers() const { return pavers_; }
    const Texture2D& Stone() const { return stone_; }
    const Texture2D& CeilingTile() const { return ceiling_; }
    const Texture2D& ChainLink() const { return chainLink_; }
    const Texture2D& Leaves() const { return leaves_; }
    const Texture2D& Bark() const { return bark_; }
    const Texture2D& Roof() const { return roof_; }

    enum class FacadeStyle { Grid, Tall, Strip, Residential };
    // One floor x one bay of a building wall, tiled across the whole facade.
    const Texture2D& Facade(FacadeStyle style, Color wall, Color glass) const;
    // Warm light in some of that facade's windows (see-through elsewhere); nullptr if unknown.
    const Texture2D* LitWindows(const Texture2D& facade) const;
    // A sign: text on a coloured board.
    const Texture2D& Sign(const std::string& text, Color board, Color ink, int w = 512, int h = 128) const;
    // A tall directory sign (Academic Block III).
    const Texture2D& BlockDirectory() const;
    const Texture2D& Flag(bool turkey) const;
    const Texture2D& Sky(Color top, Color horizon) const;
    const Texture2D& SpeedSign() const;

private:
    Font font_{};
    bool ownsFont_ = false;
    Texture2D grass_{}, dryGrass_{}, dirt_{}, concrete_{}, gravel_{}, pavers_{}, stone_{}, ceiling_{};
    Texture2D chainLink_{}, leaves_{}, bark_{}, roof_{};
    mutable std::map<unsigned int, Texture2D> litWindows_;   // by facade texture id
    mutable std::map<std::string, Texture2D> cache_;   // made on first use
};
