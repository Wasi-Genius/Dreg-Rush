#include "Level1.h"

// Use scene defaults when no origin or background color is supplied
Level1::Level1() : Scene{{0.0f, 0.0f}, "#000000"} {}

// Pass the supplied origin and background color into the base Scene class
Level1::Level1(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

// Added: count the square animation frames laid out in one row of a sprite sheet.
// Returns 0 for an unloaded texture so callers can skip drawing safely.
static int getFrameCount(const Texture2D &texture)
{
    if (texture.height <= 0 || texture.width <= 0)
        return 0;
    return texture.width / texture.height;
}

// Release resources when the Level1 object is destroyed
Level1::~Level1()
{
    shutdown();
}

// Convert a 2D (row, column) grid position into a 1D row-major array index and store a 1-based atlas tile ID (0 leaves the cell empty/transparent)
void Level1::setTile(
    unsigned int *layerData,
    int row,
    int column,
    unsigned int tileID)
{
    if (row < 0 || row >= LEVEL_1_MAP_ROWS ||
        column < 0 || column >= LEVEL_1_MAP_COLUMNS)
    {
        return;
    }

    layerData[row * LEVEL_1_MAP_COLUMNS + column] = tileID;
}

// Convert a (row, column) tile coordinate into world-space center coordinates using the floor map's top-left boundary so entities align cleanly with tiles
Vector2 Level1::getTileCenter(float row, float column) const
{
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_1_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_1_TILE_SIZE};
}

// Layer 1: Fill the entire background with grass, flowers, and a south stone path
// Uses "TX Tileset Grass.png" (256x256 px, 32x32 px per tile -> 8 columns x 8 rows)
// Atlas ID formula: tileID = atlasRow * 8 + atlasCol + 1
void Level1::buildGrassData()
{
    // Pure grass, tufted grass, and subtle wildflower tiles from rows 0..3 (IDs 1..32)
    const unsigned int grassChoices[] = {
        1, 1, 1, 2, 3, 4, 9, 10, 11, 12, 17, 18, 19, 25, 26, 27, 28, 5, 14, 21, 31};
    const int grassChoiceCount =
        static_cast<int>(sizeof(grassChoices) / sizeof(grassChoices[0]));

    for (int row = 0; row < LEVEL_1_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_1_MAP_COLUMNS; column++)
        {
            // Pseudo-random pattern based on (row, column) so the grass looks organic rather than repeating a rigid diagonal stripe
            const int patternHash =
                (row * 37 + column * 17 + row * column * 7) % grassChoiceCount;
            setTile(mGrassData, row, column, grassChoices[patternHash]);
        }
    }

    // Place a 3-tile-wide cobblestone approach path leading up to the south gate
    // (columns 8..10, rows 11..12) using the grass/stone paver tiles (33..44)
    setTile(mGrassData, 11, 8, 35);
    setTile(mGrassData, 11, 9, 33);
    setTile(mGrassData, 11, 10, 36);

    setTile(mGrassData, 12, 8, 43);
    setTile(mGrassData, 12, 9, 41);
    setTile(mGrassData, 12, 10, 44);
}

// Layer 2: Fill the walkable arena courtyard floor with seamless stone.
// Uses "TX Tileset Stone Ground.png" (256x256 px, 32x32 px per tile -> 8 columns x 8 rows)
void Level1::buildFloorData()
{
    // Start with all cells empty (0) so outer grass shows outside the arena walls
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mFloorData[i] = 0;

    // Fill only the courtyard interior (rows 3..10, columns 2..16)
    // Tile 10 (atlas row 1, col 1) is the seamless flat stone interior tile
    for (int row = 3; row <= 10; row++)
    {
        for (int column = 2; column <= 16; column++)
        {
            setTile(mFloorData, row, column, 10);
        }
    }
}

// Layer 3: Place a raised 7x5 stone battle dais in the center of the arena.
// Uses "TX Tileset Stone Ground.png" (8x8 atlas)
void Level1::buildDaisData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mDaisData[i] = 0;

    // Center the dais on rows 4..8, columns 6..12 around (row 6, col 9)
    const int topRow = 4;
    const int bottomRow = 8;
    const int leftColumn = 6;
    const int rightColumn = 12;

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

