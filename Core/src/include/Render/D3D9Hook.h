#ifndef GONDWANA_CORE_RENDER_D3D9HOOK_H
#define GONDWANA_CORE_RENDER_D3D9HOOK_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d9.h>

namespace Gondwana::Core::Render
{

struct EngineRenderSettings
{
    bool  DisableFog        { false };
    float FogDistanceScale  { 1.0f };
    bool  CustomAmbient     { false };
    float AmbientColor[3]   { 0.65f, 0.65f, 0.70f };
    bool  BorderlessWindow  { false };
};

class D3D9Hook
{
public:
    static void SetOriginalDirect3DCreate9(FARPROC origFunc);
    static IDirect3D9* WINAPI Hook_Direct3DCreate9(UINT sdkVersion);

    static void Shutdown();

    static HWND GetGameWindow();
    static IDirect3DDevice9* GetDevice();
    static EngineRenderSettings& Settings();
    static void ApplyBorderlessWindow(bool borderless);

    // Projects 3D world coordinates (X, Y, Z) to 2D screen pixel coordinates (outX, outY).
    // Returns false if the point is behind the camera.
    static bool WorldToScreen(float worldX, float worldY, float worldZ, float& outX, float& outY);

    // Extracts the live camera eye position in D3D9 world space from D3DTS_VIEW.
    static bool GetCameraWorldPosition(float& outCamX, float& outCamY, float& outCamZ);
};

} // Gondwana::Core::Render

#endif // GONDWANA_CORE_RENDER_D3D9HOOK_H