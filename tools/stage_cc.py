"""Validate the selected PE and stage Clone Campaigns in a separate workspace."""
import argparse
import filecmp
from pathlib import Path
import shutil
import sys


def check_image(path, cc):
    """The two programs overlap in memory but need different dispatch tables."""
    with open(path, 'rb') as f:
        head = f.read(4096)
    nt = int.from_bytes(head[0x3C:0x40], 'little')
    if (head[:2] != b'MZ' or nt + 56 > len(head) or head[nt:nt + 6] != b'PE\0\0\x4c\x01'
            or head[nt + 24:nt + 26] != b'\x0b\x01'):
        sys.exit('%s: expected a 32-bit x86 PE image' % path)
    count = int.from_bytes(head[nt + 6:nt + 8], 'little')
    table = nt + 24 + int.from_bytes(head[nt + 20:nt + 22], 'little')
    if any(head[table + 40 * k:].startswith(b'.bind\0') for k in range(count)):
        sys.exit('%s: Steam still wraps this copy, so its code is encrypted. '
                 'Use an unwrapped copy of your own.' % path)
    stamp = int.from_bytes(head[nt + 8:nt + 12], 'little')
    entry = int.from_bytes(head[nt + 40:nt + 44], 'little')
    base = int.from_bytes(head[nt + 52:nt + 56], 'little')
    expected = (0x3CF57142, 0x236601) if cc else (0x3C03FD69, 0x232881)
    if base != 0x400000 or (stamp, entry) != expected:
        sys.exit('%s: unsupported build (PE timestamp 0x%08X, entry RVA 0x%08X); '
                 'expected v1.1 (0x%08X, 0x%08X) at 0x00400000' % (path, stamp, entry, *expected))


EXE = 'battlegrounds_x1.exe'
REQUIRED = (EXE, 'Data/GENIE.DAT', 'Data/genie_x1.dat', 'language.dll', 'language_x1.dll',
            'Data/graphics.drs', 'Data/interfac.drs', 'Data/sounds.drs', 'Data/terrain.drs',
            'Data/graphics_x1.drs', 'Data/interfac_x1.drs', 'Data/gamedata_x1.drs',
            'Data/sounds_x1.drs', 'Data/terrain_x1.drs')


def check_game(folder):
    for name in REQUIRED:
        path = folder / name
        if not path.is_file() or not path.stat().st_size:
            sys.exit(f'Missing or empty file: {path}')
    check_image(folder / EXE, True)


def stage(game, root):
    game, root = game.resolve(), root.resolve()
    source = Path(__file__).resolve().parents[1]
    if (root.is_relative_to(game) or game.is_relative_to(root) or
            root.is_relative_to(source) or source.is_relative_to(root)):
        sys.exit('Choose a separate output directory outside the installation and source tree.')
    check_game(game)
    copy, work = root / 'game', root / 'work'
    marker = work / 'cc-source.txt'
    if root.exists() and any(root.iterdir()):
        # Resume only our own copy. Never merge into an installation or a
        # base workspace, even on -Force. Saves in the working copy stay put.
        if not marker.is_file() or Path(marker.read_text(encoding='utf-8')) != game:
            sys.exit('Output directory is occupied. Choose a fresh directory for Clone Campaigns.')
        check_game(copy)
        if (not (work / EXE).is_file() or not filecmp.cmp(game / EXE, work / EXE, shallow=False)
                or any(not filecmp.cmp(game / f, copy / f, shallow=False) for f in REQUIRED)):
            sys.exit('The installation changed. Use a fresh output directory.')
        return
    work.mkdir(parents=True)
    shutil.copytree(game, copy)
    check_game(copy)
    shutil.copyfile(copy / EXE, work / EXE)
    marker.write_text(str(game), encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game', type=Path)
    parser.add_argument('root', type=Path)
    args = parser.parse_args()
    stage(args.game, args.root)
