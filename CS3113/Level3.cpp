#include "Level3.h"

// Create the scene with default world coordinates and a dark forest background
Level3::Level3() : Scene{{0.0f, 0.0f}, "#1d2b1f"} {}

// Create the scene at the shared game origin
Level3::Level3(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

// Release scene-owned resources when the scene is deleted
Level3::~Level3()
{
    shutdown();
}

// Store a tile ID when its row and column are inside the map
void Level3::setTile(
    unsigned int *layerData,
    int row,
    int column,
    unsigned int tileID)
{
    if (row < 0 || row >= LEVEL_3_MAP_ROWS ||
        column < 0 || column >= LEVEL_3_MAP_COLUMNS)
    {
        return;
    }

    layerData[row * LEVEL_3_MAP_COLUMNS + column] = tileID;
}

// Find the world-space center of a tile
Vector2 Level3::getTileCenter(float row, float column) const
{
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_3_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_3_TILE_SIZE};
}

// Find the world-space top-left corner of a tile
Vector2 Level3::getTileTopLeft(int row, int column) const
{
    return {
        mGameState.map->getLeftBoundary() + column * LEVEL_3_TILE_SIZE,
        mGameState.map->getTopBoundary() + row * LEVEL_3_TILE_SIZE};
}

// Mark the forest and wall outside the courtyard as solid
void Level3::buildSolidData()
{
    for (int i = 0; i < LEVEL_3_MAP_CELLS; i++)
        mSolidData[i] = 1;

    for (int row = WALK_FIRST_ROW; row <= WALK_LAST_ROW; row++)
    {
        for (int column = WALK_FIRST_COLUMN; column <= WALK_LAST_COLUMN; column++)
            setTile(mSolidData, row, column, 0);
    }
}

// Give each solid prop a small collider at the base of its sprite
void Level3::buildPropColliders()
{
    const float solidPropBases[LEVEL_3_SOLID_PROP_COUNT][4] = {
        {9.5f, 4.9f, 112.0f, 24.0f},
        {6.2f, 4.9f, 36.0f, 18.0f},
        {12.8f, 4.9f, 36.0f, 18.0f},
        {4.2f, 6.0f, 28.0f, 14.0f},
        {14.8f, 6.0f, 28.0f, 14.0f},
        {4.2f, 10.0f, 28.0f, 14.0f},
        {14.8f, 10.0f, 28.0f, 14.0f},
        {2.0f, 6.8f, 58.0f, 20.0f},
        {17.1f, 6.9f, 58.0f, 20.0f},
        {2.9f, 11.3f, 58.0f, 18.0f},
        {16.3f, 11.2f, 58.0f, 18.0f}};

    const float mapLeft = mGameState.map->getLeftBoundary();
    const float mapTop = mGameState.map->getTopBoundary();
    for (int i = 0; i < LEVEL_3_SOLID_PROP_COUNT; i++)
    {
        const float colliderHeight = solidPropBases[i][3];
        mPropColliders[i].setPosition({mapLeft + solidPropBases[i][0] * LEVEL_3_TILE_SIZE,
                                       mapTop + solidPropBases[i][1] * LEVEL_3_TILE_SIZE - colliderHeight / 2.0f});
        mPropColliders[i].setColliderDimensions({solidPropBases[i][2],
                                                 colliderHeight});
        mPropColliders[i].setColliderOffset({0.0f, 0.0f});
        mPropColliders[i].activate();

        // Remember each base as a world-space rectangle so teleports can avoid it
        mSolidPropBounds[i] = {
            mapLeft + solidPropBases[i][0] * LEVEL_3_TILE_SIZE - solidPropBases[i][2] / 2.0f,
            mapTop + solidPropBases[i][1] * LEVEL_3_TILE_SIZE - colliderHeight,
            solidPropBases[i][2],
            colliderHeight};
    }
}

// Add one decoration to the list
void Level3::addProp(
    PropSheet sheet,
    PropLayer layer,
    Rectangle source,
    float column,
    float row)
{
    mProps.push_back({sheet, layer, source, column, row});
}

