"""Check the shared HTML build and the iOS icon/manifest delivery contract."""
from html.parser import HTMLParser
import base64
import gzip
import json
import re
import struct
from build_web import ROOT, build_pages


class Page(HTMLParser):
    def __init__(self, source):
        super().__init__()
        self.ids, self.refs, self.meta = set(), [], {}
        self.feed(source)

    def handle_starttag(self, tag, attrs):
        attrs = dict(attrs)
        if "id" in attrs:
            assert attrs["id"] not in self.ids, attrs["id"]
            self.ids.add(attrs["id"])
        if tag in ("script", "link", "img"):
            self.refs.extend(attrs[key] for key in ("src", "href") if key in attrs)
        if tag == "meta" and "name" in attrs:
            self.meta[attrs["name"]] = attrs.get("content")


build_pages()
page_header = (ROOT / "include/generated/app_page.h").read_text()
embedded = gzip.decompress(bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", page_header))).decode()
native = Page(embedded)
standalone = Page((ROOT / "tools/simulator.html").read_text(encoding="utf-8"))
preview_manifest_url = next(ref for ref in standalone.refs if ref.startswith("data:application/manifest+json;base64,"))
preview_manifest = base64.b64decode(preview_manifest_url.split(",", 1)[1]).decode()
assert native.meta["apple-mobile-web-app-capable"] == "yes"
assert native.meta["apple-mobile-web-app-title"] == "Kyber"
assert "viewport-fit=cover" in native.meta["viewport"]
assert all(ref.startswith("data:") for ref in standalone.refs), standalone.refs
assert "window.SaberPreviewSocket = PreviewSocket" not in embedded
assert {"saberScene", "brightness", "soundNav", "effectsNav", "settingsDialog"} <= native.ids
assert {"soundFont", "createProfile", "duplicateProfile", "wizardDialog", "wizardFinish"} <= native.ids
assert "newProfile" not in native.ids  # Creation lives only in the profile library.
for script in ("app.js", "profile_wizard.js"):
    ids = set(re.findall(r"\$\(['\"]([^'\"]+)['\"]\)", (ROOT / "web" / script).read_text(encoding="utf-8")))
    assert ids <= native.ids, (script, ids - native.ids)

manifest = json.loads((ROOT / "web/manifest.webmanifest").read_text())
assert manifest["display"] == "standalone" and manifest["start_url"] == "/"
server = (ROOT / "src/app_mode.cpp").read_text(encoding="utf-8")
routes = set(re.findall(r'http\.on\("([^"]+)"', server))
assert set(native.refs) <= routes, set(native.refs) - routes
assert {item["src"] for item in manifest["icons"]} <= routes

icons_header = (ROOT / "include/generated/app_icons.h").read_text()
for filename, symbol, expected in [("apple-touch-icon.png", "APP_TOUCH_ICON", 180),
                                    ("icon-192.png", "APP_ICON_192", 192),
                                    ("favicon.png", "APP_FAVICON", 32)]:
    raw = (ROOT / "web/icons" / filename).read_bytes()
    assert raw[:8] == b"\x89PNG\r\n\x1a\n"
    assert struct.unpack(">II", raw[16:24]) == (expected, expected)
    offset = 8
    while offset < len(raw):
        length = struct.unpack(">I", raw[offset:offset + 4])[0]
        assert raw[offset + 4:offset + 8] != b"tRNS", "Home-screen icons must be opaque"
        offset += length + 12
    array = re.search(symbol + r"\[\] PROGMEM = \{(.*?)\};", icons_header, re.S).group(1)
    assert bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", array)) == raw
    encoded = base64.b64encode(raw).decode()
    assert any(encoded in ref for ref in standalone.refs) or encoded in preview_manifest

print("Web tests passed: self-contained simulator, iOS metadata, opaque icon sizes, embedded bytes and server/manifest routes.")

# The photographic hilt must ship to both targets without a runtime dependency.
hilt = (ROOT / "web/images/saber-hilt.webp").read_bytes()
assert hilt[:4] == b"RIFF" and hilt[8:12] == b"WEBP"
assert "/images/saber-hilt.webp" in native.refs
assert "data:image/webp;base64," + base64.b64encode(hilt).decode() in standalone.refs
media_header = (ROOT / "include/generated/app_media.h").read_text()
assert bytes(int(value, 16) for value in re.findall(r"0x([0-9a-f]{2})", media_header)) == hilt
assert "image/webp" in server
print("Hilt asset passed: native route, embedded bytes and standalone image match.")
