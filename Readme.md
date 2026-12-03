# 🛡️ GONDWANA UI & CLIENT LAUNCHER

**Modern `.NET 8` WPF Launcher, `Win32 (x86)` Memory Patcher, DirectX 9 + Dear ImGui In-Game Overlay, and Real-Time `TCP_NODELAY` Server Telemetry Suite for Dark Age of Camelot (`1.127`)**

**Gondwana UI** upgrades the classic *Dark Age of Camelot* `1.127` client **without modifying `game.dll` on disk**. Combining a dark-gold C# WPF desktop launcher, a 32-bit C++20 suspended-process patcher, a Direct3D 9 + Dear ImGui (`v1.91.8`) overlay engine, and a locale-proof `TCP_NODELAY` event stream from Dawn of Light (DOL), it brings modern MMO interfaces—inspired by **Eden**, **Blackthorn**, and **`daochook`**—natively into the **Gondwana** server ecosystem.

---

## ✨ Complete Feature Matrix

### 🚀 Desktop Launcher (`GondwanaUI.exe` — C# `.NET 8` WPF)
* **Live Server & Realm Telemetry:** Polls `GET /api/status` on TCP port `10301` to display real-time server online/offline status and active player counts across **Albion**, **Midgard**, and **Hibernia**.
* **Direct Authentication & Instant Registration:** Supports secure account sign-in and optional in-launcher account creation (`POST /api/auth/login` & `/api/auth/register`) with brute-force IP rate limiting, MD5 + `##` cleartext password compatibility, `DBBannedAccount` enforcement, `AuditMgr` logging, and automatic session token bridging into `LoginRequestHandler.Token2Account`.
* **Realm-Filtered Character Showcase:** Previews all characters on the account—including **15 custom Gondwana classes (`IDs 63–77`)**, Level, Realm Rank (`1L0`–`14L0`), Region location, Platinum/Gold/Silver wealth, and **`Renaissance`**, **`Erudition`**, and **`WANTED` / `Reputation`** badges.
* **Localhost Dev Mode & Multi-Client Mutex Bypass:** One-click **`127.0.0.1` Localhost Mode** paired with automatic Win32 mutex renaming (`CreateMutexA/W`, `OpenMutexA`), allowing developers and permitted players to run multiple DAoC `1.127` clients side-by-side on the same machine.
* **Zero-File Shared Memory Configuration:** Writes UI scale (`50%–150%`), fog/lighting preferences, multi-client flags, and combat text settings directly into `Local\GondwanaSharedMemory` before spawning `Loader.exe`.

### 🔧 Native Process Spawner & Early Patcher (`Loader.exe` + `GameData.lib` — C++20 `x86`)
* **Clean On-Disk Footprint:** Launches `game.dll` with `CREATE_SUSPENDED` so the player's DAoC `1.127` installation remains 100% untouched on disk.
* **1.127 Memory & Encryption Patching:** Patches `1.127` client encryption checks (`MemoryMap_1.127.h`, `Opcodes.cpp`) in virtual memory prior to main thread execution.
* **Custom Classes (`63–77`) & Custom Tradeskills (`17–18`):** Dynamically allocates and patches client class tables (`PatchNewClasses.cpp`) for Gondwana's 15 custom classes and injects **Cooking (`17`)** and **Scholar (`18`)** 408-byte definitions directly into `game.dll`'s `CraftingInfo` table (`0xF7F910`).

### 🎨 DirectX 9 Engine & QoL Enhancements (`Core.dll` — `daochook` Style)
* **Zero-Fragile-Offset D3D9 Hooking:** Hooks `Direct3DCreate9` via PE Import Address Table (`IatHook.cpp`) + `GetProcAddress` interception to capture `IDirect3DDevice9` creation and swap VTable entries for `Reset` (`#16`), `Present` (`#17`), `EndScene` (`#42`), and `SetRenderState` (`#57`).
* **Water-Reflection Safe Rendering:** Verifies `RenderTarget == BackBuffer` inside `EndScene` so ImGui panels and combat text never render upside-down inside DAoC's offscreen water reflection passes.
* **Unicode/ANSI-Safe `WndProc` Input Routing:** Subclasses the game window (`IsWindowUnicode`-aware) and consumes mouse clicks, scroll wheels, and keystrokes whenever `ImGui::GetIO().WantCaptureMouse` or `WantCaptureKeyboard` is active—preventing accidental camera spinning, ground clicking, or movement hotkeys while typing in search bars.
* **Live Visibility, Lighting & Window Controls (`F11`):**
  * **Global UI Scaling (`50%–150%`):** Crisp `Segoe UI` TrueType rendering styled with an Obsidian & Warm Gold theme.
  * **Distance Fog Control:** Completely disable distance fog (`D3DRS_FOGENABLE`) or multiply fog start/end clip distances (`1.0x` to `5.0x` via `D3DRS_FOGSTART` / `D3DRS_FOGEND`).
  * **Night & Dungeon Ambient Light Override:** Custom RGB ambient light override (`D3DRS_AMBIENT`) for crystal-clear visibility at night or inside dark dungeons.
  * **Borderless Fullscreen Window:** Instant toggle between windowed mode and monitor-fitted borderless popup mode.

