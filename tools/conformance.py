#!/usr/bin/env python3
"""Conformance harness: milestones the recompiled game must still reach.

Runs the selected build headless (never a window: REPO_RULES section 13)
with scripted input, reads its log, and reports PASS/FAIL per milestone and
N/M at the end. Exit 1 on any FAIL. Missing game data gives SKIP and exit
code 0 unless --require-data is specified.

    py -3 tools/conformance.py [path\\to\\swgbrecomp.exe]
    py -3 tools/conformance.py --cc --root path\\to\\cc --require-data

Milestones, in the order a run reaches them:
  boot       the image maps, binds and enters the game
  genie      data\\genie.dat or data\\genie_x1.dat is opened
  directdraw the 800x600x8 mode is set and 100 frames are presented
  menu       the main menu's child windows exist (its text-entry control)
  exit       a click on the menu's Exit button ends the game with code 0
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
COMMON_CHECKS = [
    ('directdraw', r'(?s)SetDisplayMode\(800, 600, 8\).*frame 100 presented'),
    ('menu', r'CreateWindowExA "InputDisabledWindow"'),
    ('exit', r'ExitProcess\(0\)'),
]


def main(argv=None):
    parser = argparse.ArgumentParser(description='Check a headless Galactic Battlegrounds build.')
    parser.add_argument('host', nargs='?', type=Path, help='override the built host executable')
    parser.add_argument('--root', type=Path, help='directory containing game/, work/ and build/')
    parser.add_argument('--cc', action='store_true', help='check Clone Campaigns (requires --root)')
    parser.add_argument('--require-data', action='store_true', help='fail if game data is missing')
    parser.add_argument('--exit-at', type=int, default=20, help='seconds before moving to Exit')
    args = parser.parse_args(argv)
    if args.cc and not args.root:
        parser.error('--cc requires --root pointing to the Clone Campaigns build')
    if args.exit_at < 1:
        parser.error('--exit-at must be positive')

    root = (args.root or ROOT).resolve()
    host = 'swgbccrecomp.exe' if args.cc else 'swgbrecomp.exe'
    exe = args.host.resolve() if args.host else root / 'build' / host
    image = root / 'work' / ('battlegrounds_x1.exe' if args.cc else 'Battlegrounds.exe')
    checks = [
        ('boot', r'entering 0x00636601' if args.cc else r'entering 0x00632881'),
        ('genie', r'open data\\genie_x1\.dat -> ok' if args.cc else r'open data\\genie\.dat -> ok'),
        *COMMON_CHECKS,
    ]
    dat = root / 'game' / 'Data' / ('genie_x1.dat' if args.cc else 'GENIE.DAT')
    if args.require_data and (not image.is_file() or not dat.is_file()):
        print(f'Missing game data. Expected {image} and {dat}', file=sys.stderr)
        return 1
    if not (root / 'game').is_dir() or not image.is_file():
        for name, _ in checks:
            print(f'SKIP: {name} (no game data in game\\ and work\\)')
        print('0/%d (skipped)' % len(checks))
        return 0
    if not exe.is_file():
        print('no %s: build it first (README, Building from source)' % exe, file=sys.stderr)
        return 1

    # Exit is bottom left (40, 565). Allow slower machines extra startup time.
    t = args.exit_at
    watchdog = t + 40
    cmd = [str(exe), '--run', '--headless', '--files', '--watchdog', str(watchdog),
           '--keys', f'{t}:move:40:565,{t + 1}:click:40:565']
    path = root / 'work' / 'conformance.log'
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, timeout=watchdog + 60)
    except subprocess.TimeoutExpired as exc:
        path.write_bytes((exc.stdout or b'') + (exc.stderr or b''))
        print(f'Host timed out after {exc.timeout}s. Partial log in {path}', file=sys.stderr)
        return 1
    log = (r.stdout + r.stderr).decode(errors='replace')
    path.write_text(log, encoding='utf-8', newline='')
    passed = 0
    for name, pat in checks:
        ok = re.search(pat, log) is not None and (name != 'exit' or r.returncode == 0)
        passed += ok
        print('%s: %s' % ('PASS' if ok else 'FAIL', name))
    print('%d/%d' % (passed, len(checks)))
    return 0 if passed == len(checks) else 1


if __name__ == '__main__':
    sys.exit(main())
