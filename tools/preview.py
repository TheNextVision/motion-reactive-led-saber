"""Serve the shared HTML simulator locally; no packages or ESP required."""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit
from build_web import ROOT, build_pages


class PreviewHandler(BaseHTTPRequestHandler):
    def do_GET(self):
        path = self.path.split("?", 1)[0]
        if path == "/images/saber-hilt.webp":
            content = (ROOT / "web/images/saber-hilt.webp").read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "image/webp")
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            self.wfile.write(content)
            return
        icons = {"/apple-touch-icon.png": "apple-touch-icon.png", "/apple-touch-icon-precomposed.png": "apple-touch-icon.png",
                 "/icons/icon-192.png": "icon-192.png", "/favicon.png": "favicon.png"}
        if path in icons or path == "/manifest.webmanifest":
            content = (ROOT / "web/icons" / icons[path]).read_bytes() if path in icons else (ROOT / "web/manifest.webmanifest").read_bytes()
            self.send_response(200)
            self.send_header("Content-Type", "image/png" if path in icons else "application/manifest+json")
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            self.wfile.write(content)
            return
        if self.path.split("?", 1)[0] == "/mobile":
            query = parse_qs(urlsplit(self.path).query)
            try:
                width = max(320, min(480, int(query.get("width", [390])[0])))
                height = max(568, min(1024, int(query.get("height", [844])[0])))
            except ValueError:
                width, height = 390, 844
            content = f'<!doctype html><html><head><meta name="viewport" content="width=device-width,initial-scale=1"><title>Saber mobile preview</title></head><body style="margin:0;display:grid;place-items:center;background:#01050b"><iframe title="Mobile Saber-Vorschau" src="/simulator.html" style="width:{width}px;max-width:100vw;height:{height}px;border:1px solid #243e5d"></iframe></body></html>'.encode()
            self.send_response(200)
            self.send_header("Content-Type", "text/html; charset=utf-8")
            self.send_header("Content-Length", str(len(content)))
            self.end_headers()
            self.wfile.write(content)
            return
        if self.path.split("?", 1)[0] not in ("/", "/simulator.html"):
            self.send_error(404)
            return
        build_pages()
        content = (ROOT / "tools/simulator.html").read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(content)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()
    build_pages()
    server = ThreadingHTTPServer(("127.0.0.1", args.port), PreviewHandler)
    print(f"Saber-Simulator: http://127.0.0.1:{args.port}/", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
