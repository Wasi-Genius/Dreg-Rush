#include "LoseScene.h"

LoseScene::LoseScene(Vector2 origin, const char *bgColourHexCode)
    : Scene{ origin, bgColourHexCode } {}

LoseScene::~LoseScene()
{
    shutdown();
}

void LoseScene::initialise()
{
    // Start the defeat music
    mGameState.bgm = LoadMusicStream("assets/Music/Lose Music.mp3");
    SetMusicVolume(mGameState.bgm, 0.5f);
    PlayMusicStream(mGameState.bgm);
    mGameState.nextSceneID = NO_SCENE;
}

void LoseScene::update(float)
{
    UpdateMusicStream(mGameState.bgm);
}

void LoseScene::render()
{
    // Show the replay prompt
    ClearBackground(ColorFromHex(mBGColourHexCode));
    DrawText("You Lose", 190, 220, 90, WHITE);
    DrawText("Press ENTER to replay", 190, 350, 30, WHITE);
    DrawText("Use 'WASD' keys to move", 190, 420, 30, WHITE);
    DrawText("Use 'SPACE' key to dodge", 190, 460, 30, WHITE);
    DrawText("Use 'J' key to attack", 190, 500, 30, WHITE);
    DrawText("Press 1, 2, or 3 during gameplay to switch levels", 190, 540, 30, WHITE);
    DrawText("Press 'P' to pause or resume", 190, 580, 30, WHITE);
}

void LoseScene::shutdown()
{
    // Release the defeat music
    UnloadMusicStream(mGameState.bgm);
    mGameState.bgm = {};
    mGameState.nextSceneID = NO_SCENE;
}
