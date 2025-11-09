
namespace Platform
{
    Application* GetApplication();
    void* GetPlatformWindow();

    void Run(Application& app);

    float GetScreenWidth();
    float GetScreenHeight();
}