// Layer 4: Enclose the arena with top-down stone walls
// Uses "TX Tileset Wall.png" (512x512 px, 32x32 px per tile -> 16 columns x 16 rows).
// Because mWallMap is passed as the collision map to Entity::update, any nonzero tile here also acts as a solid wall barrier for the protagonist.
void Level1::buildWallData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mWallData[i] = 0;

    // North-west and north-east 2-tile-tall wall corners
    setTile(mWallData, 1, 1, 21);
    setTile(mWallData, 2, 1, 37);
    setTile(mWallData, 1, 17, 25);
    setTile(mWallData, 2, 17, 41);

    // North brick wall spanning columns 2..16 across rows 1..2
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
            // Place three evenly spaced grated wall alcoves along the north wall
            setTile(mWallData, 1, column, 103);
            setTile(mWallData, 2, column, 119);
        }
        else
        {
            // Alternate the two repeatable brick variants to avoid uniform seams
            setTile(mWallData, 1, column, (column % 2 == 0) ? 23u : 24u);
            setTile(mWallData, 2, column, (column % 2 == 0) ? 39u : 40u);
        }
    }

    // West and east vertical wall rims along the sides of the courtyard (rows 3..10)
    for (int row = 3; row <= 10; row++)
    {
        setTile(mWallData, row, 1, 53);
        setTile(mWallData, row, 17, 57);
    }

    // South wall rim along row 11, leaving columns 8..10 open as the arena entrance
    setTile(mWallData, 11, 1, 69);
    setTile(mWallData, 11, 17, 73);
    for (int column = 2; column <= 16; column++)
    {
        if (column >= 8 && column <= 10)
            continue; // Open south gate
        setTile(mWallData, 11, column, (column % 2 == 0) ? 71u : 72u);
    }
}

// Layer 5: Place props over the stone floor and dais.
// Uses "TX Props.png" (512x512 px, 32x32 px per tile -> 16 columns x 16 rows)
void Level1::buildPropsData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mPropsData[i] = 0;

    // Central 3x3 circular rune altar centered on (row 6, col 9)
    // Atlas block: cols 11..13 (0-based), rows 8..10 (0-based) -> IDs 140..174
    setTile(mPropsData, 5, 8, 140);
    setTile(mPropsData, 5, 9, 141);
    setTile(mPropsData, 5, 10, 142);

    setTile(mPropsData, 6, 8, 156);
    setTile(mPropsData, 6, 9, 157);
    setTile(mPropsData, 6, 10, 158);

    setTile(mPropsData, 7, 8, 172);
    setTile(mPropsData, 7, 9, 173);
    setTile(mPropsData, 7, 10, 174);

    // Two 3-tile-tall stone pillars in the back corners (columns 3 and 15)
    setTile(mPropsData, 3, 3, 92);
    setTile(mPropsData, 4, 3, 108);
    setTile(mPropsData, 5, 3, 124);

    setTile(mPropsData, 3, 15, 92);
    setTile(mPropsData, 4, 15, 108);
    setTile(mPropsData, 5, 15, 124);

    // Two broken 2-tile-tall ruined pillars in the front corners (columns 3 and 15)
    setTile(mPropsData, 8, 3, 110);
    setTile(mPropsData, 9, 3, 126);

    setTile(mPropsData, 8, 15, 110);
    setTile(mPropsData, 9, 15, 126);

    // Two 2-tile-tall stone lanterns flanking the inside of the south entrance
    setTile(mPropsData, 9, 7, 63);
    setTile(mPropsData, 10, 7, 79);

    setTile(mPropsData, 9, 11, 63);
    setTile(mPropsData, 10, 11, 79);

    // Small scattered stone rubble near the ruined front pillars
    setTile(mPropsData, 9, 4, 250);
    setTile(mPropsData, 10, 3, 243);
    setTile(mPropsData, 9, 14, 248);
    setTile(mPropsData, 10, 15, 245);
}

// Layer 6: Frame the outside of the arena with bushes and grass tufts
// Uses "TX Plant.png" (512x512 px, 32x32 px per tile -> 16 columns x 16 rows)
void Level1::buildPlantData()
{
    for (int i = 0; i < LEVEL_1_MAP_CELLS; i++)
        mPlantData[i] = 0;

    // Bushes (IDs 98, 100, 102, 108) along the outer grass border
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

    // Small decorative grass tufts (IDs 193..196)
    setTile(mPlantData, 0, 7, 194);
    setTile(mPlantData, 0, 11, 196);
    setTile(mPlantData, 11, 4, 193);
    setTile(mPlantData, 11, 14, 195);
}

