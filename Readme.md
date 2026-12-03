# Gondwana UI & Client Launcher (`GondwanaUI`)

![Platform](https://img.shields.io/badge/Platform-Windows%20x86%20%7C%20x64-0078D6?logo=windows)
![DAoC Client](https://img.shields.io/badge/DAoC%20Client-1.127-B8860B)
![Frontend](https://img.shields.io/badge/Launcher%20UI-.NET%20C%23%20WPF-512BD4?logo=dotnet)
![Core Engine](https://img.shields.io/badge/Client%20Core-C%2B%2B%20Win32%20%2F%20DX9-00599C?logo=cplusplus)
![Server Backend](https://img.shields.io/badge/Backend-Dawn%20of%20Light%20(GondwanaLauncherApi)-2EA44F)

**GondwanaUI** is a hybrid **C# (.NET WPF)** and **native 32-bit C++** launcher, memory patcher, and in-game client enhancement suite built specifically for the **Gondwana Dark Age of Camelot (1.127)** server.

Without permanently altering `game.dll` on disk, **GondwanaUI** authenticates accounts against the Dawn of Light (`GondwanaLauncherApi`) backend, displays live server realm populations and account characters, spawns the DAoC 1.127 client in a suspended state, unlocks custom Gondwana classes (`IDs 63–77`), establishes Inter-Process Communication (IPC) via Shared Memory, and injects `Core.dll` for runtime hooks and DirectX 9 UI overlays.

---

## Key Features

### Modern C# WPF Launcher (`GondwanaUI`)
* **Live Server Telemetry:** Displays real-time server online/offline status and realm population counts (Albion, Midgard, Hibernia) via HTTP JSON (`GET /api/status`).
* **Direct Account & Registration Flow:** Supports seamless login and optional instant account creation (`POST /api/auth/login` & `/api/auth/register`) secured with rate-limiting and session token bridging into DOL's `LoginRequestHandler.Token2Account`.
* **Rich Character Roster:** Previews all characters tied to the authenticated account—including Level, Realm Rank (`1L0`–`14L0`), Custom Classes (`63–77`), Region location, Currency, Reputation/Outlaw state, and Erudition level—before entering the game.
* **Client Directory Management:** Validates local DAoC `1.127` installation paths (`game.dll`) and persists user configuration.

### Native x86 Process Loader & Patcher (`Loader`)
* **Clean Disk Footprint:** Launches `game.dll` using Win32 `CREATE_SUSPENDED` so the player's installation stays unmodified on disk.
* **Runtime Memory Patching:** Applies 1.127 memory patches on the fly (`MemoryMap_1.127.h`, `Opcodes.cpp`), bypassing legacy encryption constraints and unlocking custom Gondwana playable classes (`PatchNewClasses.cpp`).
* **Shared Memory IPC & DLL Injection:** Initializes named Windows Shared Memory (`SharedMemory.cpp`) with session/launch parameters and injects `Core.dll` into the 32-bit client process before resuming the main thread.

### In-Game Client Hook & Data Libraries (`Core`, `GameData`, `Logger`)
* **Runtime Function Detours (`Core`):** Hooks internal `game.dll` routines (`GameCalls_1.127.h`, `Hooks.cpp`) and reads shared launcher state (`SharedMemoryMap.h`).
* **Custom Game Data Synchronization (`GameData`):** Shares canonical Gondwana class tables (`63` *Reaper* through `77` *Psion*), realm constants, and custom crafting structures (`Crafting.cpp`, `GameConsts.cpp`).
* **Structured Native Diagnostics (`Logger`):** Wide-string safe logging (`Log.cpp`, `WideStrHelpers.cpp`) across both `Loader.exe` and the injected `Core.dll`.

---

## System Architecture

```text
+-------------------------------------------------------------------------+
|                        DOL Server (Port 10301 / Game Port)              |
|  - GondwanaLauncherApi.cs (HTTP JSON Status, Auth, Wiki/Item Lookups)   |
|  - LoginRequestHandler.Token2Account (Session Token Handshake)          |
+------------------------------------+------------------------------------+
                                     | HTTP JSON (Port 10301)
                                     v
+-------------------------------------------------------------------------+
|                    GondwanaUI.exe (C# .NET WPF Launcher)                |
|  - DolApiService.cs       (REST Client: Status, Login, Register)        |
|  - MainViewModel.cs       (Account State, Character Roster, Settings)   |
|  - GameLaunchService.cs   (Invokes Loader.exe with Session Credentials) |
+------------------------------------+------------------------------------+
                                     | Process Spawn + CLI / Config
                                     v
+-------------------------------------------------------------------------+
|                      Loader.exe (C++ Win32 x86 Injector)                |
|  1. Spawns DAoC 1.127 `game.dll` with CREATE_SUSPENDED                  |
|  2. Writes Session & Config to Win32 Shared Memory                      |
|  3. Applies 1.127 Memory Patches & Custom Class Unlocks (IDs 63-77)     |
|  4. Injects `Core.dll` into `game.dll` & Resumes Main Thread            |
+------------------------------------+------------------------------------+
                                     | DLL Injection + SharedMemoryMap
                                     v
+-------------------------------------------------------------------------+
|                   DAoC Client `game.dll` (1.127 Win32 x86)              |
|  +-------------------------------------------------------------------+  |
|  | Injected `Core.dll` + `GameData.lib` + `Logger.lib`               |  |
|  | - Engine Detours (`Hooks.cpp`, `GameCalls_1.127.h`)               |  |
|  | - Planned DX9 `EndScene` & `WndProc` Overlay (SCT, Tooltips, UI)  |  |
|  +-------------------------------------------------------------------+  |
+-------------------------------------------------------------------------+
```

---

## Full Repository Arborescence

This `README.md` resides at the root of the repository alongside `GondwanaUI.sln`:

```text
Gondwana_UI/
├── GondwanaUI.sln                        # Master Visual Studio Solution (C# WPF + 4 C++ Projects)
├── README.md                             # Project documentation & architecture guide
├── .gitignore                            # Build artifacts, bin/obj, and Visual Studio ignore rules
│
├── GondwanaUI/                           # [C# WPF] Modern Desktop Launcher & Account Dashboard
│   ├── GondwanaUI.csproj                 # .NET Windows Presentation Foundation project file
│   ├── AssemblyInfo.cs                   # Assembly theme & metadata attributes
│   ├── App.xaml                          # Application-level resources & visual styles
│   ├── App.xaml.cs                       # WPF application entry point
│   ├── MainWindow.xaml                   # Main launcher UI layout (Login, Roster, Realm Status)
│   ├── MainWindow.xaml.cs                # Window code-behind & UI event wiring
│   ├── Models/
│   │   └── LauncherModels.cs             # DTOs for ServerStatus, AuthResponse, Character & Config
│   ├── Services/
│   │   ├── DolApiService.cs              # HTTP JSON client communicating with GondwanaLauncherApi
│   │   └── GameLaunchService.cs          # Validates `game.dll` path & orchestrates `Loader.exe`
│   └── ViewModels/
│       └── MainViewModel.cs              # MVVM state, commands, character filtering & launch logic
│
├── Loader/                               # [C++ x86 EXE] Suspended Process Launcher & Patcher
│   ├── Loader.vcxproj                    # MSBuild C++ executable project (MUST target Win32/x86)
│   ├── Loader.vcxproj.filters            # Visual Studio solution explorer filters
│   ├── SharedMemory.h                    # Host-side Win32 named shared memory interface
│   ├── SharedMemory.cpp                  # Writes session/client parameters for `Core.dll`
│   └── src/
│       ├── main.cpp                      # Loader entry point: parses args, patches, injects, resumes
│       ├── Config/
│       │   ├── ConfigurationManager.h    # Launcher/Loader runtime configuration definitions
│       │   └── ConfigurationManager.cpp  # Parses client path, server IP/port, and user flags
│       ├── Cracking/
│       │   ├── MemoryMap.h               # Version-agnostic memory map selector
│       │   ├── MemoryMap_1.127.h         # Exact 1.127 `game.dll` virtual memory addresses
│       │   ├── Opcodes.h                 # x86 assembly instruction helpers (NOP, JMP, CALL)
│       │   ├── Opcodes.cpp               # Low-level memory write & protection helpers
│       │   ├── PatchNewClasses.h         # Custom Gondwana class patcher declarations
│       │   └── PatchNewClasses.cpp       # Patches client tables to allow Classes 63–77
│       └── System/
│           ├── Process.h                 # Win32 process creation & remote thread injection API
│           └── Process.cpp               # `CREATE_SUSPENDED`, `VirtualAllocEx`, `LoadLibrary` logic
│
├── Core/                                 # [C++ x86 DLL] Injected In-Game Runtime & Hook Engine
│   ├── Core.vcxproj                      # MSBuild C++ Dynamic Library (MUST target Win32/x86)
│   ├── Core.vcxproj.filters              # Visual Studio solution explorer filters
│   └── src/
│       ├── include/
│       │   ├── Core.h                    # Core lifecycle initialization & shutdown interface
│       │   ├── GameCalls.h               # Version-switched client function pointer wrapper
│       │   ├── GameCalls_1.127.h         # Typedefs & offsets for native 1.127 `game.dll` functions
│       │   ├── Hooks.h                   # Function detour declarations
│       │   ├── SharedMemoryMap.h         # Client-side reader for shared memory block from Loader
│       │   └── Util/
│       │       └── Process.h             # In-process memory protection & module helpers
│       └── source/
│           ├── dllmain.cpp               # `DLL_PROCESS_ATTACH` entry point inside `game.dll`
│           ├── Core.cpp                  # Bootstraps shared memory, logging, and active hooks
│           ├── Hooks.cpp                 # Installs and manages runtime detours inside DAoC
│           └── Util/
│               └── Process.cpp           # Safe memory patching & address resolution utilities
│
├── GameData/                             # [C++ x86 Static Lib] Shared Gondwana Constants & Tables
│   ├── GameData.vcxproj                  # MSBuild C++ Static Library (Win32/x86)
│   ├── GameData.vcxproj.filters          # Visual Studio solution explorer filters
│   └── src/
│       ├── include/
│       │   ├── Crafting.h                # Custom crafting system data structures
│       │   └── GameConsts.h              # Realms, Races, and Custom Class IDs (1–77)
│       └── source/
│           ├── Crafting.cpp              # Crafting tier, recipe, and ingredient helpers
│           └── GameConsts.cpp            # String lookups & metadata for standard + Gondwana classes
│
└── Logger/                               # [C++ x86 Static Lib] Cross-Module Diagnostic Logger
    ├── Logger.vcxproj                    # MSBuild C++ Static Library (Win32/x86)
    ├── Logger.vcxproj.filters            # Visual Studio solution explorer filters
    └── src/
        ├── include/
        │   ├── Log.h                     # Thread-safe file/debug output logging macros & API
        │   └── WideStrHelpers.h          # UTF-8 <-> UTF-16 (`std::wstring`) conversion helpers
        └── source/
            ├── Log.cpp                   # Timestamped log writer implementation
            └── WideStrHelpers.cpp        # Win32 wide-string formatting implementation
```

---

## Custom Gondwana Classes (`GameConsts.h` & `GondwanaLauncherApi`)

Both the server API (`GondwanaLauncherApi.cs`) and the client patcher (`GameData` / `PatchNewClasses.cpp`) synchronize **15 custom playable classes** alongside standard DAoC classes `1–62`:

| Class ID | Class Name | Class ID | Class Name | Class ID | Class Name |
| :---: | :--- | :---: | :--- | :---: | :--- |
| **63** | Reaper | **68** | Hel Warden | **73** | Red Mage |
| **64** | Dragoon | **69** | Einherjar | **74** | Dark Knight |
| **65** | Blue Mage | **70** | Geomancer | **75** | Occultist |
| **66** | Elemental Knight | **71** | Corsair | **76** | Chaos Mage |
| **67** | Puppet Master | **72** | Alchemist | **77** | Psion |

---

## Prerequisites & Build Instructions

### 1. Development Requirements
* **OS:** Windows 10 or Windows 11
* **IDE:** Visual Studio 2022 (`v143`) or Visual Studio 2026 (`v145`) with:
  * **.NET Desktop Development** workload (for `GondwanaUI` WPF)
  * **Desktop Development with C++** workload (MSVC x86/x64 build tools + Windows 10/11 SDK)
* **Target DAoC Client:** Clean Dark Age of Camelot **1.127** client folder containing `game.dll`.

### 2. Critical Architecture Rule (`Win32` / `x86`)
Because Dark Age of Camelot's `game.dll` is a **32-bit (`x86`) PE executable**, all native C++ projects injected into or patching it **must** be compiled as **32-bit (`Win32` / `x86`)**:

| Project | Language | Output Type | Required Platform |
| :--- | :--- | :--- | :---: |
| `Logger` | C++ | Static Library (`.lib`) | **`Win32` (`x86`)** |
| `GameData` | C++ | Static Library (`.lib`) | **`Win32` (`x86`)** |
| `Core` | C++ | Dynamic Library (`.dll`) | **`Win32` (`x86`)** |
| `Loader` | C++ | Executable (`.exe`) | **`Win32` (`x86`)** |
| `GondwanaUI` | C# (.NET WPF) | Windows App (`.exe`) | `x86` or `AnyCPU` |

### 3. Building the Solution
1. Open `GondwanaUI.sln` in Visual Studio.
2. If prompted (or if migrating between Visual Studio versions), right-click the solution in Solution Explorer and select **Retarget Solution** to match your installed Windows SDK and Platform Toolset.
3. Open **Build -> Configuration Manager**:
   * Set **Active solution configuration** to `Release` (or `Debug`).
   * Verify `Logger`, `GameData`, `Core`, and `Loader` are set to **`Win32`**.
4. Build the solution (`Ctrl+Shift+B`) in dependency order:
   1. `Logger` & `GameData`
   2. `Core` (`Core.dll`)
   3. `Loader` (`Loader.exe`)
   4. `GondwanaUI` (`GondwanaUI.exe`)
5. Verify that `GondwanaUI.exe`, `Loader.exe`, and `Core.dll` are placed together in the final output directory so `GondwanaUI` can invoke `Loader.exe` and `Loader.exe` can inject `Core.dll`.

---

## Server-Side Integration (Dawn of Light)

`GondwanaUI` communicates with `GondwanaLauncherApi.cs` inside your DOL server scripts (`GameServer/scripts/`):

1. **Port Configuration:** Ensure TCP port **`10301`** (Launcher HTTP JSON API) and your DOL Game Port (default **`10300`**) are open in your firewall.
2. **Remove Legacy Conflict:** Delete or disable `GameServer/_scripts/AmteScripts/Management/AmtenaelLauncher.cs` so it does not bind port `10301` ahead of `GondwanaLauncherApi.cs`.
3. **API Endpoints Exposed by `GondwanaLauncherApi`:**
   * `GET /api/status` — Returns online state, server name, registration toggle, and Albion/Midgard/Hibernia player counts.
   * `POST /api/auth/login` — Validates credentials, checks `DBBannedAccount`, registers a one-time token in `LoginRequestHandler.Token2Account`, and returns the full character list.
   * `POST /api/auth/register` — Creates a new player `Account` with MD5 password hashing matching DOL 1.127 standards.
   * `GET /api/wiki/item?id=<Id_nb>` — Returns structured `ItemTemplate` metadata (stats, level, quality, merchant sell value) for in-game overlays.

---

## Planned In-Game Enhancements Roadmap (`Core.dll` DX9 Overlay)

Building on the existing `Loader` + `Core.dll` injection pipeline, upcoming client enhancements follow the non-destructive **DirectX 9 `EndScene` + `WndProc` Dear ImGui** architecture:

- [ ] **Scrolling Combat Text (Eden-Style):** Server-driven combat telemetry rendered in 3D world-to-screen space showing damage, absorbed mitigation `(-X)`, heals, buffs, and evade/block/parry percentages.
- [ ] **Instant Hover Item Tooltips (Blackthorn-Style):** Mouse-over inventory & equipment tooltips displaying item stats, condition/durability/quality, and exact merchant sell prices without opening a `Shift+I` delve popup.
- [ ] **Custom Crafting & Quest Journal Windows:** Scalable, theme-matched ImGui panels for custom Gondwana recipes, ingredients, and active quest tracking.
- [ ] **Integrated `/wiki` Browser:** In-game searchable database overlay powered directly by `GondwanaLauncherApi` HTTP endpoints.
- [ ] **Engine QoL Tweaks (`daochook`-inspired):** Camera zoom distance extension, FPS uncap, and lighting/visibility enhancements for 1.127.

---

## Troubleshooting

* **Launcher displays *"Offline"* when the DOL server is running:**
  * Confirm `AmtenaelLauncher.cs` has been removed from the server scripts folder so `[GondwanaLauncherApi] Listening on HTTP port 10301` appears in the server console log.
  * Test `http://127.0.0.1:10301/api/status` directly in a web browser; you should receive a JSON response with `"online": true`.
* **`Loader.exe` fails to inject `Core.dll`:**
  * Verify both `Loader.exe` and `Core.dll` were compiled as **32-bit (`Win32`)** and sit in the same folder, and check that Windows Defender / Antivirus has not quarantined the newly compiled `Core.dll`.
* **Client closes or hangs at login handshake:**
  * Verify `GondwanaLauncherApi.cs` writes the generated session token into `LoginRequestHandler.Token2Account` and that the client folder contains a clean `1.127` `game.dll`.