#include "Core.h"
#include "Hooks.h"
#include "SharedMemoryMap.h"
#include "Network/RealtimeStreamClient.h"
#include "Render/D3D9Hook.h"
#include "UI/GondwanaOverlay.h"
#include "Util/IatHook.h"
#include "Util/Process.h"
#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <memory>

static std::unique_ptr<Gondwana::Util::System::Process> s_Process;

namespace
{
    Gondwana::Core::SharedMemoryMap ReadSharedConfig()
    {
        Gondwana::Core::SharedMemoryMap cfg{};
        HANDLE hMap = OpenFileMappingA(FILE_MAP_READ, FALSE, Gondwana::Core::SharedMemoryName);
        if (hMap)
        {
            const void* view = MapViewOfFile(hMap, FILE_MAP_READ, 0, 0, sizeof(cfg));
            if (view)
            {
                cfg = *static_cast<const Gondwana::Core::SharedMemoryMap*>(view);
                UnmapViewOfFile(view);
            }
            CloseHandle(hMap);
        }
        return cfg;
    }
}

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved)
{
    switch (reason)
    {
        case DLL_PROCESS_ATTACH:
        {
            DisableThreadLibraryCalls(module);
            Gondwana::Logger::log.InitFile("gondwana_core.log");
            Gondwana::Logger::log.Write("=== Gondwana Core.dll Attached (PID={}) ===", GetCurrentProcessId());

            const auto sharedCfg = ReadSharedConfig();
            Gondwana::Core::UI::GondwanaOverlay::ApplySharedMemoryConfig(sharedCfg);
            Gondwana::Core::Util::IatHook::InstallEarlyProcessHooks(sharedCfg.AllowMultiClient);

            s_Process = std::make_unique<Gondwana::Util::System::Process>();
            Gondwana::Core::s_Core = std::make_unique<Gondwana::Core::Core>(s_Process.get());

            if (!Gondwana::Core::Hooks::InstallHooks(*s_Process))
            {
                Gondwana::Logger::log.Write("[Core] FATAL: Failed to install game hooks!");
            }
            break;
        }

        case DLL_PROCESS_DETACH:
        {
            Gondwana::Core::Network::RealtimeStreamClient::Stop();
            if (reserved == nullptr)
            {
                Gondwana::Core::Render::D3D9Hook::Shutdown();
                if (s_Process)
                    Gondwana::Core::Hooks::RemoveHooks(*s_Process);
            }
            Gondwana::Core::s_Core.reset();
            s_Process.reset();
            break;
        }
    }
    return TRUE;
}