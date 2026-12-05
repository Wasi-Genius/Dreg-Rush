#include "Level2.h"

// Added: sinf drives the drifting water ripples
#include <math.h>

// Create the scene with default world coordinates and background color
Level2::Level2() : Scene{{0.0f, 0.0f}, "#153b5c"} {}

// Create the scene at the shared game origin
Level2::Level2(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

// Release scene-owned resources when the scene is deleted
Level2::~Level2()
{
    shutdown();
}

// Store a tile ID when its row and column are inside the map
void Level2::setTile(
    unsigned int *layerData,
    int row,
    int column,
    unsigned int tileID)
{
    if (row < 0 || row >= LEVEL_2_MAP_ROWS ||
        column < 0 || column >= LEVEL_2_MAP_COLUMNS)
    {
        return;
    }

    layerData[row * LEVEL_2_MAP_COLUMNS + column] = tileID;
}

// Find the world-space center of a tile
Vector2 Level2::getTileCenter(float row, float column) const
{
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_2_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_2_TILE_SIZE};
}

// Find the world-space top-left corner of a tile
Vector2 Level2::getTileTopLeft(int row, int column) const
{
    return {
        mGameState.map->getLeftBoundary() + column * LEVEL_2_TILE_SIZE,
        mGameState.map->getTopBoundary() + row * LEVEL_2_TILE_SIZE};
}

// Start with water in every cell so it also fills the area around the island
void Level2::buildWaterData()
{
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mWaterData[i] = 1;
}

// Define the island floor and clear its cells from water collision
// Changed: the loops now use the island bound constants instead of hard-coded numbers
void Level2::buildIslandFloorData()
{
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mIslandFloorData[i] = 0;

    for (int row = ISLAND_FIRST_ROW; row <= ISLAND_LAST_ROW; row++)
    {
        for (int column = ISLAND_FIRST_COLUMN; column <= ISLAND_LAST_COLUMN; column++)
        {
            setTile(mIslandFloorData, row, column, 1);
            setTile(mWaterData, row, column, 0);
        }
    }
}

// Added: place every decoration and create narrow colliders for solid prop bases
// Props are listed from the smallest anchor row to the largest so they draw back to front
// Each source rectangle is a tight crop of the sprite in the Fall Tileset atlas
void Level2::buildPropData()
{
    mProps.clear();

    // Tent, chest, and sack form a camp along the north shore
    mProps.push_back({{192.0f, 192.0f, 96.0f, 126.0f}, 9.5f, 4.0f, 1});
    mProps.push_back({{32.0f, 22.0f, 32.0f, 36.0f}, 7.6f, 4.3f, 1});
    mProps.push_back({{288.0f, 276.0f, 32.0f, 42.0f}, 11.4f, 4.3f, 1});

    // A green tree on left north
    mProps.push_back({{0.0f, 160.0f, 96.0f, 122.0f}, 3.5f, 4.3f, 1});
    // Autumn tree on right north
    mProps.push_back({{96.0f, 160.0f, 96.0f, 122.0f}, 15.5f, 4.3f, 1});

    // Flowers, a stump, and tall grass fill the upper meadow
    mProps.push_back({{384.0f, 32.0f, 32.0f, 28.0f}, 12.4f, 5.4f, 1});
    mProps.push_back({{356.0f, 64.0f, 28.0f, 28.0f}, 7.0f, 5.6f, 1});
    mProps.push_back({{214.0f, 136.0f, 42.0f, 50.0f}, 5.3f, 6.2f, 1});
    mProps.push_back({{320.0f, 34.0f, 32.0f, 60.0f}, 13.0f, 6.3f, 1});

    // The animated campfire sits at the center of the island with a log bench beside it
    mProps.push_back({{352.0f, 110.0f, 32.0f, 44.0f}, 9.5f, 6.8f, 3});
    mProps.push_back({{256.0f, 66.0f, 62.0f, 26.0f}, 7.3f, 7.1f, 1});
    mProps.push_back({{416.0f, 2.0f, 32.0f, 56.0f}, 11.0f, 7.2f, 1});

    // Berries, cattails, rocks, and a bush decorate the lower meadow
    mProps.push_back({{192.0f, 322.0f, 30.0f, 28.0f}, 13.9f, 7.4f, 1});
    mProps.push_back({{160.0f, 320.0f, 32.0f, 56.0f}, 4.6f, 8.4f, 1});
    mProps.push_back({{196.0f, 4.0f, 56.0f, 56.0f}, 12.4f, 9.0f, 1});
    mProps.push_back({{132.0f, 10.0f, 26.0f, 18.0f}, 5.8f, 9.2f, 1});
    mProps.push_back({{352.0f, 32.0f, 32.0f, 30.0f}, 6.6f, 9.3f, 1});

    // Two bare trees stand on the south beach
    mProps.push_back({{4.0f, 70.0f, 82.0f, 84.0f}, 3.4f, 10.4f, 1});
    mProps.push_back({{96.0f, 64.0f, 86.0f, 90.0f}, 15.6f, 10.4f, 1});

    // Keep only the trunks and bases solid instead of blocking whole map tiles
    const float solidPropBases[LEVEL_2_SOLID_PROP_COUNT][4] = {
        {9.5f, 4.0f, 48.0f, 18.0f},
        {7.6f, 4.3f, 20.0f, 14.0f},
        {11.4f, 4.3f, 18.0f, 14.0f},
        {3.5f, 4.3f, 20.0f, 16.0f},
        {15.5f, 4.3f, 20.0f, 16.0f},
        {5.3f, 6.2f, 24.0f, 14.0f},
        {9.5f, 6.8f, 22.0f, 12.0f},
        {7.3f, 7.1f, 46.0f, 14.0f},
        {12.4f, 9.0f, 36.0f, 24.0f},
        {3.4f, 10.4f, 18.0f, 14.0f},
        {15.6f, 10.4f, 18.0f, 14.0f}};

    const float mapLeft = mGameState.map->getLeftBoundary();
    const float mapTop = mGameState.map->getTopBoundary();
    for (int i = 0; i < LEVEL_2_SOLID_PROP_COUNT; i++)
    {
        const float colliderHeight = solidPropBases[i][3];
        mPropColliders[i].setEntityType(BLOCK);
        mPropColliders[i].setPosition({mapLeft + solidPropBases[i][0] * LEVEL_2_TILE_SIZE,
                                       mapTop + solidPropBases[i][1] * LEVEL_2_TILE_SIZE - colliderHeight / 2.0f});
        mPropColliders[i].setColliderDimensions({solidPropBases[i][2],
                                                 colliderHeight});
        mPropColliders[i].setColliderOffset({0.0f, 0.0f});
        mPropColliders[i].activate();
    }
}

