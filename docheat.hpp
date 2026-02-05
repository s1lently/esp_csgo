#pragma once
#include <d3d9.h>
#include "help.hpp"
#include "hook.hpp"
#include <stdio.h>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx9.h"
#include "imgui/imgui_impl_win32.h"
#include "esp_core.hpp"
#pragma comment(lib, "d3d9.lib")


IDirect3D9* g_d3d9 = nullptr;
IDirect3DDevice9* g_d3d9device = nullptr;
D3DPRESENT_PARAMETERS g_pst;

inline_hook* g_Reset_hook = nullptr;
inline_hook* g_EndScene_hook = nullptr;

HWND g_game_hwnd = FindWindowW(nullptr, L"Counter-Strike: Global Offensive - Direct3D 9");

WNDPROC g_original_proc = nullptr;

UINT g_count = 0;

// Menu display state / 菜单显示状态
bool g_show_menu = false;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK self_proc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	// Toggle menu with INSERT key
	if (uMsg == WM_KEYDOWN && wParam == VK_INSERT) {
		g_show_menu = !g_show_menu;
		return true;
	}

	if (uMsg == WM_DESTROY) {
		static bool cleaned = false;
		if (!cleaned) {
			cleaned = true;
			ImGui_ImplDX9_Shutdown();
			ImGui_ImplWin32_Shutdown();
			ImGui::DestroyContext();
			delete g_Reset_hook;
			delete g_EndScene_hook;
		}
	}

	// Only handle ImGui input when menu is shown
	if (g_show_menu && ImGui_ImplWin32_WndProcHandler(hWnd, uMsg, wParam, lParam)) {
		return true;
	}

	return CallWindowProcW(g_original_proc, hWnd, uMsg, wParam, lParam);
}

void initialize_imgui(IDirect3DDevice9* d3d9device) {
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO(); (void)io;
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	
	// Cursor configuration
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;  // Prevent ImGui from changing system cursor
	io.MouseDrawCursor = false;  // Don't draw cursor initially
	
	ImGui::StyleColorsDark();
	ImGui_ImplWin32_Init(g_game_hwnd);
	ImGui_ImplDX9_Init(d3d9device);

}

HRESULT __stdcall self_Reset(IDirect3DDevice9* d3d9device,D3DPRESENT_PARAMETERS* pPresentationParameters) {

	g_Reset_hook->restore_address();
	ImGui_ImplDX9_InvalidateDeviceObjects();
	HRESULT result = d3d9device->Reset(pPresentationParameters);
	ImGui_ImplDX9_CreateDeviceObjects();
	g_Reset_hook->modify_address();

	return result;
}

HRESULT __stdcall self_EndScene(IDirect3DDevice9* d3d9device) {
	static bool fisrt_call = true;
	if (fisrt_call) {
		fisrt_call = false;
		initialize_imgui(d3d9device);
		g_original_proc = (WNDPROC)SetWindowLongA(g_game_hwnd, GWL_WNDPROC, (LONG)self_proc);
	}



	g_EndScene_hook->restore_address();
	HRESULT result = d3d9device->EndScene();
	g_EndScene_hook->modify_address();

	ImGui_ImplDX9_NewFrame();
	ImGui_ImplWin32_NewFrame();
	ImGui::NewFrame();

	// Draw ESP every frame
	DrawESP();

	// Menu
	if (g_show_menu) {
		ImGui::Begin("ESP CS:GO");
		ImGui::Text("Menu Key: INSERT");
		ImGui::Separator();
		ImGui::Checkbox("Box ESP", &g_ESP.bBox);
		ImGui::Checkbox("Bone ESP", &g_ESP.bBone);
		ImGui::Checkbox("Snapline", &g_ESP.bSnapline);
		ImGui::End();
	}

	ImGui::Render();
	ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

	return result;
}

unsigned int __stdcall initialize_d3d9(void* data)
{
	g_d3d9 = Direct3DCreate9(D3D_SDK_VERSION);
	check_error(g_d3d9,"d3d9 failed");
	memset(&g_pst,0, sizeof(g_pst));
	g_pst.Windowed = TRUE;
	g_pst.SwapEffect = D3DSWAPEFFECT_DISCARD;
	g_pst.BackBufferFormat = D3DFMT_UNKNOWN;
	HRESULT result = g_d3d9->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, g_game_hwnd,
		D3DCREATE_SOFTWARE_VERTEXPROCESSING, &g_pst, &g_d3d9device);
	check_error(result== 0, "createdevice failed");

	int* d3d9table = (int*)*(int*)g_d3d9;
	int* d3d9devicetable = (int*)*(int*)g_d3d9device;

	g_Reset_hook = new inline_hook(d3d9devicetable[16], (int)self_Reset);
	g_Reset_hook->modify_address();
	g_EndScene_hook = new inline_hook(d3d9devicetable[42], (int)self_EndScene);
	g_EndScene_hook->modify_address();
	return 0;
}

void un_load()
{
	g_Reset_hook->restore_address();
	g_EndScene_hook->restore_address();
}