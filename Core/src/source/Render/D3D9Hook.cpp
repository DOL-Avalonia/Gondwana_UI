#include "Render/D3D9Hook.h"
#include "UI/GondwanaOverlay.h"
#include "UI/GondwanaPlayerHud.h"
#include "UI/GondwanaInteractiveWindows.h"
#include "Log.h"

#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "imgui_impl_win32.h"

#include <bit>
#include <cstdint>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Gondwana::Core::Render
{

namespace
{
    using Direct3DCreate9_t = IDirect3D9*(WINAPI*)(UINT);
    using CreateDevice_t    = HRESULT(STDMETHODCALLTYPE*)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
    using Reset_t           = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
    using EndScene_t        = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*);
    using Present_t         = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
    using SetRenderState_t  = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DRENDERSTATETYPE, DWORD);

    Direct3DCreate9_t s_OrigDirect3DCreate9 = nullptr;
    CreateDevice_t    s_OrigCreateDevice    = nullptr;
    Reset_t           s_OrigReset           = nullptr;
    EndScene_t        s_OrigEndScene        = nullptr;
    Present_t         s_OrigPresent         = nullptr;
    SetRenderState_t  s_OrigSetRenderState  = nullptr;

    IDirect3DDevice9* s_Device              = nullptr;
    HWND              s_GameHwnd            = nullptr;
    WNDPROC           s_OrigWndProc         = nullptr;
    bool              s_IsUnicodeWindow     = false;
    bool              s_ImGuiInitialized    = false;
    bool              s_RenderedThisFrame   = false;
    LONG              s_SavedWinStyle       = 0;
    RECT              s_SavedWinRect        {};

    D3DMATRIX         s_ViewMatrix          {};
    D3DMATRIX         s_ProjMatrix          {};
    D3DVIEWPORT9      s_Viewport            {};
    bool              s_MatricesValid       = false;

    EngineRenderSettings s_Settings{};

    void* SwapVTableEntry(void** vtable, size_t index, void* hookFunc)
    {
        DWORD oldProtect = 0;
        if (!VirtualProtect(&vtable[index], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect))
            return nullptr;

        void* original = vtable[index];
        vtable[index] = hookFunc;

        DWORD dummy = 0;
        VirtualProtect(&vtable[index], sizeof(void*), oldProtect, &dummy);
        return original;
    }

    LRESULT CALLBACK Hook_WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (msg == WM_KEYDOWN && (lParam & 0x40000000) == 0)
        {
            if (wParam == VK_F6)  { UI::GondwanaInteractiveWindows::ToggleWiki(); return 0; }
            if (wParam == VK_F7)  { UI::GondwanaInteractiveWindows::ToggleCrafting(); return 0; }
            if (wParam == VK_F8)  { UI::GondwanaInteractiveWindows::ToggleQuestJournal(); return 0; }
            if (wParam == VK_F9)  { UI::GondwanaPlayerHud::ToggleInventoryWindow(); return 0; }
            if (wParam == VK_F11) { UI::GondwanaOverlay::ToggleSettingsWindow(); return 0; }
        }

        if (s_ImGuiInitialized)
        {
            ImGui_ImplWin32_WndProcHandler(hwnd, msg, wParam, lParam);
            const ImGuiIO& io = ImGui::GetIO();

            if (io.WantCaptureMouse)
            {
                switch (msg)
                {
                    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_LBUTTONDBLCLK:
                    case WM_RBUTTONDOWN: case WM_RBUTTONUP: case WM_RBUTTONDBLCLK:
                    case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MOUSEWHEEL:
                        return 1;
                }
            }

            if (io.WantCaptureKeyboard)
            {
                switch (msg)
                {
                    case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR: case WM_SYSKEYDOWN:
                        return 1;
                }
            }
        }

        return s_IsUnicodeWindow
            ? CallWindowProcW(s_OrigWndProc, hwnd, msg, wParam, lParam)
            : CallWindowProcA(s_OrigWndProc, hwnd, msg, wParam, lParam);
    }

    bool IsMainBackBuffer(IDirect3DDevice9* device)
    {
        IDirect3DSurface9* rt = nullptr;
        IDirect3DSurface9* bb = nullptr;
        bool isBackBuffer = true;

        if (SUCCEEDED(device->GetRenderTarget(0, &rt)) &&
            SUCCEEDED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)))
        {
            isBackBuffer = (rt == bb);
        }

        if (rt) rt->Release();
        if (bb) bb->Release();
        return isBackBuffer;
    }

    HRESULT STDMETHODCALLTYPE Hook_Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* params)
    {
        if (s_ImGuiInitialized)
            ImGui_ImplDX9_InvalidateDeviceObjects();

        const HRESULT hr = s_OrigReset(device, params);

        if (SUCCEEDED(hr) && s_ImGuiInitialized)
            ImGui_ImplDX9_CreateDeviceObjects();

        return hr;
    }

    HRESULT STDMETHODCALLTYPE Hook_SetRenderState(IDirect3DDevice9* device, D3DRENDERSTATETYPE state, DWORD value)
    {
        if (state == D3DRS_FOGENABLE && s_Settings.DisableFog)
        {
            return s_OrigSetRenderState(device, state, FALSE);
        }

        if ((state == D3DRS_FOGSTART || state == D3DRS_FOGEND) && s_Settings.FogDistanceScale > 1.01f)
        {
            const float origDist = std::bit_cast<float>(static_cast<std::uint32_t>(value));
            const float scaledDist = origDist * s_Settings.FogDistanceScale;
            value = static_cast<DWORD>(std::bit_cast<std::uint32_t>(scaledDist));
        }

        if (state == D3DRS_AMBIENT && s_Settings.CustomAmbient)
        {
            const auto r = static_cast<int>(s_Settings.AmbientColor[0] * 255.0f);
            const auto g = static_cast<int>(s_Settings.AmbientColor[1] * 255.0f);
            const auto b = static_cast<int>(s_Settings.AmbientColor[2] * 255.0f);
            value = D3DCOLOR_ARGB(255, r, g, b);
        }

        return s_OrigSetRenderState(device, state, value);
    }

    HRESULT STDMETHODCALLTYPE Hook_EndScene(IDirect3DDevice9* device)
    {
        if (!s_RenderedThisFrame && IsMainBackBuffer(device))
        {
            if (!s_ImGuiInitialized)
            {
                D3DDEVICE_CREATION_PARAMETERS cp{};
                if (SUCCEEDED(device->GetCreationParameters(&cp)) && cp.hFocusWindow != nullptr)
                    s_GameHwnd = cp.hFocusWindow;

                if (s_GameHwnd != nullptr)
                {
                    s_IsUnicodeWindow = (IsWindowUnicode(s_GameHwnd) != FALSE);
                    s_OrigWndProc = reinterpret_cast<WNDPROC>(
                        s_IsUnicodeWindow
                            ? SetWindowLongPtrW(s_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Hook_WndProc))
                            : SetWindowLongPtrA(s_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Hook_WndProc)));

                    ImGui::CreateContext();
                    ImGui_ImplWin32_Init(s_GameHwnd);
                    ImGui_ImplDX9_Init(device);
                    UI::GondwanaOverlay::Initialize();

                    s_ImGuiInitialized = true;
                    Logger::log.Write("[D3D9] ImGui initialized on HWND {:#010x} (Unicode={}).",
                        reinterpret_cast<uintptr_t>(s_GameHwnd), s_IsUnicodeWindow);
                }
            }

            if (s_ImGuiInitialized)
            {
                if (SUCCEEDED(device->GetTransform(D3DTS_VIEW, &s_ViewMatrix)) &&
                    SUCCEEDED(device->GetTransform(D3DTS_PROJECTION, &s_ProjMatrix)) &&
                    SUCCEEDED(device->GetViewport(&s_Viewport)))
                {
                    s_MatricesValid = true;
                }

                if (s_Settings.DisableFog)
                    s_OrigSetRenderState(device, D3DRS_FOGENABLE, FALSE);

                if (s_Settings.CustomAmbient)
                {
                    const auto r = static_cast<int>(s_Settings.AmbientColor[0] * 255.0f);
                    const auto g = static_cast<int>(s_Settings.AmbientColor[1] * 255.0f);
                    const auto b = static_cast<int>(s_Settings.AmbientColor[2] * 255.0f);
                    s_OrigSetRenderState(device, D3DRS_AMBIENT, D3DCOLOR_ARGB(255, r, g, b));
                }

                ImGui_ImplDX9_NewFrame();
                ImGui_ImplWin32_NewFrame();
                ImGui::NewFrame();

                UI::GondwanaOverlay::Render();

                ImGui::EndFrame();
                ImGui::Render();
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());

                s_RenderedThisFrame = true;
            }
        }

        return s_OrigEndScene(device);
    }

    HRESULT STDMETHODCALLTYPE Hook_Present(
        IDirect3DDevice9* device, const RECT* src, const RECT* dst, HWND overrideHwnd, const RGNDATA* dirty)
    {
        s_RenderedThisFrame = false;
        return s_OrigPresent(device, src, dst, overrideHwnd, dirty);
    }

    HRESULT STDMETHODCALLTYPE Hook_CreateDevice(
        IDirect3D9* d3d9,
        UINT adapter,
        D3DDEVTYPE deviceType,
        HWND focusWindow,
        DWORD behaviorFlags,
        D3DPRESENT_PARAMETERS* presentParams,
        IDirect3DDevice9** returnedDevice)
    {
        const HRESULT hr = s_OrigCreateDevice(d3d9, adapter, deviceType, focusWindow, behaviorFlags, presentParams, returnedDevice);
        if (SUCCEEDED(hr) && returnedDevice && *returnedDevice)
        {
            s_Device = *returnedDevice;
            s_GameHwnd = focusWindow ? focusWindow : (presentParams ? presentParams->hDeviceWindow : nullptr);

            void** deviceVtbl = *reinterpret_cast<void***>(s_Device);
            if (!s_OrigReset)
            {
                s_OrigReset          = reinterpret_cast<Reset_t>(SwapVTableEntry(deviceVtbl, 16, reinterpret_cast<void*>(&Hook_Reset)));
                s_OrigPresent        = reinterpret_cast<Present_t>(SwapVTableEntry(deviceVtbl, 17, reinterpret_cast<void*>(&Hook_Present)));
                s_OrigEndScene       = reinterpret_cast<EndScene_t>(SwapVTableEntry(deviceVtbl, 42, reinterpret_cast<void*>(&Hook_EndScene)));
                s_OrigSetRenderState = reinterpret_cast<SetRenderState_t>(SwapVTableEntry(deviceVtbl, 57, reinterpret_cast<void*>(&Hook_SetRenderState)));
                Logger::log.Write("[D3D9] Hooked IDirect3DDevice9 VTable (Reset, Present, EndScene, SetRenderState).");
            }
        }
        return hr;
    }
}

