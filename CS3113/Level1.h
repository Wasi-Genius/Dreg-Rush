#ifndef LEVEL_1_H
#define LEVEL_1_H

#include "Scene.h"
#include "ShaderProgram.h"

class Level1 : public Scene
{
private:
    enum BossAnimation
    {
        BOSS_IDLE,
        BOSS_WALK,
        BOSS_STOMP,
        BOSS_SWIPE
    };

    // 19 x 13 tiles at 64 px each
    static constexpr int LEVEL_1_MAP_COLUMNS = 19;
    static constexpr int LEVEL_1_MAP_ROWS = 13;
    static constexpr float LEVEL_1_TILE_SIZE = 64.0f;
    static constexpr int LEVEL_1_MAP_CELLS = LEVEL_1_MAP_COLUMNS * LEVEL_1_MAP_ROWS;

    // 4 pillar bases + 2 lantern bases + 1 south entrance gate blocker + boss
    static constexpr int LEVEL_1_OBSTACLE_COUNT = 8;

    static constexpr float BOSS_MAX_HEALTH = 200.0f;
    static constexpr float PLAYER_HIT_DAMAGE = 10.0f;
    static constexpr float BOSS_STOMP_DAMAGE = 20.0f;
    static constexpr float BOSS_SWIPE_DAMAGE = 40.0f;
    static constexpr float BOSS_ATTACK_TRIGGER_DISTANCE = 75.0f;
    static constexpr float BOSS_ANIMATION_FPS = 10.0f;

    // Flat row-major tile-ID arrays (index = row * LEVEL_1_MAP_COLUMNS + column)
    // Tile ID 0 means empty/transparent; IDs >= 1 are 1-based cells in the atlas
    unsigned int mGrassData[LEVEL_1_MAP_CELLS] = {};
    unsigned int mFloorData[LEVEL_1_MAP_CELLS] = {};
    unsigned int mDaisData[LEVEL_1_MAP_CELLS] = {};
    unsigned int mWallData[LEVEL_1_MAP_CELLS] = {};
    unsigned int mPropsData[LEVEL_1_MAP_CELLS] = {};
    unsigned int mPlantData[LEVEL_1_MAP_CELLS] = {};

    // Drawn back-to-front in render()
    Map *mGrassMap = nullptr;
    Map *mDaisMap = nullptr;
    Map *mWallMap = nullptr;
    Map *mPropsMap = nullptr;
    Map *mPlantMap = nullptr;

    // Invisible solid collision boxes matching pillar bases, lanterns, and gate bounds
    Entity mObstacles[LEVEL_1_OBSTACLE_COUNT];

    Sound mAttackSound{};
    Sound mDodgeSound{};
    Sound mFootstepSound{};
    float mFootstepTimer = 0.0f;
    Sound mLoseHealthSound{};

    Texture2D mPlayerHealthBar{};

    Entity *mBoss = nullptr;
    // Textures follow the Direction enum order
    Texture2D mBossIdleTextures[4]{};
    Texture2D mBossWalkTextures[4]{};
    Texture2D mBossStompTextures[4]{};
    Texture2D mBossSwipeTextures[4]{};
    Texture2D mBossHealthBar{};
    Sound mBossAttackSound{};
    Sound mBossFootstepSound{};
    // Boss health and action timers use the fixed scene timestep
    float mBossHealth = BOSS_MAX_HEALTH;
    float mBossAttackTimer = 0.0f;
    float mBossAttackCooldown = 0.0f;
    float mBossFootstepTimer = 0.0f;
    float mBossAnimationTime = 0.0f;
    int mBossAnimationFrame = 0;
    BossAnimation mBossAnimation = BOSS_IDLE;
    bool mBossAttackHitApplied = false;
    bool mBossPlayerHitApplied = false;
    bool mBossDefeated = false;

    ShaderProgram mDodgeShader;

public:
    Level1();
    Level1(Vector2 origin, const char *bgColourHexCode);
    ~Level1() override;

    void initialise() override;
    void update(float deltaTime) override;
    void render() override;
    void renderHUD() override;
    void shutdown() override;

private:
    void setTile(unsigned int *layerData, int row, int column, unsigned int tileID);

    Vector2 getTileCenter(float row, float column) const;

    void buildGrassData();
    void buildFloorData();
    void buildDaisData();
    void buildWallData();
    void buildPropsData();
    void buildPlantData();
    void initProtagonist();
    void initObstacles();
    void initBoss();
    void updateBoss(float deltaTime);
    Texture2D getBossAnimationTexture() const;
    void setBossAnimation(BossAnimation animation);
    void updateBossAnimation(float deltaTime, bool loops);
    void faceBossTowardPlayer();
    bool bossAttackHitsPlayer() const;
    void renderBoss();
    void renderBossHealthBar();
};

#endif