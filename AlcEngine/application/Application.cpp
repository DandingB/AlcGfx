#include "Application.h"

Application::Application()
    : m_Running(true)
{
}

void Application::Run(Application& app)
{
    while (app.m_Running)
    {
        app.OnUpdate();
    }
}