// Tile the water with a flat crop from the blue pond center in the atlas
// Changed: only cells equal to 1 are water now because solid props also use nonzero values
void Level2::renderWaterLayer()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle waterSource = {768.0f, 32.0f, 32.0f, 32.0f};

    for (int row = 0; row < LEVEL_2_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_2_MAP_COLUMNS; column++)
        {
            const int index = row * LEVEL_2_MAP_COLUMNS + column;
            if (mWaterData[index] != 1)
                continue;

            const Vector2 topLeft = getTileTopLeft(row, column);
            const Rectangle destination = {
                topLeft.x,
                topLeft.y,
                LEVEL_2_TILE_SIZE,
                LEVEL_2_TILE_SIZE};
            DrawTexturePro(
                mFallTileset,
                waterSource,
                destination,
                {0.0f, 0.0f},
                0.0f,
                WHITE);
        }
    }
}

// Added: scatter pairs of light blue ripple lines over the water and let them drift sideways
// The source is one light stripe cropped from the waterfall art in the atlas
void Level2::renderWaterRipples()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle rippleSource = {392.0f, 370.0f, 16.0f, 2.0f};
    const float ripples[][2] = {
        {1.0f, 0.6f}, {4.0f, 1.2f}, {7.5f, 0.5f}, {12.5f, 1.4f}, {15.5f, 0.7f}, {17.3f, 1.8f}, {0.7f, 4.0f}, {1.2f, 7.5f}, {0.6f, 10.5f}, {17.5f, 5.0f}, {17.8f, 8.5f}, {17.2f, 10.8f}, {2.5f, 11.8f}, {6.5f, 12.3f}, {10.5f, 11.6f}, {14.0f, 12.2f}, {16.5f, 11.9f}};
    const int rippleCount = sizeof(ripples) / sizeof(ripples[0]);
    const float time = static_cast<float>(GetTime());
    const Vector2 mapTopLeft = getTileTopLeft(0, 0);

    for (int i = 0; i < rippleCount; i++)
    {
        // Each ripple uses its index as a phase so they do not all move together
        const float drift = sinf(time * 1.2f + i * 1.7f) * 8.0f;
        const float x = mapTopLeft.x + ripples[i][0] * LEVEL_2_TILE_SIZE + drift;
        const float y = mapTopLeft.y + ripples[i][1] * LEVEL_2_TILE_SIZE;

        const Rectangle firstDestination = {x, y, 32.0f, 4.0f};
        const Rectangle secondDestination = {x + 20.0f, y + 10.0f, 32.0f, 4.0f};
        DrawTexturePro(
            mFallTileset, rippleSource, firstDestination, {0.0f, 0.0f}, 0.0f, WHITE);
        DrawTexturePro(
            mFallTileset, rippleSource, secondDestination, {0.0f, 0.0f}, 0.0f, WHITE);
    }
}