// Configure the protagonist Entity with 4-way IDLE, RUN, and ATTACK 1 sprite sheets, top-down movement, foot-aligned collision, and fast-paced dodge settings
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
    mGameState.player->setEntityType(PLAYER);

    // Scale the protagonist frames down so the hero appears smaller on screen
    mGameState.player->setScale({144.0f, 120.0f});

    // Place the collision box over the protagonist's feet so hair/shoulders can overlap lower edges of walls and pillar tops naturally in top-down view
    mGameState.player->setColliderDimensions({30.0f, 24.0f});
    mGameState.player->setColliderOffset({0.0f, 22.0f});
    mGameState.player->setSpeed(285);

    mGameState.player->setDirectionalRunAnimations(
        runPaths, sheetDimensions, eightFrames, 14);
    mGameState.player->setDirectionalIdleAnimations(
        idlePaths, sheetDimensions, eightFrames, 8);
    mGameState.player->setDirectionalAttackAnimations(
        attackPaths, sheetDimensions, eightFrames, 30);

    // Spawn just inside the south arena entrance facing UP toward the central altar
    mGameState.player->setPosition(getTileCenter(9.4f, 9.0f));
    mGameState.player->setDirection(UP);
}

// Create invisible solid collision boxes at pillar bases, lanterns, and the south gate so the protagonist cannot walk through stone props or off the bottom of the screen
void Level1::initObstacles()
{
    // Back-left and back-right intact pillar bases (row 5, cols 3 and 15)
    mObstacles[0].setEntityType(BLOCK);
    mObstacles[0].setPosition(getTileCenter(5.0f, 3.0f));
    mObstacles[0].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[1].setEntityType(BLOCK);
    mObstacles[1].setPosition(getTileCenter(5.0f, 15.0f));
    mObstacles[1].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    // Front-left and front-right ruined pillar bases (row 9, cols 3 and 15)
    mObstacles[2].setEntityType(BLOCK);
    mObstacles[2].setPosition(getTileCenter(9.0f, 3.0f));
    mObstacles[2].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    mObstacles[3].setEntityType(BLOCK);
    mObstacles[3].setPosition(getTileCenter(9.0f, 15.0f));
    mObstacles[3].setColliderDimensions({44.0f, LEVEL_1_TILE_SIZE});

    // South gate stone lantern bases (row 10, cols 7 and 11)
    mObstacles[4].setEntityType(BLOCK);
    mObstacles[4].setPosition(getTileCenter(10.0f, 7.0f));
    mObstacles[4].setColliderDimensions({36.0f, 32.0f});

    mObstacles[5].setEntityType(BLOCK);
    mObstacles[5].setPosition(getTileCenter(10.0f, 11.0f));
    mObstacles[5].setColliderDimensions({36.0f, 32.0f});

    // Invisible barrier sealing the open south gate (row 11, cols 8..10) during combat
    mObstacles[6].setEntityType(BLOCK);
    mObstacles[6].setPosition(getTileCenter(11.1f, 9.0f));
    mObstacles[6].setColliderDimensions({3.0f * LEVEL_1_TILE_SIZE, 36.0f});

    mObstacles[7].setEntityType(BLOCK);
    mObstacles[7].setColliderDimensions({58.0f, 48.0f});
    mObstacles[7].deactivate();
}

