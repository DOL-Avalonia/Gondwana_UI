#ifndef GONDWANA_CORE_HOOKS_H
#define GONDWANA_CORE_HOOKS_H

#include <cstdint>
#include <vector>

namespace Gondwana::Util::System { class Process; }

namespace Gondwana::Core::Hooks
{

class Hook
{
public:
    enum class Opcode
    {
        CALL
    };

    Hook(void* hookFunction, void* hookingAddress, Opcode opcode);

    bool Apply(Util::System::Process& process);
    bool Undo(Util::System::Process& process);

private:
    void* const  m_HookFunction;
    void* const  m_HookingAddress;
    Opcode const m_Opcode;

    std::int32_t m_OriginalRelOffset { 0 };
    bool         m_IsApplied         { false };
};

extern std::vector<Hook> Hooks;

bool InstallHooks(Util::System::Process& process);
bool RemoveHooks(Util::System::Process& process);

/* DECLARE HOOKS BELOW.
 
   These are imitations of functions called by the game.
   Their addresses will be written over legitimate calls.
   Usually these functions need to call the ones they are
   imitating and return their result back to the hijacked call.

   The function declaration is followed by a comment with
   a legitimate function name which it imitates.
 */

long long int GameStart();                            // Imitates GetGameTicks (0x00731222)
unsigned short WriteReceviedPacket(unsigned short i); // Imitates ntohs
int CraftingLoaded(int a);                            // Imitates LoadCrafting (0x004FBEEF)

}

#endif // GONDWANA_CORE_HOOKS_H
