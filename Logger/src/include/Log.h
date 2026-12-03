#ifndef LOGGER_LOG_H
#define LOGGER_LOG_H

#include "WideStrHelpers.h"

#include <filesystem>
#include <format>
#include <fstream>
#include <mutex>
#include <string>
#include <string_view>

template<>
struct std::formatter<std::wstring_view, char> : std::formatter<std::string_view, char>
{
    auto format(std::wstring_view wsv, std::format_context& ctx) const
    {
        const std::string utf8 = Gondwana::Logger::WideToStr(wsv);
        return std::formatter<std::string_view, char>::format(utf8, ctx);
    }
};

template<>
struct std::formatter<std::wstring, char> : std::formatter<std::wstring_view, char>
{
    auto format(const std::wstring& ws, std::format_context& ctx) const
    {
        return std::formatter<std::wstring_view, char>::format(ws, ctx);
    }
};

namespace Gondwana::Logger {

class Log
{
public:
    void InitFile(const std::filesystem::path& filePath);

    template<typename... Args>
    void Write(std::string_view fmt, const Args&... args)
    {
        if constexpr (sizeof...(Args) > 0)
        {
            WriteRawLine(std::vformat(fmt, std::make_format_args(args...)));
        }
        else
        {
            WriteRawLine(std::string{fmt});
        }
    }

private:
    void WriteRawLine(const std::string& message);

    std::mutex m_Mutex;
    std::ofstream m_FileStream;
};

extern Log log;

}

#endif // LOGGER_LOG_H