// Place every decoration and sort the list so props with a lower anchor row come first
// Every source rectangle is a tight crop of a sprite in the Level 3 art pack
void Level3::buildPropData()
{
    mProps.clear();

    // Tree crops from the Plants sheet, one set in dark green and one in autumn orange
    const Rectangle greenTrees[6] = {
        {7.0f, 436.0f, 109.0f, 189.0f}, {127.0f, 433.0f, 118.0f, 150.0f}, {258.0f, 444.0f, 84.0f, 125.0f}, {361.0f, 463.0f, 84.0f, 110.0f}, {459.0f, 472.0f, 73.0f, 99.0f}, {548.0f, 443.0f, 119.0f, 125.0f}};
    const Rectangle autumnTrees[6] = {
        {9.0f, 632.0f, 109.0f, 189.0f}, {129.0f, 632.0f, 118.0f, 150.0f}, {260.0f, 643.0f, 84.0f, 125.0f}, {363.0f, 662.0f, 84.0f, 110.0f}, {461.0f, 671.0f, 73.0f, 99.0f}, {550.0f, 642.0f, 119.0f, 125.0f}};

    // Autumn bushes and stumps from the Plants sheet
    const Rectangle smallBush = {703.0f, 651.0f, 33.0f, 23.0f};
    const Rectangle mediumBush = {823.0f, 642.0f, 47.0f, 38.0f};
    const Rectangle largeBush = {884.0f, 638.0f, 54.0f, 46.0f};
    const Rectangle smallStump = {698.0f, 751.0f, 23.0f, 23.0f};
    const Rectangle largeStump = {724.0f, 749.0f, 38.0f, 25.0f};

    // Ground layer: a ring of stones with a dais in the middle forms the boss arena
    addProp(SHEET_PROPS, LAYER_GROUND, {324.0f, 394.0f, 184.0f, 113.0f}, 9.5f, 9.15f);
    addProp(SHEET_PROPS, LAYER_GROUND, {234.0f, 261.0f, 82.0f, 35.0f}, 9.5f, 8.35f);
    // Ground layer: stepping stones lead toward the arena from the south
    addProp(SHEET_PROPS, LAYER_GROUND, {220.0f, 328.0f, 102.0f, 61.0f}, 9.0f, 11.5f);
    addProp(SHEET_PROPS, LAYER_GROUND, {220.0f, 328.0f, 102.0f, 61.0f}, 10.0f, 12.6f);

    // Backdrop layer: a row of forest trees stands behind the arcade wall
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[3], 1.2f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[3], 3.0f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[4], 4.8f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[4], 6.6f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[4], 12.4f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[4], 14.2f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[3], 16.0f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[3], 17.8f, 2.35f);

    // Standing layer: two angel statues flank the portal
    addProp(SHEET_PROPS, LAYER_STANDING, {205.0f, 16.0f, 51.0f, 160.0f}, 6.2f, 4.9f);
    addProp(SHEET_PROPS, LAYER_STANDING, {304.0f, 16.0f, 51.0f, 160.0f}, 12.8f, 4.9f);

    // Standing layer: four dark obelisks mark the corners of the arena
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 4.2f, 6.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 14.8f, 6.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 4.2f, 10.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 14.8f, 10.0f);

    // Standing layer: tall rock spires on the sides and small rock piles near the south
    addProp(SHEET_PROPS, LAYER_STANDING, {2.0f, 376.0f, 59.0f, 70.0f}, 2.0f, 6.8f);
    addProp(SHEET_PROPS, LAYER_STANDING, {113.0f, 380.0f, 59.0f, 66.0f}, 17.1f, 6.9f);
    addProp(SHEET_PROPS, LAYER_STANDING, {2.0f, 449.0f, 62.0f, 28.0f}, 16.3f, 11.2f);
    addProp(SHEET_PROPS, LAYER_STANDING, {0.0f, 482.0f, 64.0f, 30.0f}, 2.9f, 11.3f);

    // Standing layer: large trees frame the left and right edges
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[3], 0.6f, 5.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[3], 18.4f, 5.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[2], 0.8f, 7.2f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[2], 18.2f, 7.5f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[1], 0.6f, 11.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[1], 18.4f, 11.2f);

    // Standing layer: bushes, stumps, and small trees fill the south edge and leave the middle open
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[4], 1.0f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, smallBush, 3.0f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeBush, 5.0f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeStump, 6.8f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, smallStump, 12.2f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, mediumBush, 13.5f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeBush, 15.5f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[4], 17.6f, 12.9f);

    // Sort the list by anchor row with a simple insertion sort so deeper props draw later
    // The sort keeps the original order of props that share the same row
    for (size_t i = 1; i < mProps.size(); i++)
    {
        const Prop current = mProps[i];
        size_t j = i;
        while (j > 0 && mProps[j - 1].row > current.row)
        {
            mProps[j] = mProps[j - 1];
            j--;
        }
        mProps[j] = current;
    }
}

// Draw one sprite so its bottom center sits on a tile-unit anchor
void Level3::drawSprite(
    const Texture2D &texture,
    Rectangle source,
    float column,
    float row,
    float scale) const
{
    const float anchorX = mGameState.map->getLeftBoundary() + column * LEVEL_3_TILE_SIZE;
    const float anchorY = mGameState.map->getTopBoundary() + row * LEVEL_3_TILE_SIZE;
    const float width = source.width * scale;
    const float height = source.height * scale;
    const Rectangle destination = {
        anchorX - width * 0.5f,
        anchorY - height,
        width,
        height};
    DrawTexturePro(texture, source, destination, {0.0f, 0.0f}, 0.0f, WHITE);
}

// Cover the whole map with the flat green grass tile from the Grass sheet
void Level3::renderGroundTiles()
{
    if (mGrassTexture.id == 0 || mGameState.map == nullptr)
        return;

    const Rectangle grassSource = {0.0f, 0.0f, 32.0f, 32.0f};

    for (int row = 0; row < LEVEL_3_MAP_ROWS; row++)
    {
        for (int column = 0; column < LEVEL_3_MAP_COLUMNS; column++)
        {
            const Vector2 topLeft = getTileTopLeft(row, column);
            const Rectangle destination = {
                topLeft.x,
                topLeft.y,
                LEVEL_3_TILE_SIZE,
                LEVEL_3_TILE_SIZE};
            DrawTexturePro(
                mGrassTexture,
                grassSource,
                destination,
                {0.0f, 0.0f},
                0.0f,
                WHITE);
        }
    }
}

