# RERev Untouchable

A mod for Resident Evil Revelations (PC, Steam). It dodges enemy attacks automatically, uses the melee tech whenever it is available, handles repeated button presses, and speeds up the movement of your character and the AI partner. Everything can be changed in an in-game settings panel (F8).

[한국어](README.md)

## Requirements

- Resident Evil Revelations, Steam PC version (the current Steam build). On any other build the mod turns itself off.
- A 32-bit ASI loader in the game folder. If you use FusionFix, you already have one. Otherwise see [Installing an ASI loader](#installing-an-asi-loader).

## Installing an ASI loader

Skip this if the game folder (the folder with `rerev.exe`) already has `winmm.dll`.

1. Open the Ultimate ASI Loader releases page: https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases
2. From the latest release, download **`Ultimate-ASI-Loader.zip`** (the 32-bit one, without `_x64`).
3. Copy `dinput8.dll` from the archive into the game folder and rename it to **`winmm.dll`**. Some mods (such as Partner Raid Mode) use `dinput8.dll` in the game folder, so the `winmm.dll` name is recommended.

## Installation

1. Close the game.
2. In your Steam library, right-click Resident Evil Revelations and choose **Manage → Browse local files** to open the game folder.
3. Extract the `scripts` folder from the archive into the game folder. If asked to merge folders, choose **Yes**. The `scripts` folder must contain `RERev.Untouchable.asi` and `RERev.Untouchable.ini`.
4. Start the game.

To keep your settings when updating, replace only `scripts/RERev.Untouchable.asi`. New options use their defaults.

## Features

- **Auto dodge**: dodges an enemy attack at the moment it can be dodged. Choose always, while a chosen key is held, or while moving.
- **Auto tech**: uses the melee tech whenever it is available. The strong (charged) tech can also be chosen; press the action button while charging to strike at once.
- **Auto mash** handles repeated button presses when you need to get up or break free.
- **Swim speed** applies game-wide, regardless of the AI partner setting.
- **Movement speed**: run, forward and backward walk, strafe (sideways walk) and the turn while strafing, each from 0.5x to 3x. The same speeds can apply to the AI partner (the campaign partner and the AI partner in Raid Mode).

Every feature acts only at moments the game itself allows.

## Usage

Press **F8** in the game to open or close the settings panel. While the mouse is over the panel, the game gets no input. Changes apply at once and are saved to `RERev.Untouchable.ini`.

## Settings file

Settings are in `scripts\RERev.Untouchable.ini`. If you edit and save the INI while the game runs, it applies within a second.

| Key | Default | Description |
|---|---|---|
| `AutoDodge` | `1` | Auto dodge. `0` off, `1` always, `2` while `DodgeKey` is held, `3` while moving (left stick, WASD or arrow keys) |
| `DodgeKey` | `CapsLock` | Key for `AutoDodge=2`: `CapsLock`, `Mouse4`, `Mouse5`, `Mouse3`, `LAlt`, `Z`, `X`, `C`, `V`, `B`, gamepad (XInput) `PadLB`, `PadRB`, `PadLT`, `PadRT`, `PadL3`, `PadR3`, `PadA`, `PadB`, `PadX`, `PadY`, `PadBack`, `PadUp`, `PadDown`, `PadLeft`, `PadRight`. A pad button also keeps its normal game action. |
| `AutoTech` | `2` | Auto tech. `0` off, `1` on, `2` on with the charged tech |
| `AutoMash` | `1` | Automatic repeated presses. `0` off, `1` on |
| `RunSpeed` | `1.2` | Run speed multiplier (0.5–3). `1` is the normal speed. |
| `WalkSpeed` | `1.2` | Forward and backward walk speed multiplier (0.5–3) |
| `StrafeSpeed` | `1.2` | Strafe (sideways walk) speed multiplier (0.5–3) |
| `TurnSpeed` | `1.2` | Speed multiplier for turning toward the camera while strafing (0.5–3) |
| `PartnerSpeed` | `1` | Apply the speeds above to the AI partner too. `0` off, `1` on |
| `SwimSpeed` | `1.2` | Swim speed multiplier (0.5–3) |
| `Language` | `en` | Panel language (`en`, `ko`) |
| `PanelKey` | `F8` | Panel key (`F1`–`F12`) |

## Known limitations

- Using the mod in online Raid or online co-op is not recommended. The partner speed applies only to an AI partner.
- "While moving" for auto dodge assumes the default key layout (WASD, arrow keys).
- Korean text in the panel needs Malgun Gothic (or NanumGothic, Gulim) in the Windows Fonts folder.

## Uninstall

Close the game and delete `RERev.Untouchable.asi`, `RERev.Untouchable.ini` and `RERev.Untouchable.log` from the `scripts` folder.

## Reporting problems

Reports go to the **Bugs** tab of this mod's Nexus Mods page.

1. Play until the problem happens, then close the game.
2. Before starting the game again, put these files from the `scripts` folder into one ZIP, upload it somewhere such as Google Drive, and include the share link in the report (the log is rewritten every time the game starts):
   - `RERev.Untouchable.log`
   - `RERev.Untouchable.ini`
3. Describe what you saw, the episode or mode (campaign, Raid), and any other mods you use.

The files contain only game and mod data (settings, activity), no personal information.

## Building

On macOS or Linux you need Python 3 and the MinGW-w64 i686 compilers (`i686-w64-mingw32-gcc`, `i686-w64-mingw32-g++`). Dear ImGui and MinHook are in the `vendor` folder.

```sh
./build.sh
```

The result is `dist/RERev.Untouchable.asi`. See `LICENSE` and `THIRD_PARTY_LICENSES.txt` for licenses.
