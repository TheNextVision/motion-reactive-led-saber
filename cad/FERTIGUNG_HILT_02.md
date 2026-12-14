# Hilt 02 – Schalter und verschraubte Fensterverkleidungen

Stand: 23.10.2026. Ergänzung zu `FERTIGUNG_HILT_01.md`. Für die neue Variante haben die hier beschriebenen Druckteile, die Kabelbohrung und die Dateien in `exports_02/` Vorrang. Die alten Exporte von Hilt 01 bleiben als vorheriger Stand erhalten.

## Was geändert wurde

Der untere Griffbereich erhält einen silber-/chromfarben dargestellten Kragen mit sechs länglichen Fenstern vor einer schwarzen TPU-Unterlage. Oben ersetzt ein silberner Steuerpanzer mit drei länglichen Ausschnitten die bisherige geschlossene Manschette. Davor sitzt ein messing-/goldfarben dargestellter Schalterdeckel. Diese unregelmäßigen Konturen werden vollständig gedruckt; die Drehteile brauchen dafür keine Fräsflächen.

Der vorhandene Core wird nicht geometrisch verändert. Der Pommel bleibt abschraubbar. Die bisherigen Druckteile D01 und D08–D10 sind in der Fusion-Datei ausgeblendet, weil sie vom neuen Aufbau ersetzt werden. D02–D07 sowie D11–D13 bleiben aktiv.

## Separates Schalterbauteil

`Schalter_19mm_M19x1.f3d` ist eine eigenständig bearbeitbare Fusion-Partdatei; zusätzlich liegt eine STEP-Datei vor. Dieselbe Schalterkomponente ist im Hilt bereits platziert. Im separaten Part zeigt die lokale Z-Achse nach vorne zur Betätigungsfläche; Z0 ist die Unterseite des Kopfes, also die Montage-Auflagefläche.

| Geometrie | Umsetzung | Verlässlichkeit |
|---|---|---|
| Kopf außen | Ø21,8 mm | aus der Nutzerzeichnung |
| Kopfstärke | 2,0 mm | aus der Nutzerzeichnung |
| Gewindeschaft | nominal Ø19, Kennzeichnung M19×1 | aus der Nutzerzeichnung |
| axiales Maß hinter dem Kopf | 6,2 mm bis zum gezeichneten Schaftende | gemäß Zeichnungsinterpretation |
| rückwärtige Gesamttiefe | 9,9 mm ab Kopfunterseite | aus der Nutzerzeichnung |
| hinterer Anschlussbereich | 8,4 ×10,1 mm Hüllkontur | nach Rückansicht der Zeichnung interpretiert |
| Kontermutter | SW22, Stärke 2 mm | **angenommen, am Original messen** |
| hinteres rundes Gehäuse | Ø17 mm | **angenäherte Kontur** |
| vordere Tastfläche | Ø16,8 mm | **nur optische Näherung** |

Die maßgeblichen Rundprofile des Schalters sind native Fusion-Skizzen mit Extrusionsfeatures. Die Kopf- und Schaftdurchmesser sind über `SW19_flange_D` und `SW19_thread_D` verknüpft. Die übrigen `SW19_...`-Parameter dokumentieren die Quellmaße; nicht alle sind als treibende Parameter verdrahtet.

M19×1 ist in der installierten Fusion-Gewindetabelle nicht enthalten. Daher wurde kein anderes Gewinde eingesetzt: Der Schaft hat die korrekte nominelle Ø19-Hülle mit gespeicherter M19×1-Gewindeangabe. Die Helix ist am Kaufteil nicht ausmodelliert. Dieses Modell ist eine Einbau-/Hüllraumreferenz und keine Zeichnung zum Nachfertigen des Schalters.

Die vier Anschlüsse sind geometrisch zusammengefasst. Ihre elektrische Belegung und die genaue Form der Löt-/Kabelanschlüsse sind aus der Zeichnung nicht ableitbar. Insbesondere werden die Ziffern 1–4 keiner elektrischen Funktion zugeordnet.

## Einbau und Zugänglichkeit

