

#include "CS3113/Level1.h"
#include "CS3113/Level2.h"
#include "CS3113/Level3.h"
#include "CS3113/LoseScene.h"
#include "CS3113/MenuScene.h"
#include "CS3113/WinScene.h"

constexpr int SCREEN_WIDTH = 1200,
              SCREEN_HEIGHT = 800,
              FPS = 120;

constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;

constexpr Vector2 ORIGIN = {
    SCREEN_WIDTH / 2.0f,
    SCREEN_HEIGHT / 2.0f};

AppStatus gAppStatus = RUNNING;
float gPreviousTicks = 0.0f;
float gTimeAccumulator = 0.0f;
bool gIsPaused = false;
Camera2D gCamera = {};

// The scene map owns every scene while this pointer selects the active one
Scene *gCurrentScene = nullptr;
std::map<SceneID, Scene *> gLevels;
SceneID gLastPlayedLevel = LEVEL_1;

// Keep the camera centered on fixed-size boss arenas and clamped on larger maps
Vector2 getBoundedCameraTarget(Scene *scene)
{
    if (scene == nullptr)
        return ORIGIN;

    const Vector2 origin = scene->getOrigin();
    Map *map = scene->getState().map;
    if (map == nullptr)
        return origin;

    const float mapWidth = map->getRightBoundary() - map->getLeftBoundary();
    // Single-screen arenas (like Level 1's 1216 px arena in a 1200 px window)
    // stay centered on the scene origin so the walls never slide off-screen
    if (mapWidth <= SCREEN_WIDTH + 64.0f)
        return origin;

    Entity *player = scene->getState().player;
    if (player == nullptr)
        return origin;

    float targetX = player->getPosition().x;
    const float minX = map->getLeftBoundary() + ORIGIN.x;
    const float maxX = map->getRightBoundary() - ORIGIN.x;
    if (targetX < minX)
        targetX = minX;
    if (targetX > maxX)
        targetX = maxX;

    return {targetX, origin.y};
}

// Shut down the old scene before loading the new one
void switchToScene(Scene *scene)
{
    if (scene == nullptr)
    {
        gAppStatus = TERMINATED;
        return;
    }

    if (gCurrentScene != nullptr)
        gCurrentScene->shutdown();

    // Remember the latest arena so the lose screen can restart from there
    for (const std::pair<const SceneID, Scene *> &entry : gLevels)
    {
        if (entry.second == scene &&
            (entry.first == LEVEL_1 ||
             entry.first == LEVEL_2 ||
             entry.first == LEVEL_3))
        {
            gLastPlayedLevel = entry.first;
            break;
        }
    }

    gCurrentScene = scene;
    gCurrentScene->initialise();
    gCamera.target = getBoundedCameraTarget(gCurrentScene);
}

void initialise()
{
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Dreg Rush");
    InitAudioDevice();

    // Store each scene under its named ID
    gLevels[MAIN_MENU] = new MenuScene(ORIGIN, "#1b4998");
    // Create the first boss arena using the shared 1200 by 800 origin
    gLevels[LEVEL_1] = new Level1(ORIGIN, "#C0897E");
    gLevels[LEVEL_2] = new Level2(ORIGIN, "#153b5c");
    gLevels[LEVEL_3] = new Level3(ORIGIN, "#1d2b1f");
    gLevels[LOSE_SCREEN] = new LoseScene(ORIGIN, "#A00000");
    gLevels[WIN_SCREEN] = new WinScene(ORIGIN, "#008000");
    switchToScene(gLevels[MAIN_MENU]);

    // Keep the player centered horizontally in the camera
    gCamera.offset = ORIGIN;
    gCamera.rotation = 0.0f;
    gCamera.zoom = 1.0f;
    SetTargetFPS(FPS);

    // Start the frame timer after the first scene loads
    gPreviousTicks = static_cast<float>(GetTime());
}