// Changed: draw the sand island with the 3x3 sand patch in the atlas
// The patch at x 544, y 0 has scalloped corners and edges, and a plain sand center tile
void Level2::renderIslandFloorLayers()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const float sandPatchX = 544.0f;
    const float sandPatchY = 0.0f;

    for (int row = ISLAND_FIRST_ROW; row <= ISLAND_LAST_ROW; row++)
    {
        for (int column = ISLAND_FIRST_COLUMN; column <= ISLAND_LAST_COLUMN; column++)
        {
            // Pick the left, middle, or right column of the patch, then the top, middle, or bottom row
            const float patchColumn =
                column == ISLAND_FIRST_COLUMN ? 0.0f : column == ISLAND_LAST_COLUMN ? 2.0f
                                                                                    : 1.0f;
            const float patchRow =
                row == ISLAND_FIRST_ROW ? 0.0f : row == ISLAND_LAST_ROW ? 2.0f
                                                                        : 1.0f;

            const Rectangle source = {
                sandPatchX + patchColumn * 32.0f,
                sandPatchY + patchRow * 32.0f,
                32.0f,
                32.0f};
            const Vector2 topLeft = getTileTopLeft(row, column);
            const Rectangle destination = {
                topLeft.x,
                topLeft.y,
                LEVEL_2_TILE_SIZE,
                LEVEL_2_TILE_SIZE};
            DrawTexturePro(
                mFallTileset,
                source,
                destination,
                {0.0f, 0.0f},
                0.0f,
                WHITE);
        }
    }
}

// Added: cover the middle of the island with grass tiles chosen by a repeatable pattern
// The first four tiles are the textured grass squares and the last one is the plain green square
void Level2::renderGrassLayer()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle grassSources[5] = {
        {256.0f, 0.0f, 32.0f, 32.0f},
        {288.0f, 0.0f, 32.0f, 32.0f},
        {352.0f, 0.0f, 32.0f, 32.0f},
        {384.0f, 0.0f, 32.0f, 32.0f},
        {256.0f, 32.0f, 32.0f, 32.0f}};

    for (int row = GRASS_FIRST_ROW; row <= GRASS_LAST_ROW; row++)
    {
        for (int column = GRASS_FIRST_COLUMN; column <= GRASS_LAST_COLUMN; column++)
        {
            // The pattern is fixed so the grass does not flicker between frames
            const int pattern = (row * 5 + column * 3 + (row ^ column)) % 7;
            const Rectangle source = pattern < 4 ? grassSources[pattern] : grassSources[4];

            const Vector2 topLeft = getTileTopLeft(row, column);
            const Rectangle destination = {
                topLeft.x,
                topLeft.y,
                LEVEL_2_TILE_SIZE,
                LEVEL_2_TILE_SIZE};
            DrawTexturePro(
                mFallTileset,
                source,
                destination,
                {0.0f, 0.0f},
                0.0f,
                WHITE);
        }
    }
}

// Added: draw props whose base is above the player's feet, or the ones whose base is below them
// Props are stored back to front, so each pass keeps the correct overlap order
void Level2::renderProps(bool inFrontOfPlayer)
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    // Without a player every prop is simply drawn behind
    const bool hasPlayer = mGameState.player != nullptr;
    const float playerFeetY = hasPlayer
                                  ? mGameState.player->getPosition().y + PLAYER_FEET_OFFSET
                                  : 100000.0f;
    const float mapTop = mGameState.map->getTopBoundary();
    const float mapLeft = mGameState.map->getLeftBoundary();

    // The campfire advances one atlas frame about every eighth of a second
    const int fireFrame = static_cast<int>(GetTime() * 8.0) % 3;

    for (const Prop &prop : mProps)
    {
        const float anchorX = mapLeft + prop.column * LEVEL_2_TILE_SIZE;
        const float anchorY = mapTop + prop.row * LEVEL_2_TILE_SIZE;

        // A prop is in front of the player when its base is lower on screen than the player's feet
        const bool propIsInFront = anchorY > playerFeetY;
        if (propIsInFront != inFrontOfPlayer)
            continue;

        Rectangle source = prop.source;
        if (prop.frameCount > 1)
            source.x += source.width * static_cast<float>(fireFrame % prop.frameCount);

        const float width = source.width * LEVEL_2_PROP_SCALE;
        const float height = source.height * LEVEL_2_PROP_SCALE;
        const Rectangle destination = {
            anchorX - width * 0.5f,
            anchorY - height,
            width,
            height};
        DrawTexturePro(
            mFallTileset,
            source,
            destination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }
}

// Load directional player animations and place the player near the south shore
void Level2::initProtagonist()
{
    const std::vector<int> eightFrames = {0, 1, 2, 3, 4, 5, 6, 7};
    const Vector2 sheetDimensions = {1.0f, 8.0f};

    const std::map<Direction, const char *> idlePaths = {
        {UP, "assets/Protagonist Sprites/IDLE/idle_up.png"},
        {DOWN, "assets/Protagonist Sprites/IDLE/idle_down.png"},
        {LEFT, "assets/Protagonist Sprites/IDLE/idle_left.png"},
        {RIGHT, "assets/Protagonist Sprites/IDLE/idle_right.png"}};
    const std::map<Direction, const char *> runPaths = {
        {UP, "assets/Protagonist Sprites/RUN/run_up.png"},
        {DOWN, "assets/Protagonist Sprites/RUN/run_down.png"},
        {LEFT, "assets/Protagonist Sprites/RUN/run_left.png"},
        {RIGHT, "assets/Protagonist Sprites/RUN/run_right.png"}};
    const std::map<Direction, const char *> attackPaths = {
        {UP, "assets/Protagonist Sprites/ATTACK 1/attack1_up.png"},
        {DOWN, "assets/Protagonist Sprites/ATTACK 1/attack1_down.png"},
        {LEFT, "assets/Protagonist Sprites/ATTACK 1/attack1_left.png"},
        {RIGHT, "assets/Protagonist Sprites/ATTACK 1/attack1_right.png"}};

    mGameState.player = new Entity();
    mGameState.player->setEntityType(PLAYER);
    mGameState.player->setScale({144.0f, 120.0f});
    mGameState.player->setColliderDimensions({30.0f, 24.0f});
    mGameState.player->setColliderOffset({0.0f, 22.0f});
    mGameState.player->setSpeed(285);

    mGameState.player->setDirectionalRunAnimations(
        runPaths, sheetDimensions, eightFrames, 14);
    mGameState.player->setDirectionalIdleAnimations(
        idlePaths, sheetDimensions, eightFrames, 8);
    mGameState.player->setDirectionalAttackAnimations(
        attackPaths, sheetDimensions, eightFrames, 30);

    // Spawn in the lower half of the island facing toward its center
    mGameState.player->setPosition(getTileCenter(9.0f, 9.0f));
    mGameState.player->setDirection(UP);
}

