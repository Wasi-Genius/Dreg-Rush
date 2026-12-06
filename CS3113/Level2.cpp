#include "Level2.h"

#include <math.h>

Level2::Level2() : Scene{{0.0f, 0.0f}, "#153b5c"} {}

Level2::Level2(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

Level2::~Level2()
{
    shutdown();
}

void Level2::setTile(
    unsigned int *layerData,
    int row,
    int column,
    unsigned int tileID)
{
    // Reject invalid tile coordinates before flattening the row and column
    if (row < 0 || row >= LEVEL_2_MAP_ROWS ||
        column < 0 || column >= LEVEL_2_MAP_COLUMNS)
    {
        return;
    }

    layerData[row * LEVEL_2_MAP_COLUMNS + column] = tileID;
}

Vector2 Level2::getTileCenter(float row, float column) const
{
    // Convert fractional tile coordinates to a world-space center position
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_2_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_2_TILE_SIZE};
}

Vector2 Level2::getTileTopLeft(int row, int column) const
{
    // Convert tile coordinates to the world-space top-left corner
    return {
        mGameState.map->getLeftBoundary() + column * LEVEL_2_TILE_SIZE,
        mGameState.map->getTopBoundary() + row * LEVEL_2_TILE_SIZE};
}

void Level2::buildWaterData()
{
    // Treat every cell as water until the island floor overwrites its cells
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mWaterData[i] = 1;
}

void Level2::buildIslandFloorData()
{
    // Clear the floor layer so only the island tiles are drawn
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mIslandFloorData[i] = 0;

    // Mark island cells as floor and remove water collision from the same cells
    for (int row = ISLAND_FIRST_ROW; row <= ISLAND_LAST_ROW; row++)
    {
        for (int column = ISLAND_FIRST_COLUMN; column <= ISLAND_LAST_COLUMN; column++)
        {
            setTile(mIslandFloorData, row, column, 1);
            setTile(mWaterData, row, column, 0);
        }
    }
}

// Props are listed from the smallest anchor row to the largest so they draw back to front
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
        mPropColliders[i].setPosition({mapLeft + solidPropBases[i][0] * LEVEL_2_TILE_SIZE,
                                       mapTop + solidPropBases[i][1] * LEVEL_2_TILE_SIZE - colliderHeight / 2.0f});
        mPropColliders[i].setColliderDimensions({solidPropBases[i][2],
                                                 colliderHeight});
        mPropColliders[i].setColliderOffset({0.0f, 0.0f});
        mPropColliders[i].activate();
    }
}

void Level2::renderWaterLayer()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    // Reuse one atlas tile for every cell still marked as water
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

    // Draw two independently drifting highlights at each shoreline location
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

