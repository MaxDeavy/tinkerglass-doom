# tinkerglass-doom

Doom for the DJI Goggles 3. The game runs on the goggles themselves, with no PC and no video stream. It is a mod for [tinkerglass](https://github.com/tinkerglass-org/tinkerglass) and starts from the goggles' More menu as **Doom**.

- You aim by turning your head, by tilting an RC Motion 3, or with the stick.
- An RC Motion 3 can move, fire, turn and change weapons (drone not required).
- The shareware episode, Knee-Deep in the Dead, is included. If you own the full game, you can use your own WAD.
- There is no sound.

Version 0.10.0, tested on Goggles 3 with firmware `01.00.1600`. Changes are listed in [CHANGELOG.md](CHANGELOG.md).

## What you need

- DJI Goggles 3 with tinkerglass already installed.
- A tinkerglass checkout on your computer, with the tools tinkerglass needs: Node 24, pnpm, the Android NDK and adb.
- The goggles connected by USB, and the tinkerglass browser tab closed. The browser and the command line cannot use the connection at the same time.

On Windows, USB interface 4 of the goggles usually has no driver. Assign WinUSB to it with Zadig: Options, List All Devices, USB ID `2CA3 0020 04`, that interface only.

## Install

Run these commands in the tinkerglass folder.

**1. Get the mod.**

```powershell
git clone https://github.com/MaxDeavy/tinkerglass-doom.git mods/maxde_doom
```

**2. Try it.** This puts the mod into the goggles' memory only. Restarting the goggles removes it again, and so does `.\tg dev push --undo`.

```powershell
.\tg dev push
```

Use a plain `.\tg dev push` (not only `maxde_doom`) when this checkout also has the Motion 3 key-filter change in `core.display`. That keeps controller clicks from hitting the hidden DJI menu behind Doom. Afterwards, `.\tg dev push maxde_doom` is enough for mod-only changes.

**3. Keep it.** This installs the mod permanently. It is still there after a restart.

```powershell
.\tg install maxde_doom
```

Then open the More menu on the goggles and choose **Doom**.

On Linux and macOS the commands start with `./tg` instead of `.\tg`.

The build prints a warning that the code is larger than tinkerglass's size budget. That is the WAD file, and the install still completes.

## Controls

### Goggles

| Input | What it does |
|---|---|
| Turn or tilt your head | Look around and aim (Head mode) |
| Stick up, down | Walk forward, backward |
| Stick left, right | Strafe, or turn in Stick mode (see Controls below) |
| Press the stick | Fire, for as long as you hold it |
| Back, short press | Use: open doors, flip switches |
| Back, held | Pause menu |

To walk and strafe at once with the goggles stick, push it forward and then slide it sideways. Slide back to forward and the strafing stops. Let go and you stand still.

### RC Motion 3

Works with the drone off. Tilting the controller moves the same AR cursor the DJI menu uses; Doom reads that as aim. **Gesture aiming (tilt left/right) is experimental:** it works, but tracking can drift or feel uneven depending on how the cursor is centered.

| Input | What it does |
|---|---|
| Tilt left / right | Turn (Motion mode) |
| Joystick | Same as the goggles stick (walk / strafe, or turn in Stick mode) |
| Trigger | Fire, for as long as you hold it |
| Dial | Previous / next weapon |
| Button | Same as Back (tap = use, hold = pause) |

The Motion 3 joystick can hold two directions at once on a diagonal. Which physical button is which, and which way the dial goes for previous vs next weapon, depends on the controller; try both ways once.

### Aim modes

The title screen and the pause menu set **Controls**, **Sensitivity** (1–10), episode and skill. Sensitivity applies to head aim and to Motion 3 tilt.

| Controls | Aim | Stick / joystick left–right |
|---|---|---|
| Head | Your head | Strafe |
| Motion | Tilt the Motion 3 left/right to turn (no up/down look) | Strafe |
| Stick | — | Turn |

The view can drift sideways over time. **Recenter** in the pause menu makes the direction you are facing (and the Motion 3 aim, if used) the new straight ahead.

In the menus, the stick or the Motion 3 joystick and dial select and change values. Pressing the stick or the trigger confirms. Back goes back. The pause menu has Continue, Recenter, Controls, Sensitivity and Quit.

**Do not double-tap the goggles while Doom is open.** The double-tap opens DJI's camera view, which takes over the screen Doom draws on. The picture stays broken until you restart the goggles.

## Playing the full game

The included `doom1.wad` is the shareware version: episode 1 only. With a WAD file from a game you own, you can play the rest. These work:

- `doom.wad` (Doom, or The Ultimate Doom, which adds episode 4)
- `doom2.wad`
- `plutonia.wad`
- `tnt.wad`

There are two ways to use one.

### Replace the file before you install

Copy your WAD over the `doom1.wad` in the mod folder. Keep the name `doom1.wad`. The game looks at what is in the file, not at its name. Then install again.

```powershell
Copy-Item C:\path\to\doom2.wad mods\maxde_doom\doom1.wad
.\tg install maxde_doom
```

To go back to the shareware, restore the original file and install again:

```powershell
git -C mods/maxde_doom restore doom1.wad
.\tg install maxde_doom
```

### Upload it in the tinkerglass app

Start the app from your tinkerglass folder with `.\tg web` and connect the goggles. The Doom card has a field called **Full WAD**. Quit Doom on the goggles, choose your file there, and open Doom again.

The public tinkerglass website does not show this field yet, because it does not know this mod. Use `.\tg web`.

A WAD uploaded this way is used instead of the installed one, and it stays on the goggles when the mod is reinstalled.

## Uninstall

The mod is removed together with tinkerglass:

```powershell
.\tg uninstall
```

This removes the menu entry, the program and the installed WAD. Your settings and a WAD you uploaded in the app stay on the goggles. `.\tg uninstall --purge` removes those too.

## License

The engine under `engine/` is [doomgeneric](https://github.com/ozkl/doomgeneric), a port of Chocolate Doom. Its files are GPL-2.0-or-later, and the license text is in `LICENSE.doomgeneric`. The program is linked with tinkerglass's `tg_ui`, which is AGPL-3.0-or-later, so the combined program follows AGPL-3.0 section 13. The engine itself stays GPL-2.0-or-later. `doom1.wad` is id Software's shareware and is not under either license.

Three engine files are changed for the goggles. `g_game.c` adds continuous yaw to the direction the player faces. `r_main.c` shifts the horizon with pitch. `d_main.c` recognizes a Doom II game in a file named `doom1.wad`.
