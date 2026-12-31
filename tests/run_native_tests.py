"""Run each standalone Unity test without changing the existing directory layout."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TEST_ROOT = ROOT / "tests" / "native"
PIO = Path(sys.executable).parent / "pio.exe"
if not PIO.exists():
    PIO = Path.home() / ".platformio" / "penv" / "Scripts" / "pio.exe"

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
