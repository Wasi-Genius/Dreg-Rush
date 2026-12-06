#include "Level1.h"

Level1::Level1() : Scene{{0.0f, 0.0f}, "#000000"} {}

Level1::Level1(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

static int getFrameCount(const Texture2D &texture)
{
    // Each boss animation frame is square, so the sheet width gives the frame count
    if (texture.height <= 0 || texture.width <= 0)
        return 0;
    return texture.width / texture.height;
}

Level1::~Level1()
{
    shutdown();
}

void Level1::setTile(
    unsigned int *layerData,
    int row,
    int column,
    unsigned int tileID)
{
    // Reject invalid coordinates before converting the tile position to a flat array index
    if (row < 0 || row >= LEVEL_1_MAP_ROWS ||
        column < 0 || column >= LEVEL_1_MAP_COLUMNS)
    {
        return;
    }

    layerData[row * LEVEL_1_MAP_COLUMNS + column] = tileID;
}

Vector2 Level1::getTileCenter(float row, float column) const
{
    // Convert tile coordinates, including fractional ones, into world-space positions
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_1_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_1_TILE_SIZE};
}

// Uses "TX Tileset Grass.png" (256x256 px, 32x32 px per tile -> 8 columns x 8 rows)
// Atlas ID formula: tileID = atlasRow * 8 + atlasCol + 1
void Level1::buildGrassData()
{
    const unsigned int grassChoices[] = {
        1, 1, 1, 2, 3, 4, 9, 10, 11, 12, 17, 18, 19, 25, 26, 27, 28, 5, 14, 21, 31};
    const int grassChoiceCount =
        static_cast<int>(sizeof(grassChoices) / sizeof(grassChoices[0]));

    // Repeat the selected atlas pattern across the whole grass layer
    for (int row = 0; row < LEVEL_1_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_1_MAP_COLUMNS; column++)
        {
            const int patternIndex =
                (row * LEVEL_1_MAP_COLUMNS + column) % grassChoiceCount;
            setTile(mGrassData, row, column, grassChoices[patternIndex]);
        }
    }

    setTile(mGrassData, 11, 8, 35);
    setTile(mGrassData, 11, 9, 33);
    setTile(mGrassData, 11, 10, 36);

    setTile(mGrassData, 12, 8, 43);
    setTile(mGrassData, 12, 9, 41);
    setTile(mGrassData, 12, 10, 44);
}

// Uses "TX Tileset Stone Ground.png" (256x256 px, 32x32 px per tile -> 8 columns x 8 rows)
void Level1::buildFloorData()
{
    // Empty cells stay transparent so the grass layer remains visible outside the arena floor
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mFloorData[i] = 0;

    for (int row = 3; row <= 10; row++)
    {
        for (int column = 2; column <= 16; column++)
        {
            setTile(mFloorData, row, column, 10);
        }
    }
}

void Level1::buildDaisData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mDaisData[i] = 0;

    const int topRow = 4;
    const int bottomRow = 8;
    const int leftColumn = 6;
    const int rightColumn = 12;

    // Choose a matching atlas tile for each corner, edge, and interior cell
    for (int row = topRow; row <= bottomRow; row++)
    {
        for (int column = leftColumn; column <= rightColumn; column++)
        {
            unsigned int tileID = 10; // Interior fill

            if (row == topRow && column == leftColumn)
                tileID = 1; // Top-left corner
            else if (row == topRow && column == rightColumn)
                tileID = 3; // Top-right corner
            else if (row == bottomRow && column == leftColumn)
                tileID = 17; // Bottom-left corner
            else if (row == bottomRow && column == rightColumn)
                tileID = 19; // Bottom-right corner
            else if (row == topRow)
                tileID = 2; // Top edge
            else if (row == bottomRow)
                tileID = 18; // Bottom edge
            else if (column == leftColumn)
                tileID = 9; // Left edge
            else if (column == rightColumn)
                tileID = 11; // Right edge

            setTile(mDaisData, row, column, tileID);
        }
    }
}

