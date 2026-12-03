#ifndef GONDWANA_CORE_UI_FLOATINGCOMBATTEXT_H
#define GONDWANA_CORE_UI_FLOATINGCOMBATTEXT_H

#include <string_view>

namespace Gondwana::Core::UI
{

struct FctSettings
{
    bool  Enabled           { true };
    bool  ShowOutgoingDmg   { true };
    bool  ShowIncomingDmg   { true };
    bool  ShowMitigations   { true };
    bool  ShowHeals         { true };
    float FontScale         { 1.25f };
    float FloatSpeed        { 1.0f };
};

class FloatingCombatText
{
public:
    static FctSettings& Settings();
    static int GetDetectedCoordMode();

    static void EnqueueWireMessage(std::string_view wireLine);
    static void SpawnPreviewBurst();
    static void Render(float deltaTime, float globalUiScale);
};

} // Gondwana::Core::UI

#endif // GONDWANA_CORE_UI_FLOATINGCOMBATTEXT_H