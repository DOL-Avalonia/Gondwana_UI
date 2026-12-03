#include "Log.h"
#include "SharedMemory.h"
#include "Config/ConfigurationManager.h"
#include "System/Process.h"
#include "Cracking/MemoryMap.h"
#include "Cracking/PatchNewClasses.h"
#include "GameConsts.h"

#include <filesystem>

int main(int argc, char* argv[])
{
    using namespace Gondwana;
    using namespace Gondwana::Loader;
    using Logger::log;

    log.InitFile("gondwana_loader.log");
    log.Write("*** Gondwana Loader * 2025-2026 ***");

    ConfigurationManager config;

    if (!std::filesystem::exists(config.GetDaocGameExePath()))
    {
        log.Write("[ERROR] DAoC client binary not found at: {}", config.GetDaocGameExePath().wstring());
        return -1;
    }

    if (!std::filesystem::exists(config.GetCoreDllPath()))
    {
        log.Write("[ERROR] Gondwana Core.dll not found at: {}", config.GetCoreDllPath().wstring());
        return -1;
    }

    SharedMemory sharedMem;
    if (!sharedMem.Initialize())
    {
        log.Write("[WARN] Shared memory failed to initialize; continuing with defaults.");
    }

    log.Write("Starting suspended process: {}", config.GetDaocGameExePath().wstring());

    System::Process process{
        config.GetDaocGameExePath().wstring(),
        config.GetGameDllCommandLine(),
        config.GetDaocPath().wstring(),
        true,
        false
    };

    if (!process.Create())
    {
        log.Write("[ERROR] Could not start game.dll process.");
        return -1;
    }

    log.Write("Applying 1.127 client patches...");

    const auto initialEnc = config.GetInitialEncryption();
    const auto gameEnc = config.GetGameEncryption();

    if (!process.WriteBytes(MemoryMap::InitialEncryptionLevel, &initialEnc, sizeof(initialEnc)) ||
        !process.WriteBytes(MemoryMap::GameEncryptionLevel, &gameEnc, sizeof(gameEnc)))
    {
        log.Write("[ERROR] Patching encryption level failed. Aborting launch.");
        process.Stop();
        return -1;
    }

    PatchNewClasses patchNewClasses;
    if (!patchNewClasses.Apply(process))
    {
        log.Write("[ERROR] Patching custom classes failed. Aborting launch.");
        process.Stop();
        return -1;
    }

    log.Write("Injecting Gondwana Core: {}", config.GetCoreDllPath().wstring());
    auto coreDllHandle = process.InjectDll(config.GetCoreDllPath().wstring());
    if (!coreDllHandle)
    {
        log.Write("[ERROR] Injecting Core.dll failed. Aborting launch.");
        process.Stop();
        return -1;
    }

    log.Write("Core.dll injected successfully. Resuming game.dll main thread!");
    if (!process.Start())
    {
        log.Write("[ERROR] Failed to resume game.dll main thread.");
        process.Stop();
        return -1;
    }

    log.Write("Game is running. Waiting for game.dll to exit...");
    process.Join();
    log.Write("Game exited cleanly.");

    return 0;
}