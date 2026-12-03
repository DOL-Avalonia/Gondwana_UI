#ifndef GONDWANA_CORE_UI_GONDWANAINTERACTIVEWINDOWS_H
#define GONDWANA_CORE_UI_GONDWANAINTERACTIVEWINDOWS_H

#include <string>
#include <string_view>

namespace Gondwana::Core::UI
{

class GondwanaInteractiveWindows
{
public:
    static void ToggleWiki();
    static void ToggleCrafting();
    static void ToggleQuestJournal();
    static void ToggleQuestTracker();

    static void OnServerCommand(std::string_view line);
    static void OnNpcDialogueMessage(std::string_view line);

    static void OnQuestBegin();
    static void OnQuestWireMessage(std::string_view line);
    static void OnQuestCommit();

    static void OnCraftBegin();
    static void OnCraftSkillMessage(std::string_view line);
    static void OnCraftRecipeMessage(std::string_view line);
    static void OnCraftCommit();

    static void LoadWikiPayload(const std::string& payload);
    static void Render(float globalUiScale);
};

} // Gondwana::Core::UI

#endif // GONDWANA_CORE_UI_GONDWANAINTERACTIVEWINDOWS_H