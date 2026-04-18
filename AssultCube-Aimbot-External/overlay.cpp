#include "overlay.h"

#include <d3d11.h>
#include <dxgi.h>

#include "imgui/imgui.h"
#include "imgui/imgui_impl_win32.h"
#include "imgui/imgui_impl_dx11.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

static HWND                    g_Hwnd        = nullptr;
static WNDCLASSEXW              g_Wc          = {};
static ID3D11Device*            g_Device      = nullptr;
static ID3D11DeviceContext*     g_Ctx         = nullptr;
static IDXGISwapChain*          g_SwapChain   = nullptr;
static ID3D11RenderTargetView*  g_RTV         = nullptr;

static int g_LastX = INT_MIN, g_LastY = INT_MIN, g_LastW = 0, g_LastH = 0;
static bool g_Quit = false;

static void CreateRenderTarget()
{
	ID3D11Texture2D* back = nullptr;
	if (SUCCEEDED(g_SwapChain->GetBuffer(0, IID_PPV_ARGS(&back))) && back)
	{
		g_Device->CreateRenderTargetView(back, nullptr, &g_RTV);
		back->Release();
	}
}

static void ReleaseRenderTarget()
{
	if (g_RTV) { g_RTV->Release(); g_RTV = nullptr; }
}

static LRESULT WINAPI WndProc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
	if (ImGui_ImplWin32_WndProcHandler(h, msg, w, l))
		return true;

	switch (msg)
	{
	case WM_DESTROY:
		g_Quit = true;
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcW(h, msg, w, l);
}

bool Overlay_Init()
{
	HINSTANCE hInst = GetModuleHandle(nullptr);

	g_Wc = { sizeof(g_Wc), CS_CLASSDC, WndProc, 0L, 0L,
	         hInst, nullptr, nullptr, nullptr, nullptr, L"ACOverlay", nullptr };
	if (!RegisterClassExW(&g_Wc))
		return false;

	DWORD ex = WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_NOACTIVATE;
	g_Hwnd = CreateWindowExW(ex, g_Wc.lpszClassName, L"ACOverlay", WS_POPUP,
	                         0, 0, 100, 100, nullptr, nullptr, hInst, nullptr);
	if (!g_Hwnd)
	{
		UnregisterClassW(g_Wc.lpszClassName, hInst);
		return false;
	}

	SetLayeredWindowAttributes(g_Hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

	DXGI_SWAP_CHAIN_DESC sd = {};
	sd.BufferCount                        = 2;
	sd.BufferDesc.Width                   = 0;
	sd.BufferDesc.Height                  = 0;
	sd.BufferDesc.Format                  = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferDesc.RefreshRate.Numerator   = 60;
	sd.BufferDesc.RefreshRate.Denominator = 1;
	sd.BufferUsage                        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.OutputWindow                       = g_Hwnd;
	sd.SampleDesc.Count                   = 1;
	sd.Windowed                           = TRUE;
	sd.SwapEffect                         = DXGI_SWAP_EFFECT_DISCARD;

	UINT flags = 0;
#ifdef _DEBUG
	flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

	D3D_FEATURE_LEVEL fl;
	const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
	HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags,
	                                           levels, ARRAYSIZE(levels), D3D11_SDK_VERSION, &sd,
	                                           &g_SwapChain, &g_Device, &fl, &g_Ctx);
	if (FAILED(hr))
	{
		DestroyWindow(g_Hwnd);
		UnregisterClassW(g_Wc.lpszClassName, hInst);
		return false;
	}

	CreateRenderTarget();

	ShowWindow(g_Hwnd, SW_SHOW);
	UpdateWindow(g_Hwnd);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
	io.IniFilename = nullptr;
	ImGui::StyleColorsDark();

	ImGui_ImplWin32_Init(g_Hwnd);
	ImGui_ImplDX11_Init(g_Device, g_Ctx);
	return true;
}

void Overlay_Shutdown()
{
	if (g_Device)
	{
		ImGui_ImplDX11_Shutdown();
		ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext();
	}
	ReleaseRenderTarget();
	if (g_SwapChain) { g_SwapChain->Release(); g_SwapChain = nullptr; }
	if (g_Ctx)       { g_Ctx->Release();       g_Ctx = nullptr; }
	if (g_Device)    { g_Device->Release();    g_Device = nullptr; }
	if (g_Hwnd)      { DestroyWindow(g_Hwnd);  g_Hwnd = nullptr; }
	UnregisterClassW(g_Wc.lpszClassName, GetModuleHandle(nullptr));
}

void Overlay_TrackGameWindow(HWND game)
{
	int w, h;
	POINT tl;

	if (game && IsWindow(game) && !IsIconic(game))
	{
		RECT r;
		if (!GetClientRect(game, &r)) return;
		tl = { r.left, r.top };
		ClientToScreen(game, &tl);
		w = r.right - r.left;
		h = r.bottom - r.top;
	}
	else
	{
		tl.x = 0; tl.y = 0;
		w = GetSystemMetrics(SM_CXSCREEN);
		h = GetSystemMetrics(SM_CYSCREEN);
	}
	if (w <= 0 || h <= 0) return;

	if (!IsWindowVisible(g_Hwnd))
		ShowWindow(g_Hwnd, SW_SHOWNOACTIVATE);

	if (tl.x != g_LastX || tl.y != g_LastY || w != g_LastW || h != g_LastH)
	{
		SetWindowPos(g_Hwnd, HWND_TOPMOST, tl.x, tl.y, w, h, SWP_NOACTIVATE | SWP_SHOWWINDOW);

		if ((w != g_LastW || h != g_LastH) && g_SwapChain)
		{
			ReleaseRenderTarget();
			g_SwapChain->ResizeBuffers(0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN, 0);
			CreateRenderTarget();
		}

		g_LastX = tl.x; g_LastY = tl.y; g_LastW = w; g_LastH = h;
	}
}

struct EnumCtx { DWORD pid; HWND hwnd; };

static BOOL CALLBACK EnumProc(HWND h, LPARAM lp)
{
	EnumCtx* c = (EnumCtx*)lp;
	DWORD p = 0;
	GetWindowThreadProcessId(h, &p);
	if (p == c->pid && IsWindowVisible(h) && GetWindow(h, GW_OWNER) == nullptr)
	{
		RECT r; GetClientRect(h, &r);
		if ((r.right - r.left) > 100 && (r.bottom - r.top) > 100)
		{
			c->hwnd = h;
			return FALSE;
		}
	}
	return TRUE;
}

HWND FindWindowByProcessId(DWORD pid)
{
	EnumCtx c = { pid, nullptr };
	EnumWindows(EnumProc, (LPARAM)&c);
	return c.hwnd;
}

bool Overlay_PumpMessages()
{
	MSG msg;
	while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
		if (msg.message == WM_QUIT)
			g_Quit = true;
	}
	return !g_Quit;
}

bool Overlay_BeginFrame()
{
	if (!g_RTV) return false;
	ImGui_ImplDX11_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();
	return true;
}

void Overlay_EndFrame()
{
	ImGui::Render();

	const float clear[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	g_Ctx->OMSetRenderTargets(1, &g_RTV, nullptr);
	g_Ctx->ClearRenderTargetView(g_RTV, clear);

	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	g_SwapChain->Present(1, 0);
}