// Scatter grass tufts and tiny flowers over the courtyard using a repeatable number pattern
// The center of the arena is skipped so the stone ring stays clean
void Level3::renderGroundDecals()
{
    if (mDecalTexture.id == 0 || mGameState.map == nullptr)
        return;

    // Eight tuft cells and eight flower cells from the 32 px grid of the decal sheet
    const Rectangle tufts[8] = {
        {128.0f, 0.0f, 32.0f, 32.0f}, {160.0f, 0.0f, 32.0f, 32.0f}, {192.0f, 0.0f, 32.0f, 32.0f}, {224.0f, 0.0f, 32.0f, 32.0f}, {128.0f, 32.0f, 32.0f, 32.0f}, {160.0f, 32.0f, 32.0f, 32.0f}, {192.0f, 32.0f, 32.0f, 32.0f}, {160.0f, 64.0f, 32.0f, 32.0f}};
    const Rectangle flowers[8] = {
        {0.0f, 0.0f, 32.0f, 32.0f}, {64.0f, 0.0f, 32.0f, 32.0f}, {0.0f, 32.0f, 32.0f, 32.0f}, {64.0f, 32.0f, 32.0f, 32.0f}, {0.0f, 64.0f, 32.0f, 32.0f}, {64.0f, 64.0f, 32.0f, 32.0f}, {0.0f, 256.0f, 32.0f, 32.0f}, {64.0f, 256.0f, 32.0f, 32.0f}};

    const Vector2 mapTopLeft = getTileTopLeft(0, 0);
    const float decalSize = 32.0f * LEVEL_3_PROP_SCALE;

    for (int i = 0; i < 70; i++)
    {
        const int hash = (i * 7919 + 13) % 1000;
        const int column = 1 + (hash * 31) % 17;
        const int row = 4 + (hash * 17) % 8;
        const float x = column * LEVEL_3_TILE_SIZE + static_cast<float>((hash * 13) % 48);
        const float y = row * LEVEL_3_TILE_SIZE + static_cast<float>((hash * 7) % 48);

        // Skip the middle of the courtyard where the stone ring sits
        const float tileX = x / LEVEL_3_TILE_SIZE;
        const float tileY = y / LEVEL_3_TILE_SIZE;
        if (tileX >= 7.0f && tileX <= 12.0f && tileY >= 6.0f && tileY <= 10.0f)
            continue;

        // Two out of every three decals are grass tufts and the rest are flowers
        const Rectangle source = (i % 3 != 0) ? tufts[hash % 8] : flowers[hash % 8];
        const Rectangle destination = {
            mapTopLeft.x + x,
            mapTopLeft.y + y,
            decalSize,
            decalSize};
        DrawTexturePro(
            mDecalTexture,
            source,
            destination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }
}

// Draw the props of one layer whose base row falls after afterY and up to upToY
// Standing props are drawn in several slices so the protagonist and the knight can slip in between them
void Level3::renderProps(PropLayer layer, float afterY, float upToY)
{
    if (mGameState.map == nullptr)
        return;

    const float mapTop = mGameState.map->getTopBoundary();

    for (const Prop &prop : mProps)
    {
        if (prop.layer != layer)
            continue;

        // A prop belongs to this slice when its base sits between the two world heights
        const float anchorY = mapTop + prop.row * LEVEL_3_TILE_SIZE;
        if (anchorY <= afterY || anchorY > upToY)
            continue;

        const Texture2D &texture = prop.sheet == SHEET_PLANTS ? mPlantTexture : mPropTexture;
        if (texture.id == 0)
            continue;

        drawSprite(texture, prop.source, prop.column, prop.row, LEVEL_3_PROP_SCALE);
    }
}

// Draw the north arcade wall as nine arches from the Wall sheet
// Each 64x64 arch is drawn at 2x, so the row spans most of the map's width
void Level3::renderWall()
{
    if (mWallTexture.id == 0 || mGameState.map == nullptr)
        return;

    const Vector2 wallTopLeft = getTileTopLeft(WALL_TOP_ROW, 0);
    const float archSize = WALL_ARCH_SOURCE_SIZE * LEVEL_3_TILE_SCALE;
    // Half a tile of margin on each side centers the nine arches in the map
    const float marginX = (LEVEL_3_MAP_COLUMNS * LEVEL_3_TILE_SIZE - WALL_ARCH_COUNT * archSize) * 0.5f;

    for (int i = 0; i < WALL_ARCH_COUNT; i++)
    {
        // The clean arch strip starts at x 640, y 640 on the Wall sheet
        const Rectangle source = {
            640.0f + static_cast<float>((i % WALL_ARCH_VARIANTS) * WALL_ARCH_SOURCE_SIZE),
            640.0f,
            static_cast<float>(WALL_ARCH_SOURCE_SIZE),
            static_cast<float>(WALL_ARCH_SOURCE_SIZE)};
        const Rectangle destination = {
            wallTopLeft.x + marginX + i * archSize,
            wallTopLeft.y,
            archSize,
            archSize};
        DrawTexturePro(
            mWallTexture,
            source,
            destination,
            {0.0f, 0.0f},
            0.0f,
            WHITE);
    }
}

// Draw the animated portal on its rocky mound in front of the wall
// The opening plays once and then the last dark swirl frames loop
void Level3::renderPortal()
{
    if (mPortalTexture.id == 0 || mGameState.map == nullptr)
        return;

    const int step = static_cast<int>(mLevelTime * PORTAL_FPS);
    const int loopLength = PORTAL_FRAME_COUNT - PORTAL_LOOP_FIRST_FRAME;
    const int frame = step < PORTAL_FRAME_COUNT
                          ? step
                          : PORTAL_LOOP_FIRST_FRAME + (step - PORTAL_FRAME_COUNT) % loopLength;

    const Rectangle source = {
        frame * PORTAL_FRAME_WIDTH,
        0.0f,
        PORTAL_FRAME_WIDTH,
        PORTAL_FRAME_HEIGHT};
    drawSprite(mPortalTexture, source, PORTAL_COLUMN, PORTAL_ROW, LEVEL_3_PROP_SCALE);
}

// Load directional player animations and place the player near the south entrance
void Level3::initProtagonist()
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

    // Spawn on the stepping stones at the south of the courtyard facing the portal
    mGameState.player->setPosition(getTileCenter(10.0f, 9.0f));
    mGameState.player->setDirection(UP);
}