### ⚔️ 3D Animated Floating Combat Text (`FloatingCombatText` — Eden Style)
* **Self-Calibrating 3D World-to-Screen Projection:** Compares server player coordinates against the live Direct3D 9 camera eye extracted from `D3DTS_VIEW`, automatically locking onto DAoC's active zone coordinate convention (`Zone.Offset`, dynamic `Zone.Height` for cities/dungeons, and `+64` Z head-height) and projecting 3D world space through $\text{View} \times \text{Projection}$ to 2D screen pixels.
* **1st-Person & Flurry Safe:** Includes 1st-person camera near-clip protection (`< 38` units) and 4-slot horizontal fan + vertical cascade staggering so dual-wield and Blademaster hits never overlap.
* **Exact Server `AttackData` & Spell Telemetry:**
  * **Melee, Ranged & Spell Damage:** Outgoing melee/ranged in Eden Orange, spells/DoTs in Amber, incoming hits in Crimson, and Critical Hits with $1.50\times$ pop-scale animation and `(+/-Modifier)` + `[X abs]` ablative tags.
  * **Boss & GroupMob Mitigation:** Accurately reflects custom PvE `IsInvincible` (`IMMUNE!`), `BossAblativeShieldCurrent`, `BossSpellABS`, `BossMeleeABS`, `BossDotABS`, and `GroupMob*ABS` reductions.
  * **Exact Roll Percentages:** Displays exact server roll chances for **Emerald `Evaded (XX%)`**, **Orchid `Parried (XX%)`**, **Sky Cyan `Blocked (XX%)`**, **Silver `Missed (XX%)` / `Fumbled (XX%)`**, and **Arcane Blue `Resisted! (XX%)`**.
  * **Heals, Crowd-Control & Custom Callouts:** Radiant green `+Heal` numbers, AoE/single-target **`MEZZED!`**, **`STUNNED!`**, **`ROOTED!`**, **`SNARED (-XX%)`**, **`SILENCED!`**, **`DISARMED!`**, **`DISEASED!`**, **`-XX Stat`** debuffs, plus automatic **`+X Tension`** and **`+X Erudition`** popups.

### 📜 Scalable Windows, Gondwana HUD & Rich Tooltips (`Core.dll` — Blackthorn Style)
* **Top-Right Status & Quick-Toolbar Pill:** Displays live stream state (`LIVE` / `SYNC...`), framerate, and 1-click buttons for `Wiki [F6]`, `Craft [F7]`, `Quests [F8]`, `Bag [F9]`, and `Settings [F11]`.
* **Gondwana Custom Status HUD & `250ms` CC Countdown Bars:**
  * Draggable bottom-center HUD displaying **`Tension / MaxTension`** progress bar, **`Erudition Lv. & Points`**, and **`Reputation / WANTED`** outlaw status.
  * Center-screen **`250ms` Active Effect & CC Countdown Bars** tracking remaining seconds on **Mez**, **Stun**, **Silence**, **Disarm**, **Root/Snare**, **Disease**, **DoTs**, **`DAMNED`**, and custom **Occultist Forms** (`Chtonic`, `Spirit`, `Decrepit`).
* **Scalable Inventory, Equipped Gear & Stats (`F9`) + Hover Tooltips:**
  * Tabs for **Backpack** (`R HAND`, `L HAND`, `2-HAND`, `RANGED` + 5 switchable 8-slot Bags + vector Mithril/Platinum/Gold/Silver/Copper coins + `Weight / MaxEncumbrance` + `Bounty Points`), **Equipped Armor** (15 gear slots), and **Character Stats** (`Level`, `Max HP`, `DisplayedWeaponSkill`, `EffectiveOverallAF`, and all 8 primary stats).
  * **Instant Flush-Left Hover Tooltips:** Sliding the cursor over any weapon, armor piece, or bag slot renders a Blackthorn-style card showing Item Name (gold-highlighted at `100%` Masterpiece quality), `Level X Item`, `Magical`/`Common` tag, $2 \times 2$ `Con / Dur / Qua / Bon` grid, `[Req. Level X]` warnings, localized magical bonuses, **Weapon/Armor Procs**, **Charges (`X/Max`)**, **Active Poisons**, and exact **`NPCTradeFactor` Merchant Sell Value** coin icons.
