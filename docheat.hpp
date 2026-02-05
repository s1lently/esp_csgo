#pragma once
#include <d3d11.h>
#include <dxgi.h>
#include "hook.hpp"
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

ID3D11Device* g_d3d = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
ID3D11RenderTargetView* g_rtv = nullptr;
vmt_hook* g_dxgi_hook = nullptr;
x64_detour* g_present = nullptr; 
x64_detour* g_resize = nullptr; 
HWND g_hwnd = nullptr;
WNDPROC g_wndproc = nullptr;
bool g_menu = false;
bool g_init = false;

typedef HRESULT(__stdcall* Present_t)(IDXGISwapChain*, UINT, UINT);
Present_t oPresent;
typedef HRESULT(__stdcall* Resize_t)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
Resize_t oResize;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

inline void RenderMenu() {
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;

    if (ImGui::Begin("ESP Menu", nullptr, flags)) {
        ImGui::TextUnformatted("Press INSERT to toggle menu");
        ImGui::Separator();
        ImGui::TextUnformatted("ESP features coming soon...");
    }
    ImGui::End();
}

LRESULT CALLBACK self_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    if (m == WM_KEYDOWN && wp == VK_INSERT) {
        g_menu = !g_menu;
        return 0;
    }
    if (g_menu && ImGui_ImplWin32_WndProcHandler(w, m, wp, lp)) return true;
    return CallWindowProcW(g_wndproc, w, m, wp, lp);
}

HRESULT __stdcall self_resize(IDXGISwapChain* sc, UINT c, UINT w, UINT h, DXGI_FORMAT f, UINT fl) {
	if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
	HRESULT hr = oResize(sc, c, w, h, f, fl);
    ID3D11Texture2D* buf;
	if (SUCCEEDED(hr) && SUCCEEDED(sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&buf))) {
        g_d3d->CreateRenderTargetView(buf, NULL, &g_rtv);
        buf->Release();
        ImGui_ImplDX11_CreateDeviceObjects();
	}
    return hr;
}

HRESULT __stdcall self_present(IDXGISwapChain* sc, UINT sync, UINT flags) {
    if (!g_init) {
        if (FAILED(sc->GetDevice(__uuidof(ID3D11Device), (void**)&g_d3d))) return oPresent(sc, sync, flags);
        g_d3d->GetImmediateContext(&g_ctx);
        ID3D11Texture2D* buf;
        sc->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&buf);
        g_d3d->CreateRenderTargetView(buf, nullptr, &g_rtv);
        buf->Release();
        DXGI_SWAP_CHAIN_DESC sd; sc->GetDesc(&sd);
        g_hwnd = sd.OutputWindow;
        
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
        ImGui::StyleColorsDark();
        ImGui_ImplWin32_Init(g_hwnd);
        ImGui_ImplDX11_Init(g_d3d, g_ctx);
        g_wndproc = (WNDPROC)SetWindowLongPtr(g_hwnd, GWLP_WNDPROC, (LONG_PTR)self_proc);
        g_init = true;
    }

    if (g_rtv) {
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();

        ImGuiIO& io = ImGui::GetIO();
        ID3D11Resource* res;
        g_rtv->GetResource(&res);
        if (res) {
            D3D11_TEXTURE2D_DESC d; ((ID3D11Texture2D*)res)->GetDesc(&d); res->Release();
            RECT cr; GetClientRect(g_hwnd, &cr);
            float cw = (float)(cr.right - cr.left), ch = (float)(cr.bottom - cr.top);

            if (cw > 0 && ch > 0) {
                io.DisplaySize = ImVec2((float)d.Width, (float)d.Height);
                float sx = d.Width / cw, sy = d.Height / ch;
                if (sx != 1.0f || sy != 1.0f) {
                    POINT pt;
                    if (GetCursorPos(&pt) && ScreenToClient(g_hwnd, &pt))
                        io.AddMousePosEvent(pt.x * sx, pt.y * sy);
                }
            }
        }

        ImGui::NewFrame();
        if (g_menu) {
            RenderMenu();
        }

        ImGui::Render();
        g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
    return oPresent(sc, sync, flags);
}

void* resolve_e9(void* addr) {
    if (!addr) return nullptr;
    unsigned char* b = (unsigned char*)addr;
    while (b[0] == 0xE9) {
        addr = (void*)((uintptr_t)addr + 5 + *(int32_t*)(b + 1));
        b = (unsigned char*)addr;
    }
    return addr;
}

unsigned __stdcall initialize_dx11(void*) {
    Sleep(3000);
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_CLASSDC, DefWindowProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"D", nullptr };
    RegisterClassEx(&wc);
    HWND hwnd = CreateWindow(wc.lpszClassName, L"D", WS_OVERLAPPEDWINDOW, 0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    HRESULT hr;
    IDXGISwapChain* sc = nullptr; ID3D11Device* dev = nullptr; ID3D11DeviceContext* ctx = nullptr;
    D3D_FEATURE_LEVEL fl;
    DXGI_SWAP_CHAIN_DESC sd{ 0 };
    sd.BufferCount = 1; sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd; sd.SampleDesc.Count = 1; sd.Windowed = TRUE; sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &sd, &sc, &dev, &fl, &ctx))) {
        g_dxgi_hook = new vmt_hook(sc);
        g_present = new x64_detour();
        if (g_present->hook(resolve_e9(g_dxgi_hook->get_original<void*>(8)), self_present))
            oPresent = g_present->get_original<Present_t>();
        
        g_resize = new x64_detour();
        if (g_resize->hook(resolve_e9(g_dxgi_hook->get_original<void*>(13)), self_resize))
            oResize = g_resize->get_original<Resize_t>();

        dev->Release(); ctx->Release(); sc->Release();
    }
    DestroyWindow(hwnd); UnregisterClass(wc.lpszClassName, wc.hInstance);
    return 0;
}