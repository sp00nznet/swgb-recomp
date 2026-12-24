"""Exercise setup without any retail material or toolkit dependency."""
from pathlib import Path
import struct
import tempfile
import unittest
from unittest import mock

if __package__:
    from . import stage_cc
else:
    import stage_cc


def image(stamp, entry, section=b'.text'):
    data = bytearray(512)
    data[:2] = b'MZ'
    struct.pack_into('<I', data, 0x3c, 128)
    struct.pack_into('<4sHHI8xH', data, 128, b'PE\0\0', 0x14c, 1, stamp, 224)
    struct.pack_into('<8s', data, 376, section)
    struct.pack_into('<H', data, 152, 0x10b)
    struct.pack_into('<I8xI', data, 168, entry, 0x400000)
    return data


class StageTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.game = Path(temp.name) / 'Retail Game'
        self.root = Path(temp.name) / 'Clone Campaigns'
        (self.game / 'Data').mkdir(parents=True)
        for f in stage_cc.REQUIRED:
            (self.game / f).write_bytes(b'test')
        self.exe = self.game / stage_cc.EXE
        self.exe.write_bytes(image(0x3CF57142, 0x236601))

    def test_stage_and_resume_keep_saves_separate(self):
        save = self.game / 'save'
        save.write_bytes(b'old')
        stage_cc.stage(self.game, self.root)
        self.assertEqual((self.root / 'work' / stage_cc.EXE).read_bytes(), self.exe.read_bytes())
        local = self.root / 'game' / 'save'
        local.write_bytes(b'new')
        stage_cc.stage(self.game, self.root)
        self.assertEqual(local.read_bytes(), b'new')
        self.assertEqual(save.read_bytes(), b'old')

    def test_refuse_changed_image_on_resume(self):
        stage_cc.stage(self.game, self.root)
        self.exe.write_bytes(self.exe.read_bytes() + b'changed')
        with self.assertRaises(SystemExit):
            stage_cc.stage(self.game, self.root)

    def test_refuse_overlap_or_existing_base_workspace(self):
        self.root.mkdir()
        (self.root / 'work').mkdir()
        for target in (self.game, self.game / 'cc', self.game.parent, self.root):
            with self.subTest(target=target), self.assertRaises(SystemExit):
                stage_cc.stage(self.game, target)
        self.assertFalse((self.root / 'game').exists())

    def test_refuse_missing_expansion_data(self):
        (self.game / 'Data/genie_x1.dat').write_bytes(b'')
        with self.assertRaises(SystemExit):
            stage_cc.stage(self.game, self.root)
        self.assertFalse(self.root.exists())

    def test_refuse_missing_shared_archive(self):
        (self.game / 'Data/terrain.drs').unlink()
        with self.assertRaisesRegex(SystemExit, 'terrain.drs'):
            stage_cc.stage(self.game, self.root)
        self.assertFalse(self.root.exists())

    def test_refuse_incomplete_resume(self):
        stage_cc.stage(self.game, self.root)
        (self.root / 'game' / 'Data/graphics_x1.drs').unlink()
        with self.assertRaises(SystemExit):
            stage_cc.stage(self.game, self.root)

    def test_check_edition_before_copy(self):
        self.exe.write_bytes(image(0x3C03FD69, 0x232881))
        stage_cc.check_image(self.exe, False)
        for bad in (self.exe.read_bytes(), image(0x3CF57142, 0x232881),
                    image(0x3C03FD69, 0x236601), b'MZ'):
            self.exe.write_bytes(bad)
            with self.subTest(header=bad[:2]), self.assertRaises(SystemExit):
                stage_cc.stage(self.game, self.root)
            self.assertFalse(self.root.exists())

    def unwraps_to(self, data):
        def fake(src, dst):
            if data:
                Path(dst).write_bytes(data)
            return bool(data)
        return mock.patch.object(stage_cc, 'unwrap', fake)

    def test_unwrap_steams_copy_into_work_only(self):
        wrapped = bytes(image(0x3CF57142, 0x3B12F0, b'.bind'))
        self.exe.write_bytes(wrapped)
        plain = bytes(image(0x3CF57142, 0x236601))
        with self.unwraps_to(plain):
            for _ in ('stage', 'resume'):
                stage_cc.stage(self.game, self.root)
                self.assertEqual((self.root / 'work' / stage_cc.EXE).read_bytes(), plain)
                self.assertEqual((self.root / 'game' / stage_cc.EXE).read_bytes(), wrapped)
                self.assertEqual(self.exe.read_bytes(), wrapped)
        with self.assertRaisesRegex(SystemExit, 'Steam still wraps'):
            stage_cc.check_image(self.exe, True)

    def test_refuse_unknown_wrapper_or_wrong_build_inside(self):
        self.exe.write_bytes(image(0x3CF57142, 0x3B12F0, b'.bind'))
        for inside, why in ((None, 'could not undo'),
                            (image(0x3CF57142, 0x232881), 'unsupported build'),
                            (self.exe.read_bytes(), 'Steam still wraps')):
            with self.subTest(why), self.unwraps_to(inside), self.assertRaisesRegex(SystemExit, why):
                stage_cc.stage(self.game, self.root)
            self.assertFalse(self.root.exists())


if __name__ == '__main__':
    unittest.main()