// Load the collision map, decorations, textures, player, effects, and audio for this level
void Level3::initialise()
{
    buildSolidData();
    buildPropData();

    // The Grass sheet is 1024x512, which is 32 columns by 16 rows of 32 px cells
    // The map only uses it for collision here, so every nonzero solid cell blocks the player
    mGameState.map = new Map(
        LEVEL_3_MAP_COLUMNS,
        LEVEL_3_MAP_ROWS,
        mSolidData,
        "assets/Tilesets/Washed Out Tileset/Grass.png",
        LEVEL_3_TILE_SIZE,
        32,
        16,
        mOrigin);
    buildPropColliders();

    // Load every sheet that the level draws directly with DrawTexturePro
    mGrassTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Grass.png");
    mDecalTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Grass 2 layer.png");
    mPlantTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Plants.png");
    mPropTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Props.png");
    mWallTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Wall.png");
    mPortalTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/portal-Sheet.png");
    mLevelTime = 0.0f;

    initProtagonist();
    // Create the Grey Knight after the map exists so tile positions are valid
    initBoss();

    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Boss 1 Footstep.wav");
    mFootstepTimer = 0.0f;
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");
    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 3.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

// Advance music, the portal animation, player movement, and footsteps
void Level3::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    mLevelTime += deltaTime;

    if (mGameState.player == nullptr)
        return;

    // The knight blocks the protagonist unless it is defeated or teleporting
    int collisionCount = LEVEL_3_SOLID_PROP_COUNT;
    const bool bossBlocks =
        mBoss != nullptr &&
        !mBossDefeated &&
        !mGameState.player->isDodging() &&
        mBossState != BOSS_TELEPORT_OUT &&
        mBossState != BOSS_TELEPORT_IN;
    if (bossBlocks)
    {
        mPropColliders[LEVEL_3_SOLID_PROP_COUNT].setPosition(mBoss->getColliderPosition());
        mPropColliders[LEVEL_3_SOLID_PROP_COUNT].activate();
        collisionCount++;
    }
    else
    {
        mPropColliders[LEVEL_3_SOLID_PROP_COUNT].deactivate();
    }

    // The map blocks the forest edge while narrow colliders block solid prop bases and the knight
    mGameState.player->update(
        deltaTime,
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

    // Run the knight's behavior after the protagonist has moved this frame
    updateBoss(deltaTime);

    if (mBoss != nullptr && !mBossDefeated)
        mPropColliders[LEVEL_3_SOLID_PROP_COUNT].setPosition(mBoss->getColliderPosition());
}

// Draw the ground, backdrop, wall, and portal, then the protagonist and the knight sorted against the standing props
void Level3::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
    const bool hasBoss = mBoss != nullptr;
    const bool shaderLoaded = mDodgeShader.isLoaded();
    if (shaderLoaded)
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
    }

    // Each drawing step is wrapped so the dodge shader treats the world and the protagonist differently
    const float noLimit = 100000.0f;
    auto drawWorldStep = [&](float afterY, float upToY, bool groundLayers)
    {
        if (shaderLoaded)
        {
            mDodgeShader.setInt("isPlayer", 0);
            mDodgeShader.begin();
        }

        if (groundLayers)
        {
            renderGroundTiles();
            renderGroundDecals();
            renderProps(LAYER_GROUND, -noLimit, noLimit);
            renderProps(LAYER_BACKDROP, -noLimit, noLimit);
            renderWall();
            renderPortal();
        }
        renderProps(LAYER_STANDING, afterY, upToY);

        if (shaderLoaded)
            mDodgeShader.end();
    };
    auto drawBossStep = [&]()
    {
        if (!hasBoss)
            return;
        if (shaderLoaded)
        {
            mDodgeShader.setInt("isPlayer", 0);
            mDodgeShader.begin();
        }
        renderBoss();
        if (shaderLoaded)
            mDodgeShader.end();
    };
    auto drawPlayerStep = [&]()
    {
        if (!hasPlayer)
            return;
        if (shaderLoaded)
        {
            mDodgeShader.setInt("isPlayer", 1);
            mDodgeShader.begin();
        }
        mGameState.player->render();
        if (shaderLoaded)
            mDodgeShader.end();
    };

    // Whichever actor stands higher on screen is drawn first, with props sliced in between
    const float playerFeetY = hasPlayer
                                  ? mGameState.player->getPosition().y + PLAYER_FEET_OFFSET
                                  : noLimit;
    const float bossFeetY = hasBoss
                                ? mBoss->getPosition().y + BOSS_FEET_OFFSET
                                : noLimit;
    const bool bossIsRear = bossFeetY < playerFeetY;
    const float rearFeetY = bossIsRear ? bossFeetY : playerFeetY;
    const float frontFeetY = bossIsRear ? playerFeetY : bossFeetY;

    drawWorldStep(-noLimit, rearFeetY, true);
    if (bossIsRear)
        drawBossStep();
    else
        drawPlayerStep();
    drawWorldStep(rearFeetY, frontFeetY, false);
    if (bossIsRear)
        drawPlayerStep();
    else
        drawBossStep();
    drawWorldStep(frontFeetY, noLimit, false);
}

// Return a unit-length copy of a vector, or the fallback when the vector is too short
static Vector2 normalizeOrFallback(Vector2 vector, Vector2 fallback)
{
    const float length = GetLength(vector);
    if (length < 0.001f)
        return fallback;
    return {vector.x / length, vector.y / length};
}

// Step a simple random number generator and return a value from 0 to 1
float Level3::nextBossRandom()
{
    mBossRandomState = mBossRandomState * 1664525u + 1013904223u;
    return static_cast<float>((mBossRandomState >> 8) & 0xFFFFu) / 65535.0f;
}

// Load the Grey Knight sheets, health bar, and sounds, then place it north of the arena center
void Level3::initBoss()
{
    mBossIdleTexture = LoadTexture("assets/Grey Knight Boss/Idle.png");
    mBossWalkTexture = LoadTexture("assets/Grey Knight Boss/Walk.png");
    mBossRunTexture = LoadTexture("assets/Grey Knight Boss/Run.png");
    mBossMeleeTexture = LoadTexture("assets/Grey Knight Boss/Melee.png");
    mBossHurtTexture = LoadTexture("assets/Grey Knight Boss/TakeDamage.png");
    mBossDieTexture = LoadTexture("assets/Grey Knight Boss/Die.png");
    mBossHealthBar = LoadTexture("assets/Health Bars/Boss 3.png");
    mBossAttackSound = LoadSound("assets/Audio/Boss 3 Attack.wav");
    mBossFootstepSound = LoadSound("assets/Audio/Boss 3 Footstep.wav");
    mBossTeleportSound = LoadSound("assets/Audio/Boss 3 Teleport.wav");
    mBossLoseHealthSound = LoadSound("assets/Audio/Monster Lose Health.wav");

    if (mBossIdleTexture.id == 0 ||
        mBossWalkTexture.id == 0 ||
        mBossRunTexture.id == 0 ||
        mBossMeleeTexture.id == 0 ||
        mBossHurtTexture.id == 0 ||
        mBossDieTexture.id == 0 ||
        mBossHealthBar.id == 0)
        LOG("A Grey Knight sprite or health-bar texture could not be loaded");

    mBoss = new Entity();
    mBoss->setSpeed(BOSS_WALK_SPEED);
    mBoss->setScale({BOSS_DRAW_SIZE, BOSS_DRAW_SIZE});
    mBoss->setColliderDimensions({36.0f, 30.0f});
    mBoss->setColliderOffset({0.0f, BOSS_COLLIDER_OFFSET_Y});
    mBoss->setPosition(getTileCenter(6.0f, 9.0f));
    mBoss->setDirection(DOWN);

    // The last collider slot mirrors the knight so the protagonist cannot walk through it
    Entity &bossCollider = mPropColliders[LEVEL_3_SOLID_PROP_COUNT];
    bossCollider.setColliderDimensions(mBoss->getColliderDimensions());
    bossCollider.setColliderOffset({0.0f, 0.0f});
    bossCollider.setPosition(mBoss->getColliderPosition());
    bossCollider.activate();

    mBossState = BOSS_IDLE;
    mBossFacing = {0.0f, 1.0f};
    mBossHealth = BOSS_MAX_HEALTH;
    mBossStateTimer = 0.0f;
    mBossAttackCooldown = 1.0f;
    mBossHurtImmunityTimer = 0.0f;
    mBossFootstepTimer = 0.0f;
    mBossAnimationTime = 0.0f;
    mBossAnimationFrame = 0;
    mBossRandomState = static_cast<unsigned int>(GetTime() * 1000.0);
    if (mBossRandomState == 0u)
        mBossRandomState = 1u;
    mBossAmbush = false;
    mBossAttackHitApplied = false;
    mBossPlayerHitApplied = false;
    mBossDefeated = false;
    mBossDeathAnimationComplete = false;
    mBossTeleportTimer =
        BOSS_TELEPORT_MIN_INTERVAL +
        nextBossRandom() * (BOSS_TELEPORT_MAX_INTERVAL - BOSS_TELEPORT_MIN_INTERVAL);
}