// Nonzero wall tiles also block the protagonist during collision checks
void Level1::buildWallData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mWallData[i] = 0;

    // Build the north wall with its repeated tile pattern
    setTile(mWallData, 1, 1, 21);
    setTile(mWallData, 2, 1, 37);
    setTile(mWallData, 1, 17, 25);
    setTile(mWallData, 2, 17, 41);

    for (int column = 2; column <= 16; column++)
    {
        if (column == 2)
        {
            setTile(mWallData, 1, column, 22);
            setTile(mWallData, 2, column, 38);
        }
        else if (column == 16)
        {
            setTile(mWallData, 1, column, 24);
            setTile(mWallData, 2, column, 40);
        }
        else if (column == 5 || column == 9 || column == 13)
        {
            setTile(mWallData, 1, column, 103);
            setTile(mWallData, 2, column, 119);
        }
        else
        {
            setTile(mWallData, 1, column, (column % 2 == 0) ? 23u : 24u);
            setTile(mWallData, 2, column, (column % 2 == 0) ? 39u : 40u);
        }
    }

    // Build the vertical side walls
    for (int row = 3; row <= 10; row++)
    {
        setTile(mWallData, row, 1, 53);
        setTile(mWallData, row, 17, 57);
    }

    // Leave the center cells open to form the south entrance
    setTile(mWallData, 11, 1, 69);
    setTile(mWallData, 11, 17, 73);
    for (int column = 2; column <= 16; column++)
    {
        if (column >= 8 && column <= 10)
            continue; // Open south gate
        setTile(mWallData, 11, column, (column % 2 == 0) ? 71u : 72u);
    }
}

void Level1::buildPropsData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mPropsData[i] = 0;

    // Place the central boss structure on the dais
    setTile(mPropsData, 5, 8, 140);
    setTile(mPropsData, 5, 9, 141);
    setTile(mPropsData, 5, 10, 142);

    setTile(mPropsData, 6, 8, 156);
    setTile(mPropsData, 6, 9, 157);
    setTile(mPropsData, 6, 10, 158);

    setTile(mPropsData, 7, 8, 172);
    setTile(mPropsData, 7, 9, 173);
    setTile(mPropsData, 7, 10, 174);

    // Add matching pillars and lantern bases along both sides of the arena
    setTile(mPropsData, 3, 3, 92);
    setTile(mPropsData, 4, 3, 108);
    setTile(mPropsData, 5, 3, 124);

    setTile(mPropsData, 3, 15, 92);
    setTile(mPropsData, 4, 15, 108);
    setTile(mPropsData, 5, 15, 124);

    setTile(mPropsData, 8, 3, 110);
    setTile(mPropsData, 9, 3, 126);

    setTile(mPropsData, 8, 15, 110);
    setTile(mPropsData, 9, 15, 126);

    setTile(mPropsData, 9, 7, 63);
    setTile(mPropsData, 10, 7, 79);

    setTile(mPropsData, 9, 11, 63);
    setTile(mPropsData, 10, 11, 79);

    setTile(mPropsData, 9, 4, 250);
    setTile(mPropsData, 10, 3, 243);
    setTile(mPropsData, 9, 14, 248);
    setTile(mPropsData, 10, 15, 245);
}

void Level1::buildPlantData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mPlantData[i] = 0;

    // Keep plants around the arena edges so the combat area stays clear
    setTile(mPlantData, 0, 0, 108);
    setTile(mPlantData, 0, 4, 100);
    setTile(mPlantData, 0, 14, 102);
    setTile(mPlantData, 0, 18, 108);

    setTile(mPlantData, 4, 0, 102);
    setTile(mPlantData, 9, 0, 100);
    setTile(mPlantData, 4, 18, 102);
    setTile(mPlantData, 9, 18, 98);

    setTile(mPlantData, 12, 2, 100);
    setTile(mPlantData, 12, 6, 98);
    setTile(mPlantData, 12, 12, 102);
    setTile(mPlantData, 12, 16, 108);

    setTile(mPlantData, 0, 7, 194);
    setTile(mPlantData, 0, 11, 196);
    setTile(mPlantData, 11, 4, 193);
    setTile(mPlantData, 11, 14, 195);
}

void Level1::initProtagonist()
{
    // All protagonist sprite sheets are 768x80 px: 1 row of 8 frames (96x80 px each)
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

    // Align the collider with the protagonist's feet for top-down depth
    mGameState.player->setColliderDimensions({30.0f, 24.0f});
    mGameState.player->setColliderOffset({0.0f, 22.0f});
    mGameState.player->setSpeed(285);

    mGameState.player->setDirectionalRunAnimations(
        runPaths, sheetDimensions, eightFrames, 14);
    mGameState.player->setDirectionalIdleAnimations(
        idlePaths, sheetDimensions, eightFrames, 8);
    mGameState.player->setDirectionalAttackAnimations(
        attackPaths, sheetDimensions, eightFrames, 30);

    mGameState.player->setPosition(getTileCenter(9.4f, 9.0f));
    mGameState.player->setDirection(UP);
}

