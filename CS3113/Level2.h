#ifndef LEVEL_2_H
#define LEVEL_2_H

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

    // Nonzero cells mark water and prevent the player from leaving the island
    unsigned int mWaterData[LEVEL_2_MAP_CELLS] = {};

    // Cells occupied by the island floor
    unsigned int mIslandFloorData[LEVEL_2_MAP_CELLS] = {};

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
    void renderWaterLayer();
    void renderIslandFloorLayers();

    // Create the player for the island arena
    void initProtagonist();
};

#endif