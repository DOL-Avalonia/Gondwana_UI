#include "Core.h"
#include "Util/Process.h"
#include "GameCalls.h"
#include "Crafting.h"
#include "GameConsts.h"
#include "Network/RealtimeStreamClient.h"
#include "Log.h"

namespace Gondwana::Core
{

std::unique_ptr<Gondwana::Core::Core> s_Core;

Core::Core(Util::System::Process* process) :
    m_Process{process}
{}

void Core::OnCraftingLoaded()
{
    constexpr std::size_t entrySize = sizeof(GameData::Crafting::Crafting);
    const auto baseAddr = reinterpret_cast<std::uintptr_t>(GameCalls::CraftingInfo);

    void* cookingAddress = reinterpret_cast<void*>(
        baseAddr + entrySize * static_cast<std::size_t>(GameData::CraftingSkill::CookingCrafting));
    void* scholarAddress = reinterpret_cast<void*>(
        baseAddr + entrySize * static_cast<std::size_t>(GameData::CraftingSkill::ScholarCrafting));

    bool result = m_Process->WriteBytes(cookingAddress, &GameData::Crafting::Cooking, entrySize);
    result = result && m_Process->WriteBytes(scholarAddress, &GameData::Crafting::Scholar, entrySize);

    if (result)
        Logger::log.Write("[Core] Custom Crafting (Cooking=17, Scholar=18) injected into CraftingInfo table.");
    else
        Logger::log.Write("[Core] ERROR: Failed to write Cooking/Scholar into CraftingInfo table!");
}

void Core::OnGameStarted()
{
    Logger::log.Write("[Core] OnGameStarted reached. Starting Gondwana Realtime Stream Client...");
    Network::RealtimeStreamClient::Start();
}

}