void Level1::initObstacles()
{
    // Match invisible collision boxes to the solid bases of the arena decorations
    mObstacles[0].setPosition(getTileCenter(5.0f, 3.0f));
    mObstacles[0].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[1].setPosition(getTileCenter(5.0f, 15.0f));
    mObstacles[1].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[2].setPosition(getTileCenter(9.0f, 3.0f));
    mObstacles[2].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[3].setPosition(getTileCenter(9.0f, 15.0f));
    mObstacles[3].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[4].setPosition(getTileCenter(10.0f, 7.0f));
    mObstacles[4].setColliderDimensions({36.0f, 32.0f});

    mObstacles[5].setPosition(getTileCenter(10.0f, 11.0f));
    mObstacles[5].setColliderDimensions({36.0f, 32.0f});

    mObstacles[6].setPosition(getTileCenter(11.1f, 9.0f));
    mObstacles[6].setColliderDimensions({3.0f * LEVEL_1_TILE_SIZE, 36.0f});

    // Reserve the last slot for the boss collider that moves during the fight
    mObstacles[7].setColliderDimensions({58.0f, 48.0f});
    mObstacles[7].deactivate();
}

void Level1::initialise()
{
    // Build tile data before creating maps that use those arrays
    buildGrassData();
    buildFloorData();
    buildDaisData();
    buildWallData();
    buildPropsData();
    buildPlantData();

    // Create each visual layer separately so they can be drawn in depth order
    mGrassMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mGrassData,
        "assets/Tilesets/Grassy Unity Tileset/TX Tileset Grass.png",
        LEVEL_1_TILE_SIZE,
        8,
        8,
        mOrigin);

    // Keep the floor map in scene state for world bounds and tile placement
    mGameState.map = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mFloorData,
        "assets/Tilesets/Grassy Unity Tileset/TX Tileset Stone Ground.png",
        LEVEL_1_TILE_SIZE,
        8,
        8,
        mOrigin);

    mDaisMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mDaisData,
        "assets/Tilesets/Grassy Unity Tileset/TX Tileset Stone Ground.png",
        LEVEL_1_TILE_SIZE,
        8,
        8,
        mOrigin);

    // Use the wall layer for solid tile checks during movement
    mWallMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mWallData,
        "assets/Tilesets/Grassy Unity Tileset/TX Tileset Wall.png",
        LEVEL_1_TILE_SIZE,
        16,
        16,
        mOrigin);

    mPropsMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mPropsData,
        "assets/Tilesets/Grassy Unity Tileset/TX Props.png",
        LEVEL_1_TILE_SIZE,
        16,
        16,
        mOrigin);

    mPlantMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mPlantData,
        "assets/Tilesets/Grassy Unity Tileset/TX Plant.png",
        LEVEL_1_TILE_SIZE,
        16,
        16,
        mOrigin);

    initObstacles();
    initProtagonist();
    initBoss();

    // Load the sound effects, health bar, and dodge shader used by this arena
    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Boss 1 Footstep.wav");
    mFootstepTimer = 0.0f;
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");

    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 1.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

void Level1::update(float deltaTime)
{
    // Advance streamed music on every fixed scene update
    UpdateMusicStream(mGameState.bgm);

    if (mGameState.player == nullptr)
        return;

    // Keep the boss collider aligned unless the boss is defeated or the player is dodging
    const bool bossCanBlockPlayer =
        mBoss != nullptr &&
        !mBossDefeated &&
        mBoss->isActive() &&
        !mGameState.player->isDodging();

    if (bossCanBlockPlayer)
    {
        mObstacles[7].activate();
        mObstacles[7].setPosition(mBoss->getPosition());
        mObstacles[7].setColliderDimensions(mBoss->getColliderDimensions());
    }
    else
    {
        mObstacles[7].deactivate();
    }

    // Resolve player movement against wall tiles, props, and the active boss collider
    mGameState.player->update(
        deltaTime,
        mWallMap,
        mObstacles,
        LEVEL_1_OBSTACLE_COUNT);

    // Play queued entity sounds here so the scene owns audio playback
    if (mGameState.player->consumeAttackSoundPending())
        PlaySound(mAttackSound);

    if (mGameState.player->consumeDodgeSoundPending())
        PlaySound(mDodgeSound);

    if (mGameState.player->consumeLoseHealthSoundPending())
        PlaySound(mLoseHealthSound);

    // Time footsteps independently from animation frames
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
}

