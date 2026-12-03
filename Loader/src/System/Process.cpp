#include "Process.h"
#include "Log.h"

#include <cstring>
#include <vector>

namespace Gondwana::Loader::System
{

Process::TmpMemory::TmpMemory(TmpMemory&& other) :
    m_Process{other.m_Process},
    m_Address{other.m_Address}
{
    other.m_Address = nullptr;
}

Process::TmpMemory::TmpMemory(Process const& process, size_t size) :
    m_Process{process},
    m_Address{process.Alloc(size)}
{}

Process::TmpMemory::~TmpMemory()
{
    m_Process.Free(m_Address);
}

void* Process::TmpMemory::Address()
{
    return m_Address;
}

Process::TmpMemory::operator void*()
{
    return m_Address;
}

Process::TmpMemory::operator uintptr_t()
{
    return reinterpret_cast<uintptr_t>(m_Address);
}

Process::Process(
    std::wstring_view executable,
    std::wstring_view commandLine,
    std::wstring_view workingDirectory,
    bool suspended,
    bool attached) :
    m_Owned{true},
    m_Executable{executable},
    m_CommandLine{commandLine},
    m_WorkingDirectory{workingDirectory},
    m_Suspended{suspended},
    m_Attached{attached}
{
    ResetProcessInformation();
}

Process::Process(const PROCESS_INFORMATION processInformation) :
    m_Owned{false},
    m_Suspended{false},
    m_Attached{false}
{
    std::memcpy(&m_ProcessInformation, &processInformation, sizeof(PROCESS_INFORMATION));
}

Process::Process() :
    m_Owned{false},
    m_Suspended{false},
    m_Attached{false}
{
    m_ProcessInformation.hProcess = GetCurrentProcess();
    m_ProcessInformation.hThread = GetCurrentThread();
    m_ProcessInformation.dwProcessId = GetProcessId(m_ProcessInformation.hProcess);
    m_ProcessInformation.dwThreadId = GetThreadId(m_ProcessInformation.hThread);
}

Process::~Process()
{
    if (m_Owned)
    {
        if (m_ProcessInformation.hThread != nullptr)
            CloseHandle(m_ProcessInformation.hThread);
        if (m_ProcessInformation.hProcess != nullptr)
            CloseHandle(m_ProcessInformation.hProcess);
        ResetProcessInformation();
    }
}

bool Process::Create()
{
    if (m_ProcessInformation.hProcess != nullptr)
        return false;

    const DWORD creationFlags = NORMAL_PRIORITY_CLASS | (m_Suspended ? CREATE_SUSPENDED : 0);

    STARTUPINFOW startupInfo{};
    startupInfo.cb = sizeof(STARTUPINFOW);

    // CreateProcessW requires a modifiable wide-char buffer for lpCommandLine
    std::vector<wchar_t> mutableCmdLine(m_CommandLine.begin(), m_CommandLine.end());
    mutableCmdLine.push_back(L'\0');

    const BOOL result = CreateProcessW(
        m_Executable.c_str(),
        mutableCmdLine.data(),
        nullptr,
        nullptr,
        FALSE,
        creationFlags,
        nullptr,
        m_WorkingDirectory.empty() ? nullptr : m_WorkingDirectory.c_str(),
        &startupInfo,
        &m_ProcessInformation
    );

    if (result == FALSE)
    {
        Logger::log.Write("[Loader] CreateProcessW failed for '{}' (err={}).",
            m_Executable, GetLastError());
        ResetProcessInformation();
        return false;
    }

    return true;
}

bool Process::Start()
{
    if (m_ProcessInformation.hProcess == nullptr || m_ProcessInformation.hThread == nullptr)
        return false;

    if (ResumeThread(m_ProcessInformation.hThread) == static_cast<DWORD>(-1))
    {
        Logger::log.Write("[Loader] ResumeThread failed (err={}).", GetLastError());
        return false;
    }
    return true;
}

void Process::Stop()
{
    if (m_ProcessInformation.hProcess != nullptr)
    {
        TerminateProcess(m_ProcessInformation.hProcess, 0);
        CloseHandle(m_ProcessInformation.hProcess);
    }
    if (m_ProcessInformation.hThread != nullptr)
    {
        CloseHandle(m_ProcessInformation.hThread);
    }
    ResetProcessInformation();
}

bool Process::Join(unsigned int timeoutMs)
{
    if (m_ProcessInformation.hProcess == nullptr)
        return false;

    return WaitForSingleObject(m_ProcessInformation.hProcess, timeoutMs) == WAIT_OBJECT_0;
}

bool Process::ReadBytes(void* address, void* bytes, size_t size)
{
    if (m_ProcessInformation.hProcess == nullptr)
        return false;

    DWORD oldProtect = 0;
    if (!VirtualProtectEx(m_ProcessInformation.hProcess, address, size, PAGE_READWRITE, &oldProtect))
    {
        Logger::log.Write("[Loader] VirtualProtectEx (Read) failed at {:#010x} (err={}).",
            reinterpret_cast<std::uintptr_t>(address), GetLastError());
        return false;
    }

    const bool result = ReadBytesFromRPage(address, bytes, size);

    DWORD pageRWflags = 0;
    if (!VirtualProtectEx(m_ProcessInformation.hProcess, address, size, oldProtect, &pageRWflags))
    {
        Logger::log.Write("[Loader] Warning: cannot restore protection for {:#010x} ({} bytes).",
            reinterpret_cast<std::uintptr_t>(address), size);
    }

    return result;
}

bool Process::WriteBytes(void* address, const void* bytes, size_t size)
{
    if (m_ProcessInformation.hProcess == nullptr)
        return false;

    DWORD oldProtect = 0;
    if (!VirtualProtectEx(m_ProcessInformation.hProcess, address, size, PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        Logger::log.Write("[Loader] VirtualProtectEx (Write) failed at {:#010x} (err={}).",
            reinterpret_cast<std::uintptr_t>(address), GetLastError());
        return false;
    }

    const bool result = WriteBytesToRWPage(address, bytes, size);
    FlushInstructionCache(m_ProcessInformation.hProcess, address, size);

    DWORD pageRWflags = 0;
    if (!VirtualProtectEx(m_ProcessInformation.hProcess, address, size, oldProtect, &pageRWflags))
    {
        Logger::log.Write("[Loader] Warning: cannot restore protection for {:#010x} ({} bytes).",
            reinterpret_cast<std::uintptr_t>(address), size);
    }

    return result;
}

bool Process::ReadBytesFromRPage(void* address, void* bytes, size_t size)
{
    if (m_ProcessInformation.hProcess == nullptr)
        return false;

    SIZE_T readBytes = 0;
    const BOOL readResult = ReadProcessMemory(
        m_ProcessInformation.hProcess,
        address,
        bytes,
        size,
        &readBytes);

    return (readResult != FALSE) && (readBytes == size);
}

bool Process::WriteBytesToRWPage(void* address, const void* bytes, size_t size)
{
    if (m_ProcessInformation.hProcess == nullptr)
        return false;

    SIZE_T wroteBytes = 0;
    const BOOL writeResult = WriteProcessMemory(
        m_ProcessInformation.hProcess,
        address,
        bytes,
        size,
        &wroteBytes);

    return (writeResult != FALSE) && (wroteBytes == size);
}

void* Process::Alloc(size_t size) const
{
    if (m_ProcessInformation.hProcess == nullptr)
        return nullptr;

    return VirtualAllocEx(m_ProcessInformation.hProcess, nullptr, size, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
}

void Process::Free(void* address) const
{
    if (address == nullptr || m_ProcessInformation.hProcess == nullptr)
        return;

    VirtualFreeEx(m_ProcessInformation.hProcess, address, 0, MEM_RELEASE);
}

Process::TmpMemory Process::AllocTmp(size_t size) const
{
    return TmpMemory{ *this, size };
}

Process::Thread Process::StartThread(LPTHREAD_START_ROUTINE function, void* argument) const
{
    if (m_ProcessInformation.hProcess == nullptr)
        return Thread{};

    Thread result{};
    result.handle = CreateRemoteThread(
        m_ProcessInformation.hProcess,
        nullptr,
        0,
        function,
        argument,
        0,
        &result.id
    );

    if (result.handle == nullptr)
    {
        Logger::log.Write("[Loader] CreateRemoteThread failed (err={}).", GetLastError());
    }

    return result;
}

void Process::JoinThread(Thread& thread) const
{
    if (thread.handle == nullptr)
        return;

    WaitForSingleObject(thread.handle, INFINITE);
    GetExitCodeThread(thread.handle, &thread.result);
    CloseHandle(thread.handle);
    thread.handle = nullptr;
    thread.id = 0;
}

std::pair<bool, DWORD> Process::SyncThread(LPTHREAD_START_ROUTINE function, void* argument) const
{
    auto thread = StartThread(function, argument);
    if (thread.handle == nullptr)
        return { false, 0 };

    JoinThread(thread);
    return { true, thread.result };
}

HANDLE Process::InjectDll(std::wstring_view dllPath)
{
    if (m_ProcessInformation.hProcess == nullptr || dllPath.empty())
        return nullptr;

    constexpr size_t charSize = sizeof(wchar_t);
    const size_t bytesSize = charSize * dllPath.size();

    auto inProcessMemory = AllocTmp(bytesSize + charSize);
    if (static_cast<void*>(inProcessMemory) == nullptr)
    {
        Logger::log.Write("[Loader] InjectDll: VirtualAllocEx failed (err={}).", GetLastError());
        return nullptr;
    }

    if (!WriteBytesToRWPage(inProcessMemory, dllPath.data(), bytesSize))
    {
        Logger::log.Write("[Loader] InjectDll: Failed writing DLL path to target process.");
        return nullptr;
    }

    const wchar_t nullTerminator = L'\0';
    void* trailingZeroAddress = reinterpret_cast<void*>(static_cast<uintptr_t>(inProcessMemory) + bytesSize);
    if (!WriteBytesToRWPage(trailingZeroAddress, &nullTerminator, charSize))
        return nullptr;

    HMODULE kernel32 = GetModuleHandleW(L"kernel32.dll");
    if (kernel32 == nullptr)
        return nullptr;

    FARPROC loadLibrary = GetProcAddress(kernel32, "LoadLibraryW");
    if (loadLibrary == nullptr)
        return nullptr;

    // Safe because both Loader.exe and game.dll are strictly 32-bit (Win32 / WOW64)
    const auto [ok, returnVal] = SyncThread(
        reinterpret_cast<LPTHREAD_START_ROUTINE>(loadLibrary),
        inProcessMemory);

    if (!ok || returnVal == 0)
    {
        Logger::log.Write("[Loader] InjectDll: Remote LoadLibraryW returned NULL.");
        return nullptr;
    }

    return reinterpret_cast<HANDLE>(static_cast<uintptr_t>(returnVal));
}

void Process::ResetProcessInformation()
{
    m_ProcessInformation.dwProcessId = 0;
    m_ProcessInformation.dwThreadId = 0;
    m_ProcessInformation.hProcess = nullptr;
    m_ProcessInformation.hThread = nullptr;
}

}