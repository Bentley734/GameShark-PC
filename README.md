# <img src="docs/GameShark.png" alt="" width="46"> GameShark for iFruit

Open the shark fin on your phone in Story Mode. Pick a vehicle, return to a saved spot or set the light for a sunset drive. GameShark runs inside VODKA on Windows x64 and uses the Menyoo DX12 trainer plugin system.

**[Download v0.2.0 for Windows x64](https://github.com/Bentley734/GameShark-PC/releases/download/v0.2.0/GameShark-PC-v0.2.0-win64.zip)** · [Install](#install) · [Controls](#controls) · [Build from source](#build-from-source)

<p>
  <img src="docs/Home.png" alt="GameShark main menu" width="31%">
  <img src="docs/Spawner.png" alt="Vehicle model selector" width="31%">
  <img src="docs/Teleport.png" alt="Waypoint and saved locations" width="31%">
</p>

*Rendered phone previews with simulated status. Live gameplay has yet to be verified for this release.*

## Install

1. Install [Menyoo DX12](https://github.com/joeplenty/menyoo-dx12) separately using its **trainer** installation and enable plugins. This build targets its v4.3.0 SDK. The plugin accepts commands only in trainer mode. Online, combined and unrecognized modes are disabled.
2. Close the game and VODKA. Extract **GameShark-PC-v0.2.0-win64.zip** to a writable folder outside VODKA. GitHub’s automatic source archives omit the three DLLs.
3. Open PowerShell in the extracted folder containing `Install.ps1`. Preview the changes, then install.

   ```powershell
   .\Install.ps1 -WhatIf
   .\Install.ps1
   ```

   The default folder is `%LOCALAPPDATA%\VODKA`. For a portable setup, add `-VodkaDir 'D:\VODKA'` to each command, using your own folder containing `vodka.exe`.
4. Enable **Digamma.dll** in VODKA’s native mods. Start Story Mode, open iFruit and select **GameShark**.

GameShark works on its own or alongside Digamma, Sixify and Netsix. All four use one shared host. Install GameShark last if you use older releases. Keep the other apps’ player folders and settings in place.

| File relative to the VODKA folder | Purpose |
| --- | --- |
| `mods\Digamma.dll` | Shared iFruit host with a tile for each installed player |
| `mods\GameShark\Player.dll` | Menu, controls and session bookmarks |
| `menyooStuff\plugins\ifruit_gameshark.dll` | Menyoo trainer plugin |

Update all three files together. The installer backs up changed files and stops if it encounters an unknown shared host. If you install manually, first back up those paths outside the mod folders, then copy only the three files above. The ZIP contains no game, VODKA or Menyoo core files.

## Controls

| Action | Controller | Keyboard |
| --- | --- | --- |
| Select a row | D-pad up or down | Up or down |
| Change a value | D-pad left or right | Left or right |
| Open or confirm | A | Enter or Space |
| Back | B | Backspace |
| Close | View | Esc |

The menu waits for you to release the launch button. On the Xbox controller profile, both sticks and triggers remain available for driving.

### Vehicle spawner

Open **Vehicle → Vehicle spawner**. Browse [189 vehicle entries across 17 classes](assets/vehicles.tsv). Select a class with left or right, confirm, then choose a model. **Spawn nearby** keeps you on foot or in your current vehicle. **Spawn and drive** requests the driver’s seat. Leave room for the vehicle to appear.

**Queued** means Menyoo received the request. Loading takes time, and your mission or location can limit an action. Use **B** or Backspace to return to Vehicle. Your selection lasts for this session.

### Other controls

- [Player](docs/Player.png) lets you heal, clear wanted stars, clean your character and toggle god mode.
- [Vehicle](docs/Vehicle.png) lets you repair, wash, flip or refuel your current vehicle.
- [Teleport](docs/Teleport.png) offers the map waypoint, three saved spots and a return to your last departure point. **Save this spot** replaces the selected slot. These locations last until you exit the game.
- [Time](docs/Time.png) offers 15-minute clock steps, morning and evening presets, and game speeds from 25% to 100%.
- [Weather](docs/Weather.png) offers sunny skies, sunny noon and weather IDs 0 through 9. Weather stays unlocked.

Closing the phone leaves changes active. Turn off god mode and restore normal speed when you’re done.

## Troubleshooting and removal

| Symptom | What to check |
| --- | --- |
| Missing tile | Check that the shared host is enabled. An older phone host can hide the GameShark tile. |
| Plugin off | Check `menyooStuff\plugins.log` for `ifruit_gameshark.dll` and confirm that Menyoo plugins are enabled. |
| Waiting | Wait until Story Mode loads and check that Menyoo is using the trainer installation. |
| Installer stops on another host | Back up any legacy phone renderer outside `mods`. If another app needs a newer or custom host, verify its GameShark compatibility before replacing it. |

To undo an upgrade, close VODKA and follow `Restore.txt` in the matching `GameShark-backup-*` folder. To uninstall, move the GameShark player and plugin outside VODKA. Keep `mods\Digamma.dll` if another iFruit app still uses it, or restore your previous host from the backup. A clean first install creates no backup because it replaces no files.

## Build from source

Use the repository or the ZIP’s `source` folder. On Windows x64, install Python 3.10+, LLVM-MinGW with Clang supporting `#embed`, Rust MSVC 1.88+ for `x86_64-pc-windows-msvc`, and Visual Studio C++ build tools with the Windows SDK. Put LLVM-MinGW’s `bin` and Cargo on PATH.

Place the [Menyoo DX12 v4.3.0 source checkout](https://github.com/joeplenty/menyoo-dx12) next to this source folder, named `menyoo-dx12`. The bridge uses `../menyoo-dx12/crates/menyoo-plugin-sdk` relative to this folder. From here, cache the locked phone dependencies and run the build.

```powershell
cargo fetch --locked --manifest-path phone/Cargo.toml --target x86_64-pc-windows-msvc
python -B build.py
```

The build writes the three runtime files under `build`, renders sample screens, and runs checks using the local player and synthetic SDK calls. It leaves your VODKA installation alone.

## Credits

Bentley734’s shared phone code comes from Digamma, Sixify and Netsix. The host adapts [larp-phone-mod by aaddrruuss](https://github.com/aaddrruuss/larp-phone-mod/tree/4406d43eea249800cb8f4a37fd61f701cab47ef3) and [ReVIctory](https://github.com/ReTerryDavis/ReVIctory) by zeex64, SovietBearz0r and contributors. The plugin uses joeplenty’s [Menyoo DX12 SDK](bridge/MENYOO-LICENSE.txt). See [notices](NOTICE.txt), the [GNU GPL](LICENSE) and [Rust dependency licenses](phone/THIRD-PARTY.txt).