void Level1::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
    const int isDodging = (hasPlayer && mGameState.player->isDodging()) ? 1 : 0;

    // Send dash state to the shader before drawing the arena pass
    if (mDodgeShader.isLoaded())
    {
        mDodgeShader.setInt("isDodging", isDodging);
        if (hasPlayer)
        {
            mDodgeShader.setVector2("dodgeOrigin", mGameState.player->getDodgeOrigin());
            mDodgeShader.setVector2("dodgeDirection", mGameState.player->getDodgeDirection());
            mDodgeShader.setFloat("dodgeProgress", mGameState.player->getDodgeProgress());
        }

        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
    }

    // Draw the world from ground to foreground before rendering the player
    mGrassMap->render();
    mGameState.map->render();
    mDaisMap->render();
    mWallMap->render();
    mPropsMap->render();
    mPlantMap->render();

    renderBoss();

    if (mDodgeShader.isLoaded())
    {
        mDodgeShader.end();

        // Draw the protagonist in its own shader pass for the dash trail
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

void Level1::renderHUD()
{

    if (mGameState.player == nullptr || mPlayerHealthBar.id == 0)
        return;

    // Setting health bar scale and locationn 
    const float displayScale = 2.0f;
    const float frameSourceWidth = 50.0f;
    const float fillSourceX = 50.0f;
    const float fillSourceTop = 70.0f;
    const float fillFullWidth = 11.0f;
    const float fillFullHeight = 51.0f;
    const float tubeOffsetX = 27.0f;

    // Clamp the ratio before using it to crop the health-bar texture
    float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();

    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float screenX = 14.0f;
    const float screenY = 14.0f;

    // Crop player health bar from the top so the health fill shrinks upward from the bottom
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

void Level1::initBoss()
{
    // Load directional sheets so the boss animation can match its facing
    const char *idlePaths[4] = {
        "assets/Teal Rock Boss/Idle Sprites/Left.png",
        "assets/Teal Rock Boss/Idle Sprites/Back.png",
        "assets/Teal Rock Boss/Idle Sprites/Right.png",
        "assets/Teal Rock Boss/Idle Sprites/Front.png"};
    const char *walkPaths[4] = {
        "assets/Teal Rock Boss/Walk Sprites/Left.png",
        "assets/Teal Rock Boss/Walk Sprites/Back.png",
        "assets/Teal Rock Boss/Walk Sprites/Right.png",
        "assets/Teal Rock Boss/Walk Sprites/Front.png"};
    const char *stompPaths[4] = {
        "assets/Teal Rock Boss/Stomp Sprites/Left.png",
        "assets/Teal Rock Boss/Stomp Sprites/Back.png",
        "assets/Teal Rock Boss/Stomp Sprites/Right.png",
        "assets/Teal Rock Boss/Stomp Sprites/Front.png"};
    const char *swipePaths[4] = {
        "assets/Teal Rock Boss/Swipe Sprites/Left.png",
        "assets/Teal Rock Boss/Swipe Sprites/Back.png",
        "assets/Teal Rock Boss/Swipe Sprites/Right.png",
        "assets/Teal Rock Boss/Swipe Sprites/Front.png"};

    for (int direction = 0; direction < 4; direction++)
    {
        mBossIdleTextures[direction] = LoadTexture(idlePaths[direction]);
        mBossWalkTextures[direction] = LoadTexture(walkPaths[direction]);
        mBossStompTextures[direction] = LoadTexture(stompPaths[direction]);
        mBossSwipeTextures[direction] = LoadTexture(swipePaths[direction]);
    }

    // Load the boss HUD and sounds after its animation sheets
    mBossHealthBar = LoadTexture("assets/Health Bars/Boss 1.png");
    mBossAttackSound = LoadSound("assets/Audio/Boss 1 Attack.wav");
    mBossFootstepSound = LoadSound("assets/Audio/Boss 1 Footstep.wav");

    mBoss = new Entity();
    mBoss->setSpeed(360);
    mBoss->setScale({128.0f, 128.0f});
    mBoss->setColliderDimensions({58.0f, 48.0f});
    mBoss->setPosition(getTileCenter(5.0f, 9.0f));
    mBoss->setDirection(DOWN);

    // Reset combat timers and hit flags whenever the scene is initialized
    mBossHealth = BOSS_MAX_HEALTH;
    mBossAttackTimer = 0.0f;
    mBossAttackCooldown = 0.0f;
    mBossFootstepTimer = 0.0f;
    mBossAnimationTime = 0.0f;
    mBossAnimationFrame = 0;
    mBossAnimation = BOSS_IDLE;
    mBossAttackHitApplied = false;
    mBossPlayerHitApplied = false;
    mBossDefeated = false;
}

void Level1::updateBoss(float deltaTime)
{
    if (mBoss == nullptr || mBossDefeated)
        return;

    // Let each active slash damage the boss once, then wait for the next slash window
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

        // Compare the player hitbox with the boss collider using axis-aligned bounds

        const bool attackOverlapsBoss =
            playerAttack.x < bossBounds.x + bossBounds.width &&
            playerAttack.x + playerAttack.width > bossBounds.x &&
            playerAttack.y < bossBounds.y + bossBounds.height &&
            playerAttack.y + playerAttack.height > bossBounds.y;

        if (attackOverlapsBoss)
        {
            // Clamp boss health and advance immediately when the final hit lands
            mBossHealth -= PLAYER_HIT_DAMAGE;
            if (mBossHealth < 0.0f)
                mBossHealth = 0.0f;
            mBossPlayerHitApplied = true;

            if (mBossHealth == 0.0f)
            {
                mBossDefeated = true;
                mBoss->deactivate();
                mGameState.nextSceneID = LEVEL_2;
                return;
            }
        }
    }

    // Switch between boss swipe or boss stomp 
    const bool bossIsAttacking =
        mBossAnimation == BOSS_STOMP || mBossAnimation == BOSS_SWIPE;

    if (bossIsAttacking)
    {
        // Keep the boss stationary while the attack animation controls its hit timing
        mBossAttackTimer += deltaTime;
        updateBossAnimation(deltaTime, false);

        const int attackFrameCount = getFrameCount(getBossAnimationTexture());
        if (attackFrameCount <= 0)
        {
            setBossAnimation(BOSS_IDLE);
            mBossAttackTimer = 0.0f;
            mBossAttackCooldown = 0.25f;
            return;
        }

        // Convert the sprite-sheet frame count into the full attack duration
        const float attackDuration = attackFrameCount / BOSS_ANIMATION_FPS;

        // Apply damage once near the middle of the attack animation
        if (!mBossAttackHitApplied &&
            mBossAttackTimer >= attackDuration * 0.55f)
        {
            mBossAttackHitApplied = true;
            if (bossAttackHitsPlayer())
            {
                const float damage = mBossAnimation == BOSS_STOMP ? BOSS_STOMP_DAMAGE : BOSS_SWIPE_DAMAGE;
                if (mGameState.player->takeDamage(damage))
                    mGameState.nextSceneID = LOSE_SCREEN;
            }
        }

        // Return to idle and start recovery after the attack animation finishes
        if (mBossAttackTimer >= attackDuration)
        {
            setBossAnimation(BOSS_IDLE);
            mBossAttackTimer = 0.0f;
            mBossAttackHitApplied = false;
            mBossAttackCooldown = 0.45f;
        }
        return;
    }

    // Let player pass through the boss during the player's dodge
    Entity *playerBlocker = mGameState.player->isDodging() ? nullptr : mGameState.player;

    // Pursuit movement here so Level 1 owns Boss 1 behavior

    const Vector2 bossPosition = mBoss->getPosition();

    const Vector2 playerPosition = mGameState.player->getPosition();

    const Vector2 difference = {
        playerPosition.x - bossPosition.x,
        playerPosition.y - bossPosition.y};

    const float distance = GetLength(difference);
    if (distance > 0.0f)
    {
        mBoss->setMovement({difference.x / distance,
                            difference.y / distance});
        faceBossTowardPlayer();
    }

    else
    {
        mBoss->setMovement({0.0f, 0.0f});
    }

    // Reuse Entity collision and movement while Level 1 decides the boss direction
    mBoss->update(
        deltaTime,
        mWallMap,
        mObstacles,
        LEVEL_1_OBSTACLE_COUNT - 1,
        playerBlocker);

    // Play footsteps only while collision-resolved velocity shows real movement
    if (GetLength(mBoss->getVelocity()) > 1.0f)
    {
        mBossFootstepTimer -= deltaTime;
        if (mBossFootstepTimer <= 0.0f)
        {
            PlaySound(mBossFootstepSound);
            mBossFootstepTimer = 0.4f;
        }
    }
    else
    {
        mBossFootstepTimer = 0.0f;
    }

    // Count down recovery before checking whether the player is close enough to attack
    if (mBossAttackCooldown > 0.0f)
        mBossAttackCooldown -= deltaTime;
    if (mBossAttackCooldown <= 0.0f &&
        Vector2Distance(mBoss->getPosition(), mGameState.player->getPosition()) < BOSS_ATTACK_TRIGGER_DISTANCE)
    {
        // Choose a stomp or swipe and stop pursuit for the attack animation
        const int attackChoice = GetRandomValue(0, 1);
        faceBossTowardPlayer();
        mBoss->setMovement({0.0f, 0.0f});
        mBoss->setVelocity({0.0f, 0.0f});
        mBossAttackTimer = 0.0f;
        mBossAttackHitApplied = false;
        setBossAnimation(attackChoice == 0 ? BOSS_STOMP : BOSS_SWIPE);
        PlaySound(mBossAttackSound);
        return;
    }

    // Match the looping movement animation to the boss's current movement vector
    const BossAnimation movementAnimation =
        GetLength(mBoss->getMovement()) > 0.0f ? BOSS_WALK : BOSS_IDLE;

    setBossAnimation(movementAnimation);
    updateBossAnimation(deltaTime, true);
}

Texture2D Level1::getBossAnimationTexture() const
{
    // Use the animation state and facing direction to select the correct sprite sheet
    const int direction = static_cast<int>(mBoss->getDirection());
    switch (mBossAnimation)
    {
    case BOSS_WALK:
        return mBossWalkTextures[direction];
    case BOSS_STOMP:
        return mBossStompTextures[direction];
    case BOSS_SWIPE:
        return mBossSwipeTextures[direction];
    case BOSS_IDLE:
    default:
        return mBossIdleTextures[direction];
    }
}

void Level1::setBossAnimation(BossAnimation animation)
{
    if (mBossAnimation == animation)
        return;

    // Restart frame timing when switching to a new animation
    mBossAnimation = animation;
    mBossAnimationFrame = 0;
    mBossAnimationTime = 0.0f;
}

void Level1::updateBossAnimation(float deltaTime, bool loops)
{
    const int frameCount = getFrameCount(getBossAnimationTexture());
    if (frameCount <= 0)
        return;

    // Advance by elapsed time and either loop or hold on the final frame
    const float frameDuration = 1.0f / BOSS_ANIMATION_FPS;
    mBossAnimationTime += deltaTime;

    while (mBossAnimationTime >= frameDuration)
    {
        mBossAnimationTime -= frameDuration;
        if (mBossAnimationFrame + 1 < frameCount)
            mBossAnimationFrame++;
        else if (loops)
            mBossAnimationFrame = 0;
        else
            break;
    }
}

void Level1::faceBossTowardPlayer()
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getPosition();
    const float differenceX = playerPosition.x - bossPosition.x;
    const float differenceY = playerPosition.y - bossPosition.y;

    // Face along the dominant axis because the boss has four directional sheets
    if (fabs(differenceX) > fabs(differenceY))
        mBoss->setDirection(differenceX < 0.0f ? LEFT : RIGHT);
    else
        mBoss->setDirection(differenceY < 0.0f ? UP : DOWN);
}

