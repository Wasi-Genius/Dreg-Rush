#ifndef LEVEL_2_H
#define LEVEL_2_H

#include <vector>

#include "Scene.h"
#include "ShaderProgram.h"

class Level2 : public Scene
{
private:
    // Grid dimensions of the Level 2 island arena
    // 19 columns x 13 rows at 64 px per tile = 1216 x 832 world pixels
    static constexpr int LEVEL_2_MAP_COLUMNS = 19;
    static constexpr int LEVEL_2_MAP_ROWS = 13;
    static constexpr float LEVEL_2_TILE_SIZE = 64.0f;
    static constexpr int LEVEL_2_MAP_CELLS = LEVEL_2_MAP_COLUMNS * LEVEL_2_MAP_ROWS;
    static constexpr int LEVEL_2_SOLID_PROP_COUNT = 11;

    // Added: the sand island occupies rows 2 to 10 and columns 2 to 16
    static constexpr int ISLAND_FIRST_ROW = 2;
    static constexpr int ISLAND_LAST_ROW = 10;
    static constexpr int ISLAND_FIRST_COLUMN = 2;
    static constexpr int ISLAND_LAST_COLUMN = 16;

    // Added: the grassy meadow sits inside the sand beach, one tile smaller on the top and sides
    static constexpr int GRASS_FIRST_ROW = 4;
    static constexpr int GRASS_LAST_ROW = 8;
    static constexpr int GRASS_FIRST_COLUMN = 4;
    static constexpr int GRASS_LAST_COLUMN = 14;

    // Draw props at native size to keep them in scale with the protagonist
    static constexpr float LEVEL_2_PROP_SCALE = 1.0f;

    // Added: distance from the player's position to the bottom of the feet, used to sort props
    static constexpr float PLAYER_FEET_OFFSET = 34.0f;

    // Added: one decoration cut from the tileset atlas
    // The anchor is the bottom center of the sprite, measured in tile units from the map's top left
    struct Prop
    {
        Rectangle source;
        float column;
        float row;
        // Added: more than one frame means the sprite is animated across the atlas
        int frameCount;
    };

    // Changed: nonzero cells block the player. A value of 1 is water and a value of 2 is a solid prop
    unsigned int mWaterData[LEVEL_2_MAP_CELLS] = {};

    // Cells occupied by the island floor
    unsigned int mIslandFloorData[LEVEL_2_MAP_CELLS] = {};

    // Added: decorations stored from back to front so they can be drawn in depth order
    std::vector<Prop> mProps;
    Entity mPropColliders[LEVEL_2_SOLID_PROP_COUNT];

    Texture2D mFallTileset{};

    // Player sound effects and health display
    Sound mAttackSound{};
    Sound mDodgeSound{};
    Sound mFootstepSound{};
    float mFootstepTimer = 0.0f;
    Sound mLoseHealthSound{};
    Texture2D mPlayerHealthBar{};

    // Shader effect that highlights the player while dodging
    ShaderProgram mDodgeShader;

public:
    Level2();
    Level2(Vector2 origin, const char *bgColourHexCode);
    ~Level2() override;

    void initialise() override;
    void update(float deltaTime) override;
    void render() override;
    void renderHUD() override;
    void shutdown() override;

private:
    // Convert tile coordinates and IDs into map positions and layer data
    void setTile(unsigned int *layerData, int row, int column, unsigned int tileID);
    Vector2 getTileCenter(float row, float column) const;
    Vector2 getTileTopLeft(int row, int column) const;

    // Build collision and ground layers and draw the selected atlas crops
    void buildWaterData();
    void buildIslandFloorData();
    // Added: place the decorations and mark their bases as solid
    void buildPropData();
    void renderWaterLayer();
    // Added: draw small animated ripples on top of the flat water
    void renderWaterRipples();
    void renderIslandFloorLayers();
    // Added: draw the grass meadow inside the sand beach
    void renderGrassLayer();
    // Added: draw the props behind the player or the props in front of the player
    void renderProps(bool inFrontOfPlayer);

    // Create the player for the island arena
    void initProtagonist();
};

#endif