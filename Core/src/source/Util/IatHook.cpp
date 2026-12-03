#include "Util/IatHook.h"
#include "Render/D3D9Hook.h"
#include "Log.h"

#include <cstring>
#include <format>
#include <string>

namespace Gondwana::Core::Util
{

namespace
{
    using CreateMutexA_t = HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES, BOOL, LPCSTR);
    using CreateMutexW_t = HANDLE(WINAPI*)(LPSECURITY_ATTRIBUTES, BOOL, LPCWSTR);
    using OpenMutexA_t   = HANDLE(WINAPI*)(DWORD, BOOL, LPCSTR);
    using GetProcAddr_t  = FARPROC(WINAPI*)(HMODULE, LPCSTR);

    CreateMutexA_t s_OrigCreateMutexA = nullptr;
    CreateMutexW_t s_OrigCreateMutexW = nullptr;
    OpenMutexA_t   s_OrigOpenMutexA   = nullptr;
    GetProcAddr_t  s_OrigGetProcAddr  = nullptr;
    bool           s_AllowMultiClient = true;

    bool IsDaocMutexA(LPCSTR name)
    {
        if (!name) return false;
        return (_strnicmp(name, "DAoC", 4) == 0) || (_strnicmp(name, "Camelot", 7) == 0);
    }

    bool IsDaocMutexW(LPCWSTR name)
    {
        if (!name) return false;
        return (_wcsnicmp(name, L"DAoC", 4) == 0) || (_wcsnicmp(name, L"Camelot", 7) == 0);
    }

    HANDLE WINAPI Hook_CreateMutexA(LPSECURITY_ATTRIBUTES attr, BOOL initialOwner, LPCSTR name)
    {
        if (s_AllowMultiClient && IsDaocMutexA(name))
        {
            const std::string uniqueName = std::format("{}_{}", name, GetCurrentProcessId());
            Logger::log.Write("[MultiClient] Renamed mutex '{}' -> '{}'", name, uniqueName);
            return s_OrigCreateMutexA(attr, initialOwner, uniqueName.c_str());
        }
        return s_OrigCreateMutexA(attr, initialOwner, name);
    }

    HANDLE WINAPI Hook_CreateMutexW(LPSECURITY_ATTRIBUTES attr, BOOL initialOwner, LPCWSTR name)
    {
        if (s_AllowMultiClient && IsDaocMutexW(name))
        {
            const std::wstring uniqueName = std::wstring(name) + L"_" + std::to_wstring(GetCurrentProcessId());
            return s_OrigCreateMutexW(attr, initialOwner, uniqueName.c_str());
        }
        return s_OrigCreateMutexW(attr, initialOwner, name);
    }

    HANDLE WINAPI Hook_OpenMutexA(DWORD access, BOOL inherit, LPCSTR name)
    {
        if (s_AllowMultiClient && IsDaocMutexA(name))
        {
            SetLastError(ERROR_FILE_NOT_FOUND);
            return nullptr;
        }
        return s_OrigOpenMutexA(access, inherit, name);
    }

    FARPROC WINAPI Hook_GetProcAddress(HMODULE module, LPCSTR procName)
    {
        FARPROC real = s_OrigGetProcAddr(module, procName);
        if (real && (reinterpret_cast<uintptr_t>(procName) > 0xFFFF))
        {
            if (std::strcmp(procName, "Direct3DCreate9") == 0)
            {
                Render::D3D9Hook::SetOriginalDirect3DCreate9(real);
                return reinterpret_cast<FARPROC>(&Render::D3D9Hook::Hook_Direct3DCreate9);
            }
        }
        return real;
    }
}