void D3D9Hook::SetOriginalDirect3DCreate9(FARPROC origFunc)
{
    if (origFunc && !s_OrigDirect3DCreate9)
        s_OrigDirect3DCreate9 = reinterpret_cast<Direct3DCreate9_t>(origFunc);
}

IDirect3D9* WINAPI D3D9Hook::Hook_Direct3DCreate9(UINT sdkVersion)
{
    if (!s_OrigDirect3DCreate9)
    {
        HMODULE d3d9Mod = GetModuleHandleW(L"d3d9.dll");
        if (!d3d9Mod) d3d9Mod = LoadLibraryW(L"d3d9.dll");
        if (d3d9Mod)
            s_OrigDirect3DCreate9 = reinterpret_cast<Direct3DCreate9_t>(GetProcAddress(d3d9Mod, "Direct3DCreate9"));
    }

    IDirect3D9* d3d9 = s_OrigDirect3DCreate9 ? s_OrigDirect3DCreate9(sdkVersion) : nullptr;
    if (d3d9 && !s_OrigCreateDevice)
    {
        void** d3dVtbl = *reinterpret_cast<void***>(d3d9);
        s_OrigCreateDevice = reinterpret_cast<CreateDevice_t>(
            SwapVTableEntry(d3dVtbl, 16, reinterpret_cast<void*>(&Hook_CreateDevice)));
        Logger::log.Write("[D3D9] Hooked IDirect3D9::CreateDevice.");
    }
    return d3d9;
}

