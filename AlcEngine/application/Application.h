#pragma once
#include <mutex>

class Application 
{
    bool m_Running;
    bool m_ShouldResize;

    uint32_t m_Width;
    uint32_t m_Height;

public:
    Application();

    virtual void Initialize() = 0;
    virtual void OnUpdate() = 0;
    virtual void OnResize(float width, float height) {};

    void Stop() { m_Running = false; } 
    void GameLoop();
    void Resize(uint32_t width, uint32_t height);

    static void Run(Application& app);
    static Application& Get();
}; 