#include "ConfigurationManager.h"
#include "Log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <shellapi.h>

namespace Gondwana::Loader {

ConfigurationManager::ConfigurationManager()
{
    wchar_t modulePathBuf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, modulePathBuf, MAX_PATH);
    m_ExePath = modulePathBuf;
    m_ExeDirectory = m_ExePath.parent_path();
    m_CoreDllPath = m_ExeDirectory / L"Core.dll";

    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring_view> args;
    if (argv)
    {
        args.assign(argv, argv + argc);
    }

    m_DaocPath = GetStrArg(args, ArgIndex::DaocPath, m_DaocPath.wstring());
    m_DaocGameExe = GetStrArg(args, ArgIndex::DaocGameExe, m_DaocGameExe);
    m_DaocGameExePath = m_DaocPath / m_DaocGameExe;

    m_ServerAddress = GetStrArg(args, ArgIndex::ServerAddress, m_ServerAddress);
    m_ServerPort = static_cast<unsigned short>(GetIntArg(args, ArgIndex::ServerPort, m_ServerPort));
    m_WorldId = GetIntArg(args, ArgIndex::WorldId, m_WorldId);
    m_Login = GetStrArg(args, ArgIndex::Login, m_Login);
    m_Password = GetStrArg(args, ArgIndex::Password, m_Password);

    if (argv)
    {
        LocalFree(argv);
    }

    using Logger::log;
    log.Write("Configuration:");
    log.Write("- DAoC binary : {}", m_DaocGameExePath.wstring());
    log.Write("- Core DLL    : {}", m_CoreDllPath.wstring());
    log.Write("- Server      : {}:{} [World {}]", m_ServerAddress, m_ServerPort, m_WorldId);
    log.Write("- Account     : {}", m_Login);
}

std::filesystem::path ConfigurationManager::GetExeDirectory() const { return m_ExeDirectory; }
std::filesystem::path ConfigurationManager::GetDaocPath() const { return m_DaocPath; }
std::wstring ConfigurationManager::GetDaocGameExe() const { return m_DaocGameExe; }
std::filesystem::path ConfigurationManager::GetDaocGameExePath() const { return m_DaocGameExePath; }
std::filesystem::path ConfigurationManager::GetCoreDllPath() const { return m_CoreDllPath; }
std::wstring ConfigurationManager::GetServerAddress() const { return m_ServerAddress; }
unsigned short ConfigurationManager::GetServerPort() const { return m_ServerPort; }
int ConfigurationManager::GetWorldId() const { return m_WorldId; }
std::wstring ConfigurationManager::GetLogin() const { return m_Login; }
std::wstring ConfigurationManager::GetPassword() const { return m_Password; }
GameData::EncryptionLevel ConfigurationManager::GetInitialEncryption() const { return m_InitialEncryption; }
GameData::EncryptionLevel ConfigurationManager::GetGameEncryption() const { return m_GameEncryption; }

std::wstring ConfigurationManager::GetGameDllCommandLine() const
{
    return L"\"" + m_DaocGameExePath.wstring() + L"\" " +
        m_ServerAddress + L" " +
        std::to_wstring(m_ServerPort) + L" " +
        std::to_wstring(m_WorldId) + L" " +
        m_Login + L" " +
        m_Password;
}

std::wstring_view ConfigurationManager::GetStrArg(
    const std::vector<std::wstring_view>& args,
    const ArgIndex index,
    const std::wstring_view def)
{
    const size_t i = static_cast<size_t>(index);
    if (i >= args.size())
        return def;
    return args[i];
}

int ConfigurationManager::GetIntArg(
    const std::vector<std::wstring_view>& args,
    const ArgIndex index,
    const int def)
{
    const size_t i = static_cast<size_t>(index);
    if (i >= args.size())
        return def;

    try
    {
        return std::stoi(std::wstring(args[i]));
    }
    catch (...)
    {
        return def;
    }
}

} // Gondwana::Loader