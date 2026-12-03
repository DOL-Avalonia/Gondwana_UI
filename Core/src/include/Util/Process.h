#ifndef GONDWANA_CORE_UTIL_PROCESS_H
#define GONDWANA_CORE_UTIL_PROCESS_H

#include <cstddef>

namespace Gondwana::Util::System
{

class Process
{
public:
    Process() = default;
    ~Process() = default;

    bool ReadBytes(const void* address, void* buffer, std::size_t size) const;
    bool WriteBytes(void* address, const void* data, std::size_t size) const;
};

}

#endif // GONDWANA_CORE_UTIL_PROCESS_H