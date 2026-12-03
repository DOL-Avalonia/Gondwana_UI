#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <chrono>
#include <iostream>

namespace Gondwana::Logger {

Log log;

void Log::InitFile(const std::filesystem::path& filePath)
{
    std::lock_guard<std::mutex> lock(m_Mutex);
    if (m_FileStream.is_open())
        m_FileStream.close();

    m_FileStream.open(filePath, std::ios::out | std::ios::app);
}

void Log::WriteRawLine(const std::string& message)
{
    std::lock_guard<std::mutex> lock(m_Mutex);

    SYSTEMTIME st{};
    GetLocalTime(&st);
    const std::string formatted = std::format(
        "[{:02}:{:02}:{:02}.{:03}] {}",
        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds, message);

    std::cout << formatted << std::endl;

    if (m_FileStream.is_open())
    {
        m_FileStream << formatted << '\n';
        m_FileStream.flush();
    }

    const std::string dbgLine = formatted + "\r\n";
    OutputDebugStringA(dbgLine.c_str());
}

}