// Switch behavior states and restart the animation whenever the state really changes
void Level3::setBossState(BossState state)
{
    if (mBossState == state)
        return;

    mBossState = state;
    mBossAnimationFrame = 0;
    mBossAnimationTime = 0.0f;
}

// Stop all knight movement
void Level3::stopBoss()
{
    mBoss->setMovement({0.0f, 0.0f});
    mBoss->setVelocity({0.0f, 0.0f});
}

// Set the knight's walking direction and speed for this frame
void Level3::moveBoss(Vector2 direction, int speed)
{
    mBoss->setSpeed(speed);
    mBoss->setMovement(direction);
}

// Check whether collision resolution stopped movement along an intended axis
bool Level3::bossMovementWasBlocked() const
{
    const Vector2 movement = mBoss->getMovement();
    const Vector2 velocity = mBoss->getVelocity();
    const float movementThreshold = 0.001f;

    return (fabs(movement.x) > movementThreshold &&
            fabs(velocity.x) <= movementThreshold) ||
           (fabs(movement.y) > movementThreshold &&
            fabs(velocity.y) <= movementThreshold);
}

// Face the protagonist and start the sword swing, which has a visible wind-up before it can hit
void Level3::beginBossAttack(Vector2 directionToPlayer)
{
    stopBoss();
    mBossFacing = directionToPlayer;
    mBossAttackHitApplied = false;
    setBossState(BOSS_ATTACK);
    PlaySound(mBossAttackSound);
}

// Run directly away from the protagonist until there is enough space again
void Level3::beginBossRetreat()
{
    mBossStateTimer = BOSS_RETREAT_MAX_TIME;
    setBossState(BOSS_RETREAT);
}

// Start fading out. The knight cannot be hit while it teleports
void Level3::startBossTeleport()
{
    stopBoss();
    mBossStateTimer = BOSS_TELEPORT_FADE_TIME;
    // Chances for an ambush behind the player
    mBossAmbush = nextBossRandom() < BOSS_AMBUSH_CHANCE;
    setBossState(BOSS_TELEPORT_OUT);
    PlaySound(mBossTeleportSound);
}

// The knight is fully faded out, so move it and start fading back in
// The destination is chosen now so it uses the protagonist's latest position
void Level3::finishBossTeleportOut()
{
    const Vector2 destination = chooseBossTeleportDestination(mBossAmbush);
    mBoss->setPosition(destination);
    mBossStateTimer = BOSS_TELEPORT_FADE_TIME;

    const Vector2 playerPosition = mGameState.player->getPosition();
    mBossFacing = normalizeOrFallback(
        {playerPosition.x - destination.x, playerPosition.y - destination.y},
        mBossFacing);
    setBossState(BOSS_TELEPORT_IN);
}

// Test whether the knight's collider would sit on open courtyard ground at a position
bool Level3::isBossPositionClear(Vector2 bossPosition) const
{
    const float mapLeft = mGameState.map->getLeftBoundary();
    const float mapTop = mGameState.map->getTopBoundary();
    const Vector2 collider = mBoss->getColliderDimensions();
    const float halfWidth = collider.x * 0.5f;
    const float halfHeight = collider.y * 0.5f;
    const float centerX = bossPosition.x;
    const float centerY = bossPosition.y + BOSS_COLLIDER_OFFSET_Y;

    // The collider must stay inside the walkable courtyard
    const float minX = mapLeft + WALK_FIRST_COLUMN * LEVEL_3_TILE_SIZE + halfWidth + 8.0f;
    const float maxX = mapLeft + (WALK_LAST_COLUMN + 1) * LEVEL_3_TILE_SIZE - halfWidth - 8.0f;
    const float minY = mapTop + WALK_FIRST_ROW * LEVEL_3_TILE_SIZE + halfHeight + 8.0f;
    const float maxY = mapTop + (WALK_LAST_ROW + 1) * LEVEL_3_TILE_SIZE - halfHeight - 8.0f;
    if (centerX < minX || centerX > maxX || centerY < minY || centerY > maxY)
        return false;

    // The collider must also stay clear of every solid prop base
    for (int i = 0; i < LEVEL_3_SOLID_PROP_COUNT; i++)
    {
        const Rectangle bounds = mSolidPropBounds[i];
        if (centerX > bounds.x - halfWidth - 8.0f &&
            centerX < bounds.x + bounds.width + halfWidth + 8.0f &&
            centerY > bounds.y - halfHeight - 8.0f &&
            centerY < bounds.y + bounds.height + halfHeight + 8.0f)
            return false;
    }
    return true;
}

// Pick where the knight reappears
// An ambush lands right behind the protagonist
// If that is blocked, or it is a normal teleport, the knight tries fixed spots and prefers those far from the protagonist
Vector2 Level3::chooseBossTeleportDestination(bool &ambush)
{
    // Get the player's current center position as the reference point
    const Vector2 playerCenter = mGameState.player->getColliderPosition();

    if (ambush)
    {
        // Convert the player's facing direction into a movement vector
        Vector2 forward = {0.0f, -1.0f};
        switch (mGameState.player->getDirection())
        {
        case UP:
            forward = {0.0f, -1.0f};
            break;
        case DOWN:
            forward = {0.0f, 1.0f};
            break;
        case LEFT:
            forward = {-1.0f, 0.0f};
            break;
        default:
            forward = {1.0f, 0.0f};
            break;
        }

        // Try directly behind first, then to either side of the protagonist
        const Vector2 candidates[3] = {
            {-forward.x, -forward.y},
            {-forward.y, forward.x},
            {forward.y, -forward.x}};
        for (const Vector2 &direction : candidates)
        {
            // Offset from the player and adjust Y so the boss's sprite lines up with its hitbox
            const Vector2 position = {
                playerCenter.x + direction.x * BOSS_AMBUSH_DISTANCE,
                playerCenter.y + direction.y * BOSS_AMBUSH_DISTANCE - BOSS_COLLIDER_OFFSET_Y};

            // Use the first open ambush spot found
            if (isBossPositionClear(position))
                return position;
        }
        // Mark ambush as false so callers know it fell back to a regular teleport
        ambush = false;
    }

    // Fixed teleport spots written as (row, column) tile positions inside the courtyard
    const float spots[10][2] = {
        {5.5f, 2.5f}, {5.5f, 16.5f}, {7.5f, 5.5f}, {7.5f, 13.5f}, {9.5f, 3.0f}, {9.5f, 15.5f}, {11.0f, 6.0f}, {11.0f, 13.0f}, {7.5f, 9.5f}, {5.5f, 9.5f}};

    // Picks a random starting index from 0 to 9 so the boss does not check the 10 fixed teleport spots in the exact same order every tim
    const int startIndex = static_cast<int>(nextBossRandom() * 9.99f);

    // Save the first valid spot in case every spot is too close to the player
    Vector2 fallback = mBoss->getPosition();
    bool haveFallback = false;

    for (int i = 0; i < 10; i++)
    {
        // Wrap around the array cleanly from startIndex
        const int index = (startIndex + i) % 10;
        const Vector2 position = getTileCenter(spots[index][0], spots[index][1]);

        // Skip spots blocked by walls or obstacles
        if (!isBossPositionClear(position))
            continue;

        if (!haveFallback)
        {
            fallback = position;
            haveFallback = true;
        }

        // Prefer a clear spot that keeps a safe distance from the player
        if (Vector2Distance(position, mGameState.player->getPosition()) >=
            BOSS_TELEPORT_MIN_PLAYER_DISTANCE)
            return position;
    }

    // If no spot was far enough away, use the first clear spot found (or stay put)
    return fallback;
}

