#include "Application.h"
#include "../platform/Platform.h"

#include <thread>

static Application* g_App = nullptr;

Application::Application()
    : m_Running(true), m_ShouldResize(false)
{
}

void Application::GameLoop()
{
    while (m_Running)
    {
        if (m_ShouldResize)
        {
            OnResize(m_Width, m_Height);
            m_ShouldResize = false;
        }

        OnUpdate();
    }
}

void Application::Resize(uint32_t width, uint32_t height)
{
    m_ShouldResize = true;
    m_Width = width;
    m_Height = height;
}

void Application::Run(Application& app)
{
    g_App = &app;

    Platform::Initalize();

    app.Initialize();

    std::thread t(&Application::GameLoop, std::ref(app));

    Platform::Run();

    app.Stop();
    t.join();
}

Application& Application::Get()
{
    return *g_App;
}