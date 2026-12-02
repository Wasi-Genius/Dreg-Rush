#include "Level2.h"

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

// Start with water in every cell so it also fills the island's rounded corners
void Level2::buildWaterData()
{
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mWaterData[i] = 1;
}

// Define the island floor and clear its cells from water collision
void Level2::buildIslandFloorData()
{
    for (int i = 0; i < LEVEL_2_MAP_CELLS; i++)
        mIslandFloorData[i] = 0;

    for (int row = 2; row <= 10; row++)
    {
        for (int column = 2; column <= 16; column++)
        {
            setTile(mIslandFloorData, row, column, 1);
            setTile(mWaterData, row, column, 0);
        }
    }
}

// Tile the water with an exact crop from the blue water center in the atlas
void Level2::renderWaterLayer()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle waterSource = {800.0f, 32.0f, 16.0f, 16.0f};

    for (int row = 0; row < LEVEL_2_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_2_MAP_COLUMNS; column++)
        {
            const int index = row * LEVEL_2_MAP_COLUMNS + column;
            if (mWaterData[index] == 0)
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

// Draw a sand underlayer and the matching shoreline pieces from the atlas
void Level2::renderIslandFloorLayers()
{
    if (mFallTileset.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle groundFillSource = {560.0f, 16.0f, 64.0f, 64.0f};

    for (int row = 0; row < LEVEL_2_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_2_MAP_COLUMNS; column++)
        {
            const int index = row * LEVEL_2_MAP_COLUMNS + column;
            if (mIslandFloorData[index] == 0)
                continue;

            const Vector2 topLeft = getTileTopLeft(row, column);
            const Rectangle destination = {
                topLeft.x,
                topLeft.y,
                LEVEL_2_TILE_SIZE,
                LEVEL_2_TILE_SIZE};
            DrawTexturePro(
                mFallTileset,
                groundFillSource,
                destination,
                {0.0f, 0.0f},
                0.0f,
                WHITE);
        }
    }

    const Rectangle topLeftShore = {448.0f, 0.0f, 32.0f, 32.0f};
    const Rectangle topShore = {480.0f, 0.0f, 32.0f, 32.0f};
    const Rectangle topRightShore = {512.0f, 0.0f, 32.0f, 32.0f};
    const Rectangle leftShore = {448.0f, 32.0f, 32.0f, 32.0f};
    const Rectangle rightShore = {512.0f, 32.0f, 32.0f, 32.0f};
    const Rectangle bottomLeftShore = {448.0f, 64.0f, 32.0f, 32.0f};
    const Rectangle bottomShore = {480.0f, 64.0f, 32.0f, 32.0f};
    const Rectangle bottomRightShore = {512.0f, 64.0f, 32.0f, 32.0f};

    for (int column = 2; column <= 16; column++)
    {
        const Rectangle topSource =
            column == 2 ? topLeftShore :
            column == 16 ? topRightShore :
            topShore;
        const Vector2 topPosition = getTileTopLeft(2, column);
        const Rectangle topDestination = {
            topPosition.x,
            topPosition.y,
            LEVEL_2_TILE_SIZE,
            LEVEL_2_TILE_SIZE};
        DrawTexturePro(
            mFallTileset,
            topSource,
            topDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);

        const Rectangle bottomSource =
            column == 2 ? bottomLeftShore :
            column == 16 ? bottomRightShore :
            bottomShore;
        const Vector2 bottomPosition = getTileTopLeft(10, column);
        const Rectangle bottomDestination = {
            bottomPosition.x,
            bottomPosition.y,
            LEVEL_2_TILE_SIZE,
            LEVEL_2_TILE_SIZE};
        DrawTexturePro(
            mFallTileset,
            bottomSource,
            bottomDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }

    for (int row = 3; row <= 9; row++)
    {
        const Vector2 leftPosition = getTileTopLeft(row, 2);
        const Rectangle leftDestination = {
            leftPosition.x,
            leftPosition.y,
            LEVEL_2_TILE_SIZE,
            LEVEL_2_TILE_SIZE};
        DrawTexturePro(
            mFallTileset,
            leftShore,
            leftDestination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);

        const Vector2 rightPosition = getTileTopLeft(row, 16);
        const Rectangle rightDestination = {
            rightPosition.x,
            rightPosition.y,
            LEVEL_2_TILE_SIZE,
            LEVEL_2_TILE_SIZE};
        DrawTexturePro(
            mFallTileset,
            rightShore,
            rightDestination,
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

    // Match the atlas grid to the source image's 32-pixel cells
    mGameState.map = new Map(
        LEVEL_2_MAP_COLUMNS,
        LEVEL_2_MAP_ROWS,
        mWaterData,
        "assets/Tilesets/Fall TIleset.png",
        LEVEL_2_TILE_SIZE,
        26,
        14,
        mOrigin);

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

    // The map's nonzero water cells block the player from leaving the island
    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        nullptr,
        0);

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

// Draw water and island ground before drawing the player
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
    renderIslandFloorLayers();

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
    }
    else if (hasPlayer)
    {
        mGameState.player->render();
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