// Check whether the protagonist is inside the sword's reach and in front of the knight
bool Level3::bossAttackHitsPlayer() const
{
    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getColliderPosition();
    const Vector2 toPlayer = {
        playerPosition.x - bossPosition.x,
        playerPosition.y - bossPosition.y};
    const float distance = GetLength(toPlayer);
    if (distance > BOSS_ATTACK_REACH)
        return false;
    if (distance < 0.001f)
        return true;

    // The protagonist must be within about 70 degrees of the direction the knight is facing
    const float facing = (toPlayer.x * mBossFacing.x + toPlayer.y * mBossFacing.y) / distance;
    return facing >= 0.35f;
}

// Pick the facing row for the current direction
// The sheets run clockwise on screen: 0 east, 1 south-east, 2 south, 3 south-west,
// 4 west, 5 north-west, 6 north, 7 north-east
int Level3::getBossDirectionRow() const
{
    const float x = mBossFacing.x;
    const float y = mBossFacing.y;
    const float absoluteX = fabs(x);
    const float absoluteY = fabs(y);
    // This is the tangent of 22.5 degrees, which splits the circle into eight equal wedges
    const float wedge = 0.4142f;

    if (absoluteY <= absoluteX * wedge)
        return x >= 0.0f ? 0 : 4;
    if (absoluteX <= absoluteY * wedge)
        return y >= 0.0f ? 2 : 6;
    if (x >= 0.0f)
        return y >= 0.0f ? 1 : 7;
    return y >= 0.0f ? 3 : 5;
}

// Choose the sprite sheet for the current state
// The knight stands still while it fades in and out, so teleporting uses the idle sheet
const Texture2D &Level3::getBossTexture() const
{
    switch (mBossState)
    {
    case BOSS_WALK:
        return mBossWalkTexture;
    case BOSS_RUN:
    case BOSS_RETREAT:
        return mBossRunTexture;
    case BOSS_ATTACK:
        return mBossMeleeTexture;
    case BOSS_HURT:
        return mBossHurtTexture;
    case BOSS_DEATH:
        return mBossDieTexture;
    case BOSS_IDLE:
    case BOSS_TELEPORT_OUT:
    case BOSS_TELEPORT_IN:
    default:
        return mBossIdleTexture;
    }
}

// Choose the animation speed for the current state
float Level3::getBossAnimationFps() const
{
    switch (mBossState)
    {
    case BOSS_WALK:
        return BOSS_WALK_FPS;
    case BOSS_RUN:
    case BOSS_RETREAT:
        return BOSS_RUN_FPS;
    case BOSS_ATTACK:
        return BOSS_ATTACK_FPS;
    case BOSS_HURT:
        return BOSS_HURT_FPS;
    case BOSS_DEATH:
        return BOSS_DEATH_FPS;
    default:
        return BOSS_IDLE_FPS;
    }
}

