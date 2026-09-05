#include "../application/Application.h"
#include "KeyCode_win.h"

#include <Windows.h>
#include <thread>
#include <vector>
#include <functional>
#include <chrono>

#define IMGUI_IMPL
#include "imgui/imgui.h"
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


namespace Platform
{
	HWND g_hWnd = NULL;
	static uint32_t g_Width = 0;
	static uint32_t g_Height = 0;
	static float g_MouseDeltaX = 0.f;
	static float g_MouseDeltaY = 0.f;
	static std::function<void(KeyState, InputCode)> g_KeyCallback;

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

	void* GetPlatformWindow()
	{
		return g_hWnd;
	}

	void Initalize()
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
			CW_USEDEFAULT, CW_USEDEFAULT, 2048, 1024,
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
	}

	void Run()
	{
		float delta = 0.0;
		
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
			//else
			//{
			//	std::chrono::high_resolution_clock::time_point t1 = std::chrono::high_resolution_clock::now();
			//	Application::Get().OnUpdate(delta);
			//	std::chrono::high_resolution_clock::time_point t2 = std::chrono::high_resolution_clock::now();
			//	std::chrono::duration<float> time_span = std::chrono::duration_cast<std::chrono::duration<float>>(t2 - t1);
			//	delta = time_span.count();
			//}
		}
	}

	uint32_t GetScreenWidth()
	{
		return g_Width;
	}

	uint32_t GetScreenHeight()
	{
		return g_Height;
	}

	void ShowCursor(bool show)
	{
		::ShowCursor(show);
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

	void SetKeyCallback(std::function<void(KeyState, InputCode)> callback)
	{
		g_KeyCallback = callback;
	}

	std::vector<std::string> GetDirectoryFiles(std::string dir)
	{
		std::vector<std::string> filenames;

		dir += "*";

		WIN32_FIND_DATAA fd;
		HANDLE h = FindFirstFileA(dir.c_str(), &fd);

		if (h != INVALID_HANDLE_VALUE) 
		{
			do {
				filenames.push_back(std::string(fd.cFileName));
			} while (FindNextFileA(h, &fd));
			FindClose(h);
		}

		return filenames;
	}

	LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
	{
#ifdef IMGUI_IMPL
		if (ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam))
			return true;
#endif

		switch (uMsg)
		{
		case WM_CLOSE:
			PostQuitMessage(0);
			return 0;

		case WM_SIZE:
		{
			RECT clientRect = {};
			GetClientRect(hwnd, &clientRect);

			g_Width = clientRect.right - clientRect.left;
			g_Height = clientRect.bottom - clientRect.top;

			Application::Get().Resize(g_Width, g_Height);

			break;
		}
		case WM_KEYDOWN:
		{
			if ((HIWORD(lParam) & KF_REPEAT) == 0)
			{
				g_KeyCallback(KeyState::KEY_PRESSED, fromWinVk((int32_t)wParam));
			}
			break;
		}
		case WM_KEYUP:
		{
			g_KeyCallback(KeyState::KEY_RELEASED, fromWinVk((int32_t)wParam));
			break;
		}
		case WM_LBUTTONDOWN:
		{
			g_KeyCallback(KeyState::KEY_PRESSED, InputCode::MouseButtonLeft);
			break;
		}
		case WM_LBUTTONUP:
		{
			g_KeyCallback(KeyState::KEY_RELEASED, InputCode::MouseButtonLeft);
			break;
		}
		case WM_RBUTTONDOWN:
		{
			g_KeyCallback(KeyState::KEY_PRESSED, InputCode::MouseButtonRight);
			break;
		}
		case WM_RBUTTONUP:
		{
			g_KeyCallback(KeyState::KEY_RELEASED, InputCode::MouseButtonRight);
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
				g_MouseDeltaX += (float)raw->data.mouse.lLastX;
				g_MouseDeltaY += (float)raw->data.mouse.lLastY;
			}


			delete[] lpb;
			break;
		}
		return 0;
		}
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}

}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR pCmdLine, int nCmdShow)
{
	return alc_main();
}
