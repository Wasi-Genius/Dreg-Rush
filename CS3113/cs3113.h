#ifndef CS3113_H
#define CS3113_H

#include "raylib.h"
#include "rlgl.h"
#include "raymath.h"
#include <iostream>
#include <math.h>
#include <time.h>
#include <stdio.h>
#include <map>
#include <vector>
#include <string>

#define LOG(argument) std::cout << argument << '\n'

enum AppStatus   { TERMINATED, RUNNING };
enum TextureType { SINGLE, ATLAS       };
// NO_SCENE keeps scene ID zero available for a real scene
enum SceneID
{
    NO_SCENE = -1,
    MAIN_MENU,
    // LEVEL_1 identifies the top-down Teal Rock boss arena
    LEVEL_1,
    // LEVEL_2 identifies the island boss arena
    LEVEL_2,
    LEVEL_A,
    LEVEL_B,
    LEVEL_C,
    LOSE_SCREEN,
    WIN_SCREEN
};

Color     ColorFromHex(const char *hex);
void      Normalise(Vector2 *vector);
float     GetLength(const Vector2 vector);
Rectangle getUVRectangle(const Texture2D *texture, int index, int rows, int cols);

#endif // CS3113_H
