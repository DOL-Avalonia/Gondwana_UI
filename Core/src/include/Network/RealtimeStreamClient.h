#ifndef GONDWANA_CORE_NETWORK_REALTIMESTREAMCLIENT_H
#define GONDWANA_CORE_NETWORK_REALTIMESTREAMCLIENT_H

#include <cstdint>
#include <string>

namespace Gondwana::Core::Network
{

class RealtimeStreamClient
{
public:
    static void Configure(std::uint16_t apiPort);
    static void Start();
    static void Stop();
    static bool IsConnected();

    static void FetchWikiArticlesAsync();
    static void RequestCraftItemAsync(const std::string& recipeId);
    static void RequestQuestAbandonAsync(int questId);
    static void RequestNpcReplyAsync(int npcOid, const std::string& choice);
};

} // Gondwana::Core::Network

#endif // GONDWANA_CORE_NETWORK_REALTIMESTREAMCLIENT_H