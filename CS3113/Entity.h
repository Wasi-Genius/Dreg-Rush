#ifndef ENTITY_H
#define ENTITY_H

#include "Map.h"

enum Direction
{
    LEFT,
    UP,
    RIGHT,
    DOWN
};
enum EntityStatus
{
    ACTIVE,
    INACTIVE
};
enum EntityType
{
    PLAYER,
    BLOCK,
    NPC,
    NONE
};
enum AIType
{
    FOLLOWER,
    FLYER
};
enum AIState
{
    IDLE,
    FOLLOWING
};

class Entity
{
private:
    // Position and movement values
    Vector2 mPosition;
    Vector2 mMovement;
    Vector2 mVelocity;

    Vector2 mScale;
    Vector2 mColliderDimensions;
    Vector2 mColliderOffset{0.0f, 0.0f};

    // Directional sprite textures and animation data
    Vector2 mSpriteSheetDimensions;
    Vector2 mIdleSpriteSheetDimensions{};
    Vector2 mAttackSpriteSheetDimensions{};

    std::map<Direction, Texture2D> mDirectionalRunTextures;
    std::map<Direction, Texture2D> mDirectionalIdleTextures;
    std::map<Direction, Texture2D> mDirectionalAttackTextures;

    std::vector<int> mRunAnimationFrames;
    std::vector<int> mIdleAnimationFrames;
    std::vector<int> mAttackAnimationFrames;

    int mAttackFrameSpeed = 28;

    Direction mDirection;
    int mFrameSpeed;

    int mCurrentFrameIndex = 0;
    int mIdleAnimationFrame = 0;
    int mAttackFrameIndex = 0;
    float mAnimationTime = 0.0f;
    float mIdleAnimationTime = 0.0f;
    float mAttackAnimationTime = 0.0f;

    bool mIsIdleAnimating = false;
    bool mIsAttacking = false;

    // Fast-paced dodge-dash:
    // While mIsDodging is true:
    //   1. The player moves rapidly in the locked mDodgeDirection
    //   2. Player movement input cannot stop or redirect the dash mid-flight
    //   3. Player attacks are locked out until the dash finishes
    //   4. isInvulnerable() returns true so incoming damage is negated
    //   5. Level1 passes dodge state to dodge.fs so the GPU renders the effect

    bool mIsDodging = false;
    Vector2 mDodgeOrigin{0.0f, 0.0f};
    Vector2 mDodgeDirection{0.0f, 0.0f};
    float mDodgeTimer = 0.0f;
    float mDodgeDuration = 0.18f; // Quick burst (~0.18s across ~3.4 tiles)
    float mDodgePeakSpeed = 1650.0f;
    float mDodgeCooldownTimer = 0.0f;
    float mDodgeCooldown = 0.18f; // Brief recovery before next dodge

    // Audio flags consumed by the owning Scene so audio stays scene-owned
    bool mAttackSoundPending = false;
    bool mDodgeSoundPending = false;
    bool mLoseHealthSoundPending = false;

    // mHealth tracks the protagonist's current hit points (starts at max)
    // mMaxHealth is the ceiling used to calculate the fill ratio for the health bar
    float mHealth = 100.0f;
    float mMaxHealth = 100.0f;

    // Movement and animation settings
    int mSpeed;
    int mIdleFrameSpeed = 8;

    // Entity and AI types
    EntityStatus mEntityStatus = ACTIVE;
    EntityType mEntityType;

    AIType mAIType;
    AIState mAIState;

