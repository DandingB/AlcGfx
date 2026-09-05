#pragma once
#include "../application/Application.h"
#include "KeyCode.h"

#include <vector>
#include <functional>

namespace Platform
{
    void* GetPlatformWindow();

    void Initalize();
    void Run();

    uint32_t GetScreenWidth();
    uint32_t GetScreenHeight();

	void ShowCursor(bool show);

    bool IsKeyPressed(InputCode keyCode);
    void GetMouseDelta(float& x, float& y);
	void SetKeyCallback(std::function<void(KeyState, InputCode)> callback);

    std::vector<std::string> GetDirectoryFiles(std::string dir);
}