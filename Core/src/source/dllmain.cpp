#include "Core.h"
#include "Hooks.h"
#include "Util/Process.h"
#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <memory>

static std::unique_ptr<Gondwana::Util::System::Process> s_Process;

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved)
{
    switch (reason)
    {
        case DLL_PROCESS_ATTACH:
        {
            DisableThreadLibraryCalls(module);
            Gondwana::Logger::log.InitFile("gondwana_core.log");
            Gondwana::Logger::log.Write("=== Gondwana Core.dll Attached to game.dll ===");

            s_Process = std::make_unique<Gondwana::Util::System::Process>();
            Gondwana::Core::s_Core = std::make_unique<Gondwana::Core::Core>(s_Process.get());

            if (!Gondwana::Core::Hooks::InstallHooks(*s_Process))
            {
                Gondwana::Logger::log.Write("[Core] FATAL: Failed to install one or more hooks!");
            }
            break;
        }

        case DLL_PROCESS_DETACH:
        {
            // Only unpatch memory if dynamically unloaded (reserved == nullptr), not during process exit
            if (reserved == nullptr && s_Process)
            {
                Gondwana::Core::Hooks::RemoveHooks(*s_Process);
            }
            Gondwana::Core::s_Core.reset();
            s_Process.reset();
            break;
        }
    }
    return TRUE;
}