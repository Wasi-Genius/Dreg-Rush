#ifndef LEVEL_3_H
#define LEVEL_3_H

#include <vector>

#include "Scene.h"
#include "ShaderProgram.h"

class Level3 : public Scene
{
private:
    // Grid dimensions of the Level 3 ruined courtyard.
    // 19 columns x 13 rows at 64 px per tile = 1216 x 832 world pixels.
    static constexpr int LEVEL_3_MAP_COLUMNS = 19;
    static constexpr int LEVEL_3_MAP_ROWS = 13;
    static constexpr float LEVEL_3_TILE_SIZE = 64.0f;
    static constexpr int LEVEL_3_MAP_CELLS = LEVEL_3_MAP_COLUMNS * LEVEL_3_MAP_ROWS;
    static constexpr int LEVEL_3_SOLID_PROP_COUNT = 11;

    // The walkable courtyard covers rows 4 to 11 and columns 1 to 17.
    // Everything outside it is solid forest, wall, or border.
    static constexpr int WALK_FIRST_ROW = 4;
    static constexpr int WALK_LAST_ROW = 11;
    static constexpr int WALK_FIRST_COLUMN = 1;
    static constexpr int WALK_LAST_COLUMN = 17;

    // Ground and wall art is drawn at 2x so it matches the 64 px tiles.
    // Props, trees, and the portal are drawn at 1.5x to match the protagonist's pixel size.
    static constexpr float LEVEL_3_TILE_SCALE = 2.0f;
    static constexpr float LEVEL_3_PROP_SCALE = 1.5f;

    // The north arcade wall is made of nine 64x64 source arches drawn at 2x.
    static constexpr int WALL_ARCH_COUNT = 9;
    static constexpr int WALL_ARCH_SOURCE_SIZE = 64;
    static constexpr int WALL_ARCH_VARIANTS = 6;
    static constexpr int WALL_TOP_ROW = 2;

    // The portal sheet holds 17 frames of 192x112 px.
    // It plays its opening once, then loops the last five dark swirl frames.
    static constexpr int PORTAL_FRAME_COUNT = 17;
    static constexpr int PORTAL_LOOP_FIRST_FRAME = 12;
    static constexpr float PORTAL_FRAME_WIDTH = 192.0f;
    static constexpr float PORTAL_FRAME_HEIGHT = 112.0f;
    static constexpr float PORTAL_FPS = 5.0f;
    static constexpr float PORTAL_COLUMN = 9.5f;
    static constexpr float PORTAL_ROW = 4.9f;

    // Distance from the player's position to the bottom of the feet, used to sort props.
    static constexpr float PLAYER_FEET_OFFSET = 34.0f;

    // Which atlas a prop is cut from.
    enum PropSheet
    {
        SHEET_PLANTS,
        SHEET_PROPS
    };

    // Which drawing pass a prop belongs to.
    // Ground props lie flat under everything, backdrop props sit behind the wall,
    // and standing props are sorted against the player's feet.
    enum PropLayer
    {
        LAYER_GROUND,
        LAYER_BACKDROP,
        LAYER_STANDING
    };

    // One decoration cut from an atlas.
    // The anchor is the bottom center of the sprite, measured in tile units from the map's top left.
    struct Prop
    {
        PropSheet sheet;
        PropLayer layer;
        Rectangle source;
        float column;
        float row;
    };

    // Nonzero cells block the player.
    unsigned int mSolidData[LEVEL_3_MAP_CELLS] = {};

    // Narrow colliders block only the bases of solid decorations.
    Entity mPropColliders[LEVEL_3_SOLID_PROP_COUNT];

    // Decorations stored by layer and sorted from back to front.
    std::vector<Prop> mProps;

    // Tileset textures loaded from the Level 3 art pack.
    Texture2D mGrassTexture{};
    Texture2D mDecalTexture{};
    Texture2D mPlantTexture{};
    Texture2D mPropTexture{};
    Texture2D mWallTexture{};
    Texture2D mPortalTexture{};

    // Seconds since the level started, used to animate the portal.
    float mLevelTime = 0.0f;

    // Player sound effects and health display.
    Sound mAttackSound{};
    Sound mDodgeSound{};
    Sound mFootstepSound{};
    float mFootstepTimer = 0.0f;
    Sound mLoseHealthSound{};
    Texture2D mPlayerHealthBar{};

    // Shader effect that highlights the player while dodging.
    ShaderProgram mDodgeShader;

public:
    Level3();
    Level3(Vector2 origin, const char *bgColourHexCode);
    ~Level3() override;

    void initialise() override;
    void update(float deltaTime) override;
    void render() override;
    void renderHUD() override;
    void shutdown() override;

private:
    // Convert tile coordinates and IDs into map positions and layer data.
    void setTile(unsigned int *layerData, int row, int column, unsigned int tileID);
    Vector2 getTileCenter(float row, float column) const;
    Vector2 getTileTopLeft(int row, int column) const;

    // Build the collision grid and the list of decorations.
    void buildSolidData();
    void buildPropColliders();
    void addProp(PropSheet sheet, PropLayer layer, Rectangle source, float column, float row);
    void buildPropData();

    // Draw one sprite so its bottom center sits on a tile-unit anchor.
    void drawSprite(const Texture2D &texture, Rectangle source, float column, float row, float scale) const;

    // Draw the layers from back to front.
    void renderGroundTiles();
    void renderGroundDecals();
    void renderProps(PropLayer layer, bool inFrontOfPlayer);
    void renderWall();
    void renderPortal();

    // Create the player for the courtyard.
    void initProtagonist();
};

#endif