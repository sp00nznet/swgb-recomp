# Testing

Two checks, both headless: the conformance harness, and a scripted run into a
skirmish. Neither opens a window on your screens: `--headless` runs on
pcrecomp's private desktop (`native32_headless`), which is never shown, and
mutes the sound.

## The conformance harness

```
py -3 tools\conformance.py
```

Runs `build\swgbrecomp.exe --run --headless` with a scripted click on the
main menu's Exit button, reads the log and reports each milestone:

```
PASS: boot
PASS: genie
PASS: directdraw
PASS: menu
PASS: exit
5/5
```

| Milestone | Passes when |
|---|---|
| `boot` | the image maps, binds and enters the game (`entering 0x00632881`) |
| `genie` | `data\genie.dat` is opened and inflated by the host's decoder |
| `directdraw` | the 800x600x8 mode is set and 100 frames are presented |
| `menu` | the main menu's child windows exist |
| `exit` | the click on Exit ends the game with code 0 |

Exit code 1 on any FAIL; the full log is `work\conformance.log`. Without the
game data (`game\`, `work\Battlegrounds.exe`) every milestone is SKIP
and the exit code is 0, so it is safe on a machine with no copy.

## Clone Campaigns

After [expansion setup](building.md#clone-campaigns), run these from the
repository in a logged-on Windows session. The second command is for an
existing base build in the usual location.

```bat
py -3 tools\conformance.py --cc --root D:\SWGB-CC --require-data --exit-at 28
py -3 tools\conformance.py --require-data --exit-at 28
```

Both should report 5/5. The expansion must enter at `0x00636601` and open
`data\genie_x1.dat`. A base run cannot satisfy these checks. The exit
check needs both the game's exit message and a zero process return code.
`--require-data` makes a missing image or data file fail the test.

For a new player at 800x600, run the following in the expansion directory.
It selects Single Player, creates a player, opens Episode II Campaigns,
chooses the Confederacy and starts **Strategic Retreat**.

```bat
cd /d D:\SWGB-CC
build\swgbccrecomp.exe --run --headless --files --watchdog 103 --keys "15:move:343:240,16:click:343:240,19:c,20:d,22:move:325:355,23:click:325:355,28:move:600:170,29:click:600:170,34:shot=episode.bmp,35:move:226:323,36:click:226:323,41:shot=missions.bmp,42:move:155:145,43:click:155:145,47:move:320:480,48:click:320:480,58:shot=brief.bmp,60:enter,77:shot=obj.bmp,83:move:585:502,84:click:585:502,93:shot=geonosis.bmp"
```

Check `missions.bmp` for the Confederacy mission list, `brief.bmp` for the
briefing and `geonosis.bmp` for terrain, units and the playing interface.
Adjust the timings on slower machines. The watchdog ends this run with
code 4 after the captures. Only the conformance test checks a clean exit.

For a Standard Game with both new civilizations, start with a fresh
profile at 800x600 in the same directory.

```bat
build\swgbccrecomp.exe --run --headless --files --watchdog 115 --keys "15:move:343:240,16:click:343:240,19:shot=duelplayer.bmp,20:a,21:b,22:move:325:355,23:click:325:355,26:shot=duelsingle.bmp,27:move:600:230,28:click:600:230,32:move:250:97,33:click:250:97,34:move:295:212,35:click:295:212,36:move:250:170,37:click:250:170,38:move:295:193,39:click:295:193,43:move:115:566,44:click:115:566,57:shot=duel.bmp,on:LoqMaps.dat,9:shot=duelmap.bmp,11:move:350:155,12:click:350:155,16:shot=hq.bmp,17:rclick:490:210,20:shot=order.bmp,22:f4,26:shot=duelscore.bmp"
```

The setup should show **Republic** for the human player, **Confederacy**
for the first computer and Random for the second. Check `duel.bmp` during
loading. An earlier capture can still show the initial Random selections.
The script waits for `LoqMaps.dat` before timing the in-game clicks. Check
`duelmap.bmp` for the battlefield and `hq.bmp` for the selected building.
Map generation can change what is under the pointer.

## Checks without game files

```bat
py -3 -B -m unittest discover -s tools -p "test_*.py"
```

The menu labels could turn nearly black because GDI still had the gray
palette from when the drawing surface was created. `GetDC` now refreshes
the table used to map colors to pixel indices. To check palette attachment
and removal on an existing surface, run the following from an empty
scratch directory in an x86 Native Tools command prompt. Set `SWGB` and
`PCRECOMP` to the two source directories first.

```bat
cl /nologo /W3 /D_CRT_SECURE_NO_WARNINGS /I"%SWGB%\src\runtime" /I"%PCRECOMP%\runtime" "%SWGB%\tools\test_palette.c" "%SWGB%\src\runtime\softdd.c" /Fe:palette-test.exe /link user32.lib gdi32.lib dxguid.lib winmm.lib uuid.lib
palette-test.exe
```

## Where a test runs

Run it in a logged-on Windows session (a scheduled task with `/IT`, as
netlab's `run` does), not straight from an SSH shell: there the game reaches
the battle, draws its first frame and stops (no input, no world turns,
garbled text), while the menus seem fine. `--headless` still keeps every
window on a private desktop.

## Into a skirmish

```
build\swgbrecomp.exe --run --headless --watchdog 120 --keys "20:move:345:250,21:click:345:250,30:a,31:b,33:move:323:352,34:click:323:352,44:move:600:168,45:click:600:168,55:move:118:568,56:click:118:568,95:move:310:170,96:click:310:170,105:shot=skirmish.bmp"
```

Single Player, a name typed into the New Player dialog, OK, Standard Game,
Start Game; then the command center is clicked. It passes when `skirmish.bmp`
shows the map with the command center selected
([the screenshot](screenshots/skirmish.png) is this run). Each `--keys` entry
is `seconds:action`: `move:X:Y`, `click:X:Y`, a key name, or `shot=FILE.bmp`.

`--watchdog` ends the run and says where the game was; `--files` logs every
file opened; `NATIVE32_TRACE_EH=1` logs every guest exception and where it
lands.

More `--keys` actions: `rclick:X:Y`, `hold:KEY:SECONDS` (a key held down, as
the arrow keys scroll the map), and the keys `f1` to `f12` (`f11` shows the
game clock). At Normal the clock runs 1.5 game seconds to the second: two
shots 100 s apart are 2:30 apart on it, the check that the game runs at
its own speed. `--profile` samples which lifted function runs, every
millisecond, and prints the 30 most seen when the run ends; the watchdog's
`[state]` line says whether the game was active, its mode (2 the menus, 4 a
game) and its comm handler's state.

## A builder told to move

```
build\swgbrecomp.exe --run --headless --watchdog 130 --keys "20:move:345:250,21:click:345:250,30:a,31:b,33:move:323:352,34:click:323:352,44:move:600:168,45:click:600:168,55:move:118:568,56:click:118:568,on:LoqMaps.dat,10:dot,12:b,13:move:149:453,14:click:149:453,16:move:330:310,18:click:330:310,27:shot=build.bmp,28:rclick:300:120,31:shot=walk.bmp"
```

The start is the skirmish run's. Then the next idle worker (`dot`) starts a
building and, while at work on it, is told to move. `build.bmp` should show
the site with a Builder selected, and `walk.bmp` the same unit walking away.
Without the seeds in `run_lift.py` the run ends before `walk.bmp`, at
`unresolved VA 0x005648A0` ([lifting.md](lifting.md#functions-the-catalog-drops)).
The map is random. If something was in the way, `build.bmp` shows no
building site: run it again.

## At another size

The same run with `--res 1920x1080` (or `--args 1280` for the game's own
1280x1024) plays the skirmish at that size; `SWGB_HIRES_LOG=1` prints each
panel the remaster moved. In the battle the command center is near the
middle of the map view (930,330 at 1920x1080) and the first command button,
which trains a worker, at 47,879. Run with a window (no `--headless`), the
New Player dialog takes `enter` for OK: a scripted click on its OK does not
land there.

## With the window

Without `--headless` the run has the presenter's window (still in a
logged-on session). `PRESENT_SHOT=out\win.bmp` with `PRESENT_SHOT_AT=100`
writes the window's picture once, the game's frame scaled and letterboxed as
the player sees it. `--keys` sends the presenter's keys like any other:
`f12`, `f9`, `altenter`; `f10`, then `down` and `enter` for the menu's first
item, the game's own menu. Its clicks go through the presenter's mapping of
the window to the game's pixels, and what the keys change lands in
`swgbrecomp.ini` (`scale`, `vivid`, `fullscreen`).

On netlab's GPU test VM (2026-11-28), 1920x1080, the view swung over the
explored map: softdd alone draws about 500 to 650 frames a second uncapped
(`SWGB_FPS=0`) and holds the cap's 60; with the window, the presenter on
WARP (the Direct3D of the VM's desktop session) holds the 60 too. Forced onto
the passed-through Radeon (`UserGpuPreferences`) it drops to 6 to 8: the
window is on the VM's own display, so each frame crosses adapters. On the
CPU-only test VM, softdd's 1080p scrolling is about 7 frames a second.

## Over the LAN

Two machines, each with the game, `work\Battlegrounds.exe` and disc 2
mounted, and TCP and UDP port 47700 open on the host. Both start from the
main menu at the same moment (`PCRECOMP_DPLOG=1` logs the DirectPlay calls):

```
host:   --keys "20:move:275:410,21:click:275:410,30:h,31:o,33:move:323:352,34:click:323:352,45:move:600:453,46:click:600:453,76:move:88:517,77:click:88:517,84:move:118:568,85:click:118:568"
joiner: --keys "20:move:275:410,21:click:275:410,30:j,31:o,33:move:323:352,34:click:323:352,55:move:600:203,56:click:600:203,63:move:600:240,64:click:600:240,66:move:600:403,67:click:600:403,72:move:88:517,73:click:88:517"
```

Multiplayer, a player's name, Create (the host) or Show Games, the game and
Join (the joiner), I'm Ready! on both, Start Game. It passes when the host's
log has `node 2 joined`, the joiner's `joined "..." at <host>`, and both are
in the game (`[state] ... mode 4`), each drawing its own side of the same
map. On a [netlab](https://github.com/sp00nznet/netlab) farm,
`scenarios/swgb/lan.sh testbox3 testbox2 1920x1080` runs both and says PASS
or FAIL.