Die Schalterachse liegt bei **Z103,5 mm**, radial auf der **+X-Seite** des bisherigen Core-Bezugssystems. Der Schalter sitzt in einem äußeren Gehäuse, damit sein rückwärtiger Aufbau nicht in den eng belegten Core hineinragt. Die Kopfauflage liegt **30 mm von der Griffachse** entfernt. Die Front des Kopfes liegt bei R32 mm, die schematischen Deckelschraubenköpfe reichen bis ungefähr R32,5 mm. Gegenüber der Ø34,8-Rohroberfläche steht das Modul damit etwa 15 mm vor. An dieser Stelle ist der Griff bewusst asymmetrisch und breiter.

Der Schalterdeckel D24 ist **2,5 mm stark** und besitzt ein **Ø19,4-mm-Durchgangsloch**. Es wird kein Gewinde in den Kunststoff geschnitten. Der Schalter wird von vorne eingesetzt und hinten mit seiner eigenen M19×1-Kontermutter angezogen. Die Mutter und die Anschlüsse bleiben bei abgenommenem Deckel zugänglich. Die angenommene 2-mm-Mutter und die Lieferantenmaße vor dem endgültigen Druck anhand des realen Schalters überprüfen.

Vier M2,5×8-Schrauben befestigen den Deckel am Steuerpanzer. Die M2,5-Muttern liegen in sechseckigen Taschen im Gehäuse und werden bei offenem Deckel vom Innenraum aus eingeschoben. Die Taschen besitzen eine Druckzugabe und einen seitlichen Einführweg. Muttern bei Bedarf mit einem kleinen Punkt lösbarem Klebstoff während der Montage sichern; das Gewinde freihalten.

## Gedruckte Teile und Befestigung

| Kennung | Teil | Richtmaterial / Finish | Befestigung |
|---|---|---|---|
| D20 + D21 | unterer Fensterkragen, linke/rechte Hälfte | PETG oder ASA; Chrom-/Silberlack | vier M2×8 mit gefangenen M2-Muttern, tangential in den Endbünden |
| D22 + D23 | oberer Steuerpanzer, linke/rechte Hälfte | PETG oder ASA; Chrom-/Silberlack | vier M2×8 mit gefangenen M2-Muttern, tangential in den Endbünden |
| D24 | abnehmbarer Schalterdeckel | PETG oder ASA; Gold-/Messinglack | vier M2,5×8 und M2,5-Muttern; Schalter mit eigener Kontermutter |
| D25 | schwarze Unterlage oben | TPU, vorzugsweise ungefärbt schwarz | zwischen Rohr und Steuerpanzer formschlüssig eingeschlossen |
| D26 | schwarze Unterlage unten | TPU, schwarz | zwischen Rohr und Fensterkragen eingeschlossen |
| D27 | Kabeltülle | TPU | in Ø5-mm-Rohrbohrung; äußerer Bund unter dem Gehäuse |

Der untere Kragen reicht von **Z−31 bis Z+1**, der obere Steuerpanzer von **Z78 bis Z131**. Die mittleren Panzerabschnitte haben außen Ø40,4 mm; die zur Befestigung verstärkten Endbünde haben Ø45,6 mm. Die schwarzen Unterlagen sitzen unter den Fenstern und sind von den lackierten Schalen getrennt.

Die Halbschalen besitzen in den Klemmbünden **Ø34,9 mm** Innendurchmesser zum **Ø34,8-mm** Rohr. Die beiden Längsfugen sind zunächst je 0,3 mm offen. Die tangentialen Schrauben ziehen die Hälften zusammen und erzeugen die Klemmung auf dem Rohr. Die Befestigung benötigt keine Gewindebohrung im Aluminium. Kunststoffschraubenlöcher bleiben Durchgangs-/Freibohrungen; die Gewinde sitzen ausschließlich in Metallmuttern.

Die M2-Muttertaschen sind von außen erreichbar. Taschen mit SW4,2 sind für normale SW4-Muttern ausgelegt. Die M2-Schrauben benötigen zylindrische Köpfe bis etwa Ø3,8 ×2,0 mm; die Kopfvertiefungen haben Ø4,2 mm. Die M2,5-Muttertaschen haben SW5,3 für SW5-Muttern. Die Kaufteilkörper im CAD sind vereinfachte Referenzen; tatsächliche Schrauben und Muttern vor dem Seriendruck an einem Probestück prüfen.

## Kabelweg und zusätzliche Metallbearbeitung

