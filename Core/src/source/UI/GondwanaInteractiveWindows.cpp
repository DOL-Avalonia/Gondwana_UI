#include "UI/GondwanaInteractiveWindows.h"
#include "Network/RealtimeStreamClient.h"
#include "imgui.h"

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstring>
#include <format>
#include <mutex>
#include <string>
#include <vector>

namespace Gondwana::Core::UI
{

namespace
{
    struct QuestEntry
    {
        int                      Id          { 0 };
        int                      Level       { 1 };
        bool                     IsCompleted { false };
        std::string              Name;
        std::string              GiverNpc;
        std::string              Description;
        std::vector<std::string> Rewards;
        std::vector<std::string> Goals; // Prefix '!' = IsNegativeGoal fail-condition
    };

    struct NpcDialogueState
    {
        bool                     Open    { false };
        int                      NpcOid  { 0 };
        std::string              NpcName;
        std::string              NpcGuild;
        std::vector<std::string> BodyLines;
        std::vector<std::string> Choices;
    };

    struct IngredientReq   { std::string Name; int HaveCount{ 0 }; int NeedCount{ 1 }; };
    struct CraftSkillEntry { int SkillId{ 0 }; int Points{ 0 }; std::string Name; };
    struct CraftRecipeEntry
    {
        std::string                RecipeId;
        int                        SkillId { 0 };
        int                        Level   { 1 };
        std::string                ProductName;
        std::vector<IngredientReq> Ingredients;
    };
    struct WikiArticle { std::string Title; std::vector<std::string> Lines; };

    std::mutex s_Mutex;

    bool  s_ShowWiki         { false };
    bool  s_ShowCrafting     { false };
    bool  s_ShowJournal      { false };
    bool  s_ShowQvTracker    { true };
    float s_QvScale          { 1.0f };
    bool  s_WikiLoadedOnce   { false };
    int   s_ConfirmAbandonId { -1 };

    char  s_WikiSearch[128]  {};
    int   s_SelectedWikiIdx  { 0 };
    char  s_CraftSearch[128] {};
    int   s_SelectedSkillId  { 0 };
    int   s_SelectedRecipe   { 0 };
    int   s_SelectedQuestIdx { 0 };

    NpcDialogueState              s_Dialogue{};
    std::vector<QuestEntry>       s_StagingQuests, s_Quests;
    std::vector<CraftSkillEntry>  s_StagingSkills, s_Skills;
    std::vector<CraftRecipeEntry> s_StagingRecipes, s_Recipes;
    std::vector<WikiArticle>      s_WikiArticles;

    bool ParseInt(std::string_view sv, int& outVal)
    {
        const auto r = std::from_chars(sv.data(), sv.data() + sv.size(), outVal);
        return r.ec == std::errc{};
    }

    std::vector<std::string_view> Split(std::string_view s, char delim)
    {
        std::vector<std::string_view> out;
        size_t start = 0;
        while (true)
        {
            const size_t pos = s.find(delim, start);
            if (pos == std::string_view::npos) { out.push_back(s.substr(start)); break; }
            out.push_back(s.substr(start, pos - start));
            start = pos + 1;
        }
        return out;
    }

    bool ContainsCI(std::string_view hay, std::string_view needle)
    {
        if (needle.empty()) return true;
        return std::search(hay.begin(), hay.end(), needle.begin(), needle.end(),
            [](char a, char b)
            {
                return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
            }) != hay.end();
    }

    std::vector<std::string> UnescapeLines(std::string_view escaped)
    {
        std::vector<std::string> lines;
        std::string cur;
        for (size_t i = 0; i < escaped.size(); ++i)
        {
            if (escaped[i] == '\\' && i + 1 < escaped.size() && escaped[i + 1] == 'n')
            {
                lines.push_back(std::move(cur));
                cur.clear();
                ++i;
            }
            else cur.push_back(escaped[i]);
        }
        lines.push_back(std::move(cur));
        return lines;
    }

    void RenderCompactQuestTracker(const std::vector<QuestEntry>& quests)
    {
        if (!s_ShowQvTracker) return;
        const bool anyActive = std::any_of(quests.begin(), quests.end(), [](const auto& q) { return !q.IsCompleted; });
        if (!anyActive) return;

        const ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(disp.x - 16.0f, 55.0f), ImGuiCond_FirstUseEver, ImVec2(1.0f, 0.0f));
        ImGui::SetNextWindowBgAlpha(0.64f);

        if (ImGui::Begin("GondwanaQuestTrackerQv", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav))
        {
            ImGui::SetWindowFontScale(s_QvScale);
            ImGui::TextColored(ImVec4(0.88f, 0.72f, 0.28f, 1.0f), "QUEST OBJECTIVES (/qv)");
            ImGui::Separator();

            for (const auto& q : quests)
            {
                if (q.IsCompleted) continue;
                ImGui::TextColored(ImVec4(0.96f, 0.88f, 0.66f, 1.0f), "[%d] %s", q.Level, q.Name.c_str());
                for (const auto& g : q.Goals)
                {
                    if (!g.empty() && g[0] == '!')
                        ImGui::TextColored(ImVec4(1.0f, 0.42f, 0.42f, 1.0f), "  [!] %s", g.c_str() + 1);
                    else
                        ImGui::TextColored(ImVec4(0.82f, 0.86f, 0.82f, 1.0f), "  - %s", g.c_str());
                }
                ImGui::Spacing();
            }
            ImGui::SetWindowFontScale(1.0f);
        }
        ImGui::End();
    }

    void RenderQuestJournalWindow(const std::vector<QuestEntry>& quests, float scale)
    {
        if (!s_ShowJournal) return;

        ImGui::SetNextWindowSize(ImVec2(640.0f * scale, 430.0f * scale), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Quest Journal (/journal) [F8]", &s_ShowJournal))
        {
            ImGui::Checkbox("Show Compact HUD Tracker (/qv)", &s_ShowQvTracker);
            ImGui::SameLine(0.0f, 16.0f * scale);
            ImGui::SetNextItemWidth(140.0f * scale);
            int pct = static_cast<int>(s_QvScale * 100.0f);
            if (ImGui::SliderInt("Tracker Scale", &pct, 50, 150, "%d%%")) s_QvScale = pct / 100.0f;
            ImGui::Separator();

            ImGui::BeginChild("##QuestListPane", ImVec2(230.0f * scale, 0.0f), true);
            for (int i = 0; i < static_cast<int>(quests.size()); ++i)
            {
                const auto& q = quests[i];
                const std::string label = q.IsCompleted
                    ? std::format("[Done] {}", q.Name)
                    : std::format("[Lv.{}] {}", q.Level, q.Name);
                if (q.IsCompleted) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.78f, 0.55f, 1.0f));
                if (ImGui::Selectable(label.c_str(), s_SelectedQuestIdx == i))
                {
                    s_SelectedQuestIdx = i;
                    s_ConfirmAbandonId = -1;
                }
                if (q.IsCompleted) ImGui::PopStyleColor();
            }
            ImGui::EndChild();
            ImGui::SameLine();

            ImGui::BeginChild("##QuestDetailPane", ImVec2(0.0f, 0.0f), true);
            if (s_SelectedQuestIdx >= 0 && s_SelectedQuestIdx < static_cast<int>(quests.size()))
            {
                const auto& q = quests[s_SelectedQuestIdx];
                ImGui::TextColored(ImVec4(0.92f, 0.78f, 0.35f, 1.0f), "%s (Level %d)", q.Name.c_str(), q.Level);
                if (!q.GiverNpc.empty())
                    ImGui::TextDisabled("Quest Giver: %s", q.GiverNpc.c_str());

                ImGui::Separator();
                ImGui::TextWrapped("%s", q.Description.c_str());
                ImGui::Spacing();

                ImGui::TextColored(ImVec4(0.75f, 0.68f, 0.52f, 1.0f), "Objectives:");
                for (const auto& g : q.Goals)
                {
                    if (!g.empty() && g[0] == '!')
                        ImGui::TextColored(ImVec4(1.0f, 0.42f, 0.42f, 1.0f), "  [Warning] %s", g.c_str() + 1);
                    else
                        ImGui::BulletText("%s", g.c_str());
                }

                if (!q.Rewards.empty())
                {
                    ImGui::Spacing();
                    ImGui::TextColored(ImVec4(0.75f, 0.68f, 0.52f, 1.0f), "Rewards:");
                    for (const auto& r : q.Rewards)
                        ImGui::TextColored(ImVec4(0.58f, 0.90f, 0.64f, 1.0f), "  + %s", r.c_str());
                }

                if (!q.IsCompleted)
                {
                    ImGui::Spacing();
                    ImGui::Separator();
                    if (s_ConfirmAbandonId != q.Id)
                    {
                        if (ImGui::Button("Abandon Quest")) s_ConfirmAbandonId = q.Id;
                    }
                    else
                    {
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.72f, 0.20f, 0.20f, 1.0f));
                        if (ImGui::Button("Confirm Abandon?"))
                        {
                            Network::RealtimeStreamClient::RequestQuestAbandonAsync(q.Id);
                            s_ConfirmAbandonId = -1;
                        }
                        ImGui::PopStyleColor();
                        ImGui::SameLine();
                        if (ImGui::Button("Cancel")) s_ConfirmAbandonId = -1;
                    }
                }
            }
            else
            {
                ImGui::TextDisabled("No quests active yet, or select a quest on the left.");
            }
            ImGui::EndChild();
        }
        ImGui::End();
    }

    void RenderNpcDialogueWindow(NpcDialogueState& dlg, float scale)
    {
        if (!dlg.Open) return;

        const ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.32f), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(480.0f * scale, 0.0f), ImGuiCond_Always);

        const std::string winTitle = std::format("{} <{}>###GondwanaNpcDlg", dlg.NpcName, dlg.NpcGuild);
        bool open = dlg.Open;
        if (ImGui::Begin(winTitle.c_str(), &open, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings))
        {
            for (const auto& ln : dlg.BodyLines)
                ImGui::TextWrapped("%s", ln.c_str());

            if (!dlg.Choices.empty())
            {
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::TextColored(ImVec4(0.86f, 0.72f, 0.30f, 1.0f), "Responses:");
                for (const auto& ch : dlg.Choices)
                {
                    if (ImGui::Button(std::format(" >  {} ", ch).c_str(), ImVec2(-1.0f, 0.0f)))
                    {
                        Network::RealtimeStreamClient::RequestNpcReplyAsync(dlg.NpcOid, ch);
                    }
                }
            }
        }
        ImGui::End();

        if (!open)
        {
            std::lock_guard<std::mutex> lock(s_Mutex);
            s_Dialogue.Open = false;
        }
    }

    void RenderCraftingWindow(
        const std::vector<CraftSkillEntry>& skills,
        const std::vector<CraftRecipeEntry>& recipes,
        float scale)
    {
        if (!s_ShowCrafting) return;

        ImGui::SetNextWindowSize(ImVec2(640.0f * scale, 430.0f * scale), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Gondwana Crafting & Ingredients (/craft) [F7]", &s_ShowCrafting))
        {
            if (skills.empty())
            {
                ImGui::TextDisabled("No crafting skills learned yet. Visit a craft master in-game!");
                ImGui::End();
                return;
            }
            if (s_SelectedSkillId == 0) s_SelectedSkillId = skills.front().SkillId;

            for (size_t i = 0; i < skills.size(); ++i)
            {
                if (i > 0) ImGui::SameLine();
                const bool active = (skills[i].SkillId == s_SelectedSkillId);
                if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.50f, 0.22f, 1.0f));
                if (ImGui::Button(std::format("{} ({})", skills[i].Name, skills[i].Points).c_str()))
                {
                    s_SelectedSkillId = skills[i].SkillId;
                    s_SelectedRecipe = 0;
                }
                if (active) ImGui::PopStyleColor();
            }

            ImGui::SetNextItemWidth(240.0f * scale);
            ImGui::InputTextWithHint("##CraftFilter", "Search recipes...", s_CraftSearch, sizeof(s_CraftSearch));
            ImGui::Separator();

            ImGui::BeginChild("##RecipeListPane", ImVec2(270.0f * scale, 0.0f), true);
            for (int i = 0; i < static_cast<int>(recipes.size()); ++i)
            {
                if (recipes[i].SkillId == s_SelectedSkillId && ContainsCI(recipes[i].ProductName, s_CraftSearch))
                {
                    if (ImGui::Selectable(std::format("[{}] {}", recipes[i].Level, recipes[i].ProductName).c_str(), s_SelectedRecipe == i))
                        s_SelectedRecipe = i;
                }
            }
            ImGui::EndChild();
            ImGui::SameLine();

            ImGui::BeginChild("##IngredientPane", ImVec2(0.0f, 0.0f), true);
            if (s_SelectedRecipe >= 0 && s_SelectedRecipe < static_cast<int>(recipes.size()) &&
                recipes[s_SelectedRecipe].SkillId == s_SelectedSkillId)
            {
                const auto& r = recipes[s_SelectedRecipe];
                ImGui::TextColored(ImVec4(0.92f, 0.78f, 0.35f, 1.0f), "%s", r.ProductName.c_str());
                ImGui::TextDisabled("Required Skill Level: %d", r.Level);
                ImGui::Separator();
                ImGui::TextColored(ImVec4(0.76f, 0.68f, 0.52f, 1.0f), "Required Ingredients (Backpack):");
                ImGui::Spacing();

                bool canCraftAll = true;
                for (const auto& ing : r.Ingredients)
                {
                    const bool ok = (ing.HaveCount >= ing.NeedCount);
                    if (!ok) canCraftAll = false;
                    ImGui::TextColored(ok ? ImVec4(0.42f, 0.90f, 0.52f, 1.0f) : ImVec4(0.95f, 0.42f, 0.42f, 1.0f),
                        "%s %s :  %d / %d", ok ? "[OK]" : "[X]", ing.Name.c_str(), ing.HaveCount, ing.NeedCount);
                }

                ImGui::Spacing();
                ImGui::Separator();
                if (!canCraftAll) ImGui::BeginDisabled();
                if (ImGui::Button("CRAFT ITEM", ImVec2(160.0f * scale, 32.0f * scale)))
                    Network::RealtimeStreamClient::RequestCraftItemAsync(r.RecipeId);
                if (!canCraftAll)
                {
                    ImGui::EndDisabled();
                    ImGui::TextDisabled("Missing required materials in backpack.");
                }
            }
            else
            {
                ImGui::TextDisabled("Select a recipe on the left to inspect ingredients.");
            }
            ImGui::EndChild();
        }
        ImGui::End();
    }

    void RenderWikiWindow(const std::vector<WikiArticle>& articles, float scale)
    {
        if (!s_ShowWiki) return;

        ImGui::SetNextWindowSize(ImVec2(650.0f * scale, 440.0f * scale), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Gondwana Knowledge Wiki (/wiki) [F6]", &s_ShowWiki))
        {
            ImGui::SetNextItemWidth(260.0f * scale);
            ImGui::InputTextWithHint("##WikiSearch", "Search Wiki topics & text...", s_WikiSearch, sizeof(s_WikiSearch));
            ImGui::SameLine();
            if (ImGui::Button("Refresh Wiki")) Network::RealtimeStreamClient::FetchWikiArticlesAsync();
            ImGui::Separator();

            ImGui::BeginChild("##WikiTopics", ImVec2(210.0f * scale, 0.0f), true);
            for (int i = 0; i < static_cast<int>(articles.size()); ++i)
            {
                bool match = ContainsCI(articles[i].Title, s_WikiSearch) ||
                    std::any_of(articles[i].Lines.begin(), articles[i].Lines.end(),
                        [](const auto& l) { return ContainsCI(l, s_WikiSearch); });
                if (match && ImGui::Selectable(articles[i].Title.c_str(), s_SelectedWikiIdx == i))
                    s_SelectedWikiIdx = i;
            }
            ImGui::EndChild();
            ImGui::SameLine();

            ImGui::BeginChild("##WikiReader", ImVec2(0.0f, 0.0f), true);
            if (s_SelectedWikiIdx >= 0 && s_SelectedWikiIdx < static_cast<int>(articles.size()))
            {
                for (const auto& ln : articles[s_SelectedWikiIdx].Lines)
                {
                    if (ln.starts_with("# "))
                    {
                        ImGui::TextColored(ImVec4(0.92f, 0.76f, 0.30f, 1.0f), "%s", ln.c_str() + 2);
                        ImGui::Separator();
                    }
                    else ImGui::TextWrapped("%s", ln.c_str());
                }
            }
            else
            {
                ImGui::TextDisabled("Loading Wiki articles from server...");
            }
            ImGui::EndChild();
        }
        ImGui::End();
    }
}

void GondwanaInteractiveWindows::ToggleWiki()
{
    bool fetch = false;
    {
        std::lock_guard<std::mutex> lock(s_Mutex);
        s_ShowWiki = !s_ShowWiki;
        if (s_ShowWiki && !s_WikiLoadedOnce) { s_WikiLoadedOnce = true; fetch = true; }
    }
    if (fetch) Network::RealtimeStreamClient::FetchWikiArticlesAsync();
}

void GondwanaInteractiveWindows::ToggleCrafting()     { std::lock_guard<std::mutex> lock(s_Mutex); s_ShowCrafting = !s_ShowCrafting; }
void GondwanaInteractiveWindows::ToggleQuestJournal() { std::lock_guard<std::mutex> lock(s_Mutex); s_ShowJournal = !s_ShowJournal; }
void GondwanaInteractiveWindows::ToggleQuestTracker() { std::lock_guard<std::mutex> lock(s_Mutex); s_ShowQvTracker = !s_ShowQvTracker; }

void GondwanaInteractiveWindows::OnServerCommand(std::string_view line)
{
    const auto p = Split(line, '|');
    if (p.size() < 2) return;

    bool fetch = false;
    {
        std::lock_guard<std::mutex> lock(s_Mutex);
        if (p[1] == "WIKI")
        {
            s_ShowWiki = true;
            if (p.size() >= 3 && !p[2].empty())
            {
                const size_t n = std::min(p[2].size(), sizeof(s_WikiSearch) - 1);
                std::memcpy(s_WikiSearch, p[2].data(), n);
                s_WikiSearch[n] = '\0';
            }
            if (!s_WikiLoadedOnce) { s_WikiLoadedOnce = true; fetch = true; }
        }
        else if (p[1] == "CRAFT")   s_ShowCrafting = !s_ShowCrafting;
        else if (p[1] == "JOURNAL") s_ShowJournal = !s_ShowJournal;
        else if (p[1] == "QV")
        {
            int sc = 0;
            if (p.size() >= 3 && !p[2].empty() && ParseInt(p[2], sc))
            {
                s_ShowQvTracker = true;
                s_QvScale = std::clamp(sc, 50, 150) / 100.0f;
            }
            else s_ShowQvTracker = !s_ShowQvTracker;
        }
    }
    if (fetch) Network::RealtimeStreamClient::FetchWikiArticlesAsync();
}

void GondwanaInteractiveWindows::OnNpcDialogueMessage(std::string_view line)
{
    // 6 fields: DLG|NpcOID|NpcName|NpcGuild|EscapedBody|Choice1~Choice2
    const auto p = Split(line, '|');
    if (p.size() < 6) return;

    NpcDialogueState st{};
    if (!ParseInt(p[1], st.NpcOid)) return;
    st.Open      = true;
    st.NpcName   = std::string(p[2]);
    st.NpcGuild  = std::string(p[3]);
    st.BodyLines = UnescapeLines(p[4]);
    for (auto ch : Split(p[5], '~'))
        if (!ch.empty()) st.Choices.emplace_back(ch);

    std::lock_guard<std::mutex> lock(s_Mutex);
    s_Dialogue = std::move(st);
}

void GondwanaInteractiveWindows::OnQuestBegin()
{
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_StagingQuests.clear();
}

void GondwanaInteractiveWindows::OnQuestWireMessage(std::string_view line)
{
    // 9 fields: QST|Id|MinLvl|IsDone|Name|GiverNpc|StoryOrDesc|Rewards(;)|Goals(~)
    const auto p = Split(line, '|');
    if (p.size() < 9) return;

    QuestEntry q{};
    int done = 0;
    if (!ParseInt(p[1], q.Id) || !ParseInt(p[2], q.Level) || !ParseInt(p[3], done)) return;

    q.IsCompleted = (done != 0);
    q.Name        = std::string(p[4]);
    q.GiverNpc    = std::string(p[5]);
    q.Description = std::string(p[6]);
    for (auto r : Split(p[7], ';')) if (!r.empty()) q.Rewards.emplace_back(r);
    for (auto g : Split(p[8], '~')) if (!g.empty()) q.Goals.emplace_back(g);

    std::lock_guard<std::mutex> lock(s_Mutex);
    s_StagingQuests.push_back(std::move(q));
}

void GondwanaInteractiveWindows::OnQuestCommit()
{
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_Quests = s_StagingQuests;
}

void GondwanaInteractiveWindows::OnCraftBegin()
{
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_StagingSkills.clear();
    s_StagingRecipes.clear();
}

void GondwanaInteractiveWindows::OnCraftSkillMessage(std::string_view line)
{
    const auto p = Split(line, '|');
    if (p.size() < 4) return;
    CraftSkillEntry sk{};
    if (!ParseInt(p[1], sk.SkillId) || !ParseInt(p[2], sk.Points)) return;
    sk.Name = std::string(p[3]);
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_StagingSkills.push_back(std::move(sk));
}

void GondwanaInteractiveWindows::OnCraftRecipeMessage(std::string_view line)
{
    const auto p = Split(line, '|');
    if (p.size() < 6) return;
    CraftRecipeEntry rec{};
    rec.RecipeId = std::string(p[1]);
    if (!ParseInt(p[2], rec.SkillId) || !ParseInt(p[3], rec.Level)) return;
    rec.ProductName = std::string(p[4]);
    for (auto ingRaw : Split(p[5], ';'))
    {
        const auto f = Split(ingRaw, ':');
        if (f.size() == 3)
        {
            IngredientReq req{ std::string(f[0]), 0, 1 };
            ParseInt(f[1], req.HaveCount);
            ParseInt(f[2], req.NeedCount);
            rec.Ingredients.push_back(std::move(req));
        }
    }
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_StagingRecipes.push_back(std::move(rec));
}

void GondwanaInteractiveWindows::OnCraftCommit()
{
    std::lock_guard<std::mutex> lock(s_Mutex);
    s_Skills  = s_StagingSkills;
    s_Recipes = s_StagingRecipes;
}

void GondwanaInteractiveWindows::LoadWikiPayload(const std::string& payload)
{
    std::vector<WikiArticle> parsed;
    for (auto row : Split(payload, '\n'))
    {
        if (!row.empty() && row.back() == '\r') row.remove_suffix(1);
        if (!row.starts_with("WIKI|")) continue;
        const auto p = Split(row, '|');
        if (p.size() >= 3)
            parsed.push_back({ std::string(p[1]), UnescapeLines(p[2]) });
    }
    std::lock_guard<std::mutex> lock(s_Mutex);
    if (!parsed.empty()) s_WikiArticles = std::move(parsed);
}

void GondwanaInteractiveWindows::Render(float globalUiScale)
{
    std::vector<QuestEntry>       questsCopy;
    std::vector<CraftSkillEntry>  skillsCopy;
    std::vector<CraftRecipeEntry> recipesCopy;
    std::vector<WikiArticle>      wikiCopy;
    NpcDialogueState              dlgCopy;
    {
        std::lock_guard<std::mutex> lock(s_Mutex);
        questsCopy  = s_Quests;
        skillsCopy  = s_Skills;
        recipesCopy = s_Recipes;
        wikiCopy    = s_WikiArticles;
        dlgCopy     = s_Dialogue;
    }

    RenderCompactQuestTracker(questsCopy);
    RenderQuestJournalWindow(questsCopy, globalUiScale);
    RenderNpcDialogueWindow(dlgCopy, globalUiScale);
    RenderCraftingWindow(skillsCopy, recipesCopy, globalUiScale);
    RenderWikiWindow(wikiCopy, globalUiScale);
}

} // Gondwana::Core::UI