"""Build the HOME Menu installer from the devkitARM ELF."""

import argparse
import hashlib
from pathlib import Path
import re
import struct
import subprocess
import wave
import zlib


ROOT = Path(__file__).resolve().parents[1]


def png(path, width, height, rows, color_type=2):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    path.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, color_type, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(b"".join(b"\0" + row for row in rows)))
        + chunk(b"IEND", b"")
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--makerom", default="makerom")
    parser.add_argument("--bannertool", default="bannertool")
    args = parser.parse_args()
    version = re.search(r"^APP_VERSION\s*:=\s*(\d+\.\d+\.\d+)$",
                        (ROOT / "Makefile").read_text(), re.M).group(1)
    major, minor, micro = version.split(".")
    if not (ROOT / "poket-music.elf").is_file():
        raise SystemExit("Run make first to build poket-music.elf.")
    work = ROOT / "build" / "cia"
    work.mkdir(parents=True, exist_ok=True)
    release = ROOT / "build" / "release"
    release.mkdir(parents=True, exist_ok=True)
    assets = ROOT / "assets" / "ui"
    with wave.open(str(work / "banner.wav"), "wb") as sound:
        sound.setparams((1, 2, 22050, 0, "NONE", ""))
        sound.writeframes(b"\0\0" * 5512)
    subprocess.run([args.bannertool, "makesmdh", "-s", "Poket Music", "-l",
                    f"Your music in your pocket. v{version}", "-p", "@andressdvx",
                    "-i", assets / "home-icon.png", "-o", work / "icon.smdh", "-f", "visible"], check=True)
    subprocess.run([args.bannertool, "makebanner", "-i", assets / "home-banner.png",
                    "-a", work / "banner.wav", "-o", work / "banner.bnr"], check=True)
    temporary = work / "poket-music.cia"
    subprocess.run([args.makerom, "-f", "cia", "-target", "t", "-exefslogo",
                    "-elf", ROOT / "poket-music.elf", "-rsf", ROOT / "packaging" / "poket-music.rsf",
                    "-icon", work / "icon.smdh", "-banner", work / "banner.bnr",
                    "-major", major, "-minor", minor, "-micro", micro, "-o", temporary], check=True)
    package = release / "poket-music.cia"
    temporary.replace(package)
    digest = hashlib.sha256(package.read_bytes()).hexdigest()
    package.with_suffix(".cia.sha256").write_text(f"{digest}  {package.name}\n", encoding="ascii")
    print(package)


if __name__ == "__main__":
    main()
