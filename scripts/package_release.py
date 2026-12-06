"""Package and verify the locally built Poket Music 3DSX."""

import hashlib
from pathlib import Path
import re
import struct
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


ROOT = Path(__file__).resolve().parents[1]


def main():
    makefile = (ROOT / "Makefile").read_text(encoding="utf-8")
    version = re.search(r"^APP_VERSION\s*:=\s*(\d+\.\d+\.\d+)\s*$", makefile, re.M)
    if not version:
        raise SystemExit("APP_VERSION is missing or invalid in Makefile")
    version = version.group(1)
    executable = (ROOT / "poket-music.3dsx").read_bytes()
    if len(executable) < 44 or executable[:4] != b"3DSX":
        raise SystemExit("Invalid 3DSX. Run make before packaging.")
    header_size = struct.unpack_from("<H", executable, 4)[0]
    offset, size = struct.unpack_from("<II", executable, 32)
    if header_size < 44 or offset < header_size or offset + size > len(executable):
        raise SystemExit("Missing embedded SMDH")
    smdh = executable[offset:offset + size]
    if not smdh.startswith(b"SMDH") or f"v{version}".encode("utf-16le") not in smdh:
        raise SystemExit("SMDH has the wrong version. Rebuild before packaging.")
    if f"Poket Music {version}".encode("ascii") not in executable:
        raise SystemExit("Application display version does not match Makefile.")

    output = ROOT / "build" / "release"
    output.mkdir(parents=True, exist_ok=True)
    package = output / f"poket-music-v{version}.zip"
    target = "3ds/poket-music/poket-music.3dsx"
    files = {
        target: executable,
        "CHANGELOG.md": (ROOT / "CHANGELOG.md").read_bytes(),
        "README.md": (ROOT / "docs/release-validation.md").read_bytes(),
        "closed-lid-playback.md": (ROOT / "docs/closed-lid-playback.md").read_bytes(),
        "licenses/minimp3.txt": (ROOT / "third_party/minimp3/LICENSE").read_bytes(),
        "licenses/stb.txt": (ROOT / "third_party/stb/LICENSE").read_bytes(),
        "licenses/picojson.txt": (ROOT / "third_party/picojson/LICENSE").read_bytes(),
    }
    for name in ("libctru", "citro2d", "citro3d"):
        files[f"licenses/{name}.txt"] = (ROOT / f"third_party/devkitpro/{name}.txt").read_bytes()
    temporary = package.with_suffix(".zip.tmp")
    with ZipFile(temporary, "w", compression=ZIP_DEFLATED) as archive:
        for name, contents in sorted(files.items()):
            archive.writestr(ZipInfo(name), contents, compress_type=ZIP_DEFLATED, compresslevel=9)
    with ZipFile(temporary) as archive:
        if archive.testzip() or archive.read(target) != executable:
            raise SystemExit("ZIP verification failed")
    temporary.replace(package)
    digest = hashlib.sha256(package.read_bytes()).hexdigest()
    package.with_suffix(".zip.sha256").write_text(f"{digest}  {package.name}\n", encoding="ascii")
    print(package)
    print(digest)


if __name__ == "__main__":
    main()
