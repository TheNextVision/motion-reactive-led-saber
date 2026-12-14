# Lichtschwertgriff für die mobile App

Der Griff wurde mit dem eingebauten Imagegen-Werkzeug im Modus `background-extraction`
aus der vom Nutzer bereitgestellten UI-Vorlage freigestellt. Das unveränderte Ergebnis
liegt in `assets/saber/hilt-cutout-source.png`.

`web/images/saber-hilt.webp` ist die für das Display zugeschnittene und skalierte
Version mit erhaltenem Alphakanal (160 × 961 Pixel, ca. 52 kB). Der Beschnitt entfernt
den transparenten Rand; die Hardware-Datei ist nicht vom Bild im Temp-Verzeichnis abhängig.

Der ESP liefert das Bild als `image/webp` aus dem Flash unter `/images/saber-hilt.webp`.
`tools/build_web.py` bettet dieselben Bytes als Data-URL in den eigenständigen Simulator
ein. Weder SD-Karte noch Internetverbindung werden zum Laden der Grafik benötigt.

Die Klinge ist ein eigenes CSS-Element hinter dem Griff: ihre Basis sitzt im Emitter,
sie reicht über den oberen App-Rand hinaus und reagiert auf Farbe, Helligkeit und Vorschau.
Der Schalter liegt transparent über dem bereits im Bild enthaltenen Power-Knopf.
Auf kleinen Displays wird die Seite scrollbar, statt Griff und Bedienelemente zu stark
zu verkleinern. Die Audio-Pipeline wird durch diese Darstellung nicht verändert.

HUD und Boden sind inline gezeichnete SVGs innerhalb von `.saber-assembly`.
Dadurch skalieren beide mit demselben Griffbild: Das HUD-Zentrum liegt wie der
unsichtbare Vorschau-Schalter bei 44,8 % der Griffhöhe; die seitlichen blauen
Bogensegmente bleiben fest ausgerichtet. Die Bodenellipse hat ihren Kontaktpunkt
bei SVG-y = 112, etwas vor der Ellipsenmitte. Schwache hintere Ringe, unterbrochene
helle Vorderkanten und ein Kontaktschatten geben der Projektion ihre Tiefe.

Der separat markierte CSS-Block `Optional hologram animation trial` bewegt zwei
äußere Strichringe langsam gegeneinander und lässt einzelne Hintergrundspuren
gelegentlich aufleuchten. Zum Zurücknehmen genügt es, diesen Block zu entfernen.
Die hellen seitlichen Bögen bleiben fest; `prefers-reduced-motion` deaktiviert
auch diese zusätzlichen Animationen.

Die Spiegelung verwendet über `app.js` dieselbe Bildquelle wie der Griff, spiegelt
sie vertikal ohne Stauchung und blendet sie mit einer leicht unscharfen CSS-Maske
nach unten aus. Es wird keine zweite Bilddatei übertragen oder im Simulator
eingebettet. Holo-Beleuchtung und Boden bleiben unabhängig von der Klingenfarbe blau.

Verwendeter Prompt (built-in Imagegen, transparente Ausgabe):

```text
Use case: background-extraction
Asset type: transparent lightsaber hilt cutout for a mobile web control UI.
Input image 1 is the EDIT TARGET, a mobile UI mockup. Extract ONLY the central upright metallic lightsaber HILT from this image, from its top emitter rim to its bottom pommel. Preserve its exact design, silhouette, straight front-facing orientation, silver/chrome and warm gold materials, black ribbed grip, blue circular power button, all grooves and lighting details. Do not redraw a different hilt. REMOVE the entire surrounding UI, all text, icons, background, circular HUD rings, floor, shadow/reflection and the luminous blade. The top emitter opening must end cleanly so a colored blade can be drawn behind it in HTML. Output one isolated hilt, vertical and centered, filling the image height with only a small transparent margin. Narrow portrait composition around the object, no side objects. Actual transparent alpha background, not a checkerboard painted in the image. No new labels, no logo, no watermark. Preserve the reference product geometry faithfully.
```
