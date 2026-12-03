#ifndef GONDWANA_LOADER_SHAREDMEMORY_H
#define GONDWANA_LOADER_SHAREDMEMORY_H

#include "SharedMemoryMap.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace Gondwana::Loader {

class SharedMemory
{
public:
    SharedMemory() = default;
    ~SharedMemory();

    SharedMemory(const SharedMemory&) = delete;
    SharedMemory& operator=(const SharedMemory&) = delete;

    bool Initialize();
    Core::SharedMemoryMap* Data() const { return m_View; }

private:
    HANDLE m_MapHandle { nullptr };
    Core::SharedMemoryMap* m_View { nullptr };
};

} // Gondwana::Loader

#endif // GONDWANA_LOADER_SHAREDMEMORY_H