#include "Hooks.h"
#include "GameCalls.h"
#include "Util/Process.h"
#include "Core.h"
#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <windows.h>

namespace Gondwana::Core::Hooks
{

std::vector<Hook> Hooks = 
{
    { reinterpret_cast<void*>(&Hooks::GameStart),      GameCalls::Call_GetGameTicks_GameStart, Hooks::Hook::Opcode::CALL },
    { reinterpret_cast<void*>(&Hooks::CraftingLoaded), GameCalls::Call_LoadCrafting_1,         Hooks::Hook::Opcode::CALL },
    { reinterpret_cast<void*>(&Hooks::CraftingLoaded), GameCalls::Call_LoadCrafting_2,         Hooks::Hook::Opcode::CALL },
};

bool InstallHooks(Util::System::Process& process)
{
    bool result = true;
    for (auto& hook : Hooks)
    {
        result = hook.Apply(process) && result;
    }
    return result;
}

bool RemoveHooks(Util::System::Process& process)
{
    bool result = true;
    for (auto& hook : Hooks)
    {
        result = hook.Undo(process) && result;
    }
    return result;
}

Hook::Hook(void* hookFunction, void* hookingAddress, Opcode opcode) :
    m_HookFunction{hookFunction},
    m_HookingAddress{hookingAddress},
    m_Opcode{opcode}
{}

bool Hook::Apply(Util::System::Process& process)
{
    if (m_IsApplied)
        return true;

    if (!process.ReadBytes(m_HookingAddress, &m_OriginalRelOffset, sizeof(m_OriginalRelOffset)))
        return false;

    std::ptrdiff_t eipOffset = 0;
    switch (m_Opcode)
    {
        case Opcode::CALL: eipOffset = 4; break;
    }

    const auto newRelOffset = static_cast<std::int32_t>(
        reinterpret_cast<std::uintptr_t>(m_HookFunction) -
        (reinterpret_cast<std::uintptr_t>(m_HookingAddress) + eipOffset));

    if (!process.WriteBytes(m_HookingAddress, &newRelOffset, sizeof(newRelOffset)))
        return false;

    m_IsApplied = true;
    Logger::log.Write("[Core] Hook installed at {:#010x} -> {:#010x}",
        reinterpret_cast<std::uintptr_t>(m_HookingAddress),
        reinterpret_cast<std::uintptr_t>(m_HookFunction));
    return true;
}

bool Hook::Undo(Util::System::Process& process)
{
    if (!m_IsApplied)
        return true;

    if (!process.WriteBytes(m_HookingAddress, &m_OriginalRelOffset, sizeof(m_OriginalRelOffset)))
        return false;

    m_IsApplied = false;
    return true;
}

long long int GameStart()
{
    if (s_Core)
        s_Core->OnGameStarted();
    return Gondwana::Core::GameCalls::GetGameTicks();
}

unsigned short WriteReceviedPacket(unsigned short i)
{
    return ntohs(i);
}

int CraftingLoaded(int a)
{
    const int result = Gondwana::Core::GameCalls::LoadCrafting(a);
    if (s_Core)
        s_Core->OnCraftingLoaded();
    return result;
}

}