// Load the Samurai assets and place the boss near the island's center
void Level2::initBoss()
{
    mBossWalkTexture = LoadTexture(
        "assets/Monochrome Samurai Boss/walk.png");
    mBossAttackTexture = LoadTexture(
        "assets/Monochrome Samurai Boss/attack.png");
    mBossDeathTexture = LoadTexture(
        "assets/Monochrome Samurai Boss/death.png");
    mBossHealthBar = LoadTexture("assets/Health Bars/Boss 2.png");
    mBossAttackSound = LoadSound("assets/Audio/Boss 2 Attack.wav");
    mBossFootstepSound = LoadSound("assets/Audio/Boss 2 Footstep.wav");

    if (mBossWalkTexture.id == 0 ||
        mBossAttackTexture.id == 0 ||
        mBossDeathTexture.id == 0 ||
        mBossHealthBar.id == 0)
        LOG("A Monochrome Samurai sprite or health-bar texture could not be loaded");

    mBoss = new Entity();
    mBoss->setEntityType(NONE);
    mBoss->setAIType(FOLLOWER);
    // Changed: the Samurai now walks much faster than the old speed of 58.
    mBoss->setSpeed(130);
    mBoss->setScale({144.0f, 144.0f});
    mBoss->setColliderDimensions({34.0f, 30.0f});
    mBoss->setColliderOffset({0.0f, 20.0f});
    mBoss->setPosition(getTileCenter(6.0f, 9.0f));
    mBoss->setDirection(DOWN);

    Entity &bossCollider = mPropColliders[LEVEL_2_SOLID_PROP_COUNT];
    bossCollider.setEntityType(BLOCK);
    bossCollider.setColliderDimensions(mBoss->getColliderDimensions());
    bossCollider.setColliderOffset({0.0f, 0.0f});
    bossCollider.setPosition(mBoss->getColliderPosition());
    bossCollider.activate();

    mBossHealth = 200.0f;
    mBossWanderTimer = 0.0f;
    mBossWanderPauseTimer = 0.5f;
    mBossAttackCooldown = 0.0f;
    mBossFootstepTimer = 0.0f;
    mBossAnimationTime = 0.0f;
    mBossAnimationFrame = 0;
    mBossAnimation = BOSS_WALK;
    mBossRandomState = static_cast<unsigned int>(GetTime() * 1000.0);
    if (mBossRandomState == 0u)
        mBossRandomState = 1u;
    mBossAttackHitApplied = false;
    mBossPlayerHitApplied = false;
    mBossDefeated = false;
    mBossDeathAnimationComplete = false;
}

// Load the collision map, player, effects, and audio needed for this level
void Level2::initialise()
{
    buildWaterData();
    buildIslandFloorData();

    // Changed: the atlas has 26 columns and 15 rows of 32-pixel cells, so the row count is now 15
    mGameState.map = new Map(
        LEVEL_2_MAP_COLUMNS,
        LEVEL_2_MAP_ROWS,
        mWaterData,
        "assets/Tilesets/Fall TIleset.png",
        LEVEL_2_TILE_SIZE,
        26,
        15,
        mOrigin);

    // Added: place props and build their base colliders after map bounds are ready
    buildPropData();

    mFallTileset = LoadTexture("assets/Tilesets/Fall TIleset.png");
    initProtagonist();
    initBoss();

    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Protag Footstep.wav");
    mFootstepTimer = 0.0f;
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");
    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 2.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

// Advance music, player movement, and footsteps
void Level2::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    if (mGameState.player == nullptr)
        return;

    int collisionCount = LEVEL_2_SOLID_PROP_COUNT;
    if (mBoss != nullptr &&
        !mBossDefeated &&
        !mGameState.player->isDodging())
    {
        mPropColliders[LEVEL_2_SOLID_PROP_COUNT].setPosition(
            mBoss->getColliderPosition());
        mPropColliders[LEVEL_2_SOLID_PROP_COUNT].activate();
        collisionCount++;
    }
    else
    {
        mPropColliders[LEVEL_2_SOLID_PROP_COUNT].deactivate();
    }

    // The map blocks water while narrow prop colliders block only solid object bases
    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mPropColliders,
        collisionCount);

    if (mGameState.player->consumeAttackSoundPending())
        PlaySound(mAttackSound);

    if (mGameState.player->consumeDodgeSoundPending())
        PlaySound(mDodgeSound);

    if (mGameState.player->consumeLoseHealthSoundPending())
        PlaySound(mLoseHealthSound);

    const bool isRunning =
        !mGameState.player->isDodging() &&
        !mGameState.player->isAttacking() &&
        GetLength(mGameState.player->getMovement()) > 0.0f;

    if (isRunning)
    {
        mFootstepTimer -= deltaTime;
        if (mFootstepTimer <= 0.0f)
        {
            PlaySound(mFootstepSound);
            mFootstepTimer = 0.45f;
        }
    }
    else
    {
        mFootstepTimer = 0.0f;
    }

    updateBoss(deltaTime);

    if (mBoss != nullptr && !mBossDefeated)
        mPropColliders[LEVEL_2_SOLID_PROP_COUNT].setPosition(
            mBoss->getColliderPosition());
}