bool Level1::bossAttackHitsPlayer() const
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getColliderPosition();
    const Vector2 playerCollider = mGameState.player->getColliderDimensions();
    const float playerHalfW = playerCollider.x * 0.5f;
    const float playerHalfH = playerCollider.y * 0.5f;

    // Stomp uses a radius while swipe checks reach in the direction the boss faces
    if (mBossAnimation == BOSS_STOMP)
        return Vector2Distance(bossPosition, playerPosition) <= (68.0f + playerHalfW);

    const float differenceX = playerPosition.x - bossPosition.x;
    const float differenceY = playerPosition.y - bossPosition.y;
    const float forwardReach = 88.0f;
    const float sideHalfWidth = 42.0f;

    switch (mBoss->getDirection())
    {
    case LEFT:
        return differenceX < 0.0f &&
               fabs(differenceX) <= (forwardReach + playerHalfW) &&
               fabs(differenceY) <= (sideHalfWidth + playerHalfH);
    case RIGHT:
        return differenceX > 0.0f &&
               fabs(differenceX) <= (forwardReach + playerHalfW) &&
               fabs(differenceY) <= (sideHalfWidth + playerHalfH);
    case UP:
        return differenceY < 0.0f &&
               fabs(differenceY) <= (forwardReach + playerHalfH) &&
               fabs(differenceX) <= (sideHalfWidth + playerHalfW);
    case DOWN:
    default:
        return differenceY > 0.0f &&
               fabs(differenceY) <= (forwardReach + playerHalfH) &&
               fabs(differenceX) <= (sideHalfWidth + playerHalfW);
    }
}

