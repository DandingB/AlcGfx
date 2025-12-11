#pragma once
#include "../application/Application.h"
#include "KeyCode.h"

#include <vector>

namespace Platform
{
    void* GetPlatformWindow();

    void Initalize();
    void Run();

    uint32_t GetScreenWidth();
    uint32_t GetScreenHeight();

    bool IsKeyPressed(InputCode keyCode);
    void GetMouseDelta(float& x, float& y);

    std::vector<std::string> GetDirectoryFiles(std::string dir);
}