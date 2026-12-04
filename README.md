# tinkerglass-doom

Doom on the DJI Goggles 3, as a [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) mod. The picture is on the video plane (1920×1080; Doom draws 320×200, scaled five times and centered). Version 0.8.0. Tested on firmware `01.00.1600`.

The tinkerglass mod id is `maxde_doom`. Clone this repo into `mods/maxde_doom`.

## Persistent install

tinkerglass is already on the goggles, and this is a tinkerglass checkout. Close the tinkerglass browser tab so USB is free, then:

```powershell
git clone https://github.com/MaxDeavy/tinkerglass-doom.git mods/maxde_doom
.\tg install maxde_doom
```

On Linux and macOS the second command is `./tg install maxde_doom`.

That writes the mod to `/vendor`. It stays after the goggles reboot. Shareware `doom1.wad` (episode 1) is included, so nothing else has to be uploaded. Open **Doom** in the goggles menu.

The build prints a size warning because the WAD is larger than tinkerglass's code budget. The install still finishes.

Needs Node 24, pnpm, the Android NDK and adb, same as any tinkerglass build. The BULK interface 4 often needs WinUSB (Zadig) before `.\tg` can see the goggles.

## Uninstall

Doom only. tinkerglass and the other mods stay. `.\tg status` lists the installed mod ids. Install again without `maxde_doom`, using those ids:

```powershell
.\tg install --mods=background,pcdisplay,sounds
```

On Linux and macOS that is `./tg install --mods=background,pcdisplay,sounds`. An IWAD uploaded in the app stays in the data folder.

All of tinkerglass, including this mod:

```powershell
.\tg uninstall
```

The menu entry, the program and the bundled shareware go with it. Settings and an uploaded IWAD stay. `.\tg uninstall --purge` removes those too. On Linux and macOS, `./tg uninstall`.

## Controls

Head (default):

- Turning and tilting your head aims. Yaw is zeroed at start and with Recenter, because the IMU drifts sideways.
- Stick up/down walks, left/right strafes.
- Back fires while held.

Stick:

- Left/right turns, up/down walks. This mode has no strafe.
- Back fires while held.

OK (press the stick): a short click uses doors and switches, holding it opens the pause menu (continue, recenter, controls, sensitivity, quit). In that menu, OK confirms and Back goes up one level.

Episode and skill are on the title screen. There is no sound.

## IWAD

`doom1.wad` is id Software's shareware, episode 1 only, and ships with the mod. A file in the app's **IWAD** slot (stored as `iwad.wad`) replaces it. Commercial WADs (`doom.wad`, Doom II, Plutonia, TNT) are not in this repo.

## License

The engine in `engine/` is [doomgeneric](https://github.com/ozkl/doomgeneric) (Chocolate Doom). The file headers are GPL-2.0-or-later; the text is in `LICENSE.doomgeneric`. This program is linked with the tinkerglass UI (`tg_ui`, AGPL-3.0-or-later). The engine stays GPL-2.0-or-later, and the combination follows AGPL-3.0 section 13. `doom1.wad` is id Software shareware and is not under that license.

Two engine files are patched: `g_game.c` (yaw becomes the facing angle) and `r_main.c` (pitch shifts the horizon, Y-shear).
