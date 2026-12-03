#include "PatchNewClasses.h"
#include "MemoryMap.h"
#include "../System/Process.h"
#include "Log.h"
#include "GameConsts.h"

#include <cstring>
#include <memory>

namespace Gondwana::Loader 
{

bool PatchNewClasses::Apply(System::Process& process)
{
    Logger::log.Write("[Loader] NewClasses: Applying custom class table (IDs up to 77)...");

    if (m_OldAddress)
    {
        Logger::log.Write("[Loader] NewClasses: Already applied.");
        return false;
    }

    if (!process.ReadBytes(MemoryMap::Classes::ClassNamesRefs[0], &m_OldAddress, sizeof(m_OldAddress)))
    {
        Logger::log.Write("[Loader] NewClasses: Cannot read original class table address.");
        return false;
    }

    Logger::log.Write("[Loader] NewClasses: Original class table at {:#010x}.",
        reinterpret_cast<std::uintptr_t>(m_OldAddress));

    const auto classesCount = static_cast<size_t>(GameData::CharacterClassNames.rbegin()->first) + 1;
    const size_t memSize = ClassStrLen * classesCount;
    m_NewClasses = process.Alloc(memSize);
    if (m_NewClasses == nullptr)
    {
        Logger::log.Write("[Loader] NewClasses: Cannot allocate memory in game process.");
        return false;
    }

    auto newClasses = std::make_unique<char[]>(memSize);
    std::memset(newClasses.get(), 0, memSize);
    for (const auto& [charClass, className] : GameData::CharacterClassNames)
    {
        const auto offset = static_cast<size_t>(charClass) * ClassStrLen;
        const size_t copyLen = (className.size() < ClassStrLen - 1) ? className.size() : (ClassStrLen - 1);
        std::memcpy(newClasses.get() + offset, className.c_str(), copyLen);
    }

    if (!process.WriteBytes(m_NewClasses, newClasses.get(), memSize))
    {
        Logger::log.Write("[Loader] NewClasses: Cannot write class strings into game memory.");
        return false;
    }

    if (!PatchAddress(process, m_NewClasses))
    {
        Logger::log.Write("[Loader] NewClasses: Failed to patch class table references.");
        return false;
    }

    Logger::log.Write("[Loader] NewClasses: Patch applied at {:#010x}.",
        reinterpret_cast<std::uintptr_t>(m_NewClasses));
    return true;
}

bool PatchNewClasses::Undo(System::Process& process)
{
    if (m_OldAddress == nullptr)
        return false;

    PatchAddress(process, m_OldAddress);
    process.Free(m_NewClasses);
    m_NewClasses = nullptr;
    m_OldAddress = nullptr;
    return true;
}

bool PatchNewClasses::PatchAddress(System::Process& process, void* newDataPtr)
{
    for (auto address : MemoryMap::Classes::ClassNamesRefs)
    {
        if (!process.WriteBytes(address, &newDataPtr, sizeof(newDataPtr)))
            return false;
    }
    return true;
}

} // Gondwana::Loader