#include "../application/Application.h"
#include "KeyCode_win.h"

#include <Windows.h>
#include <thread>


static Application* g_App = nullptr;

static uint32_t g_Width = 0;
static uint32_t g_Height = 0;

static float g_MouseDeltaX = 0.f;
static float g_MouseDeltaY = 0.f;

namespace Platform
{
	HWND g_hWnd = NULL;

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	Application* GetApplication()
	{
		return g_App;
	}

	void* GetPlatformWindow()
	{
		return g_hWnd;
	}

	void Run(Application& app)
	{
		const wchar_t CLASS_NAME[] = L"MAIN_WINDOW";

		SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

		WNDCLASS wc = { };
		wc.lpfnWndProc = WindowProc;
		wc.hInstance = GetModuleHandle(NULL);
		wc.lpszClassName = CLASS_NAME;

		RegisterClass(&wc);

		g_hWnd = CreateWindowEx(
			0,
			CLASS_NAME,
			L"",
			WS_OVERLAPPEDWINDOW,

			CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,

			NULL,
			NULL,
			GetModuleHandle(NULL),
			NULL
		);

		if (g_hWnd == NULL)
		{
			return;
		}

		RAWINPUTDEVICE rid[1];
		rid[0].usUsagePage = 0x01;
		rid[0].usUsage = 0x02;
		rid[0].dwFlags = RIDEV_INPUTSINK;
		rid[0].hwndTarget = g_hWnd;
		RegisterRawInputDevices(rid, 1, sizeof(rid[0]));

		ShowWindow(g_hWnd, true);

		g_App = &app;

		app.Initialize();
		//std::thread t(Application::Run, std::ref(app));

		MSG msg = { };
		while (true)
		{
			if (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
			{
				if (msg.message == WM_QUIT)
					break;

				TranslateMessage(&msg);
				DispatchMessage(&msg);
			}
			else
			{
				app.OnUpdate();
			}
		}


		app.Stop();
		//t.join();
	}

	float GetScreenWidth()
	{
		return g_Width;
	}

	float GetScreenHeight()
	{
		return g_Height;
	}

	bool IsKeyPressed(InputCode keyCode)
	{
		return GetAsyncKeyState(toWinVk(keyCode));
	}

	void GetMouseDelta(float& x, float& y)
	{
		x = g_MouseDeltaX;
		y = g_MouseDeltaY;

		g_MouseDeltaX = 0;
		g_MouseDeltaY = 0;
	}

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
		switch (uMsg)
		{
		case WM_DESTROY:
			PostQuitMessage(0);
			return 0;

		case WM_SIZE:
		{
			RECT clientRect = {};
			GetClientRect(hwnd, &clientRect);

			g_Width = clientRect.right - clientRect.left;
			g_Height = clientRect.bottom - clientRect.top;

			if (g_App)
				g_App->OnResize(g_Width, g_Height);

			break;
		}
		case WM_INPUT:
		{
			UINT dwSize = 0;

			// TODO: Cleanup
			GetRawInputData((HRAWINPUT)lParam, RID_INPUT, NULL, &dwSize, sizeof(RAWINPUTHEADER));

			LPBYTE lpb = new BYTE[dwSize];
			if (lpb == NULL)
				return 0;

			if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, lpb, &dwSize, sizeof(RAWINPUTHEADER)) != dwSize)
				OutputDebugString(TEXT("GetRawInputData does not return correct size !\n"));

			RAWINPUT* raw = (RAWINPUT*)lpb;

			if (raw->header.dwType == RIM_TYPEMOUSE)
			{
				g_MouseDeltaX = raw->data.mouse.lLastX;
				g_MouseDeltaY = raw->data.mouse.lLastY;
			}


			delete[] lpb;
			break;
		}
		return 0;
		}
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}

}