// Load and prepare all resources owned by the first boss arena
void Level1::initialise()
{
    // Populate every layer's 1D tile array before constructing its Map object
    buildGrassData();
    buildFloorData();
    buildDaisData();
    buildWallData();
    buildPropsData();
    buildPlantData();

    // Grass & Stone Ground sheets are 256x256 with 32x32 tiles -> 8 columns x 8 rows
    mGrassMap = new Map(
        LEVEL_1_MAP_COLUMNS,
        LEVEL_1_MAP_ROWS,
        mGrassData,
        "assets/Tilesets/Grassy Unity Tileset/TX Tileset Grass.png",
        LEVEL_1_TILE_SIZE,
        8,
        8,
        mOrigin);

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

    // Wall, Props, and Plant sheets are 512x512 with 32x32 tiles -> 16 columns x 16 rows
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

    // Initialize solid prop/gate blockers and the protagonist
    initObstacles();
    initProtagonist();
    initBoss();

    // Load protagonist combat & movement sound effects owned by this scene
    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Protag Footstep.wav");
    mFootstepTimer = 0.0f;
    SetSoundVolume(mFootstepSound, 0.25f);
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    // Load the vertical health bar sprite (64x128 px image, top = full health)
    // Scale it up 2x in renderHUD so it shows at 128x256 on screen
    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");

    // Load the dodge shader
    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    // Load the level music
    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 1.mp3");
    // Set the music to half-volume
    SetMusicVolume(mGameState.bgm, 0.5f);
    // Start music immediately
    PlayMusicStream(mGameState.bgm);
    // Begin this scene without requesting a scene transition
    mGameState.nextSceneID = NO_SCENE;
}

// Update music, protagonist movement/actions, and arena collisions each fixed step
void Level1::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);

    if (mGameState.player == nullptr)
        return;

    // Pass mWallMap (solid walls) and mObstacles (pillars/lanterns/gate) as colliders

    // mGameState.map is the walkable floor so it is NOT passed for solid collision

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

    mGameState.player->update(
        deltaTime,
        nullptr,
        mWallMap,
        mObstacles,
        LEVEL_1_OBSTACLE_COUNT);

    // Play one-shot SFX when an attack or dodge started on input

    if (mGameState.player->consumeAttackSoundPending())
        PlaySound(mAttackSound);

    if (mGameState.player->consumeDodgeSoundPending())
        PlaySound(mDodgeSound);

    if (mGameState.player->consumeLoseHealthSoundPending())
        PlaySound(mLoseHealthSound);

    // Play paced footstep sounds only while actively running (not dodging or swinging)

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