void Level2::renderIslandFloorLayers()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const float sandPatchX = 544.0f;
    const float sandPatchY = 0.0f;

    // Select the matching corner, edge, or center tile from the sand patch
    for (int row = ISLAND_FIRST_ROW; row <= ISLAND_LAST_ROW; row++)
    {
        for (int column = ISLAND_FIRST_COLUMN; column <= ISLAND_LAST_COLUMN; column++)
        {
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

    // Repeat a fixed tile pattern to fill the grass area without random generation
    for (int row = GRASS_FIRST_ROW; row <= GRASS_LAST_ROW; row++)
    {
        for (int column = GRASS_FIRST_COLUMN; column <= GRASS_LAST_COLUMN; column++)
        {
            const int pattern = (row * LEVEL_2_MAP_COLUMNS + column) % 7;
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

void Level2::renderProps(bool inFrontOfPlayer)
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const bool hasPlayer = mGameState.player != nullptr;
    const float playerFeetY = hasPlayer
                                  ? mGameState.player->getPosition().y + PLAYER_FEET_OFFSET
                                  : 100000.0f;
    const float mapTop = mGameState.map->getTopBoundary();
    const float mapLeft = mGameState.map->getLeftBoundary();

    // Advance the campfire through its three frames using elapsed time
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

void Level2::initProtagonist()
{
    // Configure the shared directional animations and smaller foot-aligned collider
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

    mGameState.player->setPosition(getTileCenter(9.0f, 9.0f));
    mGameState.player->setDirection(UP);
}

void Level2::initBoss()
{
    // Load the samurai's walk, attack, and death sheets with its fight audio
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
    mBoss->setSpeed(130);
    mBoss->setScale({144.0f, 144.0f});
    mBoss->setColliderDimensions({34.0f, 30.0f});
    mBoss->setColliderOffset({0.0f, 20.0f});
    mBoss->setPosition(getTileCenter(6.0f, 9.0f));
    mBoss->setDirection(DOWN);

    // Use the extra collider slot to keep the player from passing through the boss
    Entity &bossCollider = mPropColliders[LEVEL_2_SOLID_PROP_COUNT];
    bossCollider.setColliderDimensions(mBoss->getColliderDimensions());
    bossCollider.setColliderOffset({0.0f, 0.0f});
    bossCollider.setPosition(mBoss->getColliderPosition());
    bossCollider.activate();

    // Reset boss health, wander timing, and animation state for a fresh arena
    mBossHealth = 200.0f;
    mBossWanderTimer = 0.0f;
    mBossWanderPauseTimer = 0.5f;
    mBossAttackCooldown = 0.0f;
    mBossFootstepTimer = 0.0f;
    mBossAnimationTime = 0.0f;
    mBossAnimationFrame = 0;
    mBossAnimation = BOSS_WALK;
    mBossAttackHitApplied = false;
    mBossPlayerHitApplied = false;
    mBossDefeated = false;
    mBossDeathAnimationComplete = false;
}

void Level2::initialise()
{
    // Build the water and island collision layers before creating the map
    buildWaterData();
    buildIslandFloorData();

    // The tileset atlas has 26 columns and 15 rows of 32-pixel cells
    mGameState.map = new Map(
        LEVEL_2_MAP_COLUMNS,
        LEVEL_2_MAP_ROWS,
        mWaterData,
        "assets/Tilesets/Fall TIleset.png",
        LEVEL_2_TILE_SIZE,
        26,
        15,
        mOrigin);

    // Build prop colliders after map boundaries are available
    buildPropData();

    mFallTileset = LoadTexture("assets/Tilesets/Fall TIleset.png");
    initProtagonist();
    initBoss();

    // Load player sounds, HUD art, dodge shader, and the level music
    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Boss 1 Footstep.wav");
    mFootstepTimer = 0.0f;
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");
    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 2.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

void Level2::update(float deltaTime)
{
    // Keep the streamed level track advancing during fixed updates
    UpdateMusicStream(mGameState.bgm);

    if (mGameState.player == nullptr)
        return;

    // Add the boss collider only while it should block the player's movement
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
        mGameState.map,
        mPropColliders,
        collisionCount);

    // Let this scene play audio requests produced by the player entity
    if (mGameState.player->consumeAttackSoundPending())
        PlaySound(mAttackSound);

    if (mGameState.player->consumeDodgeSoundPending())
        PlaySound(mDodgeSound);

    if (mGameState.player->consumeLoseHealthSoundPending())
        PlaySound(mLoseHealthSound);

    // Trigger footsteps only during ordinary movement, not attacks or dodges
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

    // Refresh the boss collider after its own movement for the next player update
    if (mBoss != nullptr && !mBossDefeated)
        mPropColliders[LEVEL_2_SOLID_PROP_COUNT].setPosition(
            mBoss->getColliderPosition());
}

void Level2::updateBoss(float deltaTime)
{
    if (mBoss == nullptr)
        return;

    if (mBossDefeated)
    {
        // Wait for the non-looping death animation before entering the next arena
        if (!mBossDeathAnimationComplete &&
            updateBossAnimation(
                deltaTime,
                12.0f,
                BOSS_DEATH_FRAME_COUNT,
                false))
        {
            mBossDeathAnimationComplete = true;
            mGameState.nextSceneID = LEVEL_3;
        }
        return;
    }

    // Apply at most one boss hit during each active player slash window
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

        // Test the slash rectangle against the boss's collider bounds
        const bool attackOverlapsBoss =
            playerAttack.x < bossBounds.x + bossBounds.width &&
            playerAttack.x + playerAttack.width > bossBounds.x &&
            playerAttack.y < bossBounds.y + bossBounds.height &&
            playerAttack.y + playerAttack.height > bossBounds.y;

        if (attackOverlapsBoss)
        {
            // Clamp health and start the death animation when the last hit lands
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
        // Stop wandering while the boss faces and attacks a nearby player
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

            // Apply the samurai's hit once around the middle of its attack sheet
            if (!mBossAttackHitApplied &&
                mBossAnimationFrame >= BOSS_SPRITE_SHEET_COLUMNS / 2)
            {
                mBossAttackHitApplied = true;
                if (bossAttackHitsPlayer() &&
                    mGameState.player->takeDamage(15.0f))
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

    // Continue a chosen direction until its timer expires, then pause before choosing again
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
            // Pick one cardinal direction for the next wander interval
            const int directionChoice = GetRandomValue(0, 3);
            Vector2 movement = {0.0f, 0.0f};
            switch (directionChoice)
            {
            case 0:
                movement.y = -1.0f;
                mBoss->setDirection(UP);
                break;
            case 1:
                movement.y = 1.0f;
                mBoss->setDirection(DOWN);
                break;
            case 2:
                movement.x = -1.0f;
                mBoss->setDirection(LEFT);
                break;
            default:
                movement.x = 1.0f;
                mBoss->setDirection(RIGHT);
                break;
            }

            mBoss->setMovement(movement);
            mBossWanderTimer = 1.2f + GetRandomValue(0, 255) / 255.0f * 2.0f;
        }
    }

    // Let player pass through boss when dodging 
    Entity *playerBlocker =
        mGameState.player->isDodging() ? nullptr : mGameState.player;

    mBoss->update(
        deltaTime,
        mGameState.map,
        mPropColliders,
        LEVEL_2_SOLID_PROP_COUNT,
        playerBlocker);

    // Treat blocked wandering as a completed move and begin the pause interval
    if (mBossWanderTimer > 0.0f &&
        GetLength(mBoss->getVelocity()) <= 1.0f)
    {
        mBoss->setMovement({0.0f, 0.0f});
        mBossWanderTimer = 0.0f;
        mBossWanderPauseTimer = 0.35f;
    }

    // Animate and play footsteps only when collision resolution leaves movement
    if (GetLength(mBoss->getVelocity()) > 1.0f)
    {
        mBossFootstepTimer -= deltaTime;
        if (mBossFootstepTimer <= 0.0f)
        {
            PlaySound(mBossFootstepSound);
            mBossFootstepTimer = 0.4f;
        }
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

int Level2::getBossDirectionRow() const
{
    // Map the four gameplay directions to rows in the eight-direction sprite sheet
    switch (mBoss->getDirection())
    {
    // Row 0 faces right, row 1 faces away from the camera, row 4 faces the camera, and row 7 faces left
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

void Level2::setBossAnimation(BossAnimation animation)
{
    if (mBossAnimation == animation)
        return;

    // Reset the animation clock when the boss enters a different action
    mBossAnimation = animation;
    mBossAnimationFrame = 0;
    mBossAnimationTime = 0.0f;
}

bool Level2::updateBossAnimation(
    float deltaTime,
    float framesPerSecond,
    int frameCount,
    bool loops)
{
    if (frameCount <= 0 || framesPerSecond <= 0.0f)
        return true;

    // Advance whole frames from elapsed time and report when a one-shot animation ends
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

void Level2::faceBossTowardPlayer()
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getPosition();
    const float differenceX = playerPosition.x - bossPosition.x;
    const float differenceY = playerPosition.y - bossPosition.y;

    // Choose the dominant axis to match one of the boss's four facing rows
    if (fabs(differenceX) > fabs(differenceY))
        mBoss->setDirection(differenceX < 0.0f ? LEFT : RIGHT);
    else
        mBoss->setDirection(differenceY < 0.0f ? UP : DOWN);
}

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

    // Require the player to be in front of the boss and within its attack reach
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

// Draw the water, island, back props, player, and front props in order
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
    // Draw props whose bases are above the player's feet first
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

        // Draw props whose bases are below the player's feet over the player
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

void Level2::renderBoss()
{
    if (mBoss == nullptr)
        return;

    const Texture2D *texture = nullptr;
    int rows = BOSS_SPRITE_SHEET_ROWS;
    int columns = BOSS_SPRITE_SHEET_COLUMNS;
    int frameIndex = mBossAnimationFrame;

    // Death uses a separate two-row sheet while attacks and walking use facing rows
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

void Level2::renderHUD()
{
    if (mGameState.player == nullptr || mPlayerHealthBar.id == 0)
        return;

    const float displayScale = 2.0f;
    const float frameSourceWidth = 50.0f;
    const float fillSourceX = 50.0f;
    const float fillSourceTop = 70.0f;
    const float fillFullWidth = 11.0f;
    const float fillFullHeight = 51.0f;
    const float tubeOffsetX = 27.0f;

    // Clamp health before cropping the vertical fill inside its frame
    float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float screenX = 14.0f;
    const float screenY = 14.0f;

    const float fillSourceHeight = fillFullHeight * healthRatio;
    if (fillSourceHeight > 0.0f)
    {
        const float cropTop = fillSourceTop + fillFullHeight - fillSourceHeight;
        const Rectangle fillSource = {
            fillSourceX,
            cropTop,
            fillFullWidth,
            fillSourceHeight};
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

    renderBossHealthBar();
}

void Level2::renderBossHealthBar()
{
    if (mBossDefeated || mBossHealthBar.id == 0)
        return;

    const float displayScale = 2.0f;
    const float frameSourceWidth = static_cast<float>(mBossHealthBar.width);
    const float frameSourceHeight = 38.0f;
    const float displayWidth = frameSourceWidth * displayScale;
    const float displayHeight = frameSourceHeight * displayScale;
    const float screenX = mOrigin.x - displayWidth / 2.0f;
    const float screenY = 2.0f * mOrigin.y - displayHeight - 18.0f;

    const float fillSourceX = 41.0f;
    const float fillSourceY = 41.0f;
    const float fillFullWidth = 77.0f;
    const float fillHeight = 15.0f;
    const float fillDestinationOffsetY = 13.0f;

    // Clamp the boss health ratio so the texture crop stays inside the bar
    float healthRatio = mBossHealth / 200.0f;
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float fillSourceWidth = fillFullWidth * healthRatio;
    if (fillSourceWidth > 0.0f)
    {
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

    DrawText(
        "Ma-no the Lonesome",
        static_cast<int>(frameDestination.x),
        static_cast<int>(frameDestination.y - 10.0f),
        24,
        WHITE);
}

void Level2::shutdown()
{
    // Release the dodge shader before unloading the scene's other resources
    mDodgeShader.unload();

    // Delete scene entities and the map before releasing their textures
    delete mBoss;
    mBoss = nullptr;

    delete mGameState.player;
    mGameState.player = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;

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