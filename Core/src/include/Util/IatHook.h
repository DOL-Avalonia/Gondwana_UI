#ifndef GONDWANA_CORE_UTIL_IATHOOK_H
#define GONDWANA_CORE_UTIL_IATHOOK_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace Gondwana::Core::Util
{

class IatHook
{
public:
    static void* PatchImport(HMODULE targetModule, const char* dllName, const char* funcName, void* newFunc);
    static void InstallEarlyProcessHooks(bool allowMultiClient);
};

} // Gondwana::Core::Util

#endif // GONDWANA_CORE_UTIL_IATHOOK_H