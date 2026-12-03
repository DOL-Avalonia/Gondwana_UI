#include "Network/RealtimeStreamClient.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>

#include "UI/FloatingCombatText.h"
#include "UI/GondwanaPlayerHud.h"
#include "UI/GondwanaInteractiveWindows.h"
#include "WideStrHelpers.h"
#include "Log.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <format>
#include <string>
#include <thread>

namespace Gondwana::Core::Network
{

namespace
{
    std::uint16_t       s_ApiPort   { 10301 };
    std::atomic<bool>   s_Running   { false };
    std::atomic<bool>   s_Connected { false };
    std::atomic<SOCKET> s_Socket    { INVALID_SOCKET };

    bool ParseGameCommandLine(std::string& outHost, std::string& outAccount)
    {
        int argc = 0;
        LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
        if (!argv) return false;

        // Loader passes: "path\game.dll" <ServerIP> <ServerPort> <WorldId> <Login> <Password>
        bool ok = false;
        if (argc >= 5)
        {
            outHost = Logger::WideToStr(argv[1]);
            outAccount = Logger::WideToStr(argv[4]);
            std::transform(outAccount.begin(), outAccount.end(), outAccount.begin(),
                [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            ok = !outHost.empty() && !outAccount.empty();
        }
        LocalFree(argv);
        return ok;
    }

    std::string UrlEncode(std::string_view input)
    {
        std::string out;
        out.reserve(input.size() * 3);
        for (unsigned char c : input)
        {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.')
                out.push_back(static_cast<char>(c));
            else
                out += std::format("%{:02X}", c);
        }
        return out;
    }

    std::string SimpleHttpExchange(const std::string& host, const std::string& requestRaw)
    {
        addrinfo hints{};
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_STREAM;
        addrinfo* res = nullptr;
        if (getaddrinfo(host.c_str(), std::to_string(s_ApiPort).c_str(), &hints, &res) != 0 || !res)
            return "";

        SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
        if (s == INVALID_SOCKET) { freeaddrinfo(res); return ""; }

        std::string response;
        if (connect(s, res->ai_addr, static_cast<int>(res->ai_addrlen)) == 0)
        {
            send(s, requestRaw.c_str(), static_cast<int>(requestRaw.size()), 0);
            char buf[2048];
            int n = 0;
            while ((n = recv(s, buf, sizeof(buf), 0)) > 0)
                response.append(buf, static_cast<size_t>(n));
        }
        freeaddrinfo(res);
        closesocket(s);

        const size_t bodyPos = response.find("\r\n\r\n");
        return (bodyPos != std::string::npos) ? response.substr(bodyPos + 4) : "";
    }

    void PostFormAsync(std::string endpoint, std::string extraParams)
    {
        std::thread([endpoint = std::move(endpoint), extraParams = std::move(extraParams)]()
        {
            std::string host, account;
            if (!ParseGameCommandLine(host, account)) return;

            const std::string body = "account=" + UrlEncode(account) + "&" + extraParams;
            const std::string req =
                "POST " + endpoint + " HTTP/1.1\r\nHost: " + host +
                "\r\nContent-Length: " + std::to_string(body.size()) +
                "\r\nConnection: close\r\n\r\n" + body;
            SimpleHttpExchange(host, req);
        }).detach();
    }

    void DispatchLine(std::string_view line)
    {
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);

        if (line.starts_with("FCT|"))
            UI::FloatingCombatText::EnqueueWireMessage(line);
        else if (line.starts_with("HUD|"))
            UI::GondwanaPlayerHud::OnHudWireMessage(line);
        else if (line.starts_with("FX|"))
            UI::GondwanaPlayerHud::OnEffectsWireMessage(line);
        else if (line == "INV_BEGIN")
            UI::GondwanaPlayerHud::OnInvBegin();
        else if (line.starts_with("ITEM|"))
            UI::GondwanaPlayerHud::OnItemWireMessage(line);
        else if (line == "INV_COMMIT")
            UI::GondwanaPlayerHud::OnInvCommit();
        else if (line.starts_with("CMD|"))
            UI::GondwanaInteractiveWindows::OnServerCommand(line);
        else if (line.starts_with("DLG|"))
            UI::GondwanaInteractiveWindows::OnNpcDialogueMessage(line);
        else if (line == "QST_BEGIN")
            UI::GondwanaInteractiveWindows::OnQuestBegin();
        else if (line.starts_with("QST|"))
            UI::GondwanaInteractiveWindows::OnQuestWireMessage(line);
        else if (line == "QST_COMMIT")
            UI::GondwanaInteractiveWindows::OnQuestCommit();
        else if (line == "CRF_BEGIN")
            UI::GondwanaInteractiveWindows::OnCraftBegin();
        else if (line.starts_with("CSKILL|"))
            UI::GondwanaInteractiveWindows::OnCraftSkillMessage(line);
        else if (line.starts_with("CRECIPE|"))
            UI::GondwanaInteractiveWindows::OnCraftRecipeMessage(line);
        else if (line == "CRF_COMMIT")
            UI::GondwanaInteractiveWindows::OnCraftCommit();
    }

    void WorkerLoop()
    {
        WSADATA wsa{};
        WSAStartup(MAKEWORD(2, 2), &wsa);

        std::string host, account;
        if (!ParseGameCommandLine(host, account))
        {
            Logger::log.Write("[Stream] Could not extract host/account from command line.");
            WSACleanup();
            return;
        }

        const std::string portStr = std::to_string(s_ApiPort);
        Logger::log.Write("[Stream] Connecting realtime stream to {}:{} (account='{}')...", host, portStr, account);

        while (s_Running.load())
        {
            addrinfo hints{};
            hints.ai_family = AF_INET;
            hints.ai_socktype = SOCK_STREAM;
            hints.ai_protocol = IPPROTO_TCP;

            addrinfo* res = nullptr;
            if (getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res) != 0 || !res)
            {
                for (int i = 0; i < 25 && s_Running.load(); ++i) Sleep(100);
                continue;
            }

            SOCKET sock = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
            if (sock == INVALID_SOCKET)
            {
                freeaddrinfo(res);
                for (int i = 0; i < 25 && s_Running.load(); ++i) Sleep(100);
                continue;
            }

            BOOL noDelay = TRUE;
            setsockopt(sock, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<const char*>(&noDelay), sizeof(noDelay));

            if (connect(sock, res->ai_addr, static_cast<int>(res->ai_addrlen)) != 0)
            {
                freeaddrinfo(res);
                closesocket(sock);
                for (int i = 0; i < 25 && s_Running.load(); ++i) Sleep(100);
                continue;
            }
            freeaddrinfo(res);
            s_Socket.store(sock);

            const std::string req =
                "GET /api/stream?account=" + UrlEncode(account) + " HTTP/1.1\r\nHost: " + host +
                "\r\nConnection: keep-alive\r\n\r\n";

            if (send(sock, req.c_str(), static_cast<int>(req.size()), 0) > 0)
            {
                std::string recvAccum;
                recvAccum.reserve(8192);
                bool headersDone = false;
                char buf[2048];

                while (s_Running.load())
                {
                    const int n = recv(sock, buf, sizeof(buf), 0);
                    if (n <= 0) break;
                    recvAccum.append(buf, static_cast<size_t>(n));

                    if (!headersDone)
                    {
                        const size_t hdrEnd = recvAccum.find("\r\n\r\n");
                        if (hdrEnd == std::string::npos) continue;
                        if (!recvAccum.starts_with("HTTP/1.1 200")) break;
                        recvAccum.erase(0, hdrEnd + 4);
                        headersDone = true;
                        s_Connected.store(true);
                        Logger::log.Write("[Stream] Connected! Receiving live Gondwana server events.");
                    }

                    size_t nlPos = 0;
                    while ((nlPos = recvAccum.find('\n')) != std::string::npos)
                    {
                        std::string line = recvAccum.substr(0, nlPos);
                        recvAccum.erase(0, nlPos + 1);
                        DispatchLine(line);
                    }
                }
            }

            s_Connected.store(false);
            SOCKET old = s_Socket.exchange(INVALID_SOCKET);
            if (old != INVALID_SOCKET) closesocket(old);
            for (int i = 0; i < 25 && s_Running.load(); ++i) Sleep(100);
        }
        WSACleanup();
    }
}

void RealtimeStreamClient::Configure(std::uint16_t apiPort)
{
    if (apiPort != 0)
        s_ApiPort = apiPort;
}

bool RealtimeStreamClient::IsConnected()
{
    return s_Connected.load();
}

void RealtimeStreamClient::Start()
{
    if (!s_Running.exchange(true))
        std::thread(&WorkerLoop).detach();
}

void RealtimeStreamClient::Stop()
{
    if (!s_Running.exchange(false))
        return;

    SOCKET sock = s_Socket.exchange(INVALID_SOCKET);
    if (sock != INVALID_SOCKET)
    {
        shutdown(sock, SD_BOTH);
        closesocket(sock);
    }
    s_Connected.store(false);
}

void RealtimeStreamClient::FetchWikiArticlesAsync()
{
    std::thread([]()
    {
        std::string host, account;
        if (!ParseGameCommandLine(host, account)) return;
        const std::string req = "GET /api/wiki HTTP/1.1\r\nHost: " + host + "\r\nConnection: close\r\n\r\n";
        UI::GondwanaInteractiveWindows::LoadWikiPayload(SimpleHttpExchange(host, req));
    }).detach();
}

void RealtimeStreamClient::RequestCraftItemAsync(const std::string& recipeId)
{
    PostFormAsync("/api/craft/execute", "recipe=" + UrlEncode(recipeId));
}

void RealtimeStreamClient::RequestQuestAbandonAsync(int questId)
{
    PostFormAsync("/api/quest/abandon", "questId=" + std::to_string(questId));
}

void RealtimeStreamClient::RequestNpcReplyAsync(int npcOid, const std::string& choice)
{
    PostFormAsync("/api/npc/reply", "oid=" + std::to_string(npcOid) + "&choice=" + UrlEncode(choice));
}

} // Gondwana::Core::Network