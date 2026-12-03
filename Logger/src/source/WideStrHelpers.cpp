#include "WideStrHelpers.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <stdexcept>

namespace Gondwana::Logger 
{

std::wstring StrToWide(std::string_view string)
{
    if (string.empty())
        return L"";

    const int size_needed = MultiByteToWideChar(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), nullptr, 0);
    if (size_needed <= 0)
        return L"";

    std::wstring result(static_cast<size_t>(size_needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, string.data(), static_cast<int>(string.size()), result.data(), size_needed);
    return result;
}

std::string WideToStr(std::wstring_view wide_string)
{
    if (wide_string.empty())
        return "";

    const int size_needed = WideCharToMultiByte(CP_UTF8, 0, wide_string.data(), static_cast<int>(wide_string.size()), nullptr, 0, nullptr, nullptr);
    if (size_needed <= 0)
        return "";

    std::string result(static_cast<size_t>(size_needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide_string.data(), static_cast<int>(wide_string.size()), result.data(), size_needed, nullptr, nullptr);
    return result;
}

}