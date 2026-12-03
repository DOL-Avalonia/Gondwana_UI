#include "UI/GondwanaOverlay.h"
#include "UI/FloatingCombatText.h"
#include "UI/GondwanaPlayerHud.h"
#include "UI/GondwanaInteractiveWindows.h"
#include "Network/RealtimeStreamClient.h"
#include "Render/D3D9Hook.h"
#include "imgui.h"

#include <algorithm>
#include <cmath>

namespace Gondwana::Core::UI
{

namespace
{
    bool       s_ShowSettings = false;
    float      s_UiScale      = 1.0f;
    float      s_AppliedScale = 0.0f;
    ImGuiStyle s_BaseStyle    {};

    void SetupGondwanaTheme()
    {
        ImGuiStyle& style = ImGui::GetStyle();
        style = ImGuiStyle{};

        style.WindowRounding    = 5.0f;
        style.FrameRounding     = 3.5f;
        style.PopupRounding     = 4.0f;
        style.GrabRounding      = 3.0f;
        style.WindowBorderSize  = 1.0f;
        style.FrameBorderSize   = 1.0f;
        style.WindowPadding     = ImVec2(14.0f, 12.0f);
        style.FramePadding      = ImVec2(8.0f, 5.0f);
        style.ItemSpacing       = ImVec2(8.0f, 7.0f);

        ImVec4* c = style.Colors;
        c[ImGuiCol_WindowBg]         = ImVec4(0.07f, 0.06f, 0.05f, 0.94f);
        c[ImGuiCol_PopupBg]          = ImVec4(0.08f, 0.07f, 0.06f, 0.96f);
        c[ImGuiCol_Border]           = ImVec4(0.62f, 0.50f, 0.28f, 0.80f);
        c[ImGuiCol_TitleBg]          = ImVec4(0.12f, 0.10f, 0.07f, 1.00f);
        c[ImGuiCol_TitleBgActive]    = ImVec4(0.20f, 0.16f, 0.09f, 1.00f);
        c[ImGuiCol_Text]             = ImVec4(0.94f, 0.90f, 0.81f, 1.00f);
        c[ImGuiCol_TextDisabled]     = ImVec4(0.58f, 0.53f, 0.44f, 1.00f);
        c[ImGuiCol_FrameBg]          = ImVec4(0.13f, 0.11f, 0.09f, 1.00f);
        c[ImGuiCol_FrameBgHovered]   = ImVec4(0.20f, 0.17f, 0.12f, 1.00f);
        c[ImGuiCol_FrameBgActive]    = ImVec4(0.25f, 0.20f, 0.13f, 1.00f);
        c[ImGuiCol_CheckMark]        = ImVec4(0.86f, 0.70f, 0.26f, 1.00f);
        c[ImGuiCol_SliderGrab]       = ImVec4(0.78f, 0.63f, 0.25f, 1.00f);
        c[ImGuiCol_SliderGrabActive] = ImVec4(0.92f, 0.76f, 0.32f, 1.00f);
        c[ImGuiCol_Button]           = ImVec4(0.45f, 0.35f, 0.15f, 0.90f);
        c[ImGuiCol_ButtonHovered]    = ImVec4(0.60f, 0.47f, 0.20f, 1.00f);
        c[ImGuiCol_ButtonActive]     = ImVec4(0.72f, 0.57f, 0.24f, 1.00f);
        c[ImGuiCol_Separator]        = ImVec4(0.45f, 0.36f, 0.20f, 0.60f);

        s_BaseStyle = style;
    }

    void UpdateScalingIfNeeded()
    {
        s_UiScale = std::clamp(s_UiScale, 0.50f, 1.50f);
        if (std::fabs(s_UiScale - s_AppliedScale) > 0.005f)
        {
            ImGuiStyle& style = ImGui::GetStyle();
            style = s_BaseStyle;
            style.ScaleAllSizes(s_UiScale);
            ImGui::GetIO().FontGlobalScale = s_UiScale;
            s_AppliedScale = s_UiScale;
        }
    }
}

void GondwanaOverlay::ApplySharedMemoryConfig(const SharedMemoryMap& config)
{
    s_UiScale = std::clamp(config.UiScale, 0.50f, 1.50f);
    FloatingCombatText::Settings().Enabled = config.EnableFloatingCombatText;
    GondwanaPlayerHud::Config().EnableHoverTooltips = config.EnableCustomTooltips;
    Network::RealtimeStreamClient::Configure(config.ServerApiPort);

    auto& rs = Render::D3D9Hook::Settings();
    rs.DisableFog      = config.DisableFog;
    rs.CustomAmbient   = config.CustomAmbientLight;
    rs.AmbientColor[0] = config.AmbientBrightness;
    rs.AmbientColor[1] = config.AmbientBrightness;
    rs.AmbientColor[2] = std::min(1.0f, config.AmbientBrightness + 0.05f);
}

void GondwanaOverlay::Initialize()
{
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = "gondwana_ui_layout.ini";

    ImFont* font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeuib.ttf", 16.5f);
    if (!font)
        font = io.Fonts->AddFontFromFileTTF("C:\\Windows\\Fonts\\segoeui.ttf", 16.5f);
    if (!font)
        io.Fonts->AddFontDefault();

    SetupGondwanaTheme();
    UpdateScalingIfNeeded();

    Network::RealtimeStreamClient::Start();
}

void GondwanaOverlay::ToggleSettingsWindow()
{
    s_ShowSettings = !s_ShowSettings;
}

void GondwanaOverlay::Render()
{
    UpdateScalingIfNeeded();

    const ImGuiIO& io = ImGui::GetIO();
    FloatingCombatText::Render(io.DeltaTime, s_UiScale);
    GondwanaPlayerHud::Render(s_UiScale);
    GondwanaInteractiveWindows::Render(s_UiScale);

    // Top-Right Gondwana Status & Quick-Toolbar Pill
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 12.0f, 10.0f), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowBgAlpha(0.80f);
    constexpr ImGuiWindowFlags pillFlags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;

    if (ImGui::Begin("##GondwanaTopPill", nullptr, pillFlags))
    {
        ImGui::TextColored(ImVec4(0.86f, 0.70f, 0.26f, 1.0f), "GONDWANA");
        ImGui::SameLine();

        if (Network::RealtimeStreamClient::IsConnected())
            ImGui::TextColored(ImVec4(0.38f, 0.88f, 0.48f, 1.0f), "LIVE");
        else
            ImGui::TextColored(ImVec4(0.90f, 0.58f, 0.25f, 1.0f), "SYNC...");

        ImGui::SameLine();
        ImGui::TextDisabled("| %.0f FPS |", io.Framerate);
        ImGui::SameLine();

        if (ImGui::SmallButton("Wiki [F6]")) GondwanaInteractiveWindows::ToggleWiki();
        ImGui::SameLine();
        if (ImGui::SmallButton("Craft [F7]")) GondwanaInteractiveWindows::ToggleCrafting();
        ImGui::SameLine();
        if (ImGui::SmallButton("Quests [F8]")) GondwanaInteractiveWindows::ToggleQuestJournal();
        ImGui::SameLine();
        if (ImGui::SmallButton("Bag [F9]")) GondwanaPlayerHud::ToggleInventoryWindow();
        ImGui::SameLine();
        if (ImGui::SmallButton("Settings [F11]")) s_ShowSettings = !s_ShowSettings;
    }
    ImGui::End();

    if (!s_ShowSettings)
        return;

    ImGui::SetNextWindowSize(ImVec2(440.0f * s_UiScale, 0.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Gondwana In-Game Settings [F11]", &s_ShowSettings, ImGuiWindowFlags_AlwaysAutoResize))
    {
        auto& rs  = Render::D3D9Hook::Settings();
        auto& fct = FloatingCombatText::Settings();

        ImGui::TextColored(ImVec4(0.86f, 0.70f, 0.26f, 1.0f), "INTERFACE & SCALING (BLACKTHORN STYLE)");
        int scalePct = static_cast<int>(std::round(s_UiScale * 100.0f));
        if (ImGui::SliderInt("UI Scale (%)", &scalePct, 50, 150, "%d%%"))
            s_UiScale = scalePct / 100.0f;

        if (ImGui::Checkbox("Borderless Fullscreen Window", &rs.BorderlessWindow))
            Render::D3D9Hook::ApplyBorderlessWindow(rs.BorderlessWindow);

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.86f, 0.70f, 0.26f, 1.0f), "VISIBILITY & LIGHTING (DAOCHOOK STYLE)");
        ImGui::Checkbox("Disable Distance Fog (Clear Horizon)", &rs.DisableFog);
        if (!rs.DisableFog)
            ImGui::SliderFloat("Fog Distance Multiplier", &rs.FogDistanceScale, 1.0f, 5.0f, "%.1fx");

        ImGui::Checkbox("Override Night / Dungeon Ambient Light", &rs.CustomAmbient);
        if (rs.CustomAmbient)
            ImGui::ColorEdit3("Ambient Light Color", rs.AmbientColor);

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.86f, 0.70f, 0.26f, 1.0f), "FLOATING COMBAT TEXT (EDEN STYLE)");
        ImGui::Checkbox("Enable Animated Combat Text", &fct.Enabled);
        if (fct.Enabled)
        {
            ImGui::Checkbox("Outgoing Damage & Spells", &fct.ShowOutgoingDmg);
            ImGui::SameLine();
            ImGui::Checkbox("Incoming Damage", &fct.ShowIncomingDmg);

            ImGui::Checkbox("Block / Parry / Evade / Resist %", &fct.ShowMitigations);
            ImGui::SameLine();
            ImGui::Checkbox("Healing Numbers", &fct.ShowHeals);

            ImGui::SliderFloat("Combat Text Size", &fct.FontScale, 0.75f, 2.00f, "%.2fx");
            ImGui::SliderFloat("Float Speed", &fct.FloatSpeed, 0.50f, 2.00f, "%.2fx");
        }

        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.86f, 0.70f, 0.26f, 1.0f), "INVENTORY & GONDWANA HUD (BLACKTHORN STYLE)");
        ImGui::Checkbox("Show Tension / Erudition / Wanted & CC HUD", &GondwanaPlayerHud::Config().ShowCustomBars);
        ImGui::Checkbox("Rich Item Hover Tooltips (Sell Value & Stats)", &GondwanaPlayerHud::Config().EnableHoverTooltips);

        ImGui::Separator();
        ImGui::TextDisabled("Server Stream: %s  |  3D Coord Mode: %d",
            Network::RealtimeStreamClient::IsConnected() ? "Connected" : "Reconnecting...",
            FloatingCombatText::GetDetectedCoordMode());

        if (ImGui::Button("Preview Eden Floating Combat Text"))
            FloatingCombatText::SpawnPreviewBurst();
    }
    ImGui::End();
}

} // Gondwana::Core::UI