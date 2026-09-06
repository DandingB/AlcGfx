#include "Application.h"
#include "../platform/Platform.h"

#include <thread>
#include <chrono>

static Application* g_App = nullptr;

Application::Application()
    : m_Running(true), m_ShouldResize(false)
{
}

void Application::GameLoop()
{
    float delta = 0.0;

    while (m_Running)
    {
        std::chrono::high_resolution_clock::time_point t1 = std::chrono::high_resolution_clock::now();

        //if (delta < 20.0)
        //{
        //    std::chrono::duration<double, std::milli> delta_ms(20.0 - delta);
        //    auto delta_ms_duration = std::chrono::duration_cast<std::chrono::milliseconds>(delta_ms);
        //    std::this_thread::sleep_for(std::chrono::milliseconds(delta_ms_duration.count()));
        //}

        if (m_ShouldResize)
        {
            std::lock_guard<std::mutex> guard(m_ResizeMutex);
            OnResize(m_Width, m_Height);
            m_ShouldResize = false;
        }
        else
        {
            OnUpdate(delta);
        }

        std::chrono::high_resolution_clock::time_point t2 = std::chrono::high_resolution_clock::now();

        std::chrono::duration<float> time_span = std::chrono::duration_cast<std::chrono::duration<float>>(t2 - t1);

        delta = time_span.count();
    }
}

void Application::Resize(uint32_t width, uint32_t height)
{
    std::lock_guard<std::mutex> guard(m_ResizeMutex);
    m_ShouldResize = true;
    m_Width = width;
    m_Height = height;
	printf("Resizing to %d x %d\n", width, height);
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
    app.OnClosing();
}

Application& Application::Get()
{
    return *g_App;
}