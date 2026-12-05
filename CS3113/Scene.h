#ifndef SCENE_H
#define SCENE_H

#include "Entity.h"

// State owned by the active scene
struct GameState
{
    Entity *player = nullptr;
    Map *map = nullptr;
    Music bgm{};
    SceneID nextSceneID = NO_SCENE;
};

// Each scene loads, updates, draws, and releases its own resources
class Scene
{
protected:
    GameState mGameState;
    Vector2 mOrigin;
    const char *mBGColourHexCode;

public:
    Scene();
    Scene(Vector2 origin, const char *bgColourHexCode);
    virtual ~Scene() {}

    virtual void initialise() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render() = 0;

    // renderHUD is called in main AFTER EndMode2D() so anything drawn here is in screen space so it won't move with the camera
    // Scenes that have HUD elements (health bars, boss names, etc.) override this. Others leave it empty
    virtual void renderHUD() {}
    virtual void shutdown() = 0;

    // Read scene state without copying its pointers
    const GameState &getState() const { return mGameState; }
    void requestSceneChange(SceneID sceneID) { mGameState.nextSceneID = sceneID; }
    Vector2 getOrigin() const { return mOrigin; }
    const char *getBGColourHexCode() const { return mBGColourHexCode; }
};

#endif // SCENE_H
