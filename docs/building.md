# Building and the command line

`Setup.cmd` (`tools/setup.ps1`) runs exactly the steps below, skipping the ones
already done, and logs everything to `setup.log`. It clones pcrecomp main if it is not beside this folder; main
carries the toolkit work this game needs (MSVC `__try/__except`,
frame-pointer-omitted C++ frames, throws from a statically linked CRT,
`VirtualQuery` on lifted images, the headless desktop, the DirectPlay over
TCP, the shared presenter).

Linux and macOS: not yet. The host runs the lifted game inside a 32-bit
Windows process against the real Windows DLLs (pcrecomp `native32`), and the
Wine route has not been tried; `setup.sh` says so and stops.

## Clone Campaigns

Start from your installed `Game` folder with the base and expansion data,
both language DLLs and `battlegrounds_x1.exe` v1.1 (32-bit x86, PE timestamp
`0x3CF57142`, entry RVA `0x236601`). The [Steam edition](#the-steam-edition)
is one. Use the same Windows tools as for the base game. From a command
prompt in this repository, give setup a new directory outside both the
installation and the source tree. Use the game's own program: a widescreen
mod's copy can carry the same timestamp, but the lift is for the original
code.

```bat
Setup.cmd -CloneCampaigns -OutputDir "D:\SWGB-CC"
Setup.cmd -CloneCampaigns -OutputDir "D:\SWGB-CC" -GameDir "D:\Games\SWGB\Game"
```

Without `-GameDir`, setup looks for the disc's usual folder, then in your
Steam libraries.

Setup copies the game, catalogs the expansion, lifts it and builds a
separate host. It leaves `Clone Campaigns.lnk` in the output directory.
Use that shortcut or start the host from that directory. Mount your play
disc if your edition requires it. The base game's patch and disc options
do not apply to expansion setup.

```bat
cd /d D:\SWGB-CC
build\swgbccrecomp.exe --run
```

Running setup again with the same paths keeps the working copy and its
saves, reuses the catalog and rebuilds the lift. Use `-Force` to redo the
catalog too. Use a fresh output directory for a different installation.
Keep the entire output directory private, including `work` and
`src\recomp\gen`.

For a host-only rebuild from the repository, set `SWGB_CC_ROOT` to the
output directory and run `build.cmd` in a fresh command prompt. Set
`PCRECOMP` if the toolkit is elsewhere. Clear `SWGB_CC_ROOT` before
building the base game. Never share a CMake build directory between the
two editions.

The host reads `swgbccrecomp.ini`. Choose resolution in the game's
Options. The base game's widescreen changes use its own panel addresses
and six-civilization layout, so they stay disabled here. Expansion LAN
play remains unverified. See [testing](testing.md#clone-campaigns) for
the campaign smoke test.

## The Steam edition

Steam's *Star Wars: Galactic Battlegrounds Saga* has both programs, at v1.1,
each in Steam's DRM (SteamStub 3.x): the code is encrypted until Steam starts
it. Setup finds the game in your Steam libraries, copies it, and takes the
wrapper off your copy with pcrecomp's `tools/drm/steamstub.py`, which reads
the file and runs nothing. The Steam folder is only read, and the
result stays in the private `work\`; don't share it. What comes out must
have the timestamp and entry point of v1.1, or setup stops; it also stops at
a wrapper it does not know.

The base program inside differs from the disc's v1.1 by three bytes of code,
in its disc check: it needs no disc 2. The Steam edition has no `Avi` folder,
so the movies the base game reads from disc 2 are not there.

## Step by step

Prerequisites: Windows 10 or 11; Python 3.10+ (`py -3 --version` should say
`Python 3.1x`; if `python` opens the Microsoft Store, that is the Store alias:
use `py -3` or turn the alias off in Settings); `py -3 -m pip install
capstone` (for the Steam edition also `pefile cryptography`); Visual Studio 2022 or its Build Tools with "Desktop development
with C++" (CMake and Ninja come with it); ffmpeg on `PATH` for `--record`.

1. Fetch the toolkit beside this folder:
   ```
   git clone https://github.com/sp00nznet/pcrecomp ..\pcrecomp
   ```
2. Copy the installed `Game` folder to `game\` (it has `Battlegrounds.exe`
   and `Data\GENIE.DAT`). To play, put disc 2 in the drive or mount its image
   (double-click the `.iso`; a `.cue`/`.bin` becomes one with
   `py -3 tools\cue2iso.py disc2.cue disc2.iso`). `CD_DRIVE=E` or `--cd E`
   names the drive if there is more than one.
3. If `game\Battlegrounds.exe` is v1.0, apply the update without running it:
   ```
   py -3 tools\bgupdate.py path\to\BGUpdate1_1.exe work\patch
   copy work\patch\Eng\Game\Battlegrounds.exe game\
   copy work\patch\Common\Game\Data\GENIE.DAT game\Data\
   ```
   Expected: `unpacked the v1.1 update into work\patch`.
4. Put the program to lift in `work\` (a copy, or what is inside Steam's
   wrapper), then catalog it (about ten minutes):
   ```
   mkdir work
   py -3 tools\stage_cc.py --image game\Battlegrounds.exe work\Battlegrounds.exe
   py -3 ..\pcrecomp\tools\disasm\disasm32.py work\Battlegrounds.exe -o work\functions.json
   ```
   Expected, at the end: `Functions: 14272` and `Wrote work/functions.json`.
5. Lift it:
   ```
   py -3 run_lift.py --all
   ```
   Expected: `lifted 14299   not-lifted stubs 0   errors 0` and about 4.0M
   lines of C in `src\recomp\gen\`.
6. Build it (30 minutes or more on one machine): `build.cmd`. Expected, at
   the end: `Linking C executable swgbrecomp.exe`.
7. Check it without starting the game: `build\swgbrecomp.exe` maps and binds
   the image and prints `(dry run: image mapped and bound; ...)`.
8. Run: `build\swgbrecomp.exe --run`.

Trip-ups: a different build of `Battlegrounds.exe` is refused by `run_lift.py`
by its PE timestamp; an older pcrecomp checkout lacks the EH support
(`AttributeError: module 'eh32' has no attribute 'frame'`), the DirectPlay
(`runtime/native32/dplay32.c` not found) or the presenter (CMake: "has no
runtime/present"): pull it.

## The command line

```
build\swgbrecomp.exe --run --res 1920x1080                    the game at 1920x1080 (docs/hires.md)
build\swgbrecomp.exe --run --classic                          the original game: 800x600
build\swgbrecomp.exe --run --lan-host 192.168.1.20            look for LAN games there too (docs/multiplayer.md)
build\swgbrecomp.exe --run                                    windowed, with sound
build\swgbrecomp.exe --run --fullscreen --scale integer       borderless fullscreen, whole pixels
build\swgbrecomp.exe --run --headless --record out.mp4        no window, record the frames
build\swgbrecomp.exe --run --headless --shot 20 menu.bmp      save the frame after 20 s
build\swgbrecomp.exe --run --keys "10:move:330:240,11:click:330:240"   scripted mouse and keys
build\swgbrecomp.exe --run --headless --watchdog 60 --files   stop after 60 s, log every file opened
py -3 tools\conformance.py                                    the milestones, PASS/FAIL
```

`--args "..."` passes switches to the game itself; `--game`, `--cd` and
`--exe` point at other folders. `NATIVE32_TRACE_EH=1` logs every guest
exception and where it lands. `SWGB_FPS=N` holds the game to N frames a
second (60; 0 for as fast as it can, where its clock runs fast).

## The window

The window is pcrecomp's shared presenter (pcrecomp `runtime/present`, its
`docs/PRESENT.md`): softdd hands it each frame, and it takes the game's own
window over at the first (`src/runtime/window.c`). Resizable and per-monitor
DPI aware; the picture is scaled with Direct3D 11 (WARP without a GPU, GDI
without Direct3D) and letterboxed, and the mouse is mapped back to the game's
pixels.

| Key | |
|---|---|
| Alt+Enter | borderless fullscreen on the window's monitor, and back |
| F12 | scaling: sharp-bilinear, smooth, CRT, nearest, integer |
| F9 | color: natural or vivid |
| F10, a right-click on the bars | the settings menu: the game's own menu (its F10) first, then the presenter's, then the resolution and the LAN host |
| F11 | the game's own: its clock |

The presenter's flags: `--scale NAME`, `--look natural|vivid`,
`--fullscreen`, `--windowed`, `--vsync 0|1`, `--gdi` (no Direct3D),
`--no-pad`. `--headless` and `--classic` leave it out: softdd draws into a
plain window as before (`--classic`) or nowhere (`--headless`).
`PRESENT_SHOT=file.bmp` (and `PRESENT_SHOT_AT=seconds`) writes the window's
picture once.

The Xbox controller, read while the window is in front: the left stick is the
pointer (Windows' own, so the mouse and the pad share it), A and B the left
and right buttons, the right stick and the D-pad scroll the map. The other
buttons press keys, set in `controller.ini` beside the program (written on the
first run): X `.` (the next idle worker), Y `,` (the next idle soldier), LB `H`
(the command center), Start Esc. The F10 menu turns the pad off and opens
`controller.ini`.

## Settings

`swgbrecomp.ini`, beside the program, keeps settings between runs; the
command line wins over it, and the F10 menu writes it:

```ini
[swgb]
resolution=1920x1080      ; or screen (the screen's size), or game (Options, Screen Size)
lan_host=192.168.1.20     ; where else to look for LAN games
scale=sharp               ; the presenter's: scale, vivid, fullscreen, vsync,
vivid=0                   ; window (its last place), controller (the pad)
fullscreen=0
```

## Build options

`build.cmd` configures CMake with Ninja for 32-bit MSVC and builds
`build\swgbrecomp.exe`. `-DGEN_OPT=/Od` (in `CMAKE_ARGS`) compiles the
generated C unoptimized, much faster; the default is `/O1`. With MSVC, `/Od`
is good for the menus only: a skirmish crashes in the sprite blitter when a
building is about to be placed. `/O1`, and clang-cl's `/Od`, do not. On a
[netlab](https://github.com/sp00nznet/netlab) farm:
`netlab build swgb-recomp` (recipe `projects/swgb-recomp.env`, `/Od`), which
lands the build in `build-farm\`.

Layout: `run_lift.py` (lift driver), `src/runtime/` (host, `softdd`
DirectDraw, `hires` sizes, `window` on the presenter, the deflate decoder), `tools/` (setup, the update unpacker, the
conformance harness), `third_party/miniz` (MIT, see `NOTICE`), and the
gitignored `game/`, `cd/`, `work/` and `src/recomp/gen/`.