// Advance frames and report when a non-looping sprite sheet has finished
bool Level3::updateBossAnimation(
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

// Apply the protagonist's sword to the knight
// A hit staggers the knight briefly, then it runs away. A short stagger immunity stops it from being stun-locked
void Level3::applyPlayerHitsToBoss()
{
    if (!mGameState.player->isAttackHitActive())
    {
        mBossPlayerHitApplied = false;
        return;
    }
    if (mBossPlayerHitApplied)
        return;

    // The knight cannot be hit while it is faded out or fading back in
    if (mBossState == BOSS_TELEPORT_OUT || mBossState == BOSS_TELEPORT_IN)
        return;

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
    if (!attackOverlapsBoss)
        return;

    mBossHealth -= PLAYER_HIT_DAMAGE;
    if (mBossHealth < 0.0f)
        mBossHealth = 0.0f;
    mBossPlayerHitApplied = true;
    PlaySound(mBossLoseHealthSound);

    if (mBossHealth == 0.0f)
    {
        mBossDefeated = true;
        mBossAttackHitApplied = false;
        stopBoss();
        mPropColliders[LEVEL_3_SOLID_PROP_COUNT].deactivate();
        setBossState(BOSS_DEATH);
        return;
    }

    if (mBossHurtImmunityTimer <= 0.0f)
    {
        stopBoss();
        mBossHurtImmunityTimer = BOSS_HURT_IMMUNITY_TIME;
        setBossState(BOSS_HURT);
    }
}

// Handle the states where the knight walks, runs, or idles
// It keeps a comfortable distance, backs away if the protagonist drifts close, and engages when they come near
void Level3::updateBossMovementStates(
    float deltaTime,
    Vector2 directionToPlayer,
    float distanceToPlayer)
{
    if (mBossState == BOSS_RETREAT)
    {
        mBossStateTimer -= deltaTime;

        // Run directly away from the protagonist until there is enough space again
        const Vector2 direction = {-directionToPlayer.x, -directionToPlayer.y};
        mBossFacing = direction;
        moveBoss(direction, BOSS_RETREAT_SPEED);
        mBoss->update(
            deltaTime,
            mGameState.map,
            mPropColliders,
            LEVEL_3_SOLID_PROP_COUNT,
            mGameState.player->isDodging() ? nullptr : mGameState.player);

        if (bossMovementWasBlocked())
        {
            startBossTeleport();
            return;
        }

        if (distanceToPlayer >= BOSS_RETREAT_DISTANCE)
        {
            stopBoss();
            setBossState(BOSS_IDLE);
        }
        else if (mBossStateTimer <= 0.0f)
        {
            // The retreat timed out while the protagonist is still close
            if (mBossAttackCooldown <= 0.0f)
                beginBossAttack(directionToPlayer);
            else
                startBossTeleport();
        }
        return;
    }

    // The knight always watches the protagonist while idling, walking, or running to them
    mBossFacing = directionToPlayer;

    if (distanceToPlayer <= BOSS_ENGAGE_DISTANCE)
    {
        // The protagonist came too close, so the knight either strikes or runs away
        if (mBossAttackCooldown <= 0.0f && nextBossRandom() < 0.55f)
            beginBossAttack(directionToPlayer);
        else
            beginBossRetreat();
        return;
    }

    if (distanceToPlayer > BOSS_PREFERRED_MAX_DISTANCE)
    {
        // Too far away, so walk closer, or run if the protagonist is very far
        const bool tooFar = distanceToPlayer > BOSS_RUN_DISTANCE;
        setBossState(tooFar ? BOSS_RUN : BOSS_WALK);
        moveBoss(directionToPlayer, tooFar ? BOSS_RUN_SPEED : BOSS_WALK_SPEED);
    }
    else if (distanceToPlayer < BOSS_PREFERRED_MIN_DISTANCE)
    {
        // A little too close, so back away slowly while still facing the protagonist
        setBossState(BOSS_WALK);
        moveBoss({-directionToPlayer.x, -directionToPlayer.y}, BOSS_BACKPEDAL_SPEED);
    }
    else
    {
        // At a comfortable distance, so stand idle
        setBossState(BOSS_IDLE);
        stopBoss();
    }

    mBoss->update(
        deltaTime,
        mGameState.map,
        mPropColliders,
        LEVEL_3_SOLID_PROP_COUNT,
        mGameState.player->isDodging() ? nullptr : mGameState.player);

    if (bossMovementWasBlocked())
        startBossTeleport();
}

// Advance the knight's behavior one frame
void Level3::updateBoss(float deltaTime)
{
    if (mBoss == nullptr || mGameState.player == nullptr)
        return;

    if (mBossDefeated)
    {
        if (!mBossDeathAnimationComplete &&
            updateBossAnimation(deltaTime, BOSS_DEATH_FPS, BOSS_SHEET_COLUMNS, false))
        {
            mBossDeathAnimationComplete = true;

            // Level 3 is the last arena, so the finished death leads to the win screen
            mGameState.nextSceneID = WIN_SCREEN;
        }
        return;
    }

    if (mBossAttackCooldown > 0.0f)
        mBossAttackCooldown -= deltaTime;
    if (mBossHurtImmunityTimer > 0.0f)
        mBossHurtImmunityTimer -= deltaTime;

    applyPlayerHitsToBoss();
    if (mBossDefeated)
        return;

    const Vector2 bossPosition = mBoss->getPosition();
    const Vector2 playerPosition = mGameState.player->getPosition();
    const Vector2 toPlayer = {
        playerPosition.x - bossPosition.x,
        playerPosition.y - bossPosition.y};

    const float distanceToPlayer = GetLength(toPlayer);
    const Vector2 directionToPlayer = normalizeOrFallback(toPlayer, mBossFacing);

    // The teleport countdown only runs while the knight is free to act
    const bool canTeleport =
        mBossState == BOSS_IDLE ||
        mBossState == BOSS_WALK ||
        mBossState == BOSS_RUN ||
        mBossState == BOSS_RETREAT;

    if (canTeleport)
    {
        mBossTeleportTimer -= deltaTime;
        if (mBossTeleportTimer <= 0.0f)
        {
            startBossTeleport();
            return;
        }
    }

    switch (mBossState)
    {
    case BOSS_ATTACK:
    {
        stopBoss();
        const bool attackFinished = updateBossAnimation(
            deltaTime, BOSS_ATTACK_FPS, BOSS_SHEET_COLUMNS, false);

        // The strike lands on one frame of the swing, after the visible wind-up
        if (!mBossAttackHitApplied && mBossAnimationFrame >= BOSS_ATTACK_HIT_FRAME)
        {
            mBossAttackHitApplied = true;
            if (bossAttackHitsPlayer() &&
                mGameState.player->takeDamage(BOSS_ATTACK_DAMAGE))
                mGameState.nextSceneID = LOSE_SCREEN;
        }

        if (attackFinished)
        {
            mBossAttackCooldown = BOSS_ATTACK_COOLDOWN;

            // After a strike the knight usually runs away to reset the distance
            if (nextBossRandom() < 0.7f)
                beginBossRetreat();
            else
                setBossState(BOSS_IDLE);
        }
        return;
    }

    case BOSS_HURT:
        stopBoss();
        if (updateBossAnimation(deltaTime, BOSS_HURT_FPS, BOSS_SHEET_COLUMNS, false))
            beginBossRetreat();
        return;

    case BOSS_TELEPORT_OUT:
        stopBoss();
        mBossStateTimer -= deltaTime;
        if (mBossStateTimer <= 0.0f)
            finishBossTeleportOut();
        updateBossAnimation(deltaTime, BOSS_IDLE_FPS, BOSS_SHEET_COLUMNS, true);
        return;

    case BOSS_TELEPORT_IN:
        stopBoss();
        mBossStateTimer -= deltaTime;
        updateBossAnimation(deltaTime, BOSS_IDLE_FPS, BOSS_SHEET_COLUMNS, true);
        if (mBossStateTimer <= 0.0f)
        {
            mBossTeleportTimer =
                BOSS_TELEPORT_MIN_INTERVAL +
                nextBossRandom() * (BOSS_TELEPORT_MAX_INTERVAL - BOSS_TELEPORT_MIN_INTERVAL);

            // An ambush follows the teleport with an immediate swing that can be dodged during its wind-up
            if (mBossAmbush)
            {
                mBossAmbush = false;
                beginBossAttack(directionToPlayer);
            }
            else
            {
                setBossState(BOSS_IDLE);
            }
        }
        return;
    default:
        break;
    }

    updateBossMovementStates(deltaTime, directionToPlayer, distanceToPlayer);

    // Teleporting or attacking inside the movement helper changes the state, so only animate real movement states
    if (mBossState == BOSS_IDLE || mBossState == BOSS_WALK ||
        mBossState == BOSS_RUN || mBossState == BOSS_RETREAT)
    {
        updateBossAnimation(deltaTime, getBossAnimationFps(), BOSS_SHEET_COLUMNS, true);

        // Footsteps play while the knight is really moving
        if (GetLength(mBoss->getVelocity()) > 1.0f)
        {
            mBossFootstepTimer -= deltaTime;
            if (mBossFootstepTimer <= 0.0f)
            {
                PlaySound(mBossFootstepSound);
                mBossFootstepTimer =
                    (mBossState == BOSS_RUN || mBossState == BOSS_RETREAT) ? 0.3f : 0.5f;
            }
        }
        else
        {
            mBossFootstepTimer = 0.0f;
        }
    }
}

// Draw the knight's current frame. It fades while teleporting
void Level3::renderBoss()
{
    if (mBoss == nullptr)
        return;

    const Texture2D &texture = getBossTexture();
    if (texture.id == 0)
        return;

    // Frames are stored row by row, with one facing direction per row
    int frameIndex = getBossDirectionRow() * BOSS_SHEET_COLUMNS + mBossAnimationFrame;
    const int frameCount = BOSS_SHEET_ROWS * BOSS_SHEET_COLUMNS;
    if (frameIndex >= frameCount)
        frameIndex = frameCount - 1;

    const Rectangle source = getUVRectangle(
        &texture, frameIndex, BOSS_SHEET_ROWS, BOSS_SHEET_COLUMNS);
    const Vector2 position = mBoss->getPosition();
    const Rectangle destination = {
        position.x - BOSS_DRAW_SIZE / 2.0f,
        position.y - BOSS_DRAW_SIZE / 2.0f,
        BOSS_DRAW_SIZE,
        BOSS_DRAW_SIZE};

    // The knight fades out and back in with a cool blue tint while teleporting
    Color tint = WHITE;
    if (mBossState == BOSS_TELEPORT_OUT || mBossState == BOSS_TELEPORT_IN)
    {
        float progress = 1.0f - mBossStateTimer / BOSS_TELEPORT_FADE_TIME;
        if (progress < 0.0f)
            progress = 0.0f;
        if (progress > 1.0f)
            progress = 1.0f;
        const float visibility = mBossState == BOSS_TELEPORT_OUT ? 1.0f - progress : progress;
        tint = {
            static_cast<unsigned char>(255.0f - 90.0f * (1.0f - visibility)),
            static_cast<unsigned char>(255.0f - 40.0f * (1.0f - visibility)),
            255,
            static_cast<unsigned char>(255.0f * visibility)};
    }

    DrawTexturePro(
        texture,
        source,
        destination,
        {0.0f, 0.0f},
        0.0f,
        tint);
}

// Draw the knight's health bar from Boss 3.png at the bottom center of the screen
// The 128x64 sheet holds the skull frame in y 0 to 35 and a loose fill strip at x 32 to 98, y 42 to 51
void Level3::renderBossHealthBar()
{
    if (mBossDefeated || mBossHealthBar.id == 0)
        return;

    const float displayScale = 3.0f;
    const float frameSourceHeight = 36.0f;
    const float displayWidth = mBossHealthBar.width * displayScale;
    const float displayHeight = frameSourceHeight * displayScale;
    const float screenX = mOrigin.x - displayWidth / 2.0f;
    const float screenY = 2.0f * mOrigin.y - displayHeight - 18.0f;

    // The strip is 10 px tall, exactly as tall as the open space between the frame's top and bottom bars
    // Its usable width stops at x 93 so it ends where the right-hand skulls begin
    const float fillSourceX = 32.0f;
    const float fillSourceY = 42.0f;
    const float fillFullWidth = 62.0f;
    const float fillHeight = 10.0f;
    const float fillDestinationOffsetY = 14.0f;

    // Clamp the ratio so the fill never draws past the frame
    float healthRatio = mBossHealth / BOSS_MAX_HEALTH;
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    // Draw the fill first, cropped from the left, so the skulls and bars sit on top of its edges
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
        "Knight of the Grey Shift",
        static_cast<int>(frameDestination.x),
        static_cast<int>(frameDestination.y),
        24,
        WHITE);
}

