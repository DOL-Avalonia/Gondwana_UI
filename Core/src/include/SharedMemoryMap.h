#ifndef GONDWANA_CORE_SHAREDMEMORYMAP_H
#define GONDWANA_CORE_SHAREDMEMORYMAP_H

#include "GameConsts.h"
#include <cstdint>

namespace Gondwana::Core {

inline constexpr const char* SharedMemoryName = "Local\\GondwanaSharedMemory";

#pragma pack(push, 4)
struct SharedMemoryMap
{
    GameData::EncryptionLevel InitialEncryptionLevel { GameData::EncryptionLevel::NoEncryption };
    GameData::EncryptionLevel GameEncryptionLevel    { GameData::EncryptionLevel::NoEncryption };

    float         UiScale                            { 1.0f };
    bool          EnableFloatingCombatText           { true };
    bool          EnableCustomTooltips               { true };
    bool          AllowMultiClient                   { true };
    bool          DisableFog                         { false };

    bool          CustomAmbientLight                 { false };
    std::uint8_t  Reserved0                          { 0 };
    std::uint16_t ServerApiPort                      { 10301 };
    float         AmbientBrightness                  { 0.65f };
};
#pragma pack(pop)

static_assert(sizeof(SharedMemoryMap) == 24, "SharedMemoryMap must be 24 bytes.");

} // Gondwana::Core

#endif // GONDWANA_CORE_SHAREDMEMORYMAP_H