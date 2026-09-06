#pragma once
#include <mutex>
#include <atomic>

class Application 
{
    std::atomic<bool> m_Running;
    std::atomic<bool> m_ShouldResize;

	std::mutex m_ResizeMutex;

    uint32_t m_Width;
    uint32_t m_Height;

public:
    Application();

    virtual void Initialize() = 0;
    virtual void OnUpdate(float delta) = 0;
    virtual void OnResize(uint32_t width, uint32_t height) {};
    virtual void OnClosing() {};

    void Stop() { m_Running = false; }
    void GameLoop();
    void Resize(uint32_t width, uint32_t height);

    static void Run(Application& app);
    static Application& Get();
};

int alc_main();