* **DataQuestJson Journal (`F8` / `/journal`) & Compact Tracker (`/qv [50-150]`):**
  * Full 2-pane Quest Journal displaying active and completed `DataQuestJson` quests, **Quest Giver NPC**, **Story / Description**, step-by-step objectives with **`[Zone: X, Y]` coordinates**, Crimson **`[Warning]`** markers on `IsNegativeGoal` fail conditions (e.g., `GetHarmedGoal`, `KilledGoal`), full **XP / Coin / BP / RP / Erudition / Reputation / Basic & Optional Item Rewards**, and 2-step **Abandon Quest** confirmation.
  * Independently scalable (`50%–150%` via `/qv 80`, `/qv 120`, or slider) click-through HUD **Quest Objectives Tracker**.
* **Interactive `ITextNPC` RPG Dialogue Window:** Automatically intercepts right-click NPC interactions and keyword whispers, applies `AutoTranslateManager` localization, extracts `[bracketed]` dialogue keywords, and presents clickable golden RPG response buttons executed thread-safely on the DOL `ECSGameTimer` loop.
* **Crafting & Backpack Ingredient Browser (`F7` / `/craft`):** Lists learned tradeskills—including **Cooking (`17`)** and **Scholar (`18`)**—with live backpack ingredient counts (`[OK]` green vs. `[X]` red), search filtering, and a 1-click **`CRAFT ITEM`** button wired directly to `player.CraftItem` via `ECSGameTimer`.
* **In-Game Knowledge Wiki (`F6` / `/wiki [search]`):** Instant full-text and title search over Markdown (`.md`) guides served live from your server's `config/gondwana_wiki/` folder—edit or drop new `.md` files anytime without restarting the DOL server.

---

## 🏗️ End-to-End System Architecture

```text
+-----------------------------------------------------------------------------------+
|                     DAWN OF LIGHT SERVER (DOL GameServer)                         |
|  - Game Port (:10300 TCP/UDP) : Standard DAoC 1.127 Gameplay & PacketLib1127      |
|  - GondwanaLauncherApi (:10301): DualMode HTTP REST + Persistent TCP_NODELAY Push |
|  - GondwanaCombatHook.cs       : AttackData, Resists, Boss ABS & CC -> FCT|...    |
|  - GondwanaPlayerSync.cs       : 250ms CC Bars, Tension/Wanted & Procs -> HUD/ITEM|
|  - GondwanaGameSystems.cs      : DataQuestJson, TextNPC, Craft & config/wiki/*.md |
+-------------------+-------------------------------------------+-------------------+
                    | HTTP JSON (:10301)                        | TCP_NODELAY Stream
                    | Status / Login / Register                 | + HTTP Actions (:10301)
                    v                                           v
+---------------------------------------+   +---------------------------------------+
|     GondwanaUI.exe (.NET 8 WPF)       |   |   DAoC 1.127 Process (game.dll x86)   |
|  - Live Alb/Mid/Hib Population        |   |  +---------------------------------+  |
|  - Account Login & Registration       |   |  | Injected Core.dll (C++20 x86)   |  |
|  - Realm Character Cards (IDs 1-77)   |   |  | - IatHook (D3D9 + Multi-Client) |  |
|  - Writes Local\GondwanaSharedMemory  |   |  | - D3D9Hook (EndScene + WndProc) |  |
+-------------------+-------------------+   |  | - RealtimeStreamClient (:10301) |  |
                    | Spawns w/ CLI Args    |  | - Dear ImGui v1.91.8 UI Suite   |  |
                    v                       |  +---------------------------------+  |
+---------------------------------------+   +---------------------------------------+
|      Loader.exe (C++20 Win32 x86)     |                       ^
|  1. CreateProcessW (CREATE_SUSPENDED) |                       |
|  2. Patches 1.127 Crypt & Classes     |-----------------------+
|  3. Injects Core.dll & Resumes Thread |   VirtualProtectEx + LoadLibrary + IPC
+---------------------------------------+
```

