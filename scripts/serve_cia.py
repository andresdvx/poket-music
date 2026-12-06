"""Serve only Poket Music's CIA on a private LAN and generate its FBI QR."""

import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from ipaddress import IPv4Address, IPv4Network
from pathlib import Path

from build_cia import ROOT
from make_fbi_qr import write_qr


LAN = tuple(map(IPv4Network, ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")))
ROUTE = "/poket-music.cia"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ip", required=True, type=IPv4Address, help="IPv4 address of this PC on the LAN")
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    if not any(args.ip in network for network in LAN):
        parser.error("--ip must be a private LAN address")
    package = ROOT / "build" / "release" / "poket-music.cia"
    payload = package.read_bytes()

    class Handler(BaseHTTPRequestHandler):
        def do_HEAD(self):
            self.send_file(False)

        def do_GET(self):
            self.send_file(True)

        def send_file(self, body):
            if self.path != ROUTE:
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", "application/octet-stream")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            if body:
                self.wfile.write(payload)

    with ThreadingHTTPServer((str(args.ip), args.port), Handler) as server:
        url = f"http://{args.ip}:{server.server_port}{ROUTE}"
        qr = Path(package.parent, "poket-music-qr.png")
        write_qr(url, qr)
        print(f"{url}\n{qr}\nPress Ctrl+C to stop.", flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass


if __name__ == "__main__":
    main()