void Level1::renderBoss()
{
    if (mBoss == nullptr || mBossDefeated || !mBoss->isActive())
        return;

    const Texture2D texture = getBossAnimationTexture();
    const int frameCount = getFrameCount(texture);
    if (frameCount <= 0)
        return;
    if (mBossAnimationFrame >= frameCount)
        mBossAnimationFrame = frameCount - 1;

    // Select one frame from the directional animation sheet and center it on the boss
    const Rectangle source =
        getUVRectangle(&texture, mBossAnimationFrame, 1, frameCount);
    const Vector2 position = mBoss->getPosition();
    const Vector2 scale = mBoss->getScale();
    const Rectangle destination = {
        position.x - scale.x / 2.0f,
        position.y - scale.y / 2.0f,
        scale.x,
        scale.y};
    DrawTexturePro(
        texture,
        source,
        destination,
        {0.0f, 0.0f},
        0.0f,
        WHITE);
}

void Level1::renderBossHealthBar()
{
    if (mBossDefeated || mBossHealthBar.id == 0)
        return;

    const float displayScale = 2.0f;
    const float frameSourceHeight = 44.0f;
    const float displayWidth = mBossHealthBar.width * displayScale;
    const float displayHeight = frameSourceHeight * displayScale;
    const float screenX = mOrigin.x - displayWidth / 2.0f;
    const float screenY = 2.0f * mOrigin.y - displayHeight - 18.0f;

    const float fillSourceX = 32.0f;
    const float fillSourceY = 48.0f;
    const float fillFullWidth = 82.0f;
    const float fillHeight = 14.0f;
    const float fillDestinationOffsetY = 16.0f;

    // Keep the cropped fill inside the bar even if health reaches its limits
    float healthRatio = mBossHealth / BOSS_MAX_HEALTH;
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    // Draw the fill first so the health-bar frame covers its edges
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
        static_cast<float>(mBossHealthBar.width),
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
        "Teal Minotaur",
        static_cast<int>(frameDestination.x),
        static_cast<int>(frameDestination.y - 15.0f),
        24,
        WHITE);
}

void Level1::shutdown()
{
    // Release GPU shader resources before the scene is destroyed
    mDodgeShader.unload();

    // Delete boss-owned entity and animation resources
    delete mBoss;
    mBoss = nullptr;

    for (int direction = 0; direction < 4; direction++)
    {
        UnloadTexture(mBossIdleTextures[direction]);
        mBossIdleTextures[direction] = {};
        UnloadTexture(mBossWalkTextures[direction]);
        mBossWalkTextures[direction] = {};
        UnloadTexture(mBossStompTextures[direction]);
        mBossStompTextures[direction] = {};
        UnloadTexture(mBossSwipeTextures[direction]);
        mBossSwipeTextures[direction] = {};
    }

    UnloadTexture(mBossHealthBar);
    mBossHealthBar = {};
    UnloadSound(mBossAttackSound);
    mBossAttackSound = {};
    UnloadSound(mBossFootstepSound);
    mBossFootstepSound = {};

    // Delete player and map objects owned by this scene
    delete mGameState.player;
    mGameState.player = nullptr;

    delete mPlantMap;
    mPlantMap = nullptr;

    delete mPropsMap;
    mPropsMap = nullptr;

    delete mWallMap;
    mWallMap = nullptr;

    delete mDaisMap;
    mDaisMap = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;

    delete mGrassMap;
    mGrassMap = nullptr;

    // Release remaining player audio, HUD, and music resources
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