// Draw every arena layer back-to-front, followed by the protagonist, using the dodge shader when the protagonist is dashing
void Level1::render()
{
    // Clear the screen to the scene's configured background color
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
    const int isDodging = (hasPlayer && mGameState.player->isDodging()) ? 1 : 0;

    if (mDodgeShader.isLoaded())
    {
        mDodgeShader.setInt("isDodging", isDodging);
        if (hasPlayer)
        {
            mDodgeShader.setVector2("dodgeOrigin", mGameState.player->getDodgeOrigin());
            mDodgeShader.setVector2("dodgeDirection", mGameState.player->getDodgeDirection());
            mDodgeShader.setFloat("dodgeProgress", mGameState.player->getDodgeProgress());
        }

        // Pass 1: Arena world layers (isPlayer = 0 -> expanding teal pulse)

        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
    }

    mGrassMap->render();      // 1. Grass & cobblestone entry path
    mGameState.map->render(); // 2. Stone courtyard floor
    mDaisMap->render();       // 3. Raised central stone battle platform
    mWallMap->render();       // 4. Enclosing brick & stone walls
    mPropsMap->render();      // 5. Rune altar, pillars, lanterns, and rubble
    mPlantMap->render();      // 6. Outer bushes and grass tufts

    // Draw the boss in the world pass so its position follows the arena camera
    renderBoss();

    if (mDodgeShader.isLoaded())
    {
        // End shader mode to flush the arena draw batch before switching isPlayer = 1
        mDodgeShader.end();

        if (hasPlayer)
        {
            // Pass 2: Protagonist (isPlayer = 1 -> smear + phase-shift)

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

// Draw the protagonist health bar in screen space (top-left corner of the window)
void Level1::renderHUD()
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

// Load Teal Rock's four-direction animation sheets and initialize the follower
void Level1::initBoss()
{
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

    // Load each direction in the same order used by the Direction enum
    for (int direction = 0; direction < 4; direction++)
    {
        mBossIdleTextures[direction] = LoadTexture(idlePaths[direction]);
        mBossWalkTextures[direction] = LoadTexture(walkPaths[direction]);
        mBossStompTextures[direction] = LoadTexture(stompPaths[direction]);
        mBossSwipeTextures[direction] = LoadTexture(swipePaths[direction]);
    }

    // Load the boss health frame and the requested attack and movement sounds
    mBossHealthBar = LoadTexture("assets/Health Bars/Boss 1.png");
    mBossAttackSound = LoadSound("assets/Audio/Boss 1 Attack.wav");
    mBossFootstepSound = LoadSound("assets/Audio/Boss 1 Footstep.wav");

    // Spawn Teal Rock in the middle of the arena with a top-down follower AI
    mBoss = new Entity();
    mBoss->setEntityType(NPC);
    mBoss->setAIType(FOLLOWER);
    mBoss->setAIState(FOLLOWING);
    // Give Teal Rock a higher movement speed so he reaches the player faster
    mBoss->setSpeed(360);
    mBoss->setScale({128.0f, 128.0f});
    mBoss->setColliderDimensions({58.0f, 48.0f});
    mBoss->setPosition(getTileCenter(5.0f, 9.0f));
    mBoss->setDirection(DOWN);

    // Reset boss combat state whenever this scene is initialized
    mBossHealth = BOSS_MAX_HEALTH;
    mBossAttackTimer = 0.0f;
    mBossAttackCooldown = 0.0f;
    mBossFootstepTimer = 0.0f;
    mBossAnimationTime = 0.0f;
    mBossAnimationFrame = 0;
    mBossAnimation = BOSS_IDLE;
    mBossRandomState = static_cast<unsigned int>(GetTime() * 1000.0);
    if (mBossRandomState == 0u)
        mBossRandomState = 1u;
    mBossAttackHitApplied = false;
    mBossPlayerHitApplied = false;
    mBossDefeated = false;
}

// Update player hits, follower movement, boss attacks, and paced footsteps
void Level1::updateBoss(float deltaTime)
{
    if (mBoss == nullptr || mBossDefeated)
        return;

    // Apply each player swing once while its active hit frames overlap the boss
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
            // Changed: the damage per player hit is now a named constant.
            mBossHealth -= PLAYER_HIT_DAMAGE;
            if (mBossHealth < 0.0f)
                mBossHealth = 0.0f;
            mBossPlayerHitApplied = true;

            if (mBossHealth == 0.0f)
            {
                mBossDefeated = true;
                mBoss->deactivate();
                // Continue to the second level after Teal Rock is defeated
                mGameState.nextSceneID = LEVEL_2;
                return;
            }
        }
    }

    // Pause follower movement while an attack animation is playing
    const bool bossIsAttacking =
        mBossAnimation == BOSS_STOMP || mBossAnimation == BOSS_SWIPE;
    if (bossIsAttacking)
    {
        mBossAttackTimer += deltaTime;
        updateBossAnimation(deltaTime, false);

        // Changed: the frame count comes from the shared helper.
        const int attackFrameCount = getFrameCount(getBossAnimationTexture());
        if (attackFrameCount <= 0)
        {
            LOG("Teal Rock attack sprite sheet could not be loaded");
            setBossAnimation(BOSS_IDLE);
            mBossAttackTimer = 0.0f;
            mBossAttackCooldown = 0.25f;
            return;
        }
        const float attackDuration = attackFrameCount / BOSS_ANIMATION_FPS;

        // Resolve the attack once near the middle of its animation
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

        if (mBossAttackTimer >= attackDuration)
        {
            setBossAnimation(BOSS_IDLE);
            mBossAttackTimer = 0.0f;
            mBossAttackHitApplied = false;
            mBossAttackCooldown = 0.45f;
        }
        return;
    }

    // Let the FOLLOWER AI move toward the player and collide with arena geometry
    Entity *playerBlocker = mGameState.player->isDodging() ? nullptr : mGameState.player;
    const int playerBlockerCount = playerBlocker != nullptr ? 1 : 0;

    mBoss->update(
        deltaTime,
        mGameState.player,
        mWallMap,
        playerBlocker,
        playerBlockerCount);

    // Play a short footstep sound at a steady interval while Teal Rock moves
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

    // Choose a random stomp or swipe when the boss reaches the player
    if (mBossAttackCooldown > 0.0f)
        mBossAttackCooldown -= deltaTime;
    if (mBossAttackCooldown <= 0.0f &&
        Vector2Distance(mBoss->getPosition(), mGameState.player->getPosition()) < BOSS_ATTACK_TRIGGER_DISTANCE)
    {
        mBossRandomState = mBossRandomState * 1664525u + 1013904223u;
        const unsigned int attackChoice = (mBossRandomState >> 16) & 1u;
        faceBossTowardPlayer();
        mBoss->setMovement({0.0f, 0.0f});
        mBoss->setVelocity({0.0f, 0.0f});
        mBossAttackTimer = 0.0f;
        mBossAttackHitApplied = false;
        setBossAnimation(attackChoice == 0u ? BOSS_STOMP : BOSS_SWIPE);
        PlaySound(mBossAttackSound);
        return;
    }

    // Select idle or walk animation based on the follower's current movement
    const BossAnimation movementAnimation =
        GetLength(mBoss->getMovement()) > 0.0f ? BOSS_WALK : BOSS_IDLE;
    setBossAnimation(movementAnimation);
    updateBossAnimation(deltaTime, true);
}

// Return the directional sprite sheet for the current boss animation
Texture2D Level1::getBossAnimationTexture() const
{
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

// Reset the frame and timer whenever the boss changes animation
void Level1::setBossAnimation(BossAnimation animation)
{
    if (mBossAnimation == animation)
        return;

    mBossAnimation = animation;
    mBossAnimationFrame = 0;
    mBossAnimationTime = 0.0f;
}

// Advance through frames at ten frames per second and optionally loop the sheet
void Level1::updateBossAnimation(float deltaTime, bool loops)
{
    // Changed: the frame count and frame rate use the shared helper and constant.
    const int frameCount = getFrameCount(getBossAnimationTexture());
    if (frameCount <= 0)
        return;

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

// Face Teal Rock toward the player using its nearest cardinal direction
void Level1::faceBossTowardPlayer()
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

// Check the selected stomp radius or the forward swipe range
bool Level1::bossAttackHitsPlayer() const
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getColliderPosition();
    const Vector2 playerCollider = mGameState.player->getColliderDimensions();
    const float playerHalfW = playerCollider.x * 0.5f;
    const float playerHalfH = playerCollider.y * 0.5f;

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

// Draw Teal Rock's current animation frame at its entity position
void Level1::renderBoss()
{
    if (mBoss == nullptr || mBossDefeated || !mBoss->isActive())
        return;

    const Texture2D texture = getBossAnimationTexture();
    // Changed: the frame count comes from the shared helper.
    const int frameCount = getFrameCount(texture);
    if (frameCount <= 0)
        return;
    if (mBossAnimationFrame >= frameCount)
        mBossAnimationFrame = frameCount - 1;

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

// Changed: draw Teal Rock's boss bar with the fill behind the frame, using exact coordinates from Boss 1.png.
// The 128x64 sheet holds the thorn frame in y 0 to 43 and a loose fill strip at x 32 to 115, y 48 to 61.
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

    // Added: the fill strip is 14 px tall and its usable width stops at x 113 so it stays inside the thorns.
    const float fillSourceX = 32.0f;
    const float fillSourceY = 48.0f;
    const float fillFullWidth = 82.0f;
    const float fillHeight = 14.0f;
    // Added: the strip is centered on the frame's open center, which is about y 21.
    const float fillDestinationOffsetY = 16.0f;

    // Added: the ratio is clamped so the fill never draws past the frame.
    float healthRatio = mBossHealth / BOSS_MAX_HEALTH;
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    // Changed: the fill is drawn first, cropped from the left, so the thorns overlap its edges.
    // Its source and destination heights now match, so it is no longer stretched.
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
}

// Release all heap and Raylib resources owned by Level1
void Level1::shutdown()
{
    // Unload the GPU dodge shader safely
    mDodgeShader.unload();

    // Delete Teal Rock before unloading the sprite sheets used to draw it
    delete mBoss;
    mBoss = nullptr;

    // Release every directional boss animation texture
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

    // Release the boss HUD artwork and combat sounds
    UnloadTexture(mBossHealthBar);
    mBossHealthBar = {};
    UnloadSound(mBossAttackSound);
    mBossAttackSound = {};
    UnloadSound(mBossFootstepSound);
    mBossFootstepSound = {};

    // Delete the protagonist and clear the pointer so repeated shutdown() calls are safe

    delete mGameState.player;
    mGameState.player = nullptr;

    // Delete every Map and clear its pointer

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

    // Unload sound effects and music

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
    // Clear any pending transition before leaving or restarting the scene
    mGameState.nextSceneID = NO_SCENE;
}