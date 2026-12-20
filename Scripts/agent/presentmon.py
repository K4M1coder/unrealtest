"""Install or verify the pinned standalone PresentMon for E18. No implicit downloads."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import urllib.request

VERSION = "2.6.1"
NAME = f"PresentMon-{VERSION}-x64.exe"
URL = f"https://github.com/GameTechDev/PresentMon/releases/download/v{VERSION}/{NAME}"
SHA256 = "809c339627136cb618b1c702a330045614d90bed42a9a4c74f0d817d8142845a"


def verify(path):
    if hashlib.sha256(path.read_bytes()).hexdigest() != SHA256:
        raise SystemExit(f"Unexpected SHA-256: {path}. Refusing to run or overwrite.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--install", action="store_true", help="Download if missing")
    args = parser.parse_args()
    path = Path(os.environ["LOCALAPPDATA"]) / "Programs" / "PresentMon" / NAME
    if not path.exists():
        if not args.install:
            raise SystemExit(f"Missing {path}. Run with --install after download approval.")
        path.parent.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryDirectory(dir=path.parent) as temp:
            staged = Path(temp) / NAME
            with urllib.request.urlopen(URL, timeout=60) as response, staged.open("wb") as out:
                shutil.copyfileobj(response, out)
            verify(staged)
            staged.rename(path)
    verify(path)
    # This release prints its version with --help and returns 1 for help.
    help_result = subprocess.run([str(path), "--help"], capture_output=True, timeout=10)
    banner = f"PresentMon {VERSION}"
    if banner.encode() not in help_result.stdout + help_result.stderr:
        raise SystemExit("Unexpected PresentMon banner")
    print(banner, "SHA-256 OK")
    print(path)


if __name__ == "__main__":
    main()
