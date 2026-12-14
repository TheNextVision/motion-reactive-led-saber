# Kyber App-Icon

Das Icon wurde mit dem eingebauten Imagegen-Werkzeug erzeugt und in das Projekt kopiert.
Die Originaldatei bleibt erhalten; die Webversionen sind daraus skalierte, optimierte PNGs.

| Datei | Verwendung |
| --- | --- |
| `assets/icons/kyber-source.png` | Unverändertes generiertes Original |
| `web/icons/apple-touch-icon.png` | 180 × 180, deckendes PNG für den iOS-Home-Bildschirm |
| `web/icons/icon-192.png` | 192 × 192, Web-App-Manifest |
| `web/icons/favicon.png` | 32 × 32, Browser-Symbol |
| `web/icons/icon-512.png` | 512 × 512, zusätzliche Projektdatei; nicht in die Firmware eingebettet |

`tools/build_web.py` packt die drei benötigten Icons in den Flash-Header. Im eigenständigen
Simulator sind dieselben Dateien als Data-URLs eingebettet. Der ESP liefert das Touch-Icon unter
`/apple-touch-icon.png` und `/apple-touch-icon-precomposed.png`. Die Seite enthält Touch-Icon,
kurzen Home-Bildschirm-Titel, Standalone-Metadaten und ein Manifest. Die Ecken werden dem
Betriebssystem überlassen. Das Layout berücksichtigt `safe-area-inset-*` und `viewport-fit=cover`.

Auf dem iPhone zuerst mit dem Saber-WLAN verbinden und die Seite **in Safari** öffnen.
Während WLAN noch aktiv ist: **Teilen → Zum Home-Bildschirm**. Das App-Symbol stellt keine
Verbindung zum ausgeschalteten ESP her; für die Bedienung weiterhin den WLAN-Modus aktivieren.
Bei alten Web-Clips kann erneutes Hinzufügen nötig sein, damit iOS das neue Icon übernimmt.
Die Installation auf einem echten iPhone ist noch zu prüfen.

Grundlage: [Apple: Configuring Web Applications](https://developer.apple.com/library/archive/documentation/AppleApplications/Reference/SafariWebContent/ConfiguringWebApplications/ConfiguringWebApplications.html).

## Verwendeter Generierungs-Prompt

Eingebauter Imagegen-Modus, kein API-/CLI-Fallback; deckender Hintergrund:

> Use case: logo-brand. Asset: production iOS home screen app icon for a mobile lightsaber controller called KYBER. Create one square 1024x1024 opaque image with a full bleed near-black navy background. A single centered upright futuristic lightsaber hilt in polished dark gunmetal and restrained silver, geometric clear silhouette, one luminous cyan-blue circular power switch, short bright electric cyan blade rising upward. Symmetric composition, premium cinematic sci-fi instrument aesthetic, restrained blue halo and subtle concentric ring, high contrast and extremely legible at 60 pixels. Keep generous 15 percent padding for iOS rounded-square crop, no pre-rounded corners, no frame, no lettering, no text, no Bluetooth logo, no numbers, no watermark. Render as a finished clean iconic 3D symbol, not a photograph of a phone or an app mockup. Avoid tiny busy mechanical detailing and excessive glow.
