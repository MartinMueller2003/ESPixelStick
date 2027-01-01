"""Run Python and native Unity tests, including standalone C++ suites."""
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEST_ROOT = ROOT / "tests" / "native"
PIO = shutil.which("pio")
if not PIO:
    candidates = (
        Path(sys.executable).parent / "pio.exe",
        Path(sys.executable).parent / "pio",
        Path.home() / ".platformio" / "penv" / "Scripts" / "pio.exe",
        Path.home() / ".platformio" / "penv" / "bin" / "pio",
    )
    PIO = next((str(path) for path in candidates if path.exists()), None)

def main():
    sources = sorted(
        source
        for group in ("input", "network", "output", "service", "src")
        for source in (TEST_ROOT / group).glob("test_*.cpp")
    )
    if not sources:
        print("No standalone tests found", file=sys.stderr)
        return 1

    failures = 0
    for source in sources:
        suite = "test_" + source.parent.name + "_" + source.stem.removeprefix("test_")
        destination = TEST_ROOT / suite
        destination.mkdir(exist_ok=True)
        target = destination / source.name
        try:
            target.write_bytes(source.read_bytes())
            for header in source.parent.glob("*.hpp"):
                (destination / header.name).write_bytes(header.read_bytes())
            result = subprocess.run(
                [str(PIO), "test", "-e", "native", "-f", suite],
                cwd=ROOT,
                check=False,
            )
            failures += result.returncode != 0
        finally:
            target.unlink(missing_ok=True)
            for header in source.parent.glob("*.hpp"):
                (destination / header.name).unlink(missing_ok=True)
            destination.rmdir()

    print(f"Standalone suites: {len(sources)}, failures: {failures}")
    return int(failures != 0)

if __name__ == "__main__":
    sys.exit(main())