Es ist **eine radiale Ø5-mm-Bohrung bei Z88 mm auf der +X-Seite** des Griffrohres vorgesehen. Sie ersetzt die zunächst untersuchte Position Z84; die endgültige Rohrgeometrie enthält die Bohrung bei Z88. Nur die nahe Wand bohren. Innen entgraten, ohne eine Kante zum Core stehen zu lassen. Bezug der Z-Koordinaten ist weiterhin die vorhandene Core-Konstruktion; Z88 entspricht **131 mm ab unterer Rohrstirnfläche** bei Z−43.

Die Tülle D27 hat einen äußeren Bund Ø7 mm und einen nominellen inneren Kabelkanal Ø3,2 mm. Ihr Schaft endet bei R14,3 mm und ragt damit nicht in die Ø28-mm-Ausbauhülle des Cores. Der Steuerpanzer enthält eine passende Freistellung für den Tüllenbund sowie einen geschützten axialen Kabelkanal zwischen Anschlussraum und Tülle.

Die +X-Seite wurde gewählt, weil dort eine vorhandene Core-Öffnung liegt. Ein Ø3,2-mm-Prüfkanal von R20 bis R11,5 bei Z88 wird im CAD gegen den gedruckten Core geprüft. Das ist eine Geometrieprüfung, kein Nachweis einer vollständig bestückten Verdrahtung. Kabeldurchmesser, Biegeradius und ein geeigneter lösbarer vierpoliger Anschluss müssen an der realen Bestückung kontrolliert werden. Die Tülle darf nicht über scharfkantige Kontakte gezogen werden.

Für den Core-Ausbau **zuerst den Schalterdeckel öffnen, die Schalterleitung trennen und das Kabelende durch die Tülle aus dem Einschubweg nehmen**. Erst dann den Pommel abschrauben und den Core herausziehen. Eine lose Leitung durch die Rohrwand würde den Ausbau trotz freier Rohrbohrung blockieren.

## Druck, Nacharbeit und Lackierung

Die STL-Dateien in `exports_02/` werden für den Druck auf Z0 gesetzt. Deckel und Tülle werden so gedreht, dass ihre Dicken-/Bohrungsachse auf Z liegt. Halbschalen werden mit der Griffachse senkrecht gedruckt. Die beiliegenden druckfertigen Dateien haben dieselbe Geometrie wie das CAD, aber eine andere Lage als im zusammengebauten Hilt.

Für die lackierten Hartteile ist ein Probedruck mit etwa 0,15–0,20-mm-Schichten sinnvoll. Kleine Muttertaschen, waagerechte Bohrungen und Fensterdächer im Slicer kontrollieren; bei Bedarf lokale, von außen entfernbare Stützen verwenden. Die dünnen TPU-Unterlagen haben nominal 0,6 mm Wand und benötigen passende Linienbreiten. Nicht in den lackierten Schalen festkleben.

1. Zuerst alle Teile trocken mit den tatsächlichen Muttern und dem Schalter montieren. Die Muttern müssen von Hand in ihre Taschen gehen; Schrauben dürfen den Kunststoff nicht aufsprengen.
2. Bei Bedarf Grate entfernen und Durchgangslöcher nachbohren: M2-Freibohrungen nominal Ø2,3; M2,5 nominal Ø2,8. Die Schalteröffnung auf das reale Gewinde abstimmen.
3. Äußere Sichtflächen schleifen, geeigneten Kunststoffprimer und bei Bedarf Füller nach dem System des Lackherstellers verwenden. Danach Chrom-, Gold- oder Messingeffektlack nach Wunsch aufbauen.
4. **Klemmflächen, Trennfugen, Muttertaschen, Schraubensitze und Schalterbohrung beim Lackieren abkleben.** Die kleinen Einbauspiele berücksichtigen keine dicken Lackschichten. Der Schalterdeckel lässt sich separat fertigstellen.
5. Nach vollständiger Aushärtung montieren. Die Klemmschrauben gleichmäßig und nur so weit anziehen, dass die Schalen nicht mehr rutschen. Der CAD-Entwurf legt kein Anzugsmoment für gedruckten Kunststoff fest.

## Montagefolge

