#include "UI/FloatingCombatText.h"
#include "Render/D3D9Hook.h"
#include "imgui.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <mutex>
#include <string>
#include <vector>

namespace Gondwana::Core::UI
{

namespace
{
    struct PendingEvent
    {
        std::string Category;
        bool        IsSelf    { false };
        bool        IsCrit    { false };
        float       Px{}, Py{}, Pz{};
        float       Zx{}, Zy{}, ZHeight{ 65536.0f };
        float       Tx{}, Ty{}, Tz{};
        std::string Text;
        bool        IsPreview { false };
    };

    struct ActiveParticle
    {
        std::string Text;
        ImU32       Color        { 0xFFFFFFFF };
        bool        IsSelf       { false };
        bool        IsIncoming   { false };
        bool        IsPreview    { false };
        float       WorldX{}, WorldY{}, WorldZ{};
        float       FanOffsetX   { 0.0f };
        float       CascadePushY { 0.0f };
        float       Elapsed      { 0.0f };
        float       Duration     { 1.65f };
        float       StartScale   { 1.15f };
    };

    FctSettings                 s_Settings{};
    std::mutex                  s_QueueMutex;
    std::vector<PendingEvent>   s_PendingQueue;
    std::vector<ActiveParticle> s_Particles;
    int                         s_CoordMode  { -1 };
    int                         s_FanCounter { 0 };

    bool ParseFloat(std::string_view sv, float& outVal)
    {
        const auto res = std::from_chars(sv.data(), sv.data() + sv.size(), outVal);
        return res.ec == std::errc{};
    }

    void ApplyCoordMode(
        int mode, float sx, float sy, float sz, float zx, float zy, float zHeight,
        float& outWx, float& outWy, float& outWz)
    {
        const float lx = sx - zx;
        const float ly = sy - zy;
        outWz = sz;

        switch (mode)
        {
            case 0:  outWx = lx; outWy = zHeight - ly;       break; // Zone-local inverted Y
            case 1:  outWx = lx; outWy = ly;                 break; // Zone-local direct
            case 2:  outWx = lx; outWy = -ly;                break; // Zone-local neg Y
            case 3:  outWx = sx; outWy = sy;                 break; // Region direct
            case 4:  outWx = sx; outWy = -sy;                break; // Region neg Y
            default: outWx = sx; outWy = zy + (zHeight - ly); break;
        }
    }

    bool ResolveWorldPosition(const PendingEvent& ev, float& outWx, float& outWy, float& outWz)
    {
        float camX = 0.0f, camY = 0.0f, camZ = 0.0f;
        if (!Render::D3D9Hook::GetCameraWorldPosition(camX, camY, camZ))
            return false;

        float bestDistSq = 1e30f;
        int bestMode = s_CoordMode;

        for (int m = 0; m <= 5; ++m)
        {
            float px = 0.0f, py = 0.0f, pz = 0.0f;
            ApplyCoordMode(m, ev.Px, ev.Py, ev.Pz, ev.Zx, ev.Zy, ev.ZHeight, px, py, pz);
            const float dx = px - camX;
            const float dy = py - camY;
            const float dz = (pz + 64.0f) - camZ;
            const float d2 = dx * dx + dy * dy + dz * dz;
            if (d2 < bestDistSq)
            {
                bestDistSq = d2;
                bestMode = m;
            }
        }

        if (bestDistSq < (2500.0f * 2500.0f))
        {
            s_CoordMode = bestMode;
            ApplyCoordMode(s_CoordMode, ev.Tx, ev.Ty, ev.Tz, ev.Zx, ev.Zy, ev.ZHeight, outWx, outWy, outWz);
            return true;
        }
        return false;
    }

    ImU32 ColorForCategory(std::string_view cat, bool isCrit, bool& outAllowed, bool& outIncoming)
    {
        outAllowed = true;
        outIncoming = false;

        if (cat == "OUT_DMG")    { outAllowed = s_Settings.ShowOutgoingDmg; return isCrit ? IM_COL32(255, 232, 75, 255) : IM_COL32(255, 162, 38, 255); }
        if (cat == "OUT_SPELL")  { outAllowed = s_Settings.ShowOutgoingDmg; return isCrit ? IM_COL32(255, 240, 105, 255) : IM_COL32(255, 205, 60, 255); }
        if (cat == "IN_DMG")     { outAllowed = s_Settings.ShowIncomingDmg; outIncoming = true; return IM_COL32(255, 78, 78, 255); }
        if (cat == "EVADE")      { outAllowed = s_Settings.ShowMitigations; return IM_COL32(88, 226, 126, 255); }
        if (cat == "PARRY")      { outAllowed = s_Settings.ShowMitigations; return IM_COL32(198, 118, 255, 255); }
        if (cat == "BLOCK")      { outAllowed = s_Settings.ShowMitigations; return IM_COL32(82, 186, 255, 255); }
        if (cat == "RESIST")     { outAllowed = s_Settings.ShowMitigations; return IM_COL32(140, 175, 255, 255); } // Arcane Resist Blue
        if (cat == "MISS")       { outAllowed = s_Settings.ShowMitigations; return IM_COL32(195, 200, 212, 255); }
        if (cat == "HEAL")       { outAllowed = s_Settings.ShowHeals;       return IM_COL32(75, 245, 115, 255); }
        if (cat == "CC_MEZ")     return IM_COL32(245, 110, 235, 255); // Mez Magenta
        if (cat == "CC_STUN")    return IM_COL32(255, 215, 65, 255);  // Stun Gold
        if (cat == "CC_ROOT")    return IM_COL32(240, 145, 65, 255);  // Root Amber
        if (cat == "CC_SILENCE") return IM_COL32(180, 130, 255, 255); // Silence Violet
        if (cat == "DISEASE")    return IM_COL32(185, 225, 75, 255);  // Disease Lime
        if (cat == "DEBUFF")     return IM_COL32(240, 135, 120, 255); // Stat/Snare Coral
        return IM_COL32(255, 215, 90, 255);                           // STATUS (Tension/Erudition)
    }
}

FctSettings& FloatingCombatText::Settings() { return s_Settings; }
int FloatingCombatText::GetDetectedCoordMode() { return s_CoordMode; }

void FloatingCombatText::EnqueueWireMessage(std::string_view wireLine)
{
    if (!s_Settings.Enabled) return;

    // 14 fields: FCT|Category|IsSelf|IsCrit|Px|Py|Pz|Zx|Zy|ZHeight|Tx|Ty|Tz|Text
    std::string_view parts[14];
    size_t start = 0;
    for (int i = 0; i < 13; ++i)
    {
        const size_t bar = wireLine.find('|', start);
        if (bar == std::string_view::npos) return;
        parts[i] = wireLine.substr(start, bar - start);
        start = bar + 1;
    }
    parts[13] = wireLine.substr(start);

    PendingEvent ev{};
    ev.Category = std::string(parts[1]);
    ev.IsSelf   = (parts[2] == "1");
    ev.IsCrit   = (parts[3] == "1");

    if (!ParseFloat(parts[4], ev.Px) || !ParseFloat(parts[5], ev.Py) || !ParseFloat(parts[6], ev.Pz) ||
        !ParseFloat(parts[7], ev.Zx) || !ParseFloat(parts[8], ev.Zy) || !ParseFloat(parts[9], ev.ZHeight) ||
        !ParseFloat(parts[10], ev.Tx) || !ParseFloat(parts[11], ev.Ty) || !ParseFloat(parts[12], ev.Tz))
    {
        return;
    }
    ev.Text = std::string(parts[13]);

    std::lock_guard<std::mutex> lock(s_QueueMutex);
    if (s_PendingQueue.size() < 128)
        s_PendingQueue.push_back(std::move(ev));
}

void FloatingCombatText::SpawnPreviewBurst()
{
    std::lock_guard<std::mutex> lock(s_QueueMutex);
    s_PendingQueue.push_back({ "EVADE",   true, false, 0,0,0, 0,0,65536, 0,0,0, "Evaded (21%)",    true });
    s_PendingQueue.push_back({ "OUT_DMG", true, false, 0,0,0, 0,0,65536, 0,0,0, "157 (-61)",       true });
    s_PendingQueue.push_back({ "PARRY",   true, false, 0,0,0, 0,0,65536, 0,0,0, "Parried (50%)",   true });
    s_PendingQueue.push_back({ "BLOCK",   true, false, 0,0,0, 0,0,65536, 0,0,0, "Blocked (42%)",   true });
    s_PendingQueue.push_back({ "RESIST",  true, false, 0,0,0, 0,0,65536, 0,0,0, "Resisted! (26%)", true });
    s_PendingQueue.push_back({ "OUT_DMG", true, true,  0,0,0, 0,0,65536, 0,0,0, "348 (-84)!",      true });
}

void FloatingCombatText::Render(float deltaTime, float globalUiScale)
{
    std::vector<PendingEvent> batch;
    {
        std::lock_guard<std::mutex> lock(s_QueueMutex);
        if (!s_PendingQueue.empty()) batch.swap(s_PendingQueue);
    }

    float staggerDelay = 0.0f;
    for (const auto& ev : batch)
    {
        bool allowed = true, incoming = false;
        const ImU32 col = ColorForCategory(ev.Category, ev.IsCrit, allowed, incoming);
        if (!allowed && !ev.IsPreview) continue;

        ActiveParticle p{};
        p.Text       = ev.Text;
        p.Color      = col;
        p.IsSelf     = ev.IsSelf;
        p.IsIncoming = incoming;
        p.Duration   = ev.IsCrit ? 1.85f : 1.55f;
        p.StartScale = ev.IsCrit ? 1.50f : 1.18f;
        p.Elapsed    = ev.IsPreview ? -staggerDelay : 0.0f;
        staggerDelay += 0.22f;

        static constexpr float fanPattern[4] = { 0.0f, 32.0f, -32.0f, 16.0f };
        p.FanOffsetX = fanPattern[(s_FanCounter++) & 3];

        if (ev.IsPreview || !ResolveWorldPosition(ev, p.WorldX, p.WorldY, p.WorldZ))
            p.IsPreview = true;

        for (auto& existing : s_Particles)
        {
            if (existing.Elapsed >= 0.0f && existing.Elapsed < 0.35f && existing.IsIncoming == p.IsIncoming)
                existing.CascadePushY += 22.0f;
        }
        s_Particles.push_back(std::move(p));
    }

    if (!s_Settings.Enabled || s_Particles.empty()) return;

    ImDrawList* draw = ImGui::GetBackgroundDrawList();
    const ImVec2 screenSize = ImGui::GetIO().DisplaySize;
    ImFont* font = ImGui::GetFont();
    const float baseScale = globalUiScale * s_Settings.FontScale;

    float camX = 0.0f, camY = 0.0f, camZ = 0.0f;
    const bool hasCam = Render::D3D9Hook::GetCameraWorldPosition(camX, camY, camZ);

    for (auto it = s_Particles.begin(); it != s_Particles.end(); )
    {
        it->Elapsed += deltaTime * s_Settings.FloatSpeed;
        if (it->Elapsed >= it->Duration) { it = s_Particles.erase(it); continue; }
        if (it->Elapsed < 0.0f) { ++it; continue; }

        float sx = screenSize.x * 0.5f;
        float sy = screenSize.y * (it->IsIncoming ? 0.54f : 0.43f);

        if (!it->IsPreview)
        {
            // Protect against 1st-person camera clipping when anchor is right at camera eye (< 38 units)
            bool firstPersonSelf = false;
            if (hasCam && it->IsSelf)
            {
                const float dx = it->WorldX - camX, dy = it->WorldY - camY, dz = it->WorldZ - camZ;
                firstPersonSelf = (dx * dx + dy * dy + dz * dz) < (38.0f * 38.0f);
            }

            if (!firstPersonSelf)
            {
                if (!Render::D3D9Hook::WorldToScreen(it->WorldX, it->WorldY, it->WorldZ, sx, sy))
                {
                    if (!it->IsSelf) { ++it; continue; }
                    sx = screenSize.x * 0.5f;
                    sy = screenSize.y * 0.46f;
                }
            }
        }

        const float t = it->Elapsed / it->Duration;
        const float alpha = (t < 0.68f) ? 1.0f : (1.0f - (t - 0.68f) / 0.32f);
        const float pop = (t < 0.14f) ? std::lerp(it->StartScale, 1.0f, t / 0.14f) : 1.0f;
        const float fontSize = font->FontSize * baseScale * pop;
        const float dirY = it->IsIncoming ? 0.55f : -1.0f;
        const float driftY = (t * 82.0f + it->CascadePushY) * globalUiScale * dirY;

        const ImVec2 textSize = font->CalcTextSizeA(fontSize, 1000.0f, 0.0f, it->Text.c_str());
        const ImVec2 pos(sx - textSize.x * 0.5f + it->FanOffsetX * globalUiScale, sy + driftY);

        const ImU32 a = static_cast<ImU32>(std::clamp(alpha, 0.0f, 1.0f) * 255.0f);
        const ImU32 outlineCol = IM_COL32(0, 0, 0, a);
        const ImU32 mainCol = (it->Color & 0x00FFFFFF) | (a << 24);

        draw->AddText(font, fontSize, ImVec2(pos.x - 1.2f, pos.y - 1.2f), outlineCol, it->Text.c_str());
        draw->AddText(font, fontSize, ImVec2(pos.x + 1.2f, pos.y - 1.2f), outlineCol, it->Text.c_str());
        draw->AddText(font, fontSize, ImVec2(pos.x - 1.2f, pos.y + 1.2f), outlineCol, it->Text.c_str());
        draw->AddText(font, fontSize, ImVec2(pos.x + 1.5f, pos.y + 1.5f), outlineCol, it->Text.c_str());
        draw->AddText(font, fontSize, pos, mainCol, it->Text.c_str());
        ++it;
    }
}

} // Gondwana::Core::UI