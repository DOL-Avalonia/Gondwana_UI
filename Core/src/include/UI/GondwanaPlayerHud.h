#ifndef GONDWANA_CORE_UI_GONDWANAPLAYERHUD_H
#define GONDWANA_CORE_UI_GONDWANAPLAYERHUD_H

#include <string_view>

namespace Gondwana::Core::UI
{

struct HudConfig
{
    bool ShowCustomBars      { true };  // Tension, Erudition, Wanted/Reputation & CC Timers
    bool ShowInventoryWindow { false }; // Toggled with F9 or top-bar button
    bool EnableHoverTooltips { true };  // Blackthorn hover item tooltip
};

class GondwanaPlayerHud
{
public:
    static HudConfig& Config();
    static void ToggleInventoryWindow();

    static void OnHudWireMessage(std::string_view line);
    static void OnEffectsWireMessage(std::string_view line);
    static void OnInvBegin();
    static void OnItemWireMessage(std::string_view line);
    static void OnInvCommit();

    static void Render(float uiScale);
};

} // Gondwana::Core::UI

#endif // GONDWANA_CORE_UI_GONDWANAPLAYERHUD_H