# Changelog

All notable changes. Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/);
versions follow [SemVer](https://semver.org/).

## [Unreleased]

### Added
- Opt-in Windows build for Clone Campaigns v1.1, with a separate working
  copy, executable, configuration and [headless checks](docs/testing.md#clone-campaigns).
  — *[@CodaLilitari](https://github.com/CodaLilitari)* (#8)
- The Steam edition, both programs: Setup finds it in the Steam libraries and
  takes the SteamStub wrapper off its own copy with pcrecomp's
  `steamstub.py`, then checks for v1.1 as before. The Steam folder is only
  read. The base game's Setup asks for no disc 2 there: that program has no
  disc check ([docs](docs/building.md#the-steam-edition)).
- High resolution and widescreen (`docs/hires.md`): any size from 1024x720
  to 4096x4096 (`--res WxH`, `--res screen`, or `resolution=` in
  `swgbrecomp.ini`), more of the map on screen. The game lays out and draws
  for the nearest of its own sizes (its size compares see that size:
  `run_lift.py` CLASS_SITES); the host moves its in-game panels to the real
  size as they are placed, leaves its dialogs centred, and widens the bottom
  panel's picture (`src/runtime/hires.c`).
- LAN multiplayer (`docs/multiplayer.md`): the game's DirectPlay is
  pcrecomp's `dplay32` (sp00nznet/pcrecomp#208) in place of Windows', which
  no longer finds games between machines; games are found by a LAN broadcast,
  or at `--lan-host` (`lan_host=`). The game's version check of `dplayx.dll`
  is answered by the host (sub_00477DA0).
- The window is pcrecomp's shared presenter (`runtime/present`,
  sp00nznet/pcrecomp#213; `src/runtime/window.c`): resizable and per-monitor
  DPI aware, the picture scaled with Direct3D 11 and letterboxed; Alt+Enter
  for borderless fullscreen, F12 the scaling, F9 vivid color, and an F10
  settings menu whose first item is the game's own menu (its F10) and whose
  last are the resolution (from the next game) and the LAN host. F11 stays
  the game's clock. Once the presenter has the window, the game's own moves,
  sizes and styles for it are ignored, and the presenter's keys are taken out
  of the game's message loop.
- The Xbox controller: the left stick moves the pointer, A and B click, the
  right stick and the D-pad scroll the map; X, Y, LB and Start press keys by
  `controller.ini` (the presenter's mapper).
- `--classic`: the original game, 800x600, in a plain window.
- `swgbrecomp.ini` beside the program (`[swgb] resolution=`, `lan_host=`).
- `--keys`: `rclick:X:Y`, `hold:KEY:SECONDS`, `f11`/`f12`, `altenter`, `dot`,
  `comma`; in a scripted run the real mouse's messages are dropped. `--profile`,
  a sampling profile of the lifted code; the watchdog prints the game's state.

### Fixed
- Telling a worker to move while it was building ended the game at
  `unresolved VA 0x005648A0`. The catalog drops functions that sit behind a
  switch's tables; `run_lift.py` seeds 19 of them now, and 12 in Clone
  Campaigns ([docs/lifting.md](docs/lifting.md#functions-the-catalog-drops)).
  Found by [@Michael4d45](https://github.com/Michael4d45).
  — *[@CodaLilitari](https://github.com/CodaLilitari)* (#8)
- The software DirectDraw surface now gives GDI the current palette when
  drawing text. This restores the light labels on both games' menus, and the
  resource counts and unit names in a base game. — *[@CodaLilitari](https://github.com/CodaLilitari)* (#8)
- The game ran a fifth fast. Drawing as fast as it could, about a thousand
  frames a second, its clock gained: 1.81 game seconds a second at Normal,
  where the game means 1.5. The software DirectDraw now holds it to 60 frames
  a second, as a display's refresh did (`SWGB_FPS`), and the clock keeps
  1.5.
- The game's own 1024x768 and 1280x1024: starting a game at either crashed
  (the mouse pointer centred while suspended across the mode change).
- The arrow keys scroll the map in a scripted run (`GetKeyboardState`).
- A scripted key typed its letter twice ("ab" came out "aabb").
- `--record` with `--watchdog`: the end of the run closed the video under
  the game's write of a frame, and the process died (0xC0000409) before its
  log was flushed.
- `--headless`: a game that died that way was started again by the process
  that launched it, on the visible desktop; its exit code is reported now.
- In a window the map scrolled away: the game's edge scrolling compares the
  pointer with its window's client and window rects, which were the window's
  real size, not the mode's. They are the mode's now, at the origin, as the
  game's ScreenToClient already had it.
- `--lan-host` and `lan_host=` were never asked: they went in with
  `SetEnvironmentVariable`, which the C runtime's `getenv` (dplay32's) does
  not see. `_putenv_s` now, and the F10 menu's LAN host counts from the next
  search.

### Changed
- softdd's own window, and its `--scale N`, are left to `--classic`: the
  presenter's `--scale` takes a name.
- `--record` records at the remaster's size, the 800x600 menus scaled into
  it; it took the first frame's size, and a game at another size came out
  garbled.
- `docs/testing.md`: test runs go in a logged-on session (a scheduled task);
  started straight from SSH the battle draws one frame and stops.

## [0.1.0] - 2026-11-20

- Builds against pcrecomp main; the `pcrecomp-ingame` branch is merged.

### Changed
- Brought in line with the other recomps: the README in their order (Getting
  Started, Status, Screenshots, Documentation, Contributors, License), the
  build steps and command line moved to `docs/building.md`, `NOTICE` renamed
  `NOTICE.md` and saying what the MIT license covers and what it doesn't.
- Setup and the launcher fetch pcrecomp on `pcrecomp-ingame` (was `pcrecomp-msvceh`, which lacks the headless desktop).

### Added
- `CONTRIBUTING.md`, `CONTRIBUTORS.md`, `docs/building.md`, `docs/testing.md`.
- `setup.sh`, which says Linux and macOS are not supported yet and stops.
- `.github/workflows/installer.yml`, the recomp-launcher installer for
  Windows, run by hand only (`workflow_dispatch`).

### Added
- Lift driver for `Battlegrounds.exe` v1.1 (`run_lift.py`): whole program,
  14,273 functions, 0 lift errors, 4.0M lines of C, with MSVC exception
  frames (needs pcrecomp branch `pcrecomp-msvceh`, now inside `pcrecomp-ingame`).
- Host on pcrecomp native32 (`src/runtime/host.c`): scripted mouse and
  keys (`--keys`), headless runs
  with `--record`, `--shot`, `--watchdog`, `--files`, muted test runs.
- `softdd`: X-Wing's software DirectDraw without Direct3D; 8-bit modes from
  800x600 to 1280x1024 enumerated, 8-bit recording through the palette.
- The game's deflate decoder done by the host with miniz
  (`src/runtime/inflate.c`; the original is a stack-copying coroutine).
- `tools/bgupdate.py`: unpacks LucasArts' `BGUpdate1_1.exe` without running it.
- `Setup.cmd`, launcher manifest, `tools/conformance.py` (5 milestones, 5/5),
  netlab recipe (`projects/swgb-recomp.env` in recomp-netlab).
- Reaches the main menu; hover and the Exit button work.
- In game: a random-map skirmish starts and plays headless (dialogs painted on
  the private desktop, scripted keys into the focused edit control, the
  `THIS_COD` blitter's jump tables
  seeded).

### Changed
- The CD check runs against a real CD-ROM drive: disc 2 in the drive or its
  image mounted (`CD_DRIVE` or `--cd E` names the drive; the host stores that
  letter in `CDPath`). Setup no longer copies disc 2 into `cd\`; it mounts an
  `.iso` or `.cue`/`.bin` of it and leaves it mounted.

### Fixed
- The lift read only `.text`, so functions in `THIS_COD` were empty bodies
  that never popped their return address (docs/lifting.md).
