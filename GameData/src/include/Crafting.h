#ifndef GONDWANA_GAMEDATA_CRAFTING_H
#define GONDWANA_GAMEDATA_CRAFTING_H

#include <cstdint>

namespace Gondwana::GameData::Crafting
{

#pragma pack(push, 1)
struct Crafting
{
    std::uint32_t StringId;
    std::uint16_t CraftId;
    std::uint16_t IconId;
    std::uint8_t  CraftingData[400];
};
#pragma pack(pop)

static_assert(sizeof(Crafting) == 408, "DAoC 1.127 Crafting table entry must be exactly 408 bytes.");

extern Crafting Cooking;
extern Crafting Scholar;

}

#endif // GONDWANA_GAMEDATA_CRAFTING_H