void D3D9Hook::Shutdown()
{
    if (s_GameHwnd && s_OrigWndProc)
    {
        if (s_IsUnicodeWindow)
            SetWindowLongPtrW(s_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_OrigWndProc));
        else
            SetWindowLongPtrA(s_GameHwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(s_OrigWndProc));
        s_OrigWndProc = nullptr;
    }

    if (s_ImGuiInitialized)
    {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        s_ImGuiInitialized = false;
    }
}

HWND D3D9Hook::GetGameWindow() { return s_GameHwnd; }
IDirect3DDevice9* D3D9Hook::GetDevice() { return s_Device; }
EngineRenderSettings& D3D9Hook::Settings() { return s_Settings; }

void D3D9Hook::ApplyBorderlessWindow(bool borderless)
{
    if (!s_GameHwnd) return;

    if (borderless)
    {
        s_SavedWinStyle = GetWindowLongA(s_GameHwnd, GWL_STYLE);
        GetWindowRect(s_GameHwnd, &s_SavedWinRect);

        HMONITOR mon = MonitorFromWindow(s_GameHwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi{ sizeof(mi) };
        GetMonitorInfoA(mon, &mi);

        SetWindowLongA(s_GameHwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(s_GameHwnd, HWND_TOP,
            mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
    else if (s_SavedWinStyle != 0)
    {
        SetWindowLongA(s_GameHwnd, GWL_STYLE, s_SavedWinStyle);
        SetWindowPos(s_GameHwnd, HWND_NOTOPMOST,
            s_SavedWinRect.left, s_SavedWinRect.top,
            s_SavedWinRect.right - s_SavedWinRect.left,
            s_SavedWinRect.bottom - s_SavedWinRect.top,
            SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
}

bool D3D9Hook::WorldToScreen(float worldX, float worldY, float worldZ, float& outX, float& outY)
{
    if (!s_MatricesValid) return false;

    const float vx = worldX * s_ViewMatrix._11 + worldY * s_ViewMatrix._21 + worldZ * s_ViewMatrix._31 + s_ViewMatrix._41;
    const float vy = worldX * s_ViewMatrix._12 + worldY * s_ViewMatrix._22 + worldZ * s_ViewMatrix._32 + s_ViewMatrix._42;
    const float vz = worldX * s_ViewMatrix._13 + worldY * s_ViewMatrix._23 + worldZ * s_ViewMatrix._33 + s_ViewMatrix._43;
    const float vw = worldX * s_ViewMatrix._14 + worldY * s_ViewMatrix._24 + worldZ * s_ViewMatrix._34 + s_ViewMatrix._44;

    const float cx = vx * s_ProjMatrix._11 + vy * s_ProjMatrix._21 + vz * s_ProjMatrix._31 + vw * s_ProjMatrix._41;
    const float cy = vx * s_ProjMatrix._12 + vy * s_ProjMatrix._22 + vz * s_ProjMatrix._32 + vw * s_ProjMatrix._42;
    const float cw = vx * s_ProjMatrix._14 + vy * s_ProjMatrix._24 + vz * s_ProjMatrix._34 + vw * s_ProjMatrix._44;

    if (cw <= 0.001f)
        return false;

    const float ndcX = cx / cw;
    const float ndcY = cy / cw;

    outX = s_Viewport.X + (1.0f + ndcX) * 0.5f * s_Viewport.Width;
    outY = s_Viewport.Y + (1.0f - ndcY) * 0.5f * s_Viewport.Height;
    return true;
}

bool D3D9Hook::GetCameraWorldPosition(float& outCamX, float& outCamY, float& outCamZ)
{
    if (!s_MatricesValid) return false;

    // Eye = -ViewRow4 * Transpose(ViewRotation3x3)
    outCamX = -(s_ViewMatrix._41 * s_ViewMatrix._11 + s_ViewMatrix._42 * s_ViewMatrix._12 + s_ViewMatrix._43 * s_ViewMatrix._13);
    outCamY = -(s_ViewMatrix._41 * s_ViewMatrix._21 + s_ViewMatrix._42 * s_ViewMatrix._22 + s_ViewMatrix._43 * s_ViewMatrix._23);
    outCamZ = -(s_ViewMatrix._41 * s_ViewMatrix._31 + s_ViewMatrix._42 * s_ViewMatrix._32 + s_ViewMatrix._43 * s_ViewMatrix._33);
    return true;
}

} // Gondwana::Core::Render