// Update the Samurai's wandering, melee attacks, and death animation
void Level2::updateBoss(float deltaTime)
{
    if (mBoss == nullptr)
        return;

    if (mBossDefeated)
    {
        if (!mBossDeathAnimationComplete &&
            updateBossAnimation(
                deltaTime,
                12.0f,
                BOSS_DEATH_FRAME_COUNT,
                false))
        {
            mBossDeathAnimationComplete = true;
            // Level 2 is the final available arena, so the finished death leads to the win screen
            mGameState.nextSceneID = WIN_SCREEN;
        }
        return;
    }

    if (!mGameState.player->isAttackHitActive())
        mBossPlayerHitApplied = false;
    else if (!mBossPlayerHitApplied)
    {
        const Rectangle playerAttack = mGameState.player->getAttackHitbox();
        const Vector2 bossCenter = mBoss->getColliderPosition();
        const Vector2 bossCollider = mBoss->getColliderDimensions();
        const Rectangle bossBounds = {
            bossCenter.x - bossCollider.x / 2.0f,
            bossCenter.y - bossCollider.y / 2.0f,
            bossCollider.x,
            bossCollider.y};
        const bool attackOverlapsBoss =
            playerAttack.x < bossBounds.x + bossBounds.width &&
            playerAttack.x + playerAttack.width > bossBounds.x &&
            playerAttack.y < bossBounds.y + bossBounds.height &&
            playerAttack.y + playerAttack.height > bossBounds.y;

        if (attackOverlapsBoss)
        {
            mBossHealth -= 10.0f;
            if (mBossHealth < 0.0f)
                mBossHealth = 0.0f;
            mBossPlayerHitApplied = true;

            if (mBossHealth == 0.0f)
            {
                mBossDefeated = true;
                mBossAttackHitApplied = false;
                mBoss->setMovement({0.0f, 0.0f});
                mBoss->setVelocity({0.0f, 0.0f});
                mPropColliders[LEVEL_2_SOLID_PROP_COUNT].deactivate();
                setBossAnimation(BOSS_DEATH);
                return;
            }
        }
    }

    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getPosition();
    const float distanceToPlayer = Vector2Distance(bossPosition, playerPosition);
    const float attackRange = 150.0f;

    if (distanceToPlayer <= attackRange)
    {
        mBoss->setMovement({0.0f, 0.0f});
        mBoss->setVelocity({0.0f, 0.0f});
        mBossWanderTimer = 0.0f;
        mBossWanderPauseTimer = 0.0f;
        faceBossTowardPlayer();

        if (mBossAnimation == BOSS_ATTACK)
        {
            const bool attackFinished = updateBossAnimation(
                deltaTime,
                12.0f,
                BOSS_SPRITE_SHEET_COLUMNS,
                false);

            if (!mBossAttackHitApplied &&
                mBossAnimationFrame >= BOSS_SPRITE_SHEET_COLUMNS / 2)
            {
                mBossAttackHitApplied = true;
                if (bossAttackHitsPlayer() &&
                    mGameState.player->takeDamage(20.0f))
                    mGameState.nextSceneID = LOSE_SCREEN;
            }

            if (attackFinished)
            {
                setBossAnimation(BOSS_WALK);
                mBossAttackCooldown = 0.3f;
            }
        }
        else if (mBossAttackCooldown > 0.0f)
        {
            mBossAttackCooldown -= deltaTime;
            setBossAnimation(BOSS_WALK);
        }
        else
        {
            mBossAttackHitApplied = false;
            setBossAnimation(BOSS_ATTACK);
            PlaySound(mBossAttackSound);
        }
        return;
    }

    if (mBossAnimation == BOSS_ATTACK)
    {
        setBossAnimation(BOSS_WALK);
        mBossAttackCooldown = 0.0f;
    }

    if (mBossWanderTimer > 0.0f)
    {
        mBossWanderTimer -= deltaTime;
        if (mBossWanderTimer <= 0.0f)
        {
            mBoss->setMovement({0.0f, 0.0f});
            mBoss->setVelocity({0.0f, 0.0f});
            mBossWanderPauseTimer = 0.35f;
        }
    }
    else
    {
        mBossWanderPauseTimer -= deltaTime;
        if (mBossWanderPauseTimer <= 0.0f)
        {
            mBossRandomState = mBossRandomState * 1664525u + 1013904223u;
            const unsigned int directionChoice = (mBossRandomState >> 16) & 3u;
            Vector2 movement = {0.0f, 0.0f};
            switch (directionChoice)
            {
            case 0u:
                movement.y = -1.0f;
                mBoss->setDirection(UP);
                break;
            case 1u:
                movement.y = 1.0f;
                mBoss->setDirection(DOWN);
                break;
            case 2u:
                movement.x = -1.0f;
                mBoss->setDirection(LEFT);
                break;
            default:
                movement.x = 1.0f;
                mBoss->setDirection(RIGHT);
                break;
            }

            mBoss->setMovement(movement);
            mBossWanderTimer =
                1.2f + static_cast<float>((mBossRandomState >> 8) & 255u) / 255.0f * 2.0f;
        }
    }

    Entity *playerBlocker =
        mGameState.player->isDodging() ? nullptr : mGameState.player;

    mBoss->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mPropColliders,
        LEVEL_2_SOLID_PROP_COUNT,
        playerBlocker);

    if (mBossWanderTimer > 0.0f &&
        GetLength(mBoss->getVelocity()) <= 1.0f)
    {
        mBoss->setMovement({0.0f, 0.0f});
        mBossWanderTimer = 0.0f;
        mBossWanderPauseTimer = 0.35f;
    }

    if (GetLength(mBoss->getVelocity()) > 1.0f)
    {
        mBossFootstepTimer -= deltaTime;
        if (mBossFootstepTimer <= 0.0f)
        {
            PlaySound(mBossFootstepSound);
            // Changed: footsteps are closer together to match the faster walk.
            mBossFootstepTimer = 0.4f;
        }
        // Changed: the walk cycle plays faster, from 8 to 12 frames per second.
        updateBossAnimation(
            deltaTime,
            12.0f,
            BOSS_SPRITE_SHEET_COLUMNS,
            true);
    }
    else
    {
        mBossFootstepTimer = 0.0f;
        mBossAnimationFrame = 0;
    }
}