    bool isColliding(Entity *other) const;
    void checkCollisionY(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionY(Entity *collidableEntity);
    void checkCollisionY(Map *map);

    void checkCollisionX(Entity *collidableEntities, int collisionCheckCount);
    void checkCollisionX(Entity *collidableEntity);
    void checkCollisionX(Map *map);

    void animate(float deltaTime);
    void animateIdle(float deltaTime);
    void animateAttack(float deltaTime);
    void updateDodge(float deltaTime);
    void AIActivate(Entity *target);
    void AIFollow(Entity *target);
    void AIFly(Entity *target);

public:
    static constexpr int DEFAULT_SPEED = 200;
    static constexpr int DEFAULT_FRAME_SPEED = 14;
    static constexpr float Y_COLLISION_THRESHOLD = 0.5f;

    Entity();
    ~Entity();

    void update(
        float deltaTime,
        Entity *player,
        Map *map,
        Entity *collidableEntities,
        int collisionCheckCount,
        Entity *additionalCollidableEntity = nullptr);
    void render();
    void normaliseMovement() { Normalise(&mMovement); }

    // Top-down combat & dodge triggers (return true if the action started)
    bool startAttack();
    bool startDodge(Vector2 inputDirection);

    // Consume sound requests from the owning update loop
    bool consumeAttackSoundPending();
    bool consumeDodgeSoundPending();
    bool consumeLoseHealthSoundPending();

    void activate() { mEntityStatus = ACTIVE; }
    void deactivate() { mEntityStatus = INACTIVE; }
    void displayCollider();

    bool isActive() const { return mEntityStatus == ACTIVE; }
    bool isDodging() const { return mIsDodging; }
    bool isAttacking() const { return mIsAttacking; }

    // Damage negation during a dodge: boss/projectile hits check this
    bool isInvulnerable() const { return mIsDodging; }
    bool collidesWith(Entity *other) const { return isColliding(other); }

    // Health system
    bool takeDamage(float amount);
    float getHealth() const { return mHealth; }
    float getMaxHealth() const { return mMaxHealth; }
    bool isAlive() const { return mHealth > 0.0f; }

    // Dodge state getters uploaded as GLSL uniforms by the active Scene
    Vector2 getDodgeOrigin() const { return mDodgeOrigin; }
    Vector2 getDodgeDirection() const { return mDodgeDirection; }
    float getDodgeProgress() const
    {
        return mDodgeDuration > 0.0f ? (mDodgeTimer / mDodgeDuration) : 0.0f;
    }

    // Active melee strike window & hitbox for boss damage checks
    bool isAttackHitActive() const;
    Rectangle getAttackHitbox() const;

    // Update horizontal/vertical input independently while facing the axis
    void setTopDownMovement(Vector2 movement);

    Vector2 getPosition() const { return mPosition; }
    Vector2 getMovement() const { return mMovement; }
    Vector2 getVelocity() const { return mVelocity; }
    Vector2 getScale() const { return mScale; }
    Vector2 getColliderDimensions() const { return mColliderDimensions; }
    Vector2 getColliderPosition() const
    {
        return {
            mPosition.x + (mDirection == LEFT
                               ? -mColliderOffset.x
                               : mColliderOffset.x),
            mPosition.y + mColliderOffset.y};
    }
    Direction getDirection() const { return mDirection; }

    void setPosition(Vector2 newPosition)
    {
        mPosition = newPosition;
    }
    void setMovement(Vector2 newMovement)
    {
        mMovement = newMovement;
    }
    void setVelocity(Vector2 newVelocity)
    {
        mVelocity = newVelocity;
    }
    void setScale(Vector2 newScale)
    {
        mScale = newScale;
    }

    // Load separate UP/DOWN/LEFT/RIGHT sprite sheets
    void setDirectionalRunAnimations(
        const std::map<Direction, const char *> &texturePaths,
        Vector2 spriteSheetDimensions,
        const std::vector<int> &animationFrames,
        int frameSpeed = 14);
    void setDirectionalIdleAnimations(
        const std::map<Direction, const char *> &texturePaths,
        Vector2 spriteSheetDimensions,
        const std::vector<int> &animationFrames,
        int frameSpeed = 8);
    void setDirectionalAttackAnimations(
        const std::map<Direction, const char *> &texturePaths,
        Vector2 spriteSheetDimensions,
        const std::vector<int> &animationFrames,
        int frameSpeed = 28);

    void setColliderDimensions(Vector2 newDimensions)
    {
        mColliderDimensions = newDimensions;
    }
    void setColliderOffset(Vector2 newOffset)
    {
        mColliderOffset = newOffset;
    }
    void setSpeed(int newSpeed)
    {
        mSpeed = newSpeed;
    }
    void setEntityType(EntityType entityType)
    {
        mEntityType = entityType;
    }
    void setAIState(AIState newState)
    {
        mAIState = newState;
    }
    void setAIType(AIType newType)
    {
        mAIType = newType;
    }
    void setDirection(Direction newDirection)
    {
        mDirection = newDirection;
    }
};

#endif // ENTITY_H