void* IatHook::PatchImport(HMODULE targetModule, const char* dllName, const char* funcName, void* newFunc)
{
    if (!targetModule || !dllName || !funcName || !newFunc)
        return nullptr;

    auto* base = reinterpret_cast<BYTE*>(targetModule);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (dos->e_magic != IMAGE_DOS_SIGNATURE)
        return nullptr;

    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE)
        return nullptr;

    const auto& importDir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    if (importDir.VirtualAddress == 0 || importDir.Size == 0)
        return nullptr;

    auto* desc = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + importDir.VirtualAddress);
    for (; desc->Name != 0; ++desc)
    {
        const char* importedDll = reinterpret_cast<const char*>(base + desc->Name);
        if (_stricmp(importedDll, dllName) != 0)
            continue;

        auto* origThunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
            base + (desc->OriginalFirstThunk ? desc->OriginalFirstThunk : desc->FirstThunk));
        auto* iatThunk = reinterpret_cast<IMAGE_THUNK_DATA*>(base + desc->FirstThunk);

        for (; origThunk->u1.AddressOfData != 0; ++origThunk, ++iatThunk)
        {
            if (IMAGE_SNAP_BY_ORDINAL(origThunk->u1.Ordinal))
                continue;

            auto* importByName = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + origThunk->u1.AddressOfData);
            if (std::strcmp(reinterpret_cast<const char*>(importByName->Name), funcName) == 0)
            {
                DWORD oldProtect = 0;
                if (!VirtualProtect(&iatThunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProtect))
                    return nullptr;

                void* original = reinterpret_cast<void*>(iatThunk->u1.Function);
                iatThunk->u1.Function = reinterpret_cast<ULONG_PTR>(newFunc);

                DWORD dummy = 0;
                VirtualProtect(&iatThunk->u1.Function, sizeof(void*), oldProtect, &dummy);
                return original;
            }
        }
    }
    return nullptr;
}

void IatHook::InstallEarlyProcessHooks(bool allowMultiClient)
{
    s_AllowMultiClient = allowMultiClient;
    HMODULE gameExe = GetModuleHandleW(nullptr);

    s_OrigCreateMutexA = reinterpret_cast<CreateMutexA_t>(
        PatchImport(gameExe, "kernel32.dll", "CreateMutexA", reinterpret_cast<void*>(&Hook_CreateMutexA)));
    if (!s_OrigCreateMutexA) s_OrigCreateMutexA = &CreateMutexA;

    s_OrigCreateMutexW = reinterpret_cast<CreateMutexW_t>(
        PatchImport(gameExe, "kernel32.dll", "CreateMutexW", reinterpret_cast<void*>(&Hook_CreateMutexW)));
    if (!s_OrigCreateMutexW) s_OrigCreateMutexW = &CreateMutexW;

    s_OrigOpenMutexA = reinterpret_cast<OpenMutexA_t>(
        PatchImport(gameExe, "kernel32.dll", "OpenMutexA", reinterpret_cast<void*>(&Hook_OpenMutexA)));
    if (!s_OrigOpenMutexA) s_OrigOpenMutexA = &OpenMutexA;

    // Catch Direct3DCreate9 whether imported statically or resolved via GetProcAddress
    void* staticD3D = PatchImport(
        gameExe, "d3d9.dll", "Direct3DCreate9", reinterpret_cast<void*>(&Render::D3D9Hook::Hook_Direct3DCreate9));
    if (staticD3D)
    {
        Render::D3D9Hook::SetOriginalDirect3DCreate9(reinterpret_cast<FARPROC>(staticD3D));
        Logger::log.Write("[IAT] Hooked static import d3d9.dll!Direct3DCreate9.");
    }

    s_OrigGetProcAddr = reinterpret_cast<GetProcAddr_t>(
        PatchImport(gameExe, "kernel32.dll", "GetProcAddress", reinterpret_cast<void*>(&Hook_GetProcAddress)));
    if (!s_OrigGetProcAddr) s_OrigGetProcAddr = &GetProcAddress;

    Logger::log.Write("[IAT] Early hooks installed (MultiClient={}).", allowMultiClient);
}

} // Gondwana::Core::Util