1. Rohrbohrung und vorhandene Core-Passung prüfen. Den Ø5-Kabeldurchgang bei demontierter Elektronik herstellen und sorgfältig entgraten.
2. D26 unten auflegen, D20/D21 darum setzen. Je zwei Muttern pro Fuge einsetzen und die vier unteren M2-Schrauben wechselweise anziehen. Die Oberkante endet vor dem ersten verbleibenden TPU-Griffring.
3. D27 in die Kabelbohrung setzen. D25 und die oberen Halbschalen D22/D23 auflegen. D25s Öffnung und der Kabelkanal müssen zur Tülle zeigen. Obere M2-Schrauben und Muttern einsetzen; Klemmlage kontrollieren.
4. Vier M2,5-Muttern bei offenem Deckel von der Gehäuseinnenseite in ihre Taschen einschieben.
5. Schalter in D24 einsetzen und mit seiner echten Kontermutter befestigen. Leitung und lösbare Verbindung passend zur tatsächlichen Pinbelegung vorbereiten.
6. Leitung im vorgesehenen Kanal führen, durch D27 zum Core führen und bei offenem Modul anschließen. Anschlüsse isolieren und auf Abstand zur Metallwand prüfen.
7. Deckel mit den vier M2,5×8 befestigen. Funktion und Zugänglichkeit testen. Pommel und Blade wie in Hilt 01 montieren.

## Stückliste der zusätzlichen Kaufteile

- 1 × vorhandener 19-mm-Schalter M19×1 einschließlich seiner Kontermutter.
- 8 × M2×8 mit zylindrischem Kopf, 8 × M2-Sechskantmutter SW4 / nominal 1,6 mm stark.
- 4 × M2,5×8 mit zylindrischem Kopf, 4 × M2,5-Sechskantmutter SW5 / nominal 2 mm stark.
- Passende flexible Leitung für die vier tatsächlichen Anschlüsse, Isolierung und eine lösbare vierpolige Verbindung; elektrische Ausführung noch an der Hardware festlegen.
- Kunststoffprimer/Lacksystem nach Wahl; TPU-Unterlagen und Passflächen bleiben unlackiert.

## CAD-Dateien und Prüfgrenzen

`Hilt_02.f3d` enthält den bisherigen Griff mit den neuen Druckteilen und dem platzierten separaten Schalter. Die alte Manschette bleibt ausgeblendet als Vorgängerstand enthalten. `Hilt_02.step` exportiert den sichtbaren Aufbau. `Schalter_19mm_M19x1.f3d` und `.step` enthalten nur das eigenständige Schalterbauteil einschließlich angenäherter Mutter und Anschluss-Hüllkontur.

Die neuen komplexen Druckteile sind native BRep-Volumenkörper in benannten Basisfeatures; sie lassen sich in Fusion direkt weiterbearbeiten. Ihr präziser Aufbau ist zusätzlich in `Hilt02.py` abgelegt. Sie besitzen keine vollständige parametrische Skizzenhistorie. Die ursprünglichen Aluminium-Drehprofile bleiben als native Drehfeatures erhalten; die neue Kabelbohrung ist ein eigenes Boolesches Schnittfeature.

Der aktuelle Bericht `hilt02-validation.json` prüft sichtbare Hilt-Körper einschließlich Kaufteilreferenzen gegeneinander, gegen beide Core-Körper und den Kabel-/Ausbauweg. Verdeckte Vorgängerbauteile werden dabei ausgeschlossen. Die STL-Kantenprüfung und Druckmaße stehen in `exports_02/mesh-report.json`. Die Prüfungen sagen nichts über die Belastbarkeit eines konkreten Druckmaterials oder über nicht modellierte Kabel, Kontaktfedern und reale Lötstellen aus.

Abschlussstand: 48 sichtbare Hilt-Körper geprüft; keine Überschneidungen über 0,001 mm³ zwischen diesen Körpern oder mit den beiden Core-Körpern. Der Prüfkanal für die Leitung und die Ø28-mm-Ausbauhülle haben 0 mm³ Schnittvolumen mit den jeweils geprüften Geometrien. Neue Fusion-Features ohne Fehler-/Warnzustand. Alle 17 aktiven Druckteile sind als geschlossene STL-Netze exportiert und auf Z0 gesetzt. Die bereitgestellte Fusion-Kopie wurde gespeichert.

API-Dokumentation zur nativen Körpererstellung: [Autodesk BRepBodies.add](https://help.autodesk.com/cloudhelp/ENU/Fusion-360-API/files/fusion_BRepBodies_add.htm).
