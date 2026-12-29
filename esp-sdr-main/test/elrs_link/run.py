"""Builds and runs the test for both protocol versions: python run.py [compiler, default gcc]"""

import subprocess
import sys
import tempfile
from pathlib import Path

here = Path(__file__).resolve().parent
source = here.parents[1] / "main" / "targets" / "esp32s3"
compiler = sys.argv[1] if len(sys.argv) > 1 else "gcc"
failed = False
with tempfile.TemporaryDirectory() as folder:
    for version in (3, 4):
        program = Path(folder) / f"test{version}.exe"
        subprocess.run(
            [compiler, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", f"-DELRS_VERSION={version}", f"-I{source}",
             str(here / "test_elrs_link.c"), str(source / "elrs_link.c"), "-o", str(program)],
            check=True,
        )
        failed |= subprocess.run([str(program), str(here / "vectors" / f"elrs{version}.txt")]).returncode != 0
sys.exit(failed)
