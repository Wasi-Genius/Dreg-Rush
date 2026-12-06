#include "WinScene.h"

WinScene::WinScene(Vector2 origin, const char *bgColourHexCode)
    : Scene{origin, bgColourHexCode} {}

WinScene::~WinScene()
{
    shutdown();
}

void WinScene::initialise()
{
    // Play the victory sound when the scene opens
    mVictorySound = LoadSound("assets/Misc. Sound/Victory Sound.mp3");
    PlaySound(mVictorySound);
    mGameState.nextSceneID = NO_SCENE;
}

void WinScene::update(float) {}

void WinScene::render()
{
    // Show the replay prompt
    ClearBackground(ColorFromHex(mBGColourHexCode));
    DrawText("You Win", 190, 220, 90, WHITE);
    DrawText("Press ENTER to replay", 190, 350, 30, WHITE);
    DrawText("Use 'WASD' keys to move", 190, 420, 30, WHITE);
    DrawText("Use 'SPACE' key to dodge", 190, 460, 30, WHITE);
    DrawText("Use 'J' key to attack", 190, 500, 30, WHITE);
    DrawText("Press 1, 2, or 3 during gameplay to switch levels", 190, 540, 30, WHITE);
    DrawText("Press 'P' to pause or resume", 190, 580, 30, WHITE);
}

void WinScene::shutdown()
{
    // Release the victory sound
    UnloadSound(mVictorySound);
    mVictorySound = {};
    mGameState.nextSceneID = NO_SCENE;
}
