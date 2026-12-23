"""Refusal contract of the Windows package notice gate (tools only; no build needed).

Run: python tests/windows_notices_test.py [-v]
Stage-level cases need the MSYS2 MinGW toolchain (C:/msys64/mingw64 or GBCLLR_TEST_GCC).
"""
import io
import os
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
import zipfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import static_notices  # noqa: E402
import windows_notices  # noqa: E402

GCC = Path(os.environ.get('GBCLLR_TEST_GCC', 'C:/msys64/mingw64/bin/gcc.exe'))


def pe(payload=b''):
    """A minimal readable PE image (no sections, no symbols) followed by payload bytes."""
    header = bytearray(0x40)
    header[:2] = b'MZ'
    header[0x3c:0x40] = (0x40).to_bytes(4, 'little')
    return bytes(header) + b'PE\0\0' + bytes(20) + payload


class StaticScan(unittest.TestCase):
    catalog = static_notices.load_catalog()

    def test_unknown_static_component_refused(self):
        with self.assertRaisesRegex(ValueError, 'contains zstd code'):
            static_notices.third_party(pe(b'\0ZSTD_decompressStream\0'), 'other.exe', ROOT, self.catalog)

    def test_unreadable_program_refused(self):
        for data in (b'', b'not a program', b'MZ' + bytes(0x3e) + b'\xff\xff\xff\x7f'):
            with self.assertRaisesRegex(ValueError, 'cannot read program'):
                static_notices.third_party(data, 'gbcllr-run.exe', ROOT, self.catalog)

    def test_program_whose_evidence_vanished_refused(self):
        with self.assertRaisesRegex(ValueError, 'expected component .* not detected'):
            static_notices.third_party(pe(), 'gbcllr-run.exe', ROOT, self.catalog)

    def test_changed_committed_notice_refused(self):
        with tempfile.TemporaryDirectory() as folder:
            shutil.copytree(static_notices.CATALOG, folder, dirs_exist_ok=True)
            target = Path(folder) / 'stb-LICENSE.txt'
            target.write_bytes(target.read_bytes() + b'changed')
            with self.assertRaisesRegex(ValueError, 'committed notice differs'):
                static_notices.third_party(pe(b'\0stbtt_InitFont\0'), 'other.exe', ROOT, self.catalog, folder)

    def test_import_thunks_are_not_static_evidence(self):
        self.assertEqual(static_notices.toolchain_evidence(pe()), {})


class EngineLicences(unittest.TestCase):
    def test_missing_listed_text_refused(self):
        import package_game
        with tempfile.TemporaryDirectory() as folder:
            engine, licences = Path(folder) / 'engine', Path(folder) / 'licenses'
            licences.mkdir()
            for relative, _ in package_game.ENGINE_LICENCES:
                (engine / relative).parent.mkdir(parents=True, exist_ok=True)
                (engine / relative).write_text('text')
            for relative in package_game.ENGINE_LICENCE_FOLDERS:
                (engine / relative).mkdir(parents=True, exist_ok=True)
                (engine / relative / 'LICENSE').write_text('text')
            for relative in package_game.ENGINE_DONOR_NOTICES:
                (engine / relative).mkdir(parents=True, exist_ok=True)
                (engine / relative / 'donor.txt').write_text('text')
            package_game.copy_engine_licences(engine, licences)  # Complete: accepted.
            (engine / 'third_party/sameboy/LICENSE').unlink()
            with self.assertRaisesRegex(ValueError, 'missing licence text: third_party/sameboy/LICENSE'):
                package_game.copy_engine_licences(engine, licences)
            (engine / 'third_party/sameboy/LICENSE').write_text('text')
            (engine / 'third_party/boost-context/LICENSE').unlink()
            with self.assertRaisesRegex(ValueError, 'missing licence text in third_party/boost-context'):
                package_game.copy_engine_licences(engine, licences)


class LauncherFile(unittest.TestCase):
    def test_title_file_is_optional_and_copied_unchanged(self):
        import package_game
        with tempfile.TemporaryDirectory() as folder:
            title, root = Path(folder) / 'title', Path(folder) / 'package'
            title.mkdir()
            root.mkdir()
            package_game.copy_launcher_file(title / 'games.json', root)  # None: nothing added.
            self.assertEqual(list(root.iterdir()), [])
            data = '{"name": "Pokémon"}\n'.encode('utf-8')
            (title / 'recomplauncher.json').write_bytes(data)
            package_game.copy_launcher_file(title / 'games.json', root)
            self.assertEqual((root / 'recomplauncher.json').read_bytes(), data)


@unittest.skipUnless(GCC.is_file(), 'MSYS2 MinGW toolchain required')
class StageGate(unittest.TestCase):
    def stage(self, files):
        folder = Path(tempfile.mkdtemp(prefix='notices-é-'))  # Non-ASCII stage path.
        self.addCleanup(shutil.rmtree, folder, True)
        for name, data in files.items():
            (folder / name).parent.mkdir(parents=True, exist_ok=True)
            (folder / name).write_bytes(data)
        return folder

    def gate(self, files):
        return windows_notices.stage_notices(self.stage(files), {'CMAKE_C_COMPILER': str(GCC)})

    def test_unknown_dll_refused(self):
        with self.assertRaisesRegex(ValueError, 'No licence attribution for bundled Windows runtime: helper.dll'):
            self.gate({'helper.dll': pe(b'unknown')})

    def test_unknown_executable_refused(self):
        with self.assertRaisesRegex(ValueError, 'binary has no licence attribution: tools/helper.exe'):
            self.gate({'tools/helper.exe': pe(b'unknown')})

    def test_unreadable_program_refused(self):
        with self.assertRaisesRegex(ValueError, 'cannot read program gbcllr-run.exe'):
            self.gate({'gbcllr-run.exe': b'MZ but not a PE image'})

    def test_configured_program_keeps_required_component_checks(self):
        stage=self.stage({'another-game.exe':pe()})
        with self.assertRaisesRegex(ValueError,'expected component .* not detected'):
            windows_notices.stage_notices(stage,{'CMAKE_C_COMPILER':str(GCC)},programs=('another-game.exe',))

    def test_native_archive_member_refused(self):
        buffer = io.BytesIO()
        with zipfile.ZipFile(buffer, 'w') as archive:
            archive.writestr('readme.txt', 'credit')
            archive.writestr('inner/helper.pyd', pe())
        with self.assertRaisesRegex(ValueError, 'native archive member with no attribution: .*helper.pyd'):
            self.gate({'native-data/resources/mm3/patch.zip': buffer.getvalue()})

    def test_changed_python_executable_refused(self):
        with self.assertRaisesRegex(ValueError, 'Unknown or modified Windows redistribution member: native-data/python/python.exe'):
            self.gate({'native-data/python/python.exe': pe(b'changed')})

    def test_unlisted_python_file_refused(self):
        with self.assertRaisesRegex(ValueError, 'Unknown or modified Windows redistribution member: native-data/python/extra.dat'):
            self.gate({'native-data/python/extra.dat': b'data'})

    def test_font_without_licence_refused(self):
        with self.assertRaisesRegex(ValueError, 'asset has no licence or credit entry: assets/fonts/Other.ttf'):
            self.gate({'assets/fonts/Other.ttf': b'\0\1\0\0font'})

    def test_licences_copied_as_bytes_and_manifest_utf8(self):
        stage = self.stage({})
        windows_notices.stage_notices(stage, {'CMAKE_C_COMPILER': str(GCC)})
        manifest = (stage / 'licenses/windows/packages.tsv').read_bytes()
        manifest.decode('utf-8')
        self.assertNotIn(b'\r\n', manifest)
        for path in (stage / 'licenses/windows').rglob('*'):
            if path.is_file() and path.name not in ('packages.tsv', 'static-code.json', 'README.txt'):
                break
        else:
            self.fail('no licence text staged')


if __name__ == '__main__':
    # CTest SKIP_RETURN_CODE: the stage-gate cases need the MSYS2 MinGW gcc;
    # without it this contract is reported as skipped, never as passed.
    result = unittest.main(exit=False).result
    if not result.wasSuccessful():
        sys.exit(1)
    if any(isinstance(case, StageGate) for case, _ in result.skipped):
        print(f'SKIPPED: stage-gate cases need the MSYS2 MinGW gcc ({GCC}); set GBCLLR_TEST_GCC', file=sys.stderr)
        sys.exit(77)
