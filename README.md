# VRUnreal

A VR game project for Unreal Engine 5.9, built on Epic's VR template (OpenXR). It includes a test level and a desktop mode, so you can play and test without a headset.

## Requirements

- **Unreal Engine 5.9**, installed from the Epic Games Launcher with **Templates and Feature Packs** enabled.
- **Visual Studio 2022 (17.14 or newer)** with the *Game development with C++* and *Desktop development with C++* workloads and the Windows 11 SDK (10.0.26100). Visual Studio 2026 also works. The project contains C++, so it must be compiled before it opens.
- **Git LFS**, which stores the `.uasset` and `.umap` files. Run `git lfs install` once before cloning.
- **For VR:** a PC VR headset with an OpenXR runtime. A Meta Quest needs the Meta Quest Link app running and the headset connected by Link or Air Link. SteamVR headsets work too, once SteamVR is set as the OpenXR runtime.

## First-time setup

From the repository root, run:

```powershell
powershell -ExecutionPolicy Bypass -File Scripts\Setup.ps1
```

The script finds the newest UE5 install, or you can pass `-EnginePath "C:\path\to\UE_5.9"`. It then does the following, and is safe to run again because it never overwrites an existing project or level:

1. Creates `VRUnreal.uproject` from the engine's VR template, if it doesn't exist yet.
2. Compiles the C++ module.
3. Builds `/Game/Maps/VRTestLevel` and makes its game mode use the C++ class.
4. Sets the test level as the startup map for the editor and the game.

The first run compiles shaders, which can take several minutes.

## Running the game

### From VS Code

Run these tasks with **Ctrl+Shift+P → Tasks: Run Task**. **Ctrl+Shift+B** runs the desktop launch.

| Task | What it does |
|---|---|
| Launch game (desktop) | Compiles, then starts the game in a window with keyboard and mouse controls. |
| Launch game (VR) | Compiles, then starts the game in the headset. Connect the headset first. |
| Open editor | Compiles, then opens the project in the Unreal editor. |
| Build C++ (editor) | Compiles only. Errors appear in the Problems panel. |

The engine path is written into [.vscode/tasks.json](.vscode/tasks.json). Update it if Unreal is installed somewhere else.

### From the Unreal editor

Open `VRUnreal.uproject`. If the editor asks to rebuild the `VRUnreal` module, choose **Yes**.

- **Play** runs desktop mode in the viewport. Click the viewport to capture the mouse, and press **Shift+F1** to release it.
- **Play → VR Preview** runs in the headset. It is greyed out when the editor didn't detect a headset at startup.

### From the command line

```powershell
$UE = "C:\Path\To\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe"
& $UE "$PWD\VRUnreal.uproject" -game -windowed -desktop   # desktop mode
& $UE "$PWD\VRUnreal.uproject" -game -vr                  # VR mode
```

## VR mode and desktop mode

Both modes use the same level and the same game mode. When the player spawns, the game mode ([VRUnrealGameMode.cpp](Source/VRUnreal/Private/VRUnrealGameMode.cpp)) picks the pawn:

- **Headset active:** it spawns the VR template's pawn, `BP_XRPawn`, with motion controllers, teleport and grabbing.
- **No headset, or the `-desktop` command-line flag:** it spawns `DesktopTestPawn`, a first-person character with keyboard and mouse controls. The log then shows `No headset active: spawning desktop test pawn`.

The template's game mode Blueprint, `BP_XRGameMode`, uses this C++ class as its parent, so its pawn and other settings still apply in VR.

### VR controls

| Action | Control |
|---|---|
| Teleport | Hold the right thumbstick to aim, then release |
| Snap turn | Left thumbstick |
| Grab | Hold grip |
| Fire a held pistol | Trigger |
| Menu | Menu button, or Y or B on Quest controllers |

### Desktop controls

| Action | Control |
|---|---|
| Move | W A S D |
| Look | Mouse |
| Jump | Space |
| Pick up and carry | Hold left mouse button, aiming with the crosshair |
| Throw a held object | Right mouse button |

Desktop mode is for testing the level, layout and physics. It doesn't include VR-only interactions: pistols can be carried but not fired, and there's no teleport or VR menu.

## The test level

`Content/Maps/VRTestLevel` is a copy of the template's map with these additions:

- A table with grabbable cubes and two pistols.
- A pyramid of six physics blocks on the floor, to the player's front right.
- Teleport navigation, lighting and a spectator camera from the template.

To rebuild it, delete `Content/Maps/VRTestLevel.umap` and `VRTestLevel_BuiltData.uasset`, then run `Scripts\Setup.ps1` again.

## Project layout

| Path | Contents |
|---|---|
| `Source/VRUnreal/` | C++ code: the game mode, the desktop pawn and its crosshair HUD |
| `Content/XRFramework/` | VR template content: the VR pawn, grabbing, input and the template map |
| `Content/Maps/` | The test level |
| `Config/` | Project settings, including the startup map and the OpenXR and rendering settings |
| `Scripts/` | `Setup.ps1` and the Python script that builds the test level |
| `.vscode/tasks.json` | The VS Code build and launch tasks |

`Binaries/`, `Intermediate/`, `Saved/` and `DerivedDataCache/` are generated and ignored by git.

## Troubleshooting

- **VR Preview is greyed out, or VR mode shows the desktop pawn.** The headset wasn't detected when Unreal started. Start Meta Quest Link (or SteamVR), connect the headset, then restart the editor or the game.
- **`xrCreateInstance called with invalid API version 1.1` in the log.** Unreal tries OpenXR 1.1 first, then falls back to 1.0. With the Meta runtime, this message is expected. If it's followed by `XR_ERROR_RUNTIME_UNAVAILABLE`, the runtime isn't running: start Meta Quest Link.
- **The editor reports that modules are missing or built with a different engine version.** Run the **Build C++ (editor)** task, or `Engine\Build\BatchFiles\Build.bat VRUnrealEditor Win64 Development -Project=<path>\VRUnreal.uproject`.
- **Assets fail to load after cloning.** Git LFS wasn't installed when you cloned. Run `git lfs install`, then `git lfs pull`.