---

## 📂 Complete Repository & Server Arborescence

### 1. Client & Launcher Solution (`Gondwana_UI/`)

```text
Gondwana_UI/
├── GondwanaUI.sln                                # Master Visual Studio Solution (1 C# + 4 C++ Projects)
├── README.md                                     # Complete Architecture, Setup & Protocol Documentation
├── .gitignore                                    # Visual Studio, bin/, build/, and user artifact ignores
│
├── GondwanaUI/                                   # [C# .NET 8.0 WPF] Desktop Launcher (AnyCPU)
│   ├── GondwanaUI.csproj                         # .NET 8.0-windows WPF project configuration
│   ├── AssemblyInfo.cs                           # WPF theme & assembly metadata attributes
│   ├── App.xaml                                  # Global application resources & dark-gold dictionaries
│   ├── App.xaml.cs                               # WPF startup lifecycle
│   ├── MainWindow.xaml                           # Launcher UI (Login, Register, Realm Cards, Settings)
│   ├── MainWindow.xaml.cs                        # Window chrome & interaction handlers
│   ├── Models/
│   │   └── LauncherModels.cs                     # DTOs for ServerStatus, Auth, CharacterCard & Settings
│   ├── Services/
│   │   ├── DolApiService.cs                      # Async HTTP JSON client (:10301 Status/Login/Register)
│   │   └── GameLaunchService.cs                  # Populates Local\GondwanaSharedMemory & runs Loader.exe
│   └── ViewModels/
│       └── MainViewModel.cs                      # MVVM state, realm filtering, settings & status log
│
├── Loader/                                       # [C++20 Win32 x86] Suspended Spawner & Patcher (Loader.exe)
│   ├── Loader.vcxproj                            # MSBuild C++20 Win32 executable project
│   ├── Loader.vcxproj.filters
│   ├── SharedMemory.h                            # Host-side RAII named shared memory declaration
│   ├── SharedMemory.cpp                          # Creates & maps Local\GondwanaSharedMemory
│   └── src/
│       ├── main.cpp                              # Entry point: suspended spawn, patch, inject, resume
│       ├── Config/
│       │   ├── ConfigurationManager.h            # CLI arguments & client path validation structures
│       │   └── ConfigurationManager.cpp          # Parses IP, port, account, token & game.dll path
│       ├── Cracking/
│       │   ├── MemoryMap.h                       # Client version memory map selector
│       │   ├── MemoryMap_1.127.h                 # Exact 1.127 encryption & class table virtual addresses
│       │   ├── Opcodes.h                         # x86 assembly patch primitives
│       │   ├── Opcodes.cpp                       # Memory write helpers
│       │   ├── PatchNewClasses.h                 # Custom Gondwana class table patcher interface
│       │   └── PatchNewClasses.cpp               # Allocates & wires custom playable classes (IDs 1-77)
│       └── System/
│           ├── Process.h                         # Win32 process & remote memory management API
│           └── Process.cpp                       # CreateProcessW, VirtualProtectEx & Core.dll injection
│
├── Core/                                         # [C++20 Win32 x86] In-Game Hook & DX9 UI Engine (Core.dll)
│   ├── Core.vcxproj                              # MSBuild C++20 Win32 DLL (links d3d9, ws2_32, dwmapi)
│   ├── Core.vcxproj.filters
│   ├── vendor/
│   │   └── imgui/                                # Official Dear ImGui v1.91.8 (14 flat files)
│   │       ├── imconfig.h
│   │       ├── imgui.h
│   │       ├── imgui_internal.h
│   │       ├── imstb_rectpack.h
│   │       ├── imstb_textedit.h
│   │       ├── imstb_truetype.h
│   │       ├── imgui.cpp
│   │       ├── imgui_draw.cpp
│   │       ├── imgui_tables.cpp
│   │       ├── imgui_widgets.cpp
│   │       ├── imgui_impl_dx9.h
│   │       ├── imgui_impl_dx9.cpp
│   │       ├── imgui_impl_win32.h
│   │       └── imgui_impl_win32.cpp
│   └── src/
│       ├── include/
│       │   ├── Core.h                            # Core singleton & game lifecycle callbacks
│       │   ├── GameCalls.h                       # Version-routed game.dll function pointer definitions
│       │   ├── GameCalls_1.127.h                 # GetGameTicks, LoadCrafting & CraftingInfo (0xF7F910)
│       │   ├── Hooks.h                           # x86 relative CALL displacement detour declarations
│       │   ├── SharedMemoryMap.h                 # 24-byte C#/C++ aligned shared configuration struct
│       │   ├── Network/
│       │   │   └── RealtimeStreamClient.h        # Persistent TCP_NODELAY stream & async HTTP POSTs
│       │   ├── Render/
│       │   │   └── D3D9Hook.h                    # IDirect3DDevice9 hooks, Fog/Light & WorldToScreen
│       │   ├── UI/
│       │   │   ├── FloatingCombatText.h          # 3D combat, resist, heal & CC particle system
│       │   │   ├── GondwanaInteractiveWindows.h  # Wiki, Crafting, Quest Journal, /qv & TextNPC UI
│       │   │   ├── GondwanaOverlay.h             # Obsidian-Gold theme, UI scaling, Top Pill & F11
│       │   │   └── GondwanaPlayerHud.h           # Tension/Erudition/CC HUD, F9 Bag & Hover Tooltips
│       │   └── Util/
│       │       ├── IatHook.h                     # PE IAT patcher (Direct3DCreate9 & Multi-Client)
│       │       └── Process.h                     # In-process memory protection & cache flush helpers
│       └── source/
│           ├── Core.cpp                          # Injects Cooking/Scholar tables & starts stream client
│           ├── dllmain.cpp                       # DLL_PROCESS_ATTACH bootstrap & clean D3D9 shutdown
│           ├── Hooks.cpp                         # Installs & removes native game.dll function detours
│           ├── Network/
│           │   └── RealtimeStreamClient.cpp      # Auto-reconnecting :10301 stream & form actions
│           ├── Render/
│           │   └── D3D9Hook.cpp                  # VTable hooks, WndProc capture & 3D matrix math
│           ├── UI/
│           │   ├── FloatingCombatText.cpp        # 6-mode 3D coord solver & outlined text animator
│           │   ├── GondwanaInteractiveWindows.cpp# Renders F6 Wiki, F7 Craft, F8 Quests, /qv & Dialogues
│           │   ├── GondwanaOverlay.cpp           # Master ImGui render loop, Top Pill & F11 Settings
│           │   └── GondwanaPlayerHud.cpp         # Renders CC bars, Tension HUD, F9 Gear & Sell Tooltips
│           └── Util/
│               ├── IatHook.cpp                   # Hooks CreateMutexA/W, OpenMutexA & Direct3DCreate9
│               └── Process.cpp                   # VirtualProtect & FlushInstructionCache wrappers
│
├── GameData/                                     # [C++20 Win32 x86] Shared Static Library (GameData.lib)
│   ├── GameData.vcxproj
│   ├── GameData.vcxproj.filters
│   └── src/
│       ├── include/
│       │   ├── Crafting.h                        # 408-byte DAoC 1.127 native Crafting table struct
│       │   └── GameConsts.h                      # Playable Class IDs (1-77) & CraftingSkill (1-18)
│       └── source/
│           ├── Crafting.cpp                      # Cooking (17) & Scholar (18) client definitions
│           └── GameConsts.cpp                    # Canonical class & tradeskill name tables
│
├── Logger/                                       # [C++20 Win32 x86] Diagnostic Static Library (Logger.lib)
│   ├── Logger.vcxproj
│   ├── Logger.vcxproj.filters
│   └── src/
│       ├── include/
│       │   ├── Log.h                             # Thread-safe C++20 std::vformat file/debug logger
│       │   └── WideStrHelpers.h                  # UTF-8 <-> UTF-16 Win32 string conversion
│       └── source/
│           ├── Log.cpp                           # Timestamped log output writer
│           └── WideStrHelpers.cpp                # MultiByteToWideChar / WideCharToMultiByte helpers
│
└── bin/                                          # Unified Solution Output Directory
    └── Release/                                  # (or Debug/)
        ├── GondwanaUI.exe                        # Player Desktop Launcher
        ├── Loader.exe                            # 32-bit Suspended Client Spawner & Patcher
        └── Core.dll                              # 32-bit Injected DirectX 9 & UI Overlay Module
```

### 2. Companion DOL Server Scripts (`GameServer/`)

Zero modifications to core `GamePlayer.cs` or `SpellHandler.cs` are required—all server logic lives cleanly inside modular scripts:

```text
GameServer/
├── _scripts/
│   └── Gondwana/
│       ├── GondwanaLauncherApi.cs                # Port 10301 DualMode HTTP REST + Realtime TCP_NODELAY Hub
│       ├── GondwanaCombatHook.cs                 # Exact AttackData, Spell Resists, Boss ABS & CC 3D Hooks
│       ├── GondwanaPlayerSync.cs                 # 250ms CC/Form Timers, Tension/Wanted HUD & Item Procs Sync
│       └── GondwanaGameSystems.cs                # /wiki, /craft, /qv, /journal, DataQuestJson & TextNPC
└── config/
    └── gondwana_wiki/                            # Auto-seeded, hot-editable Markdown (.md) Wiki articles
        ├── 01_Welcome.md
        ├── 02_Custom_Mechanics.md
        └── 03_Cooking_and_Scholar.md
```

---

## ⚔️ Custom Gondwana Classes & Tradeskills

Synchronized across `GameData/src/include/GameConsts.h`, `Loader/src/Cracking/PatchNewClasses.cpp`, and `GondwanaLauncherApi.cs`:

### Custom Playable Classes (`IDs 63–77`)

| Class ID | Class Name | Class ID | Class Name | Class ID | Class Name |
| :---: | :--- | :---: | :--- | :---: | :--- |
| **63** | Reaper | **68** | Hel Warden | **73** | Red Mage |
| **64** | Dragoon | **69** | Einherjar | **74** | Dark Knight |
| **65** | Blue Mage | **70** | Geomancer | **75** | Occultist |
| **66** | Elemental Knight | **71** | Corsair | **76** | Chaos Mage |
| **67** | Puppet Master | **72** | Alchemist | **77** | Psion |

### Custom Client Tradeskills (`CraftingInfo` @ `0xF7F910`)

| Skill ID | Tradeskill Name | Client Memory Injection | In-Game UI Integration |
| :---: | :--- | :--- | :--- |
| **17** | **Cooking** | `Core::OnCraftingLoaded()` (`408 bytes`) | Full recipe & backpack check in `F7` / `/craft` |
| **18** | **Scholar** | `Core::OnCraftingLoaded()` (`408 bytes`) | Full recipe & backpack check in `F7` / `/craft` |

---

## 🛠️ Prerequisites, Build & Server Setup

### 1. Client Build Prerequisites
* **OS:** Windows 10 or Windows 11.
* **IDE:** **Visual Studio 2022** (`v17.10+`, toolset `v143`) or **Visual Studio 2026** (retargeted or `v143` side-by-side) with:
  * **Desktop development with C++** (MSVC `x86/x64` build tools + Windows 10/11 SDK, which ships `<d3d9.h>` and `d3d9.lib` natively—no legacy 2010 DirectX SDK required).
  * **.NET desktop development** (`.NET 8.0 SDK` for `GondwanaUI` WPF).
* **DAoC Client:** Clean **Dark Age of Camelot `1.127`** client directory containing `game.dll`.

