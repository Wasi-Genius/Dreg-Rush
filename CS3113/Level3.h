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
    // One extra collider slot follows the solid props so the knight can block the protagonist.
    static constexpr int LEVEL_3_COLLIDER_COUNT = LEVEL_3_SOLID_PROP_COUNT + 1;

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

    // The Grey Knight sheets are 1920x1024, which is 15 frames across and 8 facing rows down.
    // The rows run clockwise on screen: east, south-east, south, south-west, west, north-west, north, north-east.
    static constexpr int BOSS_SHEET_COLUMNS = 15;
    static constexpr int BOSS_SHEET_ROWS = 8;
    static constexpr float BOSS_DRAW_SIZE = 192.0f;
    // Distance from the knight's position to the bottom of its feet, used to sort it against props.
    static constexpr float BOSS_FEET_OFFSET = 50.0f;
    static constexpr float BOSS_COLLIDER_OFFSET_Y = 36.0f;

    // Boss tuning values.
    static constexpr float BOSS_MAX_HEALTH = 200.0f;
    static constexpr float PLAYER_HIT_DAMAGE = 10.0f;
    static constexpr float BOSS_ATTACK_DAMAGE = 20.0f;
    // The knight tries to idle between these two distances from the protagonist.
    static constexpr float BOSS_PREFERRED_MIN_DISTANCE = 250.0f;
    static constexpr float BOSS_PREFERRED_MAX_DISTANCE = 340.0f;
    // Closer than this, the knight either attacks or runs away.
    static constexpr float BOSS_ENGAGE_DISTANCE = 160.0f;
    // Farther than this, the knight runs instead of walking to catch up.
    static constexpr float BOSS_RUN_DISTANCE = 520.0f;
    // A retreat ends once the knight has this much space again.
    static constexpr float BOSS_RETREAT_DISTANCE = 300.0f;
    static constexpr float BOSS_RETREAT_MAX_TIME = 1.8f;
    // Strike reach measured from the knight's center to the protagonist's collider center.
    static constexpr float BOSS_ATTACK_REACH = 125.0f;
    static constexpr int BOSS_ATTACK_HIT_FRAME = 8;
    static constexpr float BOSS_ATTACK_COOLDOWN = 1.2f;
    static constexpr float BOSS_HURT_IMMUNITY_TIME = 1.0f;
    static constexpr int BOSS_WALK_SPEED = 100;
    static constexpr int BOSS_BACKPEDAL_SPEED = 75;
    static constexpr int BOSS_RUN_SPEED = 200;
    static constexpr int BOSS_RETREAT_SPEED = 250;
    // Animation speeds in frames per second.
    static constexpr float BOSS_IDLE_FPS = 8.0f;
    static constexpr float BOSS_WALK_FPS = 12.0f;
    static constexpr float BOSS_RUN_FPS = 20.0f;
    static constexpr float BOSS_ATTACK_FPS = 18.0f;
    static constexpr float BOSS_HURT_FPS = 40.0f;
    static constexpr float BOSS_DEATH_FPS = 10.0f;
    // Teleport timing: a random wait between teleports, a fade out, and a fade in.
    static constexpr float BOSS_TELEPORT_MIN_INTERVAL = 5.0f;
    static constexpr float BOSS_TELEPORT_MAX_INTERVAL = 8.0f;
    static constexpr float BOSS_TELEPORT_FADE_TIME = 0.35f;
    // Chance that a teleport lands behind the protagonist and is followed by a strike.
    static constexpr float BOSS_AMBUSH_CHANCE = 0.45f;
    static constexpr float BOSS_AMBUSH_DISTANCE = 95.0f;
    // Random teleports only land at least this far from the protagonist.
    static constexpr float BOSS_TELEPORT_MIN_PLAYER_DISTANCE = 300.0f;

    // The knight's behavior states.
    enum BossState
    {
        BOSS_IDLE,
        BOSS_WALK,
        BOSS_RUN,
        BOSS_RETREAT,
        BOSS_ATTACK,
        BOSS_HURT,
        BOSS_TELEPORT_OUT,
        BOSS_TELEPORT_IN,
        BOSS_DEATH
    };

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
    // The last slot follows the knight so the protagonist cannot walk through it.
    Entity mPropColliders[LEVEL_3_COLLIDER_COUNT];

    // The world-space bounds of each solid prop base, used to check teleport destinations.
    Rectangle mSolidPropBounds[LEVEL_3_SOLID_PROP_COUNT] = {};

    // The Grey Knight boss entity, sprite sheets, health bar, and sounds.
    Entity *mBoss = nullptr;
    Texture2D mBossIdleTexture{};
    Texture2D mBossWalkTexture{};
    Texture2D mBossRunTexture{};
    Texture2D mBossMeleeTexture{};
    Texture2D mBossHurtTexture{};
    Texture2D mBossDieTexture{};
    Texture2D mBossHealthBar{};
    Sound mBossAttackSound{};
    Sound mBossFootstepSound{};
    Sound mBossTeleportSound{};
    Sound mBossLoseHealthSound{};

    // The knight's behavior and animation state.
    BossState mBossState = BOSS_IDLE;
    Vector2 mBossFacing = {0.0f, 1.0f};
    float mBossHealth = BOSS_MAX_HEALTH;
    float mBossStateTimer = 0.0f;
    float mBossTeleportTimer = 0.0f;
    float mBossAttackCooldown = 0.0f;
    float mBossHurtImmunityTimer = 0.0f;
    float mBossStuckTimer = 0.0f;
    float mBossFootstepTimer = 0.0f;
    float mBossAnimationTime = 0.0f;
    int mBossAnimationFrame = 0;
    float mBossRetreatSide = 1.0f;
    unsigned int mBossRandomState = 1u;
    bool mBossAmbush = false;
    bool mBossAttackHitApplied = false;
    bool mBossPlayerHitApplied = false;
    bool mBossDefeated = false;
    bool mBossDeathAnimationComplete = false;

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
    // A prop is drawn when its base row falls after afterY and up to upToY, so props can sort against two actors.
    void renderProps(PropLayer layer, float afterY, float upToY);
    void renderWall();
    void renderPortal();

    // Create the player for the courtyard.
    void initProtagonist();

    // Grey Knight setup, behavior, and drawing.
    void initBoss();
    void updateBoss(float deltaTime);
    void renderBoss();
    void renderBossHealthBar();
    // Apply the protagonist's sword hits to the knight and start its death if health runs out.
    void applyPlayerHitsToBoss();
    // State helpers.
    void setBossState(BossState state);
    void stopBoss();
    void moveBoss(Vector2 direction, int speed);
    void beginBossAttack(Vector2 directionToPlayer);
    void beginBossRetreat();
    void startBossTeleport();
    void finishBossTeleportOut();
    void updateBossMovementStates(float deltaTime, Vector2 directionToPlayer, float distanceToPlayer);
    // Sheet helpers.
    const Texture2D &getBossTexture() const;
    float getBossAnimationFps() const;
    int getBossDirectionRow() const;
    bool updateBossAnimation(float deltaTime, float framesPerSecond, int frameCount, bool loops);
    // Attack and teleport helpers.
    bool bossAttackHitsPlayer() const;
    bool isBossPositionClear(Vector2 bossPosition) const;
    Vector2 chooseBossTeleportDestination(bool &ambush);
    float nextBossRandom();
};

#endif