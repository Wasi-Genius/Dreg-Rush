#include "Level3.h"

// Create the scene with default world coordinates and a dark forest background.
Level3::Level3() : Scene{{0.0f, 0.0f}, "#1d2b1f"} {}

// Create the scene at the shared game origin.
Level3::Level3(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

// Release scene-owned resources when the scene is deleted.
Level3::~Level3()
{
    shutdown();
}

// Store a tile ID when its row and column are inside the map.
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

// Find the world-space center of a tile.
Vector2 Level3::getTileCenter(float row, float column) const
{
    return {
        mGameState.map->getLeftBoundary() + (column + 0.5f) * LEVEL_3_TILE_SIZE,
        mGameState.map->getTopBoundary() + (row + 0.5f) * LEVEL_3_TILE_SIZE};
}

// Find the world-space top-left corner of a tile.
Vector2 Level3::getTileTopLeft(int row, int column) const
{
    return {
        mGameState.map->getLeftBoundary() + column * LEVEL_3_TILE_SIZE,
        mGameState.map->getTopBoundary() + row * LEVEL_3_TILE_SIZE};
}

// Mark the forest and wall outside the courtyard as solid.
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

// Give each solid prop a small collider at the base of its sprite.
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
        mPropColliders[i].setEntityType(BLOCK);
        mPropColliders[i].setPosition({
            mapLeft + solidPropBases[i][0] * LEVEL_3_TILE_SIZE,
            mapTop + solidPropBases[i][1] * LEVEL_3_TILE_SIZE - colliderHeight / 2.0f});
        mPropColliders[i].setColliderDimensions({
            solidPropBases[i][2],
            colliderHeight});
        mPropColliders[i].setColliderOffset({0.0f, 0.0f});
        mPropColliders[i].activate();
    }
}

// Add one decoration to the list.
void Level3::addProp(
    PropSheet sheet,
    PropLayer layer,
    Rectangle source,
    float column,
    float row)
{
    mProps.push_back({sheet, layer, source, column, row});
}

// Place every decoration and sort the list so props with a lower anchor row come first.
// Every source rectangle is a tight crop of a sprite in the Level 3 art pack.
void Level3::buildPropData()
{
    mProps.clear();

    // Tree crops from the Plants sheet, one set in dark green and one in autumn orange.
    const Rectangle greenTrees[6] = {
        {7.0f, 436.0f, 109.0f, 189.0f}, {127.0f, 433.0f, 118.0f, 150.0f}, {258.0f, 444.0f, 84.0f, 125.0f}, {361.0f, 463.0f, 84.0f, 110.0f}, {459.0f, 472.0f, 73.0f, 99.0f}, {548.0f, 443.0f, 119.0f, 125.0f}};
    const Rectangle autumnTrees[6] = {
        {9.0f, 632.0f, 109.0f, 189.0f}, {129.0f, 632.0f, 118.0f, 150.0f}, {260.0f, 643.0f, 84.0f, 125.0f}, {363.0f, 662.0f, 84.0f, 110.0f}, {461.0f, 671.0f, 73.0f, 99.0f}, {550.0f, 642.0f, 119.0f, 125.0f}};

    // Autumn bushes and stumps from the Plants sheet.
    const Rectangle smallBush = {703.0f, 651.0f, 33.0f, 23.0f};
    const Rectangle mediumBush = {823.0f, 642.0f, 47.0f, 38.0f};
    const Rectangle largeBush = {884.0f, 638.0f, 54.0f, 46.0f};
    const Rectangle smallStump = {698.0f, 751.0f, 23.0f, 23.0f};
    const Rectangle largeStump = {724.0f, 749.0f, 38.0f, 25.0f};

    // Ground layer: a ring of stones with a dais in the middle forms the boss arena.
    addProp(SHEET_PROPS, LAYER_GROUND, {324.0f, 394.0f, 184.0f, 113.0f}, 9.5f, 9.15f);
    addProp(SHEET_PROPS, LAYER_GROUND, {234.0f, 261.0f, 82.0f, 35.0f}, 9.5f, 8.35f);
    // Ground layer: stepping stones lead toward the arena from the south.
    addProp(SHEET_PROPS, LAYER_GROUND, {220.0f, 328.0f, 102.0f, 61.0f}, 9.0f, 11.5f);
    addProp(SHEET_PROPS, LAYER_GROUND, {220.0f, 328.0f, 102.0f, 61.0f}, 10.0f, 12.6f);

    // Backdrop layer: a row of forest trees stands behind the arcade wall.
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[3], 1.2f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[3], 3.0f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[4], 4.8f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[4], 6.6f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[4], 12.4f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[4], 14.2f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, greenTrees[3], 16.0f, 2.35f);
    addProp(SHEET_PLANTS, LAYER_BACKDROP, autumnTrees[3], 17.8f, 2.35f);

    // Standing layer: two angel statues flank the portal.
    addProp(SHEET_PROPS, LAYER_STANDING, {205.0f, 16.0f, 51.0f, 160.0f}, 6.2f, 4.9f);
    addProp(SHEET_PROPS, LAYER_STANDING, {304.0f, 16.0f, 51.0f, 160.0f}, 12.8f, 4.9f);

    // Standing layer: four dark obelisks mark the corners of the arena.
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 4.2f, 6.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 14.8f, 6.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 4.2f, 10.0f);
    addProp(SHEET_PROPS, LAYER_STANDING, {16.0f, 16.0f, 32.0f, 80.0f}, 14.8f, 10.0f);

    // Standing layer: tall rock spires on the sides and small rock piles near the south.
    addProp(SHEET_PROPS, LAYER_STANDING, {2.0f, 376.0f, 59.0f, 70.0f}, 2.0f, 6.8f);
    addProp(SHEET_PROPS, LAYER_STANDING, {113.0f, 380.0f, 59.0f, 66.0f}, 17.1f, 6.9f);
    addProp(SHEET_PROPS, LAYER_STANDING, {2.0f, 449.0f, 62.0f, 28.0f}, 16.3f, 11.2f);
    addProp(SHEET_PROPS, LAYER_STANDING, {0.0f, 482.0f, 64.0f, 30.0f}, 2.9f, 11.3f);

    // Standing layer: large trees frame the left and right edges.
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[3], 0.6f, 5.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[3], 18.4f, 5.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[2], 0.8f, 7.2f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[2], 18.2f, 7.5f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[1], 0.6f, 11.0f);
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[1], 18.4f, 11.2f);

    // Standing layer: bushes, stumps, and small trees fill the south edge and leave the middle open.
    addProp(SHEET_PLANTS, LAYER_STANDING, autumnTrees[4], 1.0f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, smallBush, 3.0f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeBush, 5.0f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeStump, 6.8f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, smallStump, 12.2f, 12.8f);
    addProp(SHEET_PLANTS, LAYER_STANDING, mediumBush, 13.5f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, largeBush, 15.5f, 12.9f);
    addProp(SHEET_PLANTS, LAYER_STANDING, greenTrees[4], 17.6f, 12.9f);

    // Sort the list by anchor row with a simple insertion sort so deeper props draw later.
    // The sort keeps the original order of props that share the same row.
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

// Draw one sprite so its bottom center sits on a tile-unit anchor.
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

// Cover the whole map with the flat green grass tile from the Grass sheet.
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

// Scatter grass tufts and tiny flowers over the courtyard using a repeatable number pattern.
// The center of the arena is skipped so the stone ring stays clean.
void Level3::renderGroundDecals()
{
    if (mDecalTexture.id == 0 || mGameState.map == nullptr)
        return;

    // Eight tuft cells and eight flower cells from the 32 px grid of the decal sheet.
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

        // Skip the middle of the courtyard where the stone ring sits.
        const float tileX = x / LEVEL_3_TILE_SIZE;
        const float tileY = y / LEVEL_3_TILE_SIZE;
        if (tileX >= 7.0f && tileX <= 12.0f && tileY >= 6.0f && tileY <= 10.0f)
            continue;

        // Two out of every three decals are grass tufts and the rest are flowers.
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

// Draw the props of one layer.
// For standing props only the ones behind or in front of the player's feet are drawn.
void Level3::renderProps(PropLayer layer, bool inFrontOfPlayer)
{
    if (mGameState.map == nullptr)
        return;

    // Without a player every standing prop is simply drawn behind.
    const bool hasPlayer = mGameState.player != nullptr;
    const float playerFeetY = hasPlayer
                                  ? mGameState.player->getPosition().y + PLAYER_FEET_OFFSET
                                  : 100000.0f;
    const float mapTop = mGameState.map->getTopBoundary();

    for (const Prop &prop : mProps)
    {
        if (prop.layer != layer)
            continue;

        if (layer == LAYER_STANDING)
        {
            // A prop is in front of the player when its base is lower on screen than the player's feet.
            const float anchorY = mapTop + prop.row * LEVEL_3_TILE_SIZE;
            const bool propIsInFront = anchorY > playerFeetY;
            if (propIsInFront != inFrontOfPlayer)
                continue;
        }
        else if (inFrontOfPlayer)
        {
            continue;
        }

        const Texture2D &texture = prop.sheet == SHEET_PLANTS ? mPlantTexture : mPropTexture;
        if (texture.id == 0)
            continue;

        drawSprite(texture, prop.source, prop.column, prop.row, LEVEL_3_PROP_SCALE);
    }
}

// Draw the north arcade wall as nine arches from the Wall sheet.
// Each 64x64 arch is drawn at 2x, so the row spans most of the map's width.
void Level3::renderWall()
{
    if (mWallTexture.id == 0 || mGameState.map == nullptr)
        return;

    const Vector2 wallTopLeft = getTileTopLeft(WALL_TOP_ROW, 0);
    const float archSize = WALL_ARCH_SOURCE_SIZE * LEVEL_3_TILE_SCALE;
    // Half a tile of margin on each side centers the nine arches in the map.
    const float marginX = (LEVEL_3_MAP_COLUMNS * LEVEL_3_TILE_SIZE - WALL_ARCH_COUNT * archSize) * 0.5f;

    for (int i = 0; i < WALL_ARCH_COUNT; i++)
    {
        // The clean arch strip starts at x 640, y 640 on the Wall sheet.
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

// Draw the animated portal on its rocky mound in front of the wall.
// The opening plays once and then the last dark swirl frames loop.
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

// Load directional player animations and place the player near the south entrance.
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

    // Spawn on the stepping stones at the south of the courtyard facing the portal.
    mGameState.player->setPosition(getTileCenter(10.0f, 9.0f));
    mGameState.player->setDirection(UP);
}

// Load the collision map, decorations, textures, player, effects, and audio for this level.
void Level3::initialise()
{
    buildSolidData();
    buildPropData();

    // The Grass sheet is 1024x512, which is 32 columns by 16 rows of 32 px cells.
    // The map only uses it for collision here, so every nonzero solid cell blocks the player.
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

    // Load every sheet that the level draws directly with DrawTexturePro.
    mGrassTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Grass.png");
    mDecalTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Grass 2 layer.png");
    mPlantTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Plants.png");
    mPropTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Props.png");
    mWallTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/Wall.png");
    mPortalTexture = LoadTexture("assets/Tilesets/Washed Out Tileset/portal-Sheet.png");
    mLevelTime = 0.0f;

    initProtagonist();

    mAttackSound = LoadSound("assets/Audio/Protag Attack.wav");
    mDodgeSound = LoadSound("assets/Audio/Protag Dodge.wav");
    mFootstepSound = LoadSound("assets/Audio/Protag Footstep.wav");
    mFootstepTimer = 0.0f;
    mLoseHealthSound = LoadSound("assets/Audio/Protag Lose Health.wav");

    mPlayerHealthBar = LoadTexture("assets/Health Bars/Protag.png");
    mDodgeShader.load("assets/Shaders/dodge.vs", "assets/Shaders/dodge.fs");

    mGameState.bgm = LoadMusicStream("assets/Music/Boss Music Level 3.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

// Advance music, the portal animation, player movement, and footsteps.
void Level3::update(float deltaTime)
{
    UpdateMusicStream(mGameState.bgm);
    mLevelTime += deltaTime;

    if (mGameState.player == nullptr)
        return;

    // The map blocks the forest edge while narrow colliders block solid prop bases.
    mGameState.player->update(
        deltaTime,
        nullptr,
        mGameState.map,
        mPropColliders,
        LEVEL_3_SOLID_PROP_COUNT);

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

// Draw the ground, backdrop, wall, and portal, then the player sorted against the standing props.
void Level3::render()
{
    ClearBackground(ColorFromHex(mBGColourHexCode));

    const bool hasPlayer = mGameState.player != nullptr;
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

        // Draw the world behind the player in the shader pass that creates the dash pulse.
        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
    }

    renderGroundTiles();
    renderGroundDecals();
    renderProps(LAYER_GROUND, false);
    renderProps(LAYER_BACKDROP, false);
    renderWall();
    renderPortal();
    // Standing props whose bases are above the player's feet are drawn first.
    renderProps(LAYER_STANDING, false);

    if (shaderLoaded)
    {
        mDodgeShader.end();

        if (hasPlayer)
        {
            mDodgeShader.setInt("isPlayer", 1);
            mDodgeShader.begin();
            mGameState.player->render();
            mDodgeShader.end();
        }

        // Standing props whose bases are below the player's feet are drawn over the player.
        mDodgeShader.setInt("isPlayer", 0);
        mDodgeShader.begin();
        renderProps(LAYER_STANDING, true);
        mDodgeShader.end();
    }
    else
    {
        if (hasPlayer)
            mGameState.player->render();
        renderProps(LAYER_STANDING, true);
    }
}

// Draw the protagonist health bar in screen space.
// The Protag.png sheet holds the frame in x 0 to 49 and a loose red fill capsule at x 50 to 60, y 70 to 120.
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

    // Clamp the ratio so a negative or overflowing health value cannot draw outside the tube.
    float healthRatio = mGameState.player->getHealth() / mGameState.player->getMaxHealth();
    if (healthRatio < 0.0f)
        healthRatio = 0.0f;
    if (healthRatio > 1.0f)
        healthRatio = 1.0f;

    const float screenX = 14.0f;
    const float screenY = 14.0f;

    // Draw the fill first, cropped from its top, so the frame sits on top of it.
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
}

// Release textures, sounds, player, map, and music owned by this scene.
void Level3::shutdown()
{
    mDodgeShader.unload();

    delete mGameState.player;
    mGameState.player = nullptr;

    delete mGameState.map;
    mGameState.map = nullptr;

    // Forget the decorations so shutdown stays safe to call twice.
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