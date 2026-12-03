#include "UI/GondwanaPlayerHud.h"
#include "imgui.h"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <format>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace Gondwana::Core::UI
{

namespace
{
    struct PlayerHudData
    {
        bool         Valid          { false };
        int          Level          { 1 };
        int          MaxHealth      { 100 };
        int          Tension        { 0 };
        int          MaxTension     { 100 };
        int          EruditionLevel { 0 };
        std::int64_t EruditionPts   { 0 };
        int          Reputation     { 0 };
        bool         IsWanted       { false };
        bool         IsRenaissance  { false };
        std::int64_t CopperBalance  { 0 };
        std::int64_t BountyPoints   { 0 };
        int          Encumbrance    { 0 };
        int          MaxEncumbrance { 100 };
        int          WeaponSkill    { 0 };
        int          EffectiveAF    { 0 };
        int          Stats[8]       {}; // STR, DEX, CON, QUI, INT, PIE, EMP, CHR
    };

    struct ActiveStatusPill
    {
        std::string Label;
        int         RemMs { 0 };
        int         DurMs { 1 };
        std::string Kind;
    };

    struct RichItemData
    {
        int                      Slot        { 0 };
        int                      Level       { 1 };
        int                      ConPct      { 100 };
        int                      DurPct      { 100 };
        int                      Quality     { 95 };
        int                      Bonus       { 0 };
        std::int64_t             SellCopper  { 0 };
        bool                     IsMagical   { false };
        int                      DpsAf       { 0 };
        int                      SpdAbs      { 0 };
        int                      ObjType     { 0 };
        std::string              Name;
        std::vector<std::string> StatLines;
    };

    HudConfig                     s_Config{};
    std::mutex                    s_DataMutex;
    PlayerHudData                 s_Hud{};
    std::vector<ActiveStatusPill> s_ActiveEffects;
    std::map<int, RichItemData>   s_StagingItems, s_ActiveItems;
    int                           s_SelectedBagTab { 0 };

    template<typename TInt>
    bool ParseInt(std::string_view sv, TInt& outVal)
    {
        const auto res = std::from_chars(sv.data(), sv.data() + sv.size(), outVal);
        return res.ec == std::errc{};
    }

    std::vector<std::string_view> SplitSv(std::string_view s, char delim)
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

    void DrawCoinAmount(ImU32 coinFillCol, const std::string& label, float scale)
    {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 cur = ImGui::GetCursorScreenPos();
        const float r = 5.5f * scale;
        const ImVec2 center(cur.x + r + 1.0f, cur.y + ImGui::GetTextLineHeight() * 0.52f);

        dl->AddCircleFilled(center, r, coinFillCol, 16);
        dl->AddCircle(center, r, IM_COL32(25, 20, 15, 230), 16, 1.2f);
        ImGui::Dummy(ImVec2(r * 2.0f + 4.0f * scale, ImGui::GetTextLineHeight()));
        ImGui::SameLine(0.0f, 3.0f * scale);
        ImGui::TextUnformatted(label.c_str());
    }

    void RenderCoinBreakdown(std::int64_t totalCopper, float scale, bool showZeroes)
    {
        if (totalCopper <= 0 && !showZeroes) { ImGui::TextDisabled("Cannot be sold"); return; }

        const std::int64_t copper   = totalCopper % 100;
        const std::int64_t silver   = (totalCopper / 100) % 100;
        const std::int64_t gold     = (totalCopper / 10000) % 1000;
        const std::int64_t platinum = (totalCopper / 10000000) % 1000;
        const std::int64_t mithril  = (totalCopper / 10000000000LL);

        bool any = false;
        auto sep = [&]() { if (any) ImGui::SameLine(0.0f, 10.0f * scale); any = true; };

        if (mithril > 0)              { sep(); DrawCoinAmount(IM_COL32(110, 225, 255, 255), std::format("{}m", mithril), scale); }
        if (platinum > 0)             { sep(); DrawCoinAmount(IM_COL32(225, 230, 240, 255), std::format("{}p", platinum), scale); }
        if (gold > 0 || showZeroes)   { sep(); DrawCoinAmount(IM_COL32(238, 192, 68, 255),  std::format("{}g", gold), scale); }
        if (silver > 0 || showZeroes) { sep(); DrawCoinAmount(IM_COL32(190, 198, 210, 255), std::format("{}s", silver), scale); }
        if (copper > 0 || !any)       { sep(); DrawCoinAmount(IM_COL32(208, 124, 72, 255),  std::format("{}c", copper), scale); }
    }

    void RenderBlackthornTooltip(const RichItemData& item, const ImVec2& invWindowPos, float rowScreenY, float scale)
    {
        if (!s_Config.EnableHoverTooltips) return;

        const float desiredWidth = 240.0f * scale;
        const bool placeOnRight = (invWindowPos.x < desiredWidth + 20.0f);
        const ImVec2 tipPos(placeOnRight ? (invWindowPos.x + 308.0f * scale) : (invWindowPos.x - 8.0f * scale), rowScreenY);

        ImGui::SetNextWindowPos(tipPos, ImGuiCond_Always, ImVec2(placeOnRight ? 0.0f : 1.0f, 0.0f));
        ImGui::SetNextWindowSizeConstraints(ImVec2(desiredWidth, 0.0f), ImVec2(desiredWidth * 1.35f, 800.0f));

        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.06f, 0.05f, 0.04f, 0.97f));
        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.65f, 0.53f, 0.34f, 0.92f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);

        constexpr ImGuiWindowFlags tipFlags =
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoInputs;

        if (ImGui::Begin("##BlackthornItemTooltip", nullptr, tipFlags))
        {
            const ImVec4 titleCol = (item.Quality >= 100)
                ? ImVec4(1.00f, 0.84f, 0.32f, 1.0f)
                : ImVec4(0.86f, 0.78f, 0.62f, 1.0f);
            ImGui::TextColored(titleCol, "%s", item.Name.c_str());
            ImGui::Text("Level %d Item", item.Level);
            ImGui::TextUnformatted(item.IsMagical ? "Magical Item" : "Common Item");
            ImGui::Spacing();

            if (ImGui::BeginTable("##ItemCondGrid", 2, ImGuiTableFlags_SizingStretchSame))
            {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("Con: %d%%", item.ConPct);
                ImGui::TableSetColumnIndex(1); ImGui::Text("Dur: %d%%", item.DurPct);
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0); ImGui::Text("Qua: %d%%", item.Quality);
                ImGui::TableSetColumnIndex(1); ImGui::Text("Bon: %d%%", item.Bonus);
                ImGui::EndTable();
            }

            if (!item.StatLines.empty())
            {
                ImGui::Spacing();
                ImGui::TextColored(ImVec4(0.66f, 0.60f, 0.50f, 1.0f), "Stats");
                for (const auto& st : item.StatLines)
                {
                    if (st.starts_with("[Req."))
                        ImGui::TextColored(ImVec4(0.95f, 0.55f, 0.30f, 1.0f), "%s", st.c_str());
                    else if (st.starts_with("Proc:") || st.starts_with("Charge:"))
                        ImGui::TextColored(ImVec4(0.50f, 0.82f, 1.00f, 1.0f), "%s", st.c_str());
                    else if (st.starts_with("Poison:"))
                        ImGui::TextColored(ImVec4(0.52f, 0.95f, 0.55f, 1.0f), "%s", st.c_str());
                    else
                        ImGui::TextUnformatted(st.c_str());
                }
            }

            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.66f, 0.60f, 0.50f, 1.0f), "Merchant sell value");
            RenderCoinBreakdown(item.SellCopper, scale, false);
        }
        ImGui::End();
        ImGui::PopStyleVar();
        ImGui::PopStyleColor(2);
    }

    void RenderSlotRow(int slotId, const char* emptyLabel, const std::map<int, RichItemData>& items, const ImVec2& invWinPos, float scale)
    {
        ImGui::PushID(slotId);
        const auto it = items.find(slotId);
        const float rowY = ImGui::GetCursorScreenPos().y;
        const float boxSz = 20.0f * scale;
        ImDrawList* dl = ImGui::GetWindowDrawList();
        const ImVec2 p0 = ImGui::GetCursorScreenPos();
        const ImVec2 p1(p0.x + boxSz, p0.y + boxSz);

        if (it != items.end())
        {
            dl->AddRectFilled(p0, p1, IM_COL32(42, 34, 22, 255), 3.0f);
            dl->AddRect(p0, p1, IM_COL32(168, 136, 72, 230), 3.0f);
            ImGui::Dummy(ImVec2(boxSz, boxSz));
            ImGui::SameLine(0.0f, 8.0f * scale);
            ImGui::Selectable(it->second.Name.c_str(), false, ImGuiSelectableFlags_SpanAllColumns);
            if (ImGui::IsItemHovered())
                RenderBlackthornTooltip(it->second, invWinPos, rowY, scale);
        }
        else
        {
            dl->AddRectFilled(p0, p1, IM_COL32(20, 18, 16, 220), 3.0f);
            dl->AddRect(p0, p1, IM_COL32(68, 60, 48, 180), 3.0f);
            ImGui::Dummy(ImVec2(boxSz, boxSz));
            if (emptyLabel && emptyLabel[0] != '\0')
            {
                ImGui::SameLine(0.0f, 8.0f * scale);
                ImGui::TextDisabled("%s", emptyLabel);
            }
        }
        ImGui::PopID();
    }
}

HudConfig& GondwanaPlayerHud::Config() { return s_Config; }
void GondwanaPlayerHud::ToggleInventoryWindow() { s_Config.ShowInventoryWindow = !s_Config.ShowInventoryWindow; }

void GondwanaPlayerHud::OnHudWireMessage(std::string_view line)
{
    const auto p = SplitSv(line, '|');
    if (p.size() < 24) return;

    PlayerHudData d{};
    int wanted = 0, ren = 0;
    if (!ParseInt(p[1], d.Level) || !ParseInt(p[2], d.MaxHealth) ||
        !ParseInt(p[3], d.Tension) || !ParseInt(p[4], d.MaxTension) ||
        !ParseInt(p[5], d.EruditionLevel) || !ParseInt(p[6], d.EruditionPts) ||
        !ParseInt(p[7], d.Reputation) || !ParseInt(p[8], wanted) ||
        !ParseInt(p[9], ren) || !ParseInt(p[10], d.CopperBalance) ||
        !ParseInt(p[11], d.BountyPoints) || !ParseInt(p[12], d.Encumbrance) ||
        !ParseInt(p[13], d.MaxEncumbrance) || !ParseInt(p[14], d.WeaponSkill) ||
        !ParseInt(p[15], d.EffectiveAF))
    {
        return;
    }

    for (int i = 0; i < 8; ++i)
        ParseInt(p[16 + i], d.Stats[i]);

    d.IsWanted = (wanted != 0);
    d.IsRenaissance = (ren != 0);
    d.Valid = true;

    std::lock_guard<std::mutex> lock(s_DataMutex);
    s_Hud = d;
}

void GondwanaPlayerHud::OnEffectsWireMessage(std::string_view line)
{
    std::vector<ActiveStatusPill> list;
    if (line.size() > 3)
    {
        for (auto entry : SplitSv(line.substr(3), '~'))
        {
            if (entry.empty()) continue;
            const auto f = SplitSv(entry, '|');
            if (f.size() == 4)
            {
                ActiveStatusPill pill{ std::string(f[0]), 0, 1, std::string(f[3]) };
                ParseInt(f[1], pill.RemMs);
                ParseInt(f[2], pill.DurMs);
                list.push_back(std::move(pill));
            }
        }
    }
    std::lock_guard<std::mutex> lock(s_DataMutex);
    s_ActiveEffects = std::move(list);
}

void GondwanaPlayerHud::OnInvBegin()
{
    std::lock_guard<std::mutex> lock(s_DataMutex);
    s_StagingItems.clear();
}

void GondwanaPlayerHud::OnItemWireMessage(std::string_view line)
{
    const auto p = SplitSv(line, '|');
    if (p.size() < 14) return;

    RichItemData item{};
    int isMag = 0;
    if (!ParseInt(p[1], item.Slot) || !ParseInt(p[2], item.Level) ||
        !ParseInt(p[3], item.ConPct) || !ParseInt(p[4], item.DurPct) ||
        !ParseInt(p[5], item.Quality) || !ParseInt(p[6], item.Bonus) ||
        !ParseInt(p[7], item.SellCopper) || !ParseInt(p[8], isMag) ||
        !ParseInt(p[9], item.DpsAf) || !ParseInt(p[10], item.SpdAbs) ||
        !ParseInt(p[11], item.ObjType))
    {
        return;
    }

    item.IsMagical = (isMag != 0);
    item.Name = std::string(p[12]);
    if (!p[13].empty())
    {
        for (auto st : SplitSv(p[13], ';'))
            if (!st.empty()) item.StatLines.emplace_back(st);
    }

    std::lock_guard<std::mutex> lock(s_DataMutex);
    s_StagingItems[item.Slot] = std::move(item);
}

void GondwanaPlayerHud::OnInvCommit()
{
    std::lock_guard<std::mutex> lock(s_DataMutex);
    s_ActiveItems = s_StagingItems;
}

void GondwanaPlayerHud::Render(float uiScale)
{
    PlayerHudData                 hudCopy;
    std::vector<ActiveStatusPill> fxCopy;
    std::map<int, RichItemData>   itemsCopy;
    {
        std::lock_guard<std::mutex> lock(s_DataMutex);
        hudCopy   = s_Hud;
        fxCopy    = s_ActiveEffects;
        itemsCopy = s_ActiveItems;
    }

    // 1. Live Crowd-Control, Affliction & Occultist Form Countdown Overlay
    if (s_Config.ShowCustomBars && !fxCopy.empty())
    {
        const ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y * 0.34f), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowBgAlpha(0.82f);

        if (ImGui::Begin("##GondwanaActiveEffects", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav))
        {
            for (const auto& fx : fxCopy)
            {
                ImVec4 barCol(0.75f, 0.25f, 0.25f, 0.95f);
                if (fx.Kind == "MEZ")  barCol = ImVec4(0.78f, 0.28f, 0.75f, 0.95f);
                if (fx.Kind == "STUN") barCol = ImVec4(0.85f, 0.65f, 0.15f, 0.95f);
                if (fx.Kind == "SIL")  barCol = ImVec4(0.55f, 0.32f, 0.85f, 0.95f);
                if (fx.Kind == "DIS")  barCol = ImVec4(0.52f, 0.68f, 0.18f, 0.95f);
                if (fx.Kind == "FORM") barCol = ImVec4(0.22f, 0.55f, 0.78f, 0.95f);

                ImGui::PushStyleColor(ImGuiCol_PlotHistogram, barCol);
                if (fx.RemMs > 0 && fx.DurMs > 0)
                {
                    const float frac = std::clamp(static_cast<float>(fx.RemMs) / static_cast<float>(fx.DurMs), 0.0f, 1.0f);
                    const std::string txt = std::format("{}  ({:.1f}s)", fx.Label, fx.RemMs / 1000.0f);
                    ImGui::ProgressBar(frac, ImVec2(220.0f * uiScale, 18.0f * uiScale), txt.c_str());
                }
                else
                {
                    ImGui::ProgressBar(1.0f, ImVec2(220.0f * uiScale, 18.0f * uiScale), fx.Label.c_str());
                }
                ImGui::PopStyleColor();
            }
        }
        ImGui::End();
    }

    // 2. Gondwana Custom Status Bars (Tension / Erudition / Wanted)
    if (s_Config.ShowCustomBars && hudCopy.Valid)
    {
        const ImVec2 disp = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(disp.x * 0.5f, disp.y - 95.0f * uiScale), ImGuiCond_FirstUseEver, ImVec2(0.5f, 1.0f));
        ImGui::SetNextWindowBgAlpha(0.84f);

        if (ImGui::Begin("GondwanaCustomHud", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoFocusOnAppearing))
        {
            const float fracT = std::clamp(hudCopy.Tension / static_cast<float>(std::max(1, hudCopy.MaxTension)), 0.0f, 1.0f);
            ImGui::PushStyleColor(ImGuiCol_PlotHistogram, ImVec4(0.82f, 0.26f, 0.18f, 0.95f));
            ImGui::ProgressBar(fracT, ImVec2(175.0f * uiScale, 17.0f * uiScale),
                std::format("Tension: {} / {}", hudCopy.Tension, hudCopy.MaxTension).c_str());
            ImGui::PopStyleColor();

            ImGui::SameLine(0.0f, 12.0f * uiScale);
            ImGui::TextColored(ImVec4(0.76f, 0.58f, 0.96f, 1.0f), "Erudition Lv.%d (%lld)",
                hudCopy.EruditionLevel, static_cast<long long>(hudCopy.EruditionPts));

            ImGui::SameLine(0.0f, 12.0f * uiScale);
            if (hudCopy.IsWanted)
                ImGui::TextColored(ImVec4(1.0f, 0.32f, 0.32f, 1.0f), "WANTED (Rep: %d)", hudCopy.Reputation);
            else
                ImGui::TextColored(ImVec4(0.62f, 0.85f, 0.68f, 1.0f), "Rep: %d", hudCopy.Reputation);
        }
        ImGui::End();
    }

    // 3. Scalable Blackthorn-Style Inventory & Character Window (F9)
    if (!s_Config.ShowInventoryWindow) return;

    ImGui::SetNextWindowSize(ImVec2(305.0f * uiScale, 0.0f), ImGuiCond_Always);
    if (ImGui::Begin("Inventory & Gear [F9]", &s_Config.ShowInventoryWindow, ImGuiWindowFlags_NoResize))
    {
        const ImVec2 invWinPos = ImGui::GetWindowPos();
        if (ImGui::BeginTabBar("##InvTabs"))
        {
            if (ImGui::BeginTabItem("Backpack"))
            {
                ImGui::TextColored(ImVec4(0.78f, 0.68f, 0.48f, 1.0f), "WEAPONS");
                RenderSlotRow(10, "[R HAND]", itemsCopy, invWinPos, uiScale);
                RenderSlotRow(11, "[L HAND]", itemsCopy, invWinPos, uiScale);
                RenderSlotRow(12, "[2-HAND]", itemsCopy, invWinPos, uiScale);
                RenderSlotRow(13, "[RANGED]", itemsCopy, invWinPos, uiScale);
                ImGui::Separator();

                for (int b = 0; b < 5; ++b)
                {
                    if (b > 0) ImGui::SameLine();
                    const bool active = (s_SelectedBagTab == b);
                    if (active) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.65f, 0.50f, 0.22f, 1.0f));
                    if (ImGui::SmallButton(std::format("Bag {}", b + 1).c_str())) s_SelectedBagTab = b;
                    if (active) ImGui::PopStyleColor();
                }

                ImGui::Spacing();
                const int firstSlot = 40 + s_SelectedBagTab * 8;
                for (int s = firstSlot; s < firstSlot + 8; ++s)
                    RenderSlotRow(s, "", itemsCopy, invWinPos, uiScale);

                ImGui::Separator();
                RenderCoinBreakdown(hudCopy.CopperBalance, uiScale, true);

                const ImVec4 encCol = (hudCopy.Encumbrance > hudCopy.MaxEncumbrance)
                    ? ImVec4(0.95f, 0.38f, 0.38f, 1.0f) : ImVec4(0.70f, 0.66f, 0.58f, 1.0f);
                ImGui::TextColored(encCol, "Weight: %d / %d   |   BP: %lld",
                    hudCopy.Encumbrance, hudCopy.MaxEncumbrance, static_cast<long long>(hudCopy.BountyPoints));
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Equipped"))
            {
                static constexpr std::pair<int, const char*> armorSlots[] = {
                    {21, "[Head]"}, {25, "[Torso]"}, {28, "[Arms]"}, {22, "[Hands]"},
                    {27, "[Legs]"}, {23, "[Boots]"}, {26, "[Cloak]"}, {29, "[Neck]"},
                    {24, "[Jewel]"}, {32, "[Waist]"}, {33, "[L.Bracer]"}, {34, "[R.Bracer]"},
                    {35, "[L.Ring]"}, {36, "[R.Ring]"}, {37, "[Mythirian]"}
                };
                for (const auto& [slotId, label] : armorSlots)
                    RenderSlotRow(slotId, label, itemsCopy, invWinPos, uiScale);
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Stats"))
            {
                static constexpr const char* statNames[8] = {
                    "Strength", "Dexterity", "Constitution", "Quickness",
                    "Intelligence", "Piety", "Empathy", "Charisma"
                };
                ImGui::TextColored(ImVec4(0.86f, 0.72f, 0.32f, 1.0f), "Lv. %d  |  HP: %d  |  WS: %d  |  AF: %d",
                    hudCopy.Level, hudCopy.MaxHealth, hudCopy.WeaponSkill, hudCopy.EffectiveAF);
                ImGui::Separator();
                for (int i = 0; i < 8; ++i)
                    ImGui::Text("%-14s : %d", statNames[i], hudCopy.Stats[i]);
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();
}

} // Gondwana::Core::UI