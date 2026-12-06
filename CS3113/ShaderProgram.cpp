#include "ShaderProgram.h"

ShaderProgram::~ShaderProgram()
{
    unload();
}

bool ShaderProgram::load(
    const char *vertexFilePath,
    const char *fragmentFilePath
)
{
    // Release any previous shader before loading a replacement
    unload();

    mShader = LoadShader(vertexFilePath, fragmentFilePath);
    // A nonzero shader ID indicates that the program loaded successfully
    mIsLoaded = mShader.id > 0;

    if (!mIsLoaded)
        LOG("Failed to load shader program.");

    return mIsLoaded;
}

void ShaderProgram::unload()
{
    // Skip GPU cleanup when no shader was loaded
    if (!mIsLoaded) return;

    UnloadShader(mShader);
    mShader = {};
    mIsLoaded = false;
}

void ShaderProgram::begin() const
{
    // Only enable a valid shader program
    if (!mIsLoaded) return;
    BeginShaderMode(mShader);
}

void ShaderProgram::end() const
{
    // Only end shader mode when this wrapper successfully loaded a program
    if (!mIsLoaded) return;
    EndShaderMode();
}

void ShaderProgram::setVector2(const char *uniformName, Vector2 value) const
{
    if (!mIsLoaded) return;

    // Resolve the GLSL uniform before uploading the vector
    const int location = GetShaderLocation(mShader, uniformName);
    if (location != NOT_LOADED)
        SetShaderValue(mShader, location, &value, SHADER_UNIFORM_VEC2);
}

void ShaderProgram::setFloat(const char *uniformName, float value) const
{
    if (!mIsLoaded) return;

    // Resolve the GLSL uniform before uploading the float
    const int location = GetShaderLocation(mShader, uniformName);
    if (location != NOT_LOADED)
        SetShaderValue(mShader, location, &value, SHADER_UNIFORM_FLOAT);
}

void ShaderProgram::setInt(const char *uniformName, int value) const
{
    if (!mIsLoaded) return;

    // Resolve the GLSL uniform before uploading the integer
    const int location = GetShaderLocation(mShader, uniformName);
    if (location != NOT_LOADED)
        SetShaderValue(mShader, location, &value, SHADER_UNIFORM_INT);
}
