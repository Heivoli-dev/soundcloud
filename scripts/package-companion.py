"""Package native desktop output without losing macOS symlinks or executable bits."""
from pathlib import Path
import os
import shutil
import subprocess
import zipfile
root = Path(__file__).resolve().parents[1]
platform = os.environ.get("PLATFORM", "macOS" if os.sys.platform == "darwin" else "Windows")
dist = root / "companion" / "dist"
archive = root / "companion" / f"SoundCloud-Companion-{platform}.zip"
if platform == "macOS":
    subprocess.run(["ditto", "-c", "-k", "--sequesterRsrc", "--keepParent", str(dist / "SoundCloud Companion.app"), str(archive)], check=True)
else:
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as output:
        for path in (dist / "SoundCloud Companion").rglob("*"):
            if path.is_file():
                output.write(path, path.relative_to(dist))
print(archive)
