import importlib.util
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("converter", ROOT / "script/xyce_raw_to_ic0.py")
converter = importlib.util.module_from_spec(spec)
spec.loader.exec_module(converter)


def raw(variables, values, *, points=1, flags="real", plot="DC transfer characteristic"):
    definitions = "".join(f"{i} {name} {kind}\n" for i, (name, kind) in enumerate(variables))
    return (f"Plotname: {plot}\nFlags: {flags}\nNo. Variables: {len(variables)}\n"
            f"No. Points: {points}\nVariables:\n{definitions}Values:\n0 {values}\n")


class RawConverterTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)
        self.source = self.path / "PDN.raw"
        self.output = self.path / "PDN.ic0"
        self.variables = [("sweep", "voltage"), ("NV1_100_200", "voltage"),
                          ("V(NV7_300_400)", "voltage"), ("V1#branch", "current")]

    def test_conversion_and_extractor(self):
        self.source.write_text(raw(self.variables, "0 1.05 0.99 -0.2"))
        self.assertEqual(converter.convert(self.source, self.output), 2)
        text = self.output.read_text()
        self.assertIn("+ Nv1_100_200 = 1.050000000000e+00", text)
        self.assertIn("+ Nv7_300_400 = 9.900000000000e-01", text)
        self.assertNotIn("branch", text)
        # The legacy script returns the final grep's status when nvm is absent.
        subprocess.run(["bash", str(ROOT / "ir_map_plot/extract_nvX.bash"), "PDN.ic0"],
                       cwd=self.path, check=False)
        self.assertIn("Nv1_100_200", (self.path / "PDN_Nv1.ic0").read_text())
        self.assertIn("Nv7_300_400", (self.path / "PDN_Nv7.ic0").read_text())

    def test_name_capitalization(self):
        variables = [("sweep", "voltage"), ("NVM_1_2", "voltage"),
                     ("V(Foo/BAR)", "voltage")]
        self.source.write_text(raw(variables, "0 1 2"))
        converter.convert(self.source, self.output)
        text = self.output.read_text()
        self.assertIn("+ Nvm_1_2 =", text)
        self.assertIn("+ Foo/bar =", text)

    def test_reject_bad_inputs_preserves_output(self):
        cases = [
            raw(self.variables, "0 1 2 3", points=2),
            raw(self.variables, "0 1 2 3", flags="complex"),
            raw(self.variables, "0 1 2 3", plot="Transient Analysis"),
            raw(self.variables, "0 1 2"),
            raw(self.variables, "0 1 2 3 1 4"),
            raw(self.variables, "0 1 1e999 3"),
            raw([("NV1_1_2", "voltage"), ("nv1_1_2", "voltage")], "1 2"),
        ]
        for text in cases:
            with self.subTest(text=text):
                self.source.write_text(text)
                self.output.write_text("original")
                with self.assertRaises(ValueError):
                    converter.convert(self.source, self.output)
                self.assertEqual(self.output.read_text(), "original")

    def test_same_path(self):
        self.source.write_text(raw(self.variables, "0 1 2 3"))
        with self.assertRaises(ValueError):
            converter.convert(self.source, self.source)


if __name__ == "__main__":
    unittest.main()
