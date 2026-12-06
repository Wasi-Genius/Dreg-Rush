#ifndef LEVEL_2_H
#define LEVEL_2_H

#include <vector>

#include "Scene.h"
#include "ShaderProgram.h"

class Level2 : public Scene
{
private:
    enum BossAnimation
    {
        BOSS_WALK,
        BOSS_ATTACK,
        BOSS_DEATH
    };

    // Grid dimensions of the Level 2 island arena
    // 19 columns x 13 rows at 64 px per tile = 1216 x 832 world pixels
    static constexpr int LEVEL_2_MAP_COLUMNS = 19;
    static constexpr int LEVEL_2_MAP_ROWS = 13;
    static constexpr float LEVEL_2_TILE_SIZE = 64.0f;
    static constexpr int LEVEL_2_MAP_CELLS = LEVEL_2_MAP_COLUMNS * LEVEL_2_MAP_ROWS;
    static constexpr int LEVEL_2_SOLID_PROP_COUNT = 11;
    static constexpr int LEVEL_2_COLLIDER_COUNT = LEVEL_2_SOLID_PROP_COUNT + 1;
    static constexpr int BOSS_SPRITE_SHEET_COLUMNS = 24;
    static constexpr int BOSS_SPRITE_SHEET_ROWS = 8;
    static constexpr int BOSS_DEATH_FRAME_COUNT = BOSS_SPRITE_SHEET_COLUMNS * 2;

    // The sand island occupies rows 2 to 10 and columns 2 to 16
    static constexpr int ISLAND_FIRST_ROW = 2;
    static constexpr int ISLAND_LAST_ROW = 10;
    static constexpr int ISLAND_FIRST_COLUMN = 2;
    static constexpr int ISLAND_LAST_COLUMN = 16;

    static constexpr int GRASS_FIRST_ROW = 4;
    static constexpr int GRASS_LAST_ROW = 8;
    static constexpr int GRASS_FIRST_COLUMN = 4;
    static constexpr int GRASS_LAST_COLUMN = 14;

    static constexpr float LEVEL_2_PROP_SCALE = 1.0f;

    // Distance from the player's position to the bottom of the feet, used to sort props
    static constexpr float PLAYER_FEET_OFFSET = 34.0f;

    // The anchor is the bottom center of the sprite, measured in tile units from the map's top left
    struct Prop
    {
        Rectangle source;
        float column;
        float row;
        int frameCount;
    };

    // Nonzero water cells block the player while zero cells are walkable island floor
    unsigned int mWaterData[LEVEL_2_MAP_CELLS] = {};

    unsigned int mIslandFloorData[LEVEL_2_MAP_CELLS] = {};

    // Props are rendered back to front
    std::vector<Prop> mProps;
    // Solid prop bases and the final slot for the moving boss collider
    Entity mPropColliders[LEVEL_2_COLLIDER_COUNT];

    // Boss entity, sprite sheets, health, attack timing, and animation state
    Entity *mBoss = nullptr;
    Texture2D mBossWalkTexture{};
    Texture2D mBossAttackTexture{};
    Texture2D mBossDeathTexture{};
    Texture2D mBossHealthBar{};
    Sound mBossAttackSound{};
    Sound mBossFootstepSound{};
    float mBossHealth = 200.0f;
    float mBossWanderTimer = 0.0f;
    float mBossWanderPauseTimer = 0.0f;
    float mBossAttackCooldown = 0.0f;
    float mBossFootstepTimer = 0.0f;
    float mBossAnimationTime = 0.0f;
    int mBossAnimationFrame = 0;
    BossAnimation mBossAnimation = BOSS_WALK;
    bool mBossAttackHitApplied = false;
    bool mBossPlayerHitApplied = false;
    bool mBossDefeated = false;
    bool mBossDeathAnimationComplete = false;

    Texture2D mFallTileset{};

    Sound mAttackSound{};
    Sound mDodgeSound{};
    Sound mFootstepSound{};
    float mFootstepTimer = 0.0f;
    Sound mLoseHealthSound{};
    Texture2D mPlayerHealthBar{};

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
    void setTile(unsigned int *layerData, int row, int column, unsigned int tileID);
    Vector2 getTileCenter(float row, float column) const;
    Vector2 getTileTopLeft(int row, int column) const;

    void buildWaterData();
    void buildIslandFloorData();
    void buildPropData();
    void renderWaterLayer();
    void renderWaterRipples();
    void renderIslandFloorLayers();
    void renderGrassLayer();
    void renderProps(bool inFrontOfPlayer);

    void initProtagonist();
    void initBoss();
    void updateBoss(float deltaTime);
    void renderBoss();
    void renderBossHealthBar();
    int getBossDirectionRow() const;
    void setBossAnimation(BossAnimation animation);
    bool updateBossAnimation(float deltaTime, float framesPerSecond, int frameCount, bool loops);
    void faceBossTowardPlayer();
    bool bossAttackHitsPlayer() const;
};

#endif