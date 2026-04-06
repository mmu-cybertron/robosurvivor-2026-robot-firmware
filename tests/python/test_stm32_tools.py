import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[2]
IMPORT_SCRIPT = REPO_ROOT / "tools" / "import_stm32_tables.py"
VALIDATE_SCRIPT = REPO_ROOT / "tools" / "validate_stm32_tables.py"
SIMULATOR_ROOT = Path("/Users/yoyojun/Documents/GitHub/path-planning-simulator")
SIMULATOR_GENERATED = SIMULATOR_ROOT / "generated" / "stm32"
LOCAL_GENERATED = REPO_ROOT / "generated" / "plans"


class Stm32ToolingTests(unittest.TestCase):
    def test_validate_reports_success_for_simulator_generated_tables(self) -> None:
        result = subprocess.run(
            [sys.executable, str(VALIDATE_SCRIPT), "--tables-dir", str(LOCAL_GENERATED)],
            capture_output=True,
            text=True,
            check=False,
        )

        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        self.assertIn("validation ok", result.stdout.lower())

    def test_validate_rejects_missing_symbols(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            temp_root = Path(tmp_dir)
            for source in LOCAL_GENERATED.glob("*"):
                if source.is_file():
                    shutil.copy2(source, temp_root / source.name)

            broken_header = temp_root / "generated_layouts.h"
            broken_header.write_text(
                broken_header.read_text().replace(
                    "extern const layout_desc_t g_layouts[576];",
                    "extern const layout_desc_t g_layouts[128];",
                )
            )

            result = subprocess.run(
                [sys.executable, str(VALIDATE_SCRIPT), "--tables-dir", str(temp_root)],
                capture_output=True,
                text=True,
                check=False,
            )

            self.assertNotEqual(result.returncode, 0)
            self.assertIn("g_layouts[576]", result.stdout + result.stderr)

    def test_validate_rejects_missing_plan_action_aliases(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            temp_root = Path(tmp_dir)
            for source in LOCAL_GENERATED.glob("*"):
                if source.is_file():
                    shutil.copy2(source, temp_root / source.name)

            plan_header = temp_root / "generated_plan_table.h"
            plan_header.write_text(
                plan_header.read_text().replace(
                    "#define DROP_RESOURCE ACT_DROP_RESOURCE\n",
                    "",
                )
            )

            result = subprocess.run(
                [sys.executable, str(VALIDATE_SCRIPT), "--tables-dir", str(temp_root)],
                capture_output=True,
                text=True,
                check=False,
            )

            self.assertNotEqual(result.returncode, 0)
            self.assertIn("#define DROP_RESOURCE ACT_DROP_RESOURCE", result.stdout + result.stderr)

    def test_import_copies_all_expected_files(self) -> None:
        with tempfile.TemporaryDirectory() as tmp_dir:
            destination = Path(tmp_dir) / "generated" / "plans"
            source_dir = Path(tmp_dir) / "source"
            shutil.copytree(LOCAL_GENERATED, source_dir)
            result = subprocess.run(
                [
                    sys.executable,
                    str(IMPORT_SCRIPT),
                    "--source-dir",
                    str(source_dir),
                    "--destination-dir",
                    str(destination),
                ],
                capture_output=True,
                text=True,
                check=False,
            )

            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertTrue((destination / "generated_layouts.h").exists())
            self.assertTrue((destination / "generated_plan_table.c").exists())
            self.assertTrue((destination / "generated_plan_table_bus_route.c").exists())
            self.assertIn("copied 10 files", result.stdout.lower())


if __name__ == "__main__":
    unittest.main()
