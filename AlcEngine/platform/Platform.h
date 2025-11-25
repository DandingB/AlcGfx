#pragma once
#include "../application/Application.h"
#include "KeyCode.h"

namespace Platform
{
    void* GetPlatformWindow();

    void Initalize();
    void Run();

    float GetScreenWidth();
    float GetScreenHeight();

    bool IsKeyPressed(InputCode keyCode);
    void GetMouseDelta(float& x, float& y);
}