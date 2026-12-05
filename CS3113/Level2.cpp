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
        mPropColliders[i].setPosition({
            mapLeft + solidPropBases[i][0] * LEVEL_2_TILE_SIZE,
            mapTop + solidPropBases[i][1] * LEVEL_2_TILE_SIZE - colliderHeight / 2.0f});
        mPropColliders[i].setColliderDimensions({
            solidPropBases[i][2],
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
    mGameState.player->setTopDown(true);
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

    // The map blocks water while narrow prop colliders block only solid object bases
    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mPropColliders,
        LEVEL_2_SOLID_PROP_COUNT);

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
}

// Changed: draw water, island, and back props, then the player, then the props in front of the player
void Level2::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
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
        renderProps(true);
    }
}

// Draw the player health bar in screen space
void Level2::renderHUD()
{
    if (mGameState.player == nullptr || mPlayerHealthBar.id == 0)
        return;

    const float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();
    const float sourceBarTop = 75.0f;
    const float sourceBarBottom = 116.0f;
    const float sourceBarHeight = sourceBarBottom - sourceBarTop;
    const float sourceFillHeight = sourceBarHeight * healthRatio;
    const float displayScale = 2.0f;
    const float displayHeight = static_cast<float>(mPlayerHealthBar.height) * displayScale;

    const float screenX = 14.0f;
    const float screenY = 14.0f;

    const Rectangle artworkSource = {
        0.0f,
        0.0f,
        50.0f,
        static_cast<float>(mPlayerHealthBar.height)};
    const Rectangle artworkDestination = {
        screenX,
        screenY,
        artworkSource.width * displayScale,
        displayHeight};
    DrawTexturePro(
        mPlayerHealthBar,
        artworkSource,
        artworkDestination,
        {0.0f, 0.0f},
        0.0f,
        WHITE);

    const float fillDisplayHeight = sourceFillHeight * displayScale;
    if (fillDisplayHeight > 0.0f)
    {
        const Rectangle fillSource = {
            52.0f,
            sourceBarBottom - sourceFillHeight,
            7.0f,
            sourceFillHeight};
        const Rectangle fillDestination = {
            screenX + 29.0f * displayScale,
            screenY + sourceBarBottom * displayScale - fillDisplayHeight,
            7.0f * displayScale,
            fillDisplayHeight};
        DrawTexturePro(
            mPlayerHealthBar,
            fillSource,
            fillDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }
}

// Release textures, sounds, player, map, and music owned by this scene
void Level2::shutdown()
{
    mDodgeShader.unload();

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

    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    mGameState.nextSceneID = NO_SCENE;
}