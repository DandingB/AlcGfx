#pragma once

class Application 
{
    bool m_Running;

public:
    Application();

    virtual void Initialize() = 0;
    virtual void OnUpdate() = 0;
    virtual void OnResize(float width, float height) {};

    void Stop() { m_Running = false; } 

    static void Run(Application& app);
}; 