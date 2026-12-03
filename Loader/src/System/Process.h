#ifndef GONDWANA_LOADER_PROCESS_H
#define GONDWANA_LOADER_PROCESS_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>

namespace Gondwana::Loader::System
{

class Process
{
public:
    struct Thread
    {
        HANDLE handle { nullptr };
        DWORD  id     { 0 };
        DWORD  result { 0 };
    };

    Process(
        std::wstring_view executable,
        std::wstring_view commandLine,
        std::wstring_view workingDirectory,
        bool suspended,
        bool attached
    );

    explicit Process(const PROCESS_INFORMATION processInformation);
    Process();

    class TmpMemory
    {
    public:
        TmpMemory(TmpMemory&& other);
        ~TmpMemory();
        void* Address();
        operator void*();
        operator uintptr_t();

    private:
        friend class Process;

        TmpMemory(Process const& process, size_t size);

        Process const& m_Process;
        void* m_Address;
    };

    ~Process();

    bool Create();
    bool Start();
    void Stop();
    bool Join(unsigned int timeoutMs = INFINITE);

    bool ReadBytes(void* address, void* bytes, size_t size);
    bool WriteBytes(void* address, const void* bytes, size_t size);
    bool ReadBytesFromRPage(void* address, void* bytes, size_t size);
    bool WriteBytesToRWPage(void* address, const void* bytes, size_t size);

    void* Alloc(size_t size) const;
    void Free(void* address) const;
    TmpMemory AllocTmp(size_t size) const;

    Thread StartThread(LPTHREAD_START_ROUTINE function, void* argument) const;
    void JoinThread(Thread& thread) const;
    std::pair<bool, DWORD> SyncThread(LPTHREAD_START_ROUTINE function, void* argument) const;

    HANDLE InjectDll(std::wstring_view dllPath);

private:
    void ResetProcessInformation();

    const bool m_Owned;
    const std::wstring m_Executable;
    const std::wstring m_CommandLine;
    const std::wstring m_WorkingDirectory;
    const bool m_Suspended;
    const bool m_Attached;
    PROCESS_INFORMATION m_ProcessInformation;
};

}

#endif // GONDWANA_LOADER_PROCESS_H