// Return the correct directional row for the Samurai's current facing
int Level2::getBossDirectionRow() const
{
    switch (mBoss->getDirection())
    {
    // Changed: rows were checked against the sheet art, where the pink face mark shows the facing.
    // Row 0 faces right, row 1 faces away from the camera, row 4 faces the camera, and row 7 faces left.
    case LEFT:
        return 7;
    case UP:
        return 1;
    case RIGHT:
        return 0;
    case DOWN:
    default:
        return 4;
    }
}

// Reset the frame and elapsed time when the Samurai starts another action
void Level2::setBossAnimation(BossAnimation animation)
{
    if (mBossAnimation == animation)
        return;

    mBossAnimation = animation;
    mBossAnimationFrame = 0;
    mBossAnimationTime = 0.0f;
}

// Advance frames and report when a non-looping sprite sheet has finished
bool Level2::updateBossAnimation(
    float deltaTime,
    float framesPerSecond,
    int frameCount,
    bool loops)
{
    if (frameCount <= 0 || framesPerSecond <= 0.0f)
        return true;

    const float frameDuration = 1.0f / framesPerSecond;
    mBossAnimationTime += deltaTime;
    while (mBossAnimationTime >= frameDuration)
    {
        mBossAnimationTime -= frameDuration;
        if (mBossAnimationFrame + 1 < frameCount)
            mBossAnimationFrame++;
        else if (loops)
            mBossAnimationFrame = 0;
        else
            return true;
    }
    return false;
}

// Face the Samurai toward the protagonist using its nearest cardinal direction
void Level2::faceBossTowardPlayer()
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getPosition();
    const float differenceX = playerPosition.x - bossPosition.x;
    const float differenceY = playerPosition.y - bossPosition.y;

    if (fabs(differenceX) > fabs(differenceY))
        mBoss->setDirection(differenceX < 0.0f ? LEFT : RIGHT);
    else
        mBoss->setDirection(differenceY < 0.0f ? UP : DOWN);
}

// Check the Samurai's forward slash against the protagonist's collider
bool Level2::bossAttackHitsPlayer() const
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getColliderPosition();
    const Vector2 playerCollider = mGameState.player->getColliderDimensions();
    const float playerHalfWidth = playerCollider.x * 0.5f;
    const float playerHalfHeight = playerCollider.y * 0.5f;
    const float forwardReach = 112.0f;
    const float sideReach = 52.0f;
    const float differenceX = playerPosition.x - bossPosition.x;
    const float differenceY = playerPosition.y - bossPosition.y;

    switch (mBoss->getDirection())
    {
    case LEFT:
        return differenceX < 0.0f &&
               fabs(differenceX) <= forwardReach + playerHalfWidth &&
               fabs(differenceY) <= sideReach + playerHalfHeight;
    case RIGHT:
        return differenceX > 0.0f &&
               fabs(differenceX) <= forwardReach + playerHalfWidth &&
               fabs(differenceY) <= sideReach + playerHalfHeight;
    case UP:
        return differenceY < 0.0f &&
               fabs(differenceY) <= forwardReach + playerHalfHeight &&
               fabs(differenceX) <= sideReach + playerHalfWidth;
    case DOWN:
    default:
        return differenceY > 0.0f &&
               fabs(differenceY) <= forwardReach + playerHalfHeight &&
               fabs(differenceX) <= sideReach + playerHalfWidth;
    }
}

// Changed: draw water, island, and back props, then the player, then the props in front of the player
void Level2::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
    const bool hasBoss = mBoss != nullptr;
    const bool bossBehindPlayer =
        !hasPlayer ||
        (hasBoss &&
         mBoss->getPosition().y + 48.0f <
             mGameState.player->getPosition().y + PLAYER_FEET_OFFSET);

    if (mDodgeShader.isLoaded())
    {
        mDodgeShader.setInt(
            "isDodging",
            hasPlayer && mGameState.player->isDodging() ? 1 : 0);
        if (hasPlayer)
        {
            mDodgeShader.setVector2("dodgeOrigin", mGameState.player->getDodgeOrigin());
            mDodgeShader.setVector2("dodgeDirection", mGameState.player->getDodgeDirection());
            mDodgeShader.setFloat("dodgeProgress", mGameState.player->getDodgeProgress());
        }

        // Draw the water and island in the shader pass that creates the dash pulse
        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
    }

    renderWaterLayer();
    renderWaterRipples();
    renderIslandFloorLayers();
    renderGrassLayer();
    // Added: props whose bases are above the player's feet are drawn first
    renderProps(false);
    if (hasBoss && bossBehindPlayer)
        renderBoss();

    if (mDodgeShader.isLoaded())
    {
        mDodgeShader.end();

        if (hasPlayer)
        {
            mDodgeShader.setInt("isPlayer", 1);
            mDodgeShader.begin();
            mGameState.player->render();
            mDodgeShader.end();
        }

        if (hasBoss && !bossBehindPlayer)
        {
            mDodgeShader.setInt("isPlayer", 0);
            mDodgeShader.begin();
            renderBoss();
            mDodgeShader.end();
        }

        // Added: props whose bases are below the player's feet are drawn over the player
        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
        renderProps(true);
        mDodgeShader.end();
    }
    else
    {
        if (hasPlayer)
            mGameState.player->render();
        if (hasBoss && !bossBehindPlayer)
            renderBoss();
        renderProps(true);
    }
}

// Draw the Samurai's current directional sprite frame in world space
void Level2::renderBoss()
{
    if (mBoss == nullptr)
        return;

    const Texture2D *texture = nullptr;
    int rows = BOSS_SPRITE_SHEET_ROWS;
    int columns = BOSS_SPRITE_SHEET_COLUMNS;
    int frameIndex = mBossAnimationFrame;

    if (mBossAnimation == BOSS_DEATH)
    {
        texture = &mBossDeathTexture;
        rows = 2;
        frameIndex = mBossAnimationFrame;
    }
    else
    {
        texture = mBossAnimation == BOSS_ATTACK
                      ? &mBossAttackTexture
                      : &mBossWalkTexture;
        frameIndex += getBossDirectionRow() * BOSS_SPRITE_SHEET_COLUMNS;
    }

    if (texture == nullptr || texture->id == 0)
        return;

    const int frameCount = rows * columns;
    if (frameIndex >= frameCount)
        frameIndex = frameCount - 1;

    const Rectangle source = getUVRectangle(texture, frameIndex, rows, columns);
    const Vector2 position = mBoss->getPosition();
    const Vector2 scale = mBoss->getScale();
    const Rectangle destination = {
        position.x - scale.x / 2.0f,
        position.y - scale.y / 2.0f,
        scale.x,
        scale.y};
    DrawTexturePro(
        *texture,
        source,
        destination,
        {0.0f, 0.0f},
        0.0f,
        WHITE);
}

