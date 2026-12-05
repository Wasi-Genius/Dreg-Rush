#include "Entity.h"

namespace
{

    // Helper to load one Texture2D per Direction into a map after unloading old ones
    void loadDirectionalTextureMap(
        std::map<Direction, Texture2D> &destinationMap,
        const std::map<Direction, const char *> &texturePaths)
    {
        for (std::pair<const Direction, Texture2D> &entry : destinationMap)
            UnloadTexture(entry.second);
        destinationMap.clear();

        for (std::map<Direction, const char *>::const_iterator it = texturePaths.begin();
             it != texturePaths.end();
             ++it)
        {
            destinationMap[it->first] = LoadTexture(it->second);
        }
    }

    // Convert a movement vector into the closest 4-way sprite Direction
    Direction directionFromVector(Vector2 vector, Direction fallback)
    {
        if (GetLength(vector) <= 0.0f)
            return fallback;

        if (fabs(vector.x) >= fabs(vector.y))
            return vector.x < 0.0f ? LEFT : RIGHT;

        return vector.y < 0.0f ? UP : DOWN;
    }
}

Entity::Entity()
    : mPosition{0.0f, 0.0f},
      mMovement{0.0f, 0.0f},
      mVelocity{0.0f, 0.0f},
      mScale{0.0f, 0.0f},
      mColliderDimensions{0.0f, 0.0f},
      mDirection{RIGHT},
      mFrameSpeed{DEFAULT_FRAME_SPEED},
      mSpeed{DEFAULT_SPEED},
      mEntityType{NONE},
      mAIType{FOLLOWER},
      mAIState{IDLE}
{
}

Entity::~Entity()
{
    for (std::pair<const Direction, Texture2D> &entry : mDirectionalRunTextures)
        UnloadTexture(entry.second);
    mDirectionalRunTextures.clear();

    for (std::pair<const Direction, Texture2D> &entry : mDirectionalIdleTextures)
        UnloadTexture(entry.second);
    mDirectionalIdleTextures.clear();

    for (std::pair<const Direction, Texture2D> &entry : mDirectionalAttackTextures)
        UnloadTexture(entry.second);
    mDirectionalAttackTextures.clear();
}

void Entity::setDirectionalRunAnimations(
    const std::map<Direction, const char *> &texturePaths,
    Vector2 spriteSheetDimensions,
    const std::vector<int> &animationFrames,
    int frameSpeed)
{
    loadDirectionalTextureMap(mDirectionalRunTextures, texturePaths);
    mSpriteSheetDimensions = spriteSheetDimensions;
    mRunAnimationFrames = animationFrames;
    mFrameSpeed = frameSpeed > 0 ? frameSpeed : DEFAULT_FRAME_SPEED;
    mCurrentFrameIndex = 0;
    mAnimationTime = 0.0f;
}

void Entity::setDirectionalIdleAnimations(
    const std::map<Direction, const char *> &texturePaths,
    Vector2 spriteSheetDimensions,
    const std::vector<int> &animationFrames,
    int frameSpeed)
{
    loadDirectionalTextureMap(mDirectionalIdleTextures, texturePaths);
    mIdleSpriteSheetDimensions = spriteSheetDimensions;
    mIdleAnimationFrames = animationFrames;
    mIdleFrameSpeed = frameSpeed > 0 ? frameSpeed : 8;
    mIdleAnimationFrame = 0;
    mIdleAnimationTime = 0.0f;
}

void Entity::setDirectionalAttackAnimations(
    const std::map<Direction, const char *> &texturePaths,
    Vector2 spriteSheetDimensions,
    const std::vector<int> &animationFrames,
    int frameSpeed)
{
    loadDirectionalTextureMap(mDirectionalAttackTextures, texturePaths);
    mAttackSpriteSheetDimensions = spriteSheetDimensions;
    mAttackAnimationFrames = animationFrames;
    mAttackFrameSpeed = frameSpeed > 0 ? frameSpeed : 28;
    mAttackFrameIndex = 0;
    mAttackAnimationTime = 0.0f;
}

void Entity::setTopDownMovement(Vector2 movement)
{
    // Ignore input while mid-dodge so the player cannot stop or steer a dodge
    if (mIsDodging)
        return;

    mMovement = movement;
    if (GetLength(mMovement) > 1.0f)
        normaliseMovement();

    // Do not change facing mid-slash so the sword arc stays aligned with the start direction
    if (!mIsAttacking && GetLength(mMovement) > 0.0f)
        setDirection(directionFromVector(mMovement, mDirection));
}

bool Entity::startAttack()
{
    // Lock out attacks while dodging or while a slash is already playing
    if (mIsDodging || mIsAttacking || mAttackAnimationFrames.empty())
        return false;

    mIsAttacking = true;
    mAttackFrameIndex = 0;
    mAttackAnimationTime = 0.0f;
    mAttackSoundPending = true;
    return true;
}

bool Entity::startDodge(Vector2 inputDirection)
{
    // Prevent re-triggering during an active dash or while cooling down
    if (mIsDodging || mDodgeCooldownTimer > 0.0f)
        return false;

    // A dodge can interrupt an attack so combat stays responsive, but once the dodge begins it cannot be canceled until completion
    mIsAttacking = false;
    mAttackFrameIndex = 0;
    mAttackAnimationTime = 0.0f;

    // Dash in the held WASD direction
    // If none is held, dash forward along mDirection
    Vector2 dashDir = inputDirection;
    if (GetLength(dashDir) > 0.0f)
    {
        Normalise(&dashDir);
        setDirection(directionFromVector(dashDir, mDirection));
    }
    else
    {
        switch (mDirection)
        {
        case LEFT:
            dashDir = {-1.0f, 0.0f};
            break;
        case RIGHT:
            dashDir = {1.0f, 0.0f};
            break;
        case UP:
            dashDir = {0.0f, -1.0f};
            break;
        case DOWN:
        default:
            dashDir = {0.0f, 1.0f};
            break;
        }
    }

    mIsDodging = true;
    mDodgeOrigin = mPosition;
    mDodgeDirection = dashDir;
    mDodgeTimer = 0.0f;
    mMovement = dashDir;
    mDodgeSoundPending = true;
    return true;
}

bool Entity::consumeAttackSoundPending()
{
    const bool pending = mAttackSoundPending;
    mAttackSoundPending = false;
    return pending;
}

bool Entity::consumeDodgeSoundPending()
{
    const bool pending = mDodgeSoundPending;
    mDodgeSoundPending = false;
    return pending;
}

bool Entity::consumeLoseHealthSoundPending()
{
    const bool pending = mLoseHealthSoundPending;
    mLoseHealthSoundPending = false;
    return pending;
}

bool Entity::takeDamage(float amount)
{
    // Dodge window grants invulnerability to damage
    if (isInvulnerable())
        return false;

    // Subtract damage and prevent dip below 0 or above max
    mHealth -= amount;
    if (mHealth < 0.0f)
        mHealth = 0.0f;
    if (mHealth > mMaxHealth)
        mHealth = mMaxHealth;

    // Signal Level1 to play the lose-health sound
    mLoseHealthSoundPending = true;

    // Return true so caller knows protagonist has died
    return mHealth <= 0.0f;
}

bool Entity::isAttackHitActive() const
{
    // In attack1_*.png (8 frames), frames 2..4 are the wide sword-arc frames
    return mIsAttacking && mAttackFrameIndex >= 2 && mAttackFrameIndex <= 4;
}

Rectangle Entity::getAttackHitbox() const
{
    // Project a melee slash box in front of the protagonist's collider
    const Vector2 center = getColliderPosition();
    const float reach = 56.0f;
    const float width = 68.0f;

    switch (mDirection)
    {
    case LEFT:
        return {center.x - reach - 12.0f, center.y - width / 2.0f, reach, width};
    case RIGHT:
        return {center.x + 12.0f, center.y - width / 2.0f, reach, width};
    case UP:
        return {center.x - width / 2.0f, center.y - reach - 12.0f, width, reach};
    case DOWN:
    default:
        return {center.x - width / 2.0f, center.y + 12.0f, width, reach};
    }
}

// Resolve vertical collisions with other entities
void Entity::checkCollisionY(
    Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        // Check each entity in the collision list
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            const Vector2 position = getColliderPosition();
            const Vector2 otherPosition =
                collidableEntity->getColliderPosition();

            // Find the vertical overlap between the colliders
            float yDistance = fabs(position.y - otherPosition.y);
            float yOverlap = fabs(
                yDistance - (mColliderDimensions.y / 2.0f) -
                (collidableEntity->mColliderDimensions.y / 2.0f));

            // Move out of the collision and stop vertical motion
            if (mVelocity.y > 0)
            {
                mPosition.y -= yOverlap;
                mVelocity.y = 0;
            }
            else if (mVelocity.y < 0)
            {
                mPosition.y += yOverlap;
                mVelocity.y = 0;
            }
        }
    }
}

void Entity::checkCollisionX(
    Entity *collidableEntities, int collisionCheckCount)
{
    for (int i = 0; i < collisionCheckCount; i++)
    {
        Entity *collidableEntity = &collidableEntities[i];

        if (isColliding(collidableEntity))
        {
            const Vector2 position = getColliderPosition();
            const Vector2 otherPosition =
                collidableEntity->getColliderPosition();

            // Ignore small vertical overlap while grazing a corner edge
            float yDistance = fabs(position.y - otherPosition.y);
            float yOverlap = fabs(
                yDistance - (mColliderDimensions.y / 2.0f) -
                (collidableEntity->mColliderDimensions.y / 2.0f));

            // Skip horizontal resolution when barely touching vertically
            if (yOverlap < Y_COLLISION_THRESHOLD)
                continue;

            float xDistance = fabs(position.x - otherPosition.x);
            float xOverlap = fabs(
                xDistance - (mColliderDimensions.x / 2.0f) -
                (collidableEntity->mColliderDimensions.x / 2.0f));

            if (mVelocity.x > 0)
            {
                mPosition.x -= xOverlap;
                mVelocity.x = 0;
            }
            else if (mVelocity.x < 0)
            {
                mPosition.x += xOverlap;
                mVelocity.x = 0;
            }
        }
    }
}

void Entity::checkCollisionY(Map *map)
{
    if (map == nullptr)
        return;

    // Inset horizontal corner probes slightly so sliding along a side wall does not catch on wall corners
    const float halfWidth = mColliderDimensions.x / 2.0f;
    const float halfHeight = mColliderDimensions.y / 2.0f;
    const float probeInsetX = halfWidth > 3.0f ? halfWidth - 2.0f : halfWidth;

    const Vector2 position = getColliderPosition();
    Vector2 topCentreProbe = {position.x, position.y - halfHeight};
    Vector2 topLeftProbe = {position.x - probeInsetX, position.y - halfHeight};
    Vector2 topRightProbe = {position.x + probeInsetX, position.y - halfHeight};

    Vector2 bottomCentreProbe = {position.x, position.y + halfHeight};
    Vector2 bottomLeftProbe = {position.x - probeInsetX, position.y + halfHeight};
    Vector2 bottomRightProbe = {position.x + probeInsetX, position.y + halfHeight};

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // Stop upward motion at a solid tile
    if ((map->isSolidTileAt(topCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(topRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y < 0.0f)
    {
        mPosition.y += yOverlap; // push down
        mVelocity.y = 0.0f;
    }

    // Stop downward motion at a solid tile
    if ((map->isSolidTileAt(bottomCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomLeftProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(bottomRightProbe, &xOverlap, &yOverlap)) &&
        mVelocity.y > 0.0f)
    {
        mPosition.y -= yOverlap;
        mVelocity.y = 0.0f;
    }
}

void Entity::checkCollisionX(Map *map)
{
    if (map == nullptr)
        return;

    // Vertical corner probes for smooth wall sliding
    const float halfWidth = mColliderDimensions.x / 2.0f;
    const float halfHeight = mColliderDimensions.y / 2.0f;
    const float probeInsetY = halfHeight > 3.0f ? halfHeight - 2.0f : halfHeight;

    const Vector2 position = getColliderPosition();
    Vector2 leftCentreProbe = {position.x - halfWidth, position.y};
    Vector2 leftTopProbe = {position.x - halfWidth, position.y - probeInsetY};
    Vector2 leftBottomProbe = {position.x - halfWidth, position.y + probeInsetY};

    Vector2 rightCentreProbe = {position.x + halfWidth, position.y};
    Vector2 rightTopProbe = {position.x + halfWidth, position.y - probeInsetY};
    Vector2 rightBottomProbe = {position.x + halfWidth, position.y + probeInsetY};

    float xOverlap = 0.0f;
    float yOverlap = 0.0f;

    // Stop rightward motion at a solid tile
    if ((map->isSolidTileAt(rightCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(rightTopProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(rightBottomProbe, &xOverlap, &yOverlap)) &&
        mVelocity.x > 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x -= xOverlap * 1.01f;
        mVelocity.x = 0.0f;
    }

    // Stop leftward motion at a solid tile
    if ((map->isSolidTileAt(leftCentreProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(leftTopProbe, &xOverlap, &yOverlap) ||
         map->isSolidTileAt(leftBottomProbe, &xOverlap, &yOverlap)) &&
        mVelocity.x < 0.0f && yOverlap >= 0.5f)
    {
        mPosition.x += xOverlap * 1.01f;
        mVelocity.x = 0.0f;
    }
}

// Check whether two active entities overlap
bool Entity::isColliding(Entity *other) const
{
    if (!other->isActive() || other == this)
        return false;

    const Vector2 position = getColliderPosition();
    const Vector2 otherPosition = other->getColliderPosition();
    float xDistance = fabs(position.x - otherPosition.x) -
                      ((mColliderDimensions.x + other->getColliderDimensions().x) / 2.0f);
    float yDistance = fabs(position.y - otherPosition.y) -
                      ((mColliderDimensions.y + other->getColliderDimensions().y) / 2.0f);

    return xDistance < 0.0f && yDistance < 0.0f;
}

// Advance the current movement animation
void Entity::animate(float deltaTime)
{
    if (mRunAnimationFrames.empty())
        return;

    mAnimationTime += deltaTime;
    const float secondsPerFrame = 1.0f / mFrameSpeed;

    while (mAnimationTime >= secondsPerFrame)
    {
        mAnimationTime -= secondsPerFrame;
        mCurrentFrameIndex = (mCurrentFrameIndex + 1) %
                             static_cast<int>(mRunAnimationFrames.size());
    }
}

void Entity::animateIdle(float deltaTime)
{
    if (mIdleAnimationFrames.empty())
        return;

    mIdleAnimationTime += deltaTime;
    const float secondsPerFrame = 1.0f / mIdleFrameSpeed;

    while (mIdleAnimationTime >= secondsPerFrame)
    {
        mIdleAnimationTime -= secondsPerFrame;
        mIdleAnimationFrame = (mIdleAnimationFrame + 1) %
                              static_cast<int>(mIdleAnimationFrames.size());
    }
}

void Entity::animateAttack(float deltaTime)
{
    if (mAttackAnimationFrames.empty())
    {
        mIsAttacking = false;
        return;
    }

    mAttackAnimationTime += deltaTime;
    const float secondsPerFrame = 1.0f / static_cast<float>(mAttackFrameSpeed);

    while (mAttackAnimationTime >= secondsPerFrame && mIsAttacking)
    {
        mAttackAnimationTime -= secondsPerFrame;
        mAttackFrameIndex++;

        if (mAttackFrameIndex >= static_cast<int>(mAttackAnimationFrames.size()))
        {
            mIsAttacking = false;
            mAttackFrameIndex = 0;
            mAttackAnimationTime = 0.0f;
        }
    }
}

void Entity::updateDodge(float deltaTime)
{
    // Tick dodge cooldown while not currently dodging
    if (!mIsDodging)
    {
        if (mDodgeCooldownTimer > 0.0f)
        {
            mDodgeCooldownTimer -= deltaTime;
            if (mDodgeCooldownTimer < 0.0f)
                mDodgeCooldownTimer = 0.0f;
        }
        return;
    }

    mDodgeTimer += deltaTime;

    // End the dodge once its fixed duration finishes
    if (mDodgeTimer >= mDodgeDuration)
    {
        mIsDodging = false;
        mDodgeTimer = 0.0f;
        mDodgeCooldownTimer = mDodgeCooldown;
        mVelocity = {0.0f, 0.0f};
        mMovement = {0.0f, 0.0f};
    }
}

void Entity::displayCollider()
{
    // Draw the entity collision box
    const Vector2 position = getColliderPosition();
    Rectangle colliderBox = {
        position.x - mColliderDimensions.x / 2.0f,
        position.y - mColliderDimensions.y / 2.0f,
        mColliderDimensions.x,
        mColliderDimensions.y};

    DrawRectangleLines(
        colliderBox.x,
        colliderBox.y,
        colliderBox.width,
        colliderBox.height,
        GREEN);
}

void Entity::AIFollow(Entity *target)
{
    if (target == nullptr)
        return;

    switch (mAIState)
    {
    case IDLE:
        if (Vector2Distance(mPosition, target->getPosition()) < 250.0f)
            mAIState = FOLLOWING;
        break;
    case FOLLOWING:
    {
        const Vector2 targetPosition = target->getPosition();
        const Vector2 difference = {
            targetPosition.x - mPosition.x,
            targetPosition.y - mPosition.y};
        const float distance = GetLength(difference);

        if (distance == 0.0f)
        {
            mMovement = {0.0f, 0.0f};
            return;
        }

        mMovement = {
            difference.x / distance,
            difference.y / distance};
        setDirection(directionFromVector(mMovement, mDirection));
        break;
    }
    default:
        break;
    }
}

void Entity::AIFly(Entity *target)
{
    if (target == nullptr)
    {
        mMovement = {0.0f, 0.0f};
        return;
    }

    const Vector2 targetPosition = target->getPosition();
    const float differenceX = targetPosition.x - mPosition.x;
    const float differenceY = targetPosition.y - mPosition.y;
    const float distance = GetLength({differenceX, differenceY});

    if (distance == 0.0f)
    {
        mMovement = {0.0f, 0.0f};
        return;
    }

    mMovement = {differenceX / distance, differenceY / distance};

    if (differenceX < 0.0f)
        setDirection(LEFT);
    else if (differenceX > 0.0f)
        setDirection(RIGHT);
}

void Entity::AIActivate(Entity *target)
{
    switch (mAIType)
    {
    case FOLLOWER:
        AIFollow(target);
        break;
    case FLYER:
        AIFly(target);
        break;
    default:
        break;
    }
}

void Entity::update(
    float deltaTime,
    Entity *player,
    Map *map,
    Entity *collidableEntities,
    int collisionCheckCount)
{
    if (mEntityStatus == INACTIVE)
        return;

    if (mEntityType == NPC)
        AIActivate(player);

    // Update dodge timer before resolving motion
    updateDodge(deltaTime);

    // Flyers move freely while other entities collide with props and solid map tiles
    if (mAIType == FLYER)
    {
        mVelocity = {
            mMovement.x * mSpeed,
            mMovement.y * mSpeed};
        mPosition.x += mVelocity.x * deltaTime;
        mPosition.y += mVelocity.y * deltaTime;
    }
    else
    {
        if (mIsDodging)
        {
            // Ease-out burst speed: fast launch that settles crisply across ~3.4 tiles
            const float progress = mDodgeTimer / mDodgeDuration;
            const float currentSpeed = mDodgePeakSpeed * (1.0f - 0.55f * progress);
            mVelocity = {
                mDodgeDirection.x * currentSpeed,
                mDodgeDirection.y * currentSpeed};
        }
        else if (mIsAttacking)
        {
            // Commit briefly to the sword slash so attacks feel punchy
            mVelocity = {0.0f, 0.0f};
        }
        else
        {
            mVelocity = {
                mMovement.x * mSpeed,
                mMovement.y * mSpeed};
        }

        // Resolve Y then X independently so the protagonist slides smoothly along walls
        mPosition.y += mVelocity.y * deltaTime;
        checkCollisionY(collidableEntities, collisionCheckCount);
        checkCollisionY(map);

        mPosition.x += mVelocity.x * deltaTime;
        checkCollisionX(collidableEntities, collisionCheckCount);
        checkCollisionX(map);
    }

    // Idle animation activates when standing still
    const bool shouldAnimateIdle =
        !mIdleAnimationFrames.empty() &&
        !mIsAttacking &&
        !mIsDodging &&
        GetLength(mMovement) == 0.0f;
    if (shouldAnimateIdle != mIsIdleAnimating)
    {
        mIsIdleAnimating = shouldAnimateIdle;
        mIdleAnimationFrame = 0;
        mIdleAnimationTime = 0.0f;

        if (!mIsIdleAnimating)
        {
            mCurrentFrameIndex = 0;
            mAnimationTime = 0.0f;
        }
    }

    if (mIsAttacking)
        animateAttack(deltaTime);
    else if (mIsDodging)
        mCurrentFrameIndex = 2;
    else if (mIsIdleAnimating)
        animateIdle(deltaTime);
    else if (GetLength(mMovement) != 0.0f)
        animate(deltaTime);
}

void Entity::render()
{
    if (mEntityStatus == INACTIVE)
        return;

    Texture2D texture{};
    int frameIndex = 0;
    Vector2 sheetDimensions{};
    if (mIsAttacking)
    {
        const std::map<Direction, Texture2D>::const_iterator attackTexture =
            mDirectionalAttackTextures.find(mDirection);
        if (attackTexture == mDirectionalAttackTextures.end() ||
            mAttackAnimationFrames.empty())
            return;

        texture = attackTexture->second;
        frameIndex = mAttackAnimationFrames[mAttackFrameIndex];
        sheetDimensions = mAttackSpriteSheetDimensions;
    }
    else if (mIsIdleAnimating)
    {
        const std::map<Direction, Texture2D>::const_iterator idleTexture =
            mDirectionalIdleTextures.find(mDirection);
        if (idleTexture == mDirectionalIdleTextures.end() ||
            mIdleAnimationFrames.empty())
            return;

        texture = idleTexture->second;
        frameIndex = mIdleAnimationFrames[mIdleAnimationFrame];
        sheetDimensions = mIdleSpriteSheetDimensions;
    }
    else
    {
        const std::map<Direction, Texture2D>::const_iterator runTexture =
            mDirectionalRunTextures.find(mDirection);
        if (runTexture == mDirectionalRunTextures.end() ||
            mRunAnimationFrames.empty())
            return;

        texture = runTexture->second;
        frameIndex = mRunAnimationFrames[mCurrentFrameIndex];
        sheetDimensions = mSpriteSheetDimensions;
    }

    if (texture.id == 0)
        return;

    const Rectangle textureArea = getUVRectangle(
        &texture,
        frameIndex,
        static_cast<int>(sheetDimensions.x),
        static_cast<int>(sheetDimensions.y));

    // Apply a subtle stretch and lean while dashing
    Vector2 drawScale = mScale;
    float drawAngle = 0.0f;

    if (mIsDodging)
    {
        if (fabs(mDodgeDirection.x) > fabs(mDodgeDirection.y))
        {
            drawScale = {mScale.x * 1.18f, mScale.y * 0.86f};
            drawAngle = mDodgeDirection.x > 0.0f ? 8.0f : -8.0f;
        }
        else if (fabs(mDodgeDirection.y) > fabs(mDodgeDirection.x))
        {
            drawScale = {mScale.x * 0.88f, mScale.y * 1.15f};
        }
        else
        {
            drawScale = {mScale.x * 1.10f, mScale.y * 0.92f};
            drawAngle = mDodgeDirection.x > 0.0f ? 6.0f : -6.0f;
        }
    }

    // Center the sprite on the entity position
    Rectangle destinationArea = {
        mPosition.x,
        mPosition.y,
        drawScale.x,
        drawScale.y};

    // Rotate around the sprite center
    Vector2 originOffset = {
        drawScale.x / 2.0f,
        drawScale.y / 2.0f};

    DrawTexturePro(
        texture,
        textureArea, destinationArea, originOffset,
        drawAngle, WHITE);
}
