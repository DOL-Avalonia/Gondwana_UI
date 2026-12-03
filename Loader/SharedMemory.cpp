#include "SharedMemory.h"
#include "Log.h"
#include <new>

namespace Gondwana::Loader {

SharedMemory::~SharedMemory()
{
    if (m_View)
    {
        UnmapViewOfFile(m_View);
        m_View = nullptr;
    }
    if (m_MapHandle)
    {
        CloseHandle(m_MapHandle);
        m_MapHandle = nullptr;
    }
}

bool SharedMemory::Initialize()
{
    m_MapHandle = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0,
        sizeof(Core::SharedMemoryMap),
        Core::SharedMemoryName);

    if (!m_MapHandle)
    {
        Logger::log.Write("[Loader] Failed to create shared memory '{}' (err={}).",
            Core::SharedMemoryName, GetLastError());
        return false;
    }

    const bool alreadyExisted = (GetLastError() == ERROR_ALREADY_EXISTS);

    m_View = static_cast<Core::SharedMemoryMap*>(MapViewOfFile(
        m_MapHandle,
        FILE_MAP_ALL_ACCESS,
        0,
        0,
        sizeof(Core::SharedMemoryMap)));

    if (!m_View)
    {
        Logger::log.Write("[Loader] Failed to map shared memory view (err={}).", GetLastError());
        return false;
    }

    if (!alreadyExisted)
    {
        new (m_View) Core::SharedMemoryMap{};
    }

    return true;
}

} // Gondwana::Loader