void processInput()
{
    if (IsKeyPressed(KEY_Q) || WindowShouldClose())
    {
        gAppStatus = TERMINATED;
        return;
    }

    // Toggle the pause state with P and keep the music at its current position
    if (IsKeyPressed(KEY_P))
    {
        gIsPaused = !gIsPaused;
        const Music activeMusic = gCurrentScene->getState().bgm;
        if (activeMusic.stream.buffer != nullptr)
        {
            // Pause or resume the active streamed track
            if (gIsPaused)
                PauseMusicStream(activeMusic);
            else
                ResumeMusicStream(activeMusic);
        }

        // Reset elapsed time so paused time is not simulated after resuming
        gPreviousTicks = static_cast<float>(GetTime());
        gTimeAccumulator = 0.0f;
        return;
    }

    if (gIsPaused)
        return;

    Entity *player = gCurrentScene->getState().player;

    if (player != nullptr)
    {
        // Number keys switch between the boss levels during gameplay

        SceneID selectedLevel = NO_SCENE;
        if (IsKeyPressed(KEY_ONE))
            // Pressing 1 directly selects the Level 1 boss arena
            selectedLevel = LEVEL_1;

        if (IsKeyPressed(KEY_TWO))
            // Pressing 2 directly selects the Level 2 boss arena
            selectedLevel = LEVEL_2;

        if (IsKeyPressed(KEY_THREE))
            // Pressing 3 directly selects the Level 3 courtyard
            selectedLevel = LEVEL_3;

        if (selectedLevel != NO_SCENE)
        {
            switchToScene(gLevels[selectedLevel]);
            return;
        }

        // Read horizontal and vertical axes independently so diagonal WASD movement works
        Vector2 movementInput = {0.0f, 0.0f};
        if (IsKeyDown(KEY_A))
            movementInput.x -= 1.0f;
        if (IsKeyDown(KEY_D))
            movementInput.x += 1.0f;
        if (IsKeyDown(KEY_W))
            movementInput.y -= 1.0f;
        if (IsKeyDown(KEY_S))
            movementInput.y += 1.0f;

        // Update movement only when not mid-dodge
        player->setTopDownMovement(movementInput);

        // SPACE dodges and J starts a melee attack
        if (IsKeyPressed(KEY_SPACE))
            player->startDodge(movementInput);
        else if (IsKeyPressed(KEY_J))
            player->startAttack();
    }

    // Press enter leaving the menu
    else if (IsKeyPressed(KEY_ENTER))
    {
        // Pick the last played level if on the lose screen, or level 1 otherwise
        const SceneID restartLevel =
            gCurrentScene == gLevels[LOSE_SCREEN] ? gLastPlayedLevel : LEVEL_1;
        gCurrentScene->requestSceneChange(restartLevel);
    }
}

void update()
{
    if (gIsPaused)
    {
        gPreviousTicks = static_cast<float>(GetTime());
        gTimeAccumulator = 0.0f;
        return;
    }

    // Carry leftover time forward so physics uses a fixed update interval
    const float ticks = static_cast<float>(GetTime());
    float deltaTime = ticks - gPreviousTicks;
    gPreviousTicks = ticks;
    deltaTime += gTimeAccumulator;

    while (deltaTime >= FIXED_TIMESTEP)
    {
        gCurrentScene->update(FIXED_TIMESTEP);
        deltaTime -= FIXED_TIMESTEP;

        gCamera.target = getBoundedCameraTarget(gCurrentScene);
    }

    gTimeAccumulator = deltaTime;
}

void render()
{
    BeginDrawing();
    BeginMode2D(gCamera);
    gCurrentScene->render();
    EndMode2D();
    // Draw the HUD outside camera space so it stays fixed on screen
    gCurrentScene->renderHUD();
    if (gIsPaused)
    {
        // Show a screen-space pause prompt while scene rendering is frozen
        DrawText("PAUSED - Press P to resume", 330, 374, 36, BLACK);
        DrawText("PAUSED - Press P to resume", 330, 370, 36, WHITE);
    }
    EndDrawing();
}

void shutdown()
{
    // Delete each scene through the shared base class
    for (std::pair<const SceneID, Scene *> &entry : gLevels)
        delete entry.second;
    gLevels.clear();
    gCurrentScene = nullptr;

    // Close shared devices after every scene has released its own resources
    CloseAudioDevice();
    CloseWindow();
}

int main(void)
{
    initialise();

    while (gAppStatus == RUNNING)
    {
        processInput();
        update();

        // Handle scene changes after the current update finishes
        const SceneID nextSceneID = gCurrentScene->getState().nextSceneID;
        if (nextSceneID != NO_SCENE)
        {
            std::map<SceneID, Scene *>::iterator nextScene =
                gLevels.find(nextSceneID);

            if (nextScene == gLevels.end())
            {
                LOG("Cannot switch: the requested scene ID does not exist.");
                gAppStatus = TERMINATED;
            }
            else
            {
                switchToScene(nextScene->second);
            }
        }

        render();
    }

    shutdown();
    return 0;
}
