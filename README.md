# tinkerglass-doom

Doom on the DJI Goggles 3, running on the goggles. [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) starts it from the More menu, hides DJI's own interface, and puts the game on the video plane. You are wearing the machine that is drawing the level.

The engine is [doomgeneric](https://github.com/ozkl/doomgeneric), a Chocolate Doom port. It still draws the original 320×200. Those pixels are scaled five times and centered on the 1920×1080 panel, so the picture stays square and the bars stay black. Version 0.8.0. Changes after that are in [CHANGELOG.md](CHANGELOG.md). Played on Goggles 3 with firmware `01.00.1600`.

You aim with your head. The goggles' IMU supplies yaw and pitch: turn to look sideways, tilt to look up and down. The stick walks and strafes, and pressing it is the use key. A short click opens a door or throws a switch. Hold it and the pause menu comes up, on the goggles, without taking them off. Back fires for as long as you hold it. The title screen can switch to stick controls: left and right turn, up and down walk. Strafe stays on the head scheme.

The shareware episode is part of the mod. Knee-Deep in the Dead starts without a separate download. This version is silent: the engine is built without music or sound effects.

Inside tinkerglass the mod id is `maxde_doom`. The menu entry is **Doom**.

## Your own WAD

The Doom card in the tinkerglass app has a file field called **Full WAD**. That is the mod's data slot: the app writes the file onto the goggles, and the next launch uses it instead of the shareware. The engine reads the WAD itself, so a registered `doom.wad`, the Ultimate Doom `doom.wad`, `doom2.wad`, `plutonia.wad` and `tnt.wad` all start as themselves. Episode 4 is only in Ultimate Doom.

Quit Doom if it is running, choose the file, then open Doom again.

The field is there when the app was built with this mod (`.\tg web` from the tinkerglass checkout). The public tinkerglass site only knows the mods in its own bundle, so the field shows up on that site once this mod is part of it.

## Controls

Head is the default.

| | |
|---|---|
| Head | Aim. Yaw is taken from the moment you start or recenter, because the IMU drifts sideways. Pitch is gravity-referenced, so the horizon stays honest when you look up. |
| Stick | Up and down walk. Left and right strafe. |
| Back | Fire, held. |
| Stick click | A short click uses doors and switches. Holding it opens the pause menu. |

Stick mode turns with the stick instead, and does not strafe. Back still fires. The click still uses and, held, still pauses.

The title screen sets episode, skill, head or stick, and sensitivity (1–10). Pause is continue, recenter, controls, sensitivity, and quit. In either menu, OK confirms and Back steps up. Episode 1 is the one the shareware contains.

Double-tap on the goggles opens DJI's camera view. That view takes the same video plane Doom is drawing on, and the picture breaks until the goggles are rebooted. Leave the gesture alone while Doom is open.

## Try it

tinkerglass is already on the goggles. Run this from a tinkerglass checkout, with the goggles on USB and the tinkerglass browser tab closed, so nothing else is holding the connection.

```powershell
git clone https://github.com/MaxDeavy/tinkerglass-doom.git mods/maxde_doom
.\tg dev push maxde_doom
```

On Linux and macOS the second command is `./tg dev push maxde_doom`.

`dev push` installs into RAM. Open **Doom** and play. Rebooting the goggles brings back the previous install and this try is gone. `.\tg dev push --undo` ends it immediately.

The same tools as any tinkerglass build: Node 24, pnpm, the Android NDK and adb. On Windows the BULK interface 4 usually has no driver until Zadig assigns WinUSB to it (Options, List All Devices, USB ID `2CA3 0020 04`, that interface only). The build warns that the package is larger than tinkerglass's code budget, because the WAD is in it. The install still finishes.

## Persistent install

When the try is the one you want to keep, the same checkout writes it to `/vendor`. A reboot leaves it in place.

```powershell
.\tg install maxde_doom
```

On Linux and macOS, `./tg install maxde_doom`.

## Uninstall

Uninstall tinkerglass and this mod is removed with it: the menu entry, the program and the bundled shareware.

```powershell
.\tg uninstall
```

On Linux and macOS, `./tg uninstall`. Settings and an IWAD you uploaded yourself stay. `.\tg uninstall --purge` removes those as well.

## License

The engine under `engine/` is doomgeneric. Its file headers are GPL-2.0-or-later, and the license text is `LICENSE.doomgeneric`. The goggles UI it is linked with (`tg_ui`) is AGPL-3.0-or-later, so the combined program follows AGPL-3.0 section 13. The engine itself stays GPL-2.0-or-later. `doom1.wad` is id Software's shareware and is not under either license.

Two engine files are patched for the goggles. `g_game.c` adds the head's yaw to the player's facing angle. `r_main.c` shifts the horizon with pitch.
