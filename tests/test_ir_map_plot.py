import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


SCRIPT = Path(__file__).resolve().parents[1] / "ir_map_plot" / "ir_map_plot.py"


class PlotSmokeTest(unittest.TestCase):
    def test_dense_grid_maps(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory)
            lines = []
            for y in range(4):
                for x in range(4):
                    voltage = 0.03 + x * 0.001 if y % 2 == 0 else 1.02 - x * 0.001
                    lines.append(f"+ Nv1_{x * 100}_{y * 100} = {voltage}\n")
            (path / "nodes.ic0").write_text("".join(lines))
            subprocess.run([sys.executable, str(SCRIPT), "nodes.ic0"],
                           cwd=path, check=True, capture_output=True, text=True)
            effective = (path / "eff_voltage_nom_abs.txt").read_text().splitlines()
            gradient = (path / "voltage_nom_gradient_x.txt").read_text().splitlines()
            self.assertEqual(len(effective), 12)
            self.assertEqual(len(gradient), 16)
            self.assertAlmostEqual(float(effective[0].split(",")[1]), 0.06 / 1.05)
            self.assertAlmostEqual(float(gradient[0].split(",")[1]), 0.001 / 1.05)
            self.assertTrue((path / "voltage_nom_gradient.png").is_file())


if __name__ == "__main__":
    unittest.main()
