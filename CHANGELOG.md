# Changelog

Changes from 0.8.0 on. The mod id stays `maxde_doom`.

## 0.9.0 — 2026-12-11

### Fixed

- A short stick click opens doors and switches. The use key was pressed and released in the same tic, so Doom never saw it. The press now lasts one tic.
- Letting go of a diagonal no longer leaves one direction stuck. The stick is read from the keys the kernel still reports as held.

### Added

- The Doom card in the tinkerglass app has a **Full WAD** field. A `doom.wad` you own (registered or Ultimate), `doom2.wad`, `plutonia.wad` or `tnt.wad` replaces the shareware. The app stores the upload as `iwad.wad`. TNT and Plutonia are recognized by the lumps `REDTNT2` and `CAMO1`.

### Changed

- The project is named tinkerglass-doom.
- The README leads with the Windows commands. A RAM try (`.\tg dev push maxde_doom`) is the test before `.\tg install maxde_doom`. Uninstalling tinkerglass removes the mod.
- The README describes how the game plays, and notes that a double-tap into DJI's camera view breaks the picture until the goggles reboot.

## 0.8.0 — 2026-12-04

### Added

- Doom on the DJI Goggles 3, as a tinkerglass mod. Tested on firmware `01.00.1600`.
- Head aiming is the default. The stick walks and strafes. Stick mode turns and walks, with no strafe.
- A short stick click uses doors and switches. Holding it opens the pause menu. Back fires while held.
- Shareware `doom1.wad` (Knee-Deep in the Dead) is installed with the mod. There is no sound.
- Menus and the README are in English. The mod is a normal install, not an experiment: `.\tg install maxde_doom` keeps it after a reboot.