// Draw the player health bar in screen space
void Level2::renderHUD()
{
    // Skip drawing if the player or the texture hasn't been loaded yet
    if (mGameState.player == nullptr || mPlayerHealthBar.id == 0)
        return;

    // Changed: the Protag.png layout is now described by named values instead of guessed numbers.
    // The 64x128 sheet holds the frame in x 0 to 49 and a loose red fill capsule at x 50 to 60, y 70 to 120.
    // The glass tube in the frame is 11 px wide (x 27 to 37), exactly as wide as the fill capsule.
    const float displayScale = 2.0f;
    const float frameSourceWidth = 50.0f;
    const float fillSourceX = 50.0f;
    const float fillSourceTop = 70.0f;
    const float fillFullWidth = 11.0f;
    const float fillFullHeight = 51.0f;
    const float tubeOffsetX = 27.0f;

    // Changed: the ratio is clamped so a negative or overflowing health value cannot draw outside the tube.
    float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    // Screen-space position: 14 px from left and top edges so it clears the window border
    const float screenX = 14.0f;
    const float screenY = 14.0f;

    // Changed: the fill is drawn first so the frame's glass edges and cup sit on top of it.
    // Added: the fill is cropped from its top, so the red level drops toward the cup as health falls.
    const float fillSourceHeight = fillFullHeight * healthRatio;
    if (fillSourceHeight > 0.0f)
    {
        const float cropTop = fillSourceTop + fillFullHeight - fillSourceHeight;
        const Rectangle fillSource = {
            fillSourceX,
            cropTop,
            fillFullWidth,
            fillSourceHeight};
        // Changed: the fill keeps its natural 11 px width and sits at the tube's x offset in the frame.
        const Rectangle fillDestination = {
            screenX + tubeOffsetX * displayScale,
            screenY + cropTop * displayScale,
            fillFullWidth * displayScale,
            fillSourceHeight * displayScale};
        DrawTexturePro(
            mPlayerHealthBar,
            fillSource,
            fillDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }

    // The frame crop stops at x 50 so the loose fill capsule on the right is never drawn as part of it.
    const Rectangle frameSource = {
        0.0f,
        0.0f,
        frameSourceWidth,
        static_cast<float>(mPlayerHealthBar.height)};
    const Rectangle frameDestination = {
        screenX,
        screenY,
        frameSourceWidth * displayScale,
        frameSource.height * displayScale};
    DrawTexturePro(
        mPlayerHealthBar,
        frameSource,
        frameDestination,
        {0.0f, 0.0f},
        0.0f,
        WHITE);

    // Draw the boss health bar at the bottom of the screen
    renderBossHealthBar();
}

// Changed: draw the Samurai's health bar from Boss 2.png at the bottom center of the screen.
// The PNG is 128x64. The frame fills y 0 to 38 and the teal fill strip sits below it at x 41 to 117, y 41 to 55.
void Level2::renderBossHealthBar()
{
    if (mBossDefeated || mBossHealthBar.id == 0)
        return;

    const float displayScale = 2.0f;
    const float frameSourceWidth = static_cast<float>(mBossHealthBar.width);
    // Changed: the frame crop stops at y 38 so the spare fill strip below it is never drawn.
    const float frameSourceHeight = 38.0f;
    const float displayWidth = frameSourceWidth * displayScale;
    const float displayHeight = frameSourceHeight * displayScale;
    const float screenX = mOrigin.x - displayWidth / 2.0f;
    const float screenY = 2.0f * mOrigin.y - displayHeight - 18.0f;

    // Added: the fill strip is 77 px wide and 15 px tall in the PNG.
    const float fillSourceX = 41.0f;
    const float fillSourceY = 41.0f;
    const float fillFullWidth = 77.0f;
    const float fillHeight = 15.0f;
    // Added: the strip is moved so it is centered in the frame's open center, which spans y 14 to 27.
    const float fillDestinationOffsetY = 13.0f;

    // Added: the fill is drawn first so the frame's dark inner outline covers the strip's edges.
    float healthRatio = mBossHealth / 200.0f;
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float fillSourceWidth = fillFullWidth * healthRatio;
    if (fillSourceWidth > 0.0f)
    {
        // Added: the strip is cropped from the left so the bar shrinks toward the heart icon.
        const Rectangle fillSource = {
            fillSourceX,
            fillSourceY,
            fillSourceWidth,
            fillHeight};
        const Rectangle fillDestination = {
            screenX + fillSourceX * displayScale,
            screenY + fillDestinationOffsetY * displayScale,
            fillSourceWidth * displayScale,
            fillHeight * displayScale};
        DrawTexturePro(
            mBossHealthBar,
            fillSource,
            fillDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }

    const Rectangle frameSource = {
        0.0f,
        0.0f,
        frameSourceWidth,
        frameSourceHeight};
    const Rectangle frameDestination = {
        screenX,
        screenY,
        displayWidth,
        displayHeight};
    DrawTexturePro(
        mBossHealthBar,
        frameSource,
        frameDestination,
        {0.0f, 0.0f},
        0.0f,
        WHITE);
}

// Release textures, sounds, player, map, and music owned by this scene
void Level2::shutdown()
{
    mDodgeShader.unload();

    delete mBoss;
    mBoss = nullptr;

    delete mGameState.player;
    mGameState.player = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;

    // Added: forget the decorations so shutdown stays safe to call twice
    mProps.clear();

    UnloadTexture(mFallTileset);
    mFallTileset = {};

    UnloadSound(mAttackSound);
    mAttackSound = {};
    UnloadSound(mDodgeSound);
    mDodgeSound = {};
    UnloadSound(mFootstepSound);
    mFootstepSound = {};
    UnloadSound(mLoseHealthSound);
    mLoseHealthSound = {};
    UnloadTexture(mPlayerHealthBar);
    mPlayerHealthBar = {};

    UnloadTexture(mBossWalkTexture);
    mBossWalkTexture = {};
    UnloadTexture(mBossAttackTexture);
    mBossAttackTexture = {};
    UnloadTexture(mBossDeathTexture);
    mBossDeathTexture = {};
    UnloadTexture(mBossHealthBar);
    mBossHealthBar = {};
    UnloadSound(mBossAttackSound);
    mBossAttackSound = {};
    UnloadSound(mBossFootstepSound);
    mBossFootstepSound = {};

    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    mGameState.nextSceneID = NO_SCENE;
}