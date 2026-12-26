"""Exercise the compiled C converter in isolated working directories."""
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
PROGRAM = ROOT / ("bmp_to_ascii.exe" if os.name == "nt" else "bmp_to_ascii")
SAMPLE = (ROOT / "input.bmp").read_bytes()


class BitmapTests(unittest.TestCase):
    def convert(self, data, success=True):
        with tempfile.TemporaryDirectory() as folder:
            work = Path(folder)
            if data is not None:
                (work / "input.bmp").write_bytes(data)
            run = subprocess.run([PROGRAM], cwd=folder, capture_output=True,
                                 text=True, timeout=5)
            if not success:
                self.assertEqual(run.returncode, 1)
                self.assertFalse((work / "output.txt").exists())
                return
            self.assertEqual(run.returncode, 0, run.stderr)
            self.assertEqual(run.stdout, (work / "output.txt").read_text())
            return run.stdout

    def test_sample_matches_reference(self):
        output = self.convert(SAMPLE)
        self.assertEqual(output, (ROOT / "docs/example-output.txt").read_text())
        self.assertEqual(output.count("##"), 46)

    def test_all_sample_pixels(self):
        rows = self.convert(SAMPLE).splitlines()
        offset = struct.unpack_from("<I", SAMPLE, 10)[0]
        for y in range(32):
            raw = SAMPLE[offset + 8*y:offset + 8*(y+1)]
            bits = "".join(format(b, "08b") for b in raw)
            self.assertEqual(rows[y], "".join("##" if b == "1" else "  " for b in bits))

    def test_bottom_up_and_padding(self):
        # Nine pixels need two bytes and two padding bytes per stored row.
        header = bytearray(SAMPLE[:62])
        struct.pack_into("<I", header, 2, 70)
        struct.pack_into("<ii", header, 18, 9, 2)
        struct.pack_into("<I", header, 34, 0)
        data = header + bytes([0x00, 0x80, 0xff, 0xff, 0x80, 0, 0xff, 0xff])
        output = self.convert(data)
        self.assertEqual(output.splitlines()[:2], ["##" + " "*16, " "*16 + "##"])
        self.assertIn("Image size: 8 bytes", output)

    def test_incomplete_files(self):
        for data in (None, SAMPLE[:30], SAMPLE[:-1]):
            self.convert(data, success=False)

    def test_unsupported_inputs(self):
        for offset, value in [(0, 0), (10, 10), (18, 0), (28, 24), (30, 1)]:
            modified = bytearray(SAMPLE)
            modified[offset] = value
            with self.subTest(offset=offset):
                self.convert(modified, success=False)


if __name__ == "__main__":
    unittest.main()