// Draw the protagonist health bar in screen space
// The Protag.png sheet holds the frame in x 0 to 49 and a loose red fill capsule at x 50 to 60, y 70 to 120
void Level3::renderHUD()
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

    // Clamp the ratio so a negative or overflowing health value cannot draw outside the tube
    float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float screenX = 14.0f;
    const float screenY = 14.0f;

    // Draw the fill first, cropped from its top, so the frame sits on top of it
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

    // Draw the knight's health bar at the bottom of the screen
    renderBossHealthBar();
}

// Release textures, sounds, player, map, and music owned by this scene
void Level3::shutdown()
{
    mDodgeShader.unload();

    delete mGameState.player;
    mGameState.player = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;

    // Release the knight and everything it owns
    delete mBoss;
    mBoss = nullptr;
    UnloadTexture(mBossIdleTexture);
    mBossIdleTexture = {};
    UnloadTexture(mBossWalkTexture);
    mBossWalkTexture = {};
    UnloadTexture(mBossRunTexture);
    mBossRunTexture = {};
    UnloadTexture(mBossMeleeTexture);
    mBossMeleeTexture = {};
    UnloadTexture(mBossHurtTexture);
    mBossHurtTexture = {};
    UnloadTexture(mBossDieTexture);
    mBossDieTexture = {};
    UnloadTexture(mBossHealthBar);
    mBossHealthBar = {};
    UnloadSound(mBossAttackSound);
    mBossAttackSound = {};
    UnloadSound(mBossFootstepSound);
    mBossFootstepSound = {};
    UnloadSound(mBossTeleportSound);
    mBossTeleportSound = {};
    UnloadSound(mBossLoseHealthSound);
    mBossLoseHealthSound = {};

    // Forget the decorations so shutdown stays safe to call twice
    mProps.clear();

    UnloadTexture(mGrassTexture);
    mGrassTexture = {};
    UnloadTexture(mDecalTexture);
    mDecalTexture = {};
    UnloadTexture(mPlantTexture);
    mPlantTexture = {};
    UnloadTexture(mPropTexture);
    mPropTexture = {};
    UnloadTexture(mWallTexture);
    mWallTexture = {};
    UnloadTexture(mPortalTexture);
    mPortalTexture = {};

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