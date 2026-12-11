# Changelog

Changes from 0.8.0 on. The mod id stays `maxde_doom`.

## 0.9.0 — 2026-12-11

### Fixed

- A tap on the use button opens doors and switches. The use key was pressed and released in the same tic, so Doom never saw it. The press now lasts one tic.
- A direction no longer stays active after the stick has moved on, and no longer ignores its next press. The stick reports one direction at a time and sends no release when it goes from one direction straight to another. The mod reads it that way and writes the missing release itself.
- Walking and strafing together works by pushing forward and sliding sideways. Going back to forward ends the strafe, and the middle ends both.

### Added

- The Doom card in the tinkerglass app has a **Full WAD** field. A `doom.wad` you own (registered or Ultimate), `doom2.wad`, `plutonia.wad` or `tnt.wad` replaces the shareware. The app stores the upload as `iwad.wad`. TNT and Plutonia are recognized by the lumps `REDTNT2` and `CAMO1`.
- A WAD you own can also take the place of `doom1.wad` in the mod folder before installing. The file keeps that name, and the engine goes by its content: a file with `MAP01` and no `E1M1` is a Doom II game.

### Changed

- The stick click fires. Back uses doors and switches with a tap and opens the pause menu when held. In 0.8.0 the two buttons were the other way round.
- The project is named tinkerglass-doom.
- The README is rewritten as plain steps, with the Windows commands first. A RAM try (`.\tg dev push maxde_doom`) is the test before `.\tg install maxde_doom`. Uninstalling tinkerglass removes the mod.
- The README warns that a double-tap into DJI's camera view breaks the picture until the goggles reboot.

## 0.8.0 — 2026-12-04

### Added

- Doom on the DJI Goggles 3, as a tinkerglass mod. Tested on firmware `01.00.1600`.
- Head aiming is the default. The stick walks and strafes. Stick mode turns and walks, with no strafe.
- A short stick click uses doors and switches. Holding it opens the pause menu. Back fires while held.
- Shareware `doom1.wad` (Knee-Deep in the Dead) is installed with the mod. There is no sound.
- Menus and the README are in English. The mod is a normal install, not an experiment: `.\tg install maxde_doom` keeps it after a reboot.
