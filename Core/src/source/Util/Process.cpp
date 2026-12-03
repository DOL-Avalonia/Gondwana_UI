#include "Util/Process.h"
#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdint>
#include <cstring>

namespace Gondwana::Util::System
{

bool Process::ReadBytes(const void* address, void* buffer, std::size_t size) const
{
    if (!address || !buffer || size == 0)
        return false;

    DWORD oldProtect = 0;
    if (!VirtualProtect(const_cast<void*>(address), size, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        Logger::log.Write("[Core] VirtualProtect (Read) failed at {:#010x} (err={}).",
            reinterpret_cast<std::uintptr_t>(address), GetLastError());
        return false;
    }

    std::memcpy(buffer, address, size);

    DWORD dummy = 0;
    VirtualProtect(const_cast<void*>(address), size, oldProtect, &dummy);
    return true;
}

bool Process::WriteBytes(void* address, const void* data, std::size_t size) const
{
    if (!address || !data || size == 0)
        return false;

    DWORD oldProtect = 0;
    if (!VirtualProtect(address, size, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        Logger::log.Write("[Core] VirtualProtect (Write) failed at {:#010x} (err={}).",
            reinterpret_cast<std::uintptr_t>(address), GetLastError());
        return false;
    }

    std::memcpy(address, data, size);
    FlushInstructionCache(GetCurrentProcess(), address, size);

    DWORD dummy = 0;
    if (!VirtualProtect(address, size, oldProtect, &dummy))
    {
        Logger::log.Write("[Core] Warning: could not restore protection at {:#010x}.",
            reinterpret_cast<std::uintptr_t>(address));
    }

    return true;
}

}