### 2. Step 1 — Fetch Official Dear ImGui (`v1.91.8`)
Open **PowerShell** in the solution root folder (alongside `GondwanaUI.sln`) and run this snippet to download all **14** official Dear ImGui `v1.91.8` core and Win32/DX9 backend files flat into `Core\vendor\imgui\`:

```powershell
$dest = "Core\vendor\imgui"; New-Item -ItemType Directory -Force -Path $dest | Out-Null
$base = "https://raw.githubusercontent.com/ocornut/imgui/v1.91.8"
$files = @("imconfig.h","imgui.h","imgui_internal.h","imstb_rectpack.h","imstb_textedit.h","imstb_truetype.h","imgui.cpp","imgui_draw.cpp","imgui_tables.cpp","imgui_widgets.cpp","backends/imgui_impl_dx9.h","backends/imgui_impl_dx9.cpp","backends/imgui_impl_win32.h","backends/imgui_impl_win32.cpp")
foreach ($f in $files) { Invoke-WebRequest -Uri "$base/$f" -OutFile (Join-Path $dest (Split-Path $f -Leaf)) }
```

> **Note:** Keep `v1.91.8` pinned and keep all 14 files in the flat `Core\vendor\imgui\` directory so `Core.vcxproj` compiles out of the box without path changes.

### 3. Step 2 — Compile `GondwanaUI.sln`
1. Open **`GondwanaUI.sln`** in Visual Studio.
2. Select **`Release`** (or **`Debug`**) in the configuration dropdown.
   * **Architecture Rule:** Because DAoC's `game.dll` is a 32-bit executable, `Logger`, `GameData`, `Core`, and `Loader` **must** remain set to **`Win32` (`x86`)** in Configuration Manager, while `GondwanaUI` builds as `.NET 8` (`AnyCPU`).
3. Press **`Ctrl + Shift + B`** (**Build Solution**).
4. Verify that **`GondwanaUI.exe`**, **`Loader.exe`**, and **`Core.dll`** are emitted side-by-side inside `bin\Release\` (or `bin\Debug\`).

### 4. Step 3 — Dawn of Light Server Installation & Migration Checklist
1. **Remove Legacy Port Conflict:** Delete (or move outside your server tree) `GameServer/_scripts/AmteScripts/Management/AmtenaelLauncher.cs`. Both `AmtenaelLauncher` and `GondwanaLauncherApi` bind TCP port **`10301`**; `GondwanaLauncherApi.cs` completely replaces `AmtenaelLauncher` while preserving `LoginRequestHandler.Token2Account` and `AuditMgr` compatibility.
2. **Install Gondwana Scripts:** Place `GondwanaLauncherApi.cs`, `GondwanaCombatHook.cs`, `GondwanaPlayerSync.cs`, and `GondwanaGameSystems.cs` into `GameServer/_scripts/Gondwana/`.
3. **Recommended Server Hardening & `1.127` Zoning Check:**
   * In `AmteCreator.cs` (port `42421`), bind `IPAddress.Loopback` instead of `IPAddress.Any` (or block TCP `42421` in your firewall) so external clients cannot trigger unauthenticated item cache reloads.
   * In `PacketLib1126.cs` (`SendRegions`), ensure your server configuration `RegionIP` is set to `127.0.0.1` locally or your public VPS IP in production (never `0.0.0.0`), or translate `"0.0.0.0"` via `m_gameClient.Socket.LocalEndPoint`.
   * *(Optional)* If you want Heal-Over-Time ticks in `HoTSpellHandler.cs` to spawn floating green `+Heal` numbers, use `target.ChangeHealth(Caster, GameLiving.eHealthChangeType.Spell, (int)heal);` instead of `target.Health += (int)heal;`.
4. **Firewall Ports:** Allow **TCP/UDP `10300`** (or your configured DOL game port) and **TCP `10301`** (Launcher REST API + In-Game `Core.dll` Realtime Stream).

---

## 🎮 In-Game Hotkeys & Slash Commands

| Hotkey | Chat Command | Feature / Window Description |
| :---: | :--- | :--- |
| **`F6`** | `/wiki [search]` | Opens the **Gondwana Knowledge Wiki** (optionally pre-filtered by `[search]`). |
| **`F7`** | `/craft` | Opens the **Crafting & Backpack Ingredient Browser** (incl. *Cooking* & *Scholar*). |
| **`F8`** | `/journal` | Opens the **DataQuestJson Journal** (Story, NPC Giver, `[Zone: X, Y]`, Rewards, Abandon). |
| — | `/qv [50-150]` | Toggles the **Compact HUD Quest Tracker**, or sets its independent scale (`50%`–`150%`). |
| **`F9`** | — | Toggles the **Scalable Inventory, Equipped Gear & Stats** window + **Hover Sell Tooltips**. |
| **`F11`** | — | Toggles **Gondwana In-Game Settings** (UI Scale, Fog, Night-Light, Borderless, FCT Preview). |
| *Right-Click NPC* | — | Opens the **Interactive `ITextNPC` RPG Dialogue Window** with clickable `[response]` buttons. |

---

## 📡 Network Protocol Reference (TCP Port `10301`)

`GondwanaLauncherApi.cs` hosts a lightweight, zero-URLACL DualMode HTTP & `TCP_NODELAY` server on port `10301` (all floating-point numbers use `CultureInfo.InvariantCulture` / `std::from_chars` so French `,` and English `.` Windows locales never clash):

### HTTP Endpoints

| Method | Path | Caller | Purpose |
| :---: | :--- | :--- | :--- |
| `GET` | `/api/status` | `GondwanaUI.exe` | Online state, server name, registration toggle, and Alb/Mid/Hib player counts. |
| `POST` | `/api/auth/login` | `GondwanaUI.exe` | Authenticates account, registers `Token2Account` token, returns character roster. |
| `POST` | `/api/auth/register` | `GondwanaUI.exe` | Creates a new player `Account` (when `AllowAccountRegistration = true`). |
| `GET` | `/api/stream?account=<id>` | `Core.dll` | Persistent `keep-alive` (`TCP_NODELAY`) newline-delimited server-to-client push feed. |
| `GET` | `/api/wiki` | `Core.dll` | Fetches all Markdown articles from `config/gondwana_wiki/*.md` (`WIKI\|Title\|Body`). |
| `POST` | `/api/craft/execute` | `Core.dll` | Queues `player.CraftItem` on the main DOL `ECSGameTimer` loop. |
| `POST` | `/api/quest/abandon` | `Core.dll` | Aborts the selected `PlayerQuest` on the main DOL `ECSGameTimer` loop. |
| `POST` | `/api/npc/reply` | `Core.dll` | Executes `player.Whisper(targetNpc, choice)` on the main DOL `ECSGameTimer` loop. |

### Realtime Stream Wire Messages (`/api/stream`)

| Prefix | Wire Format Summary | Consumer Module |
| :--- | :--- | :--- |
| **`FCT\|`** | `FCT\|Cat\|IsSelf\|IsCrit\|Px\|Py\|Pz\|Zx\|Zy\|ZHeight\|Tx\|Ty\|Tz\|Text` *(14 fields)* | `FloatingCombatText` |
| **`HUD\|`** | `HUD\|Lvl\|MaxHP\|Ten\|MaxTen\|EruLvl\|EruPts\|Rep\|Wanted\|Ren\|Copper\|BP\|Enc\|MaxEnc\|WS\|EAF\|Stats(8)` *(24 fields)* | `GondwanaPlayerHud` |
| **`FX\|`** | `FX\|Label\|RemMs\|DurMs\|Kind~...` *(250ms active CC, DoT & Occultist Form pills)* | `GondwanaPlayerHud` |
| **`ITEM\|`** | `INV_BEGIN` -> `ITEM\|Slot\|Lvl\|Con\|Dur\|Qua\|Bon\|Sell\|IsMag\|DpsAf\|SpdAbs\|Type\|Name\|Stats(;)` -> `INV_COMMIT` | `GondwanaPlayerHud` |
| **`QST\|`** | `QST_BEGIN` -> `QST\|Id\|MinLvl\|Done\|Name\|Giver\|Story\|Rewards(;)\|Goals(~)` -> `QST_COMMIT` | `GondwanaInteractiveWindows` |
| **`CRF_*`** | `CRF_BEGIN` -> `CSKILL\|Id\|Pts\|Name` + `CRECIPE\|Id\|Skill\|Lvl\|Name\|Ings(;)` -> `CRF_COMMIT` | `GondwanaInteractiveWindows` |
| **`DLG\|`** | `DLG\|NpcOID\|NpcName\|NpcGuild\|EscapedBody\|Choice1~Choice2` | `GondwanaInteractiveWindows` |
| **`CMD\|`** | `CMD\|WIKI\|[query]`, `CMD\|CRAFT`, `CMD\|JOURNAL`, `CMD\|QV\|[50-150]` | `GondwanaInteractiveWindows` |

---

## 🔍 Diagnostics, Logs & Troubleshooting

* **`gondwana_loader.log`** *(in Launcher folder)*: Records `game.dll` suspended creation, `1.127` memory patching, custom class table allocation (`1–77`), Shared Memory creation, and `Core.dll` injection.
* **`gondwana_core.log`** *(in DAoC `1.127` client folder)*: Records `Core.dll` attach PID, IAT hook status (`Direct3DCreate9` + Multi-Client mutexes), `Cooking`/`Scholar` table writes, D3D9 `HWND` & VTable initialization, and `:10301` stream connection events.
* **`gondwana_ui_layout.ini`** *(in DAoC `1.127` client folder)*: Automatically persists custom ImGui window positions across sessions.

### Common Troubleshooting Checks
* **Launcher shows *"Offline"* while DOL server is running:**
  * Verify `AmtenaelLauncher.cs` was removed so `[GondwanaLauncherApi] Listening on port 10301` prints in your DOL console on startup.
  * Open `http://127.0.0.1:10301/api/status` in a browser—you should see `{"online":true,...}`.
* **Top-Right In-Game Pill stays orange (`SYNC...`) instead of green (`LIVE`):**
  * Ensure TCP port `10301` is open in your server firewall (for remote VPS connections) and that you logged in using the same IP address for both the game server and API stream.
* **`Loader.exe` fails to inject `Core.dll`:**
  * Confirm `Loader.exe` and `Core.dll` are both compiled as **`Win32` (`x86`)** and sit in the same `bin\Release\` directory, and add an exclusion in Windows Defender if local unsigned DLL injection is flagged during development.
  