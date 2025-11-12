#pragma once
#include "../application/Application.h"
#include "KeyCode.h"

namespace Platform
{
    Application* GetApplication();
    void* GetPlatformWindow();

    void Run(Application& app);

    float GetScreenWidth();
    float GetScreenHeight();

    bool IsKeyPressed(InputCode keyCode);
    void GetMouseDelta(float& x, float& y);
}