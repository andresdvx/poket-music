"""Write a PNG for FBI Remote Install from a CIA download URL."""

import argparse
from pathlib import Path
from urllib.parse import urlsplit

import qrcode

from build_cia import png


def write_qr(url, output):
    target = urlsplit(url)
    if target.scheme not in ("http", "https") or not target.netloc or not target.path.endswith(".cia"):
        raise ValueError("Use an HTTP(S) URL to a .cia file")
    code = qrcode.QRCode(border=4)
    code.add_data(url)
    matrix = code.get_matrix()
    scale = 12
    side = len(matrix) * scale
    rows = (bytes(0 if cell else 255 for cell in row for _ in range(scale)) for row in matrix)
    output.parent.mkdir(parents=True, exist_ok=True)
    png(output, side, side, (row for row in rows for _ in range(scale)), color_type=0)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("url")
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        write_qr(args.url, args.output)
    except ValueError as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
