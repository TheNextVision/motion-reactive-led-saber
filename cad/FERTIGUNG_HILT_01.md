# Hilt 01 – Konstruktions- und Fertigungsstand

Entwurf vom 23.10.2026 für die geöffnete Fusion-Kopie „Lightsaber Rev2 Core (AI editable file)“. Der vorhandene Core bleibt geometrisch unverändert. Schalter und Schalterverdrahtung sind zurückgestellt.

## Aufbau

Der Griff kombiniert silberne Drehteile, sieben dunkle TPU-Griffringe und eine dunkle, abnehmbare Bedienmanschette mit zwei messingfarben dargestellten Druckringen. Der Emitter besitzt drei breite umlaufende Ringe. Der Pommel hat zwei umlaufende Griffnuten und einen axialen Schallauslass mit austauschbarem Druckgitter.

| Teil | Rohmaterial | Fertiglänge | Wesentliche Maße |
|---|---|---:|---|
| Griffrohr | Alu-Rohr Ø35 / Ø28 ×300 | 198 mm | außen Ø34,8; innen fertig Ø28,3; Griffnuten Ø33,6 |
| Emitter | Alu-Vollmaterial Ø40 ×150 | 58 mm | maximal Ø39,4; Blade-Aufnahme Ø25,6 ×45 |
| Pommel | dasselbe Ø40-Vollmaterial | 28 mm | maximal Ø39,4; Schallöffnung Ø22 |

Die zusammengebaute Länge beträgt **262 mm** ohne Blade. Die Verschraubungsüberdeckungen sind dabei berücksichtigt. Aus dem Vollmaterial werden nur 86 mm Fertiglänge benötigt. Als vorläufige Rohzuschnitte sind etwa 62 mm für den Emitter und 32 mm für den Pommel sinnvoll; Sägeschnitt und Spannkonzept vorher berücksichtigen. Das Rohr zunächst etwa 202 mm ablängen und auf 198 mm fertig planen.

Alle Aluminium-Außenkonturen und axialen Bohrungen sind rotationssymmetrisch. Zusätzlich ist ausschließlich am Emitter eine radiale M4-Gewindebohrung für die Blade-Klemmung vorgesehen. Diese Zusatzbearbeitung wurde vom Nutzer bestätigt. Längsnuten, Fenster und Fräsflächen sind in den Metallteilen nicht erforderlich.

## Bezugssystem und Passungen

Die Z-Koordinaten entsprechen dem vorhandenen Core-Modell. Die gemeinsame Achse liegt bei X = −1,037177 mm, Y = −0,649232 mm. Der Haupt-Core reicht von Z = −25 bis +155 mm; mit Lautsprecherträger reicht die Baugruppe bis Z = −37 mm und ist insgesamt 192 mm lang.

| Bereich | Z von / bis | Funktion |
|---|---|---|
| Griffrohr | −43 / +155 | tragendes Gehäuse |
| Pommel | −61 / −33 | abschraubbarer Abschluss |
| Emitter | +143 / +201 | aufgeschraubte Blade-Aufnahme |
| Blade-Sitz | +156 / +201 | 45 mm nominale Einstecktiefe |
| M4-Klemmung | +172 | 29 mm unter Emitteroberkante |
| freie Bedienzone | +84 / +123 | Druckmanschette, ohne Schalterloch |

**Die Rohr-Innenbohrung muss nachgearbeitet werden:** Der Core hat nominal Ø28,00 mm und passt ohne Spiel nicht zuverlässig in ein unbearbeitetes Ø28-Rohr. Konstruktionsziel ist Ø28,30 mm fertig, entsprechend 0,15 mm radialem Spiel. Für einen ersten Passversuch etwa Ø28,25–28,35 mm anstreben; gemessene Druckteilmaße, Geradheit und Oberflächen berücksichtigen. Von beiden Enden bearbeiten und die Übergangsstelle prüfen. Nicht allein anhand des Rohmaterial-Nennmaßes fertigen.

Die Blade ist nominal Ø25,40 mm. Die modellierte Bohrung Ø25,60 mm ergibt 0,20 mm Durchmesserspiel. **Das tatsächliche Blade einschließlich eventueller Beschichtung vorher messen und den Bohrungsdurchmesser daran anpassen.**

Die kleinste Rohrwand liegt im Bereich der M33×1-Außengewinde. Die Griffnuten bleiben mit Ø33,6 bei 2,65 mm nomineller Wanddicke. Gehäuse und Gewinde sind geometrisch konstruiert; eine Belastungsfreigabe oder ein Festigkeitsnachweis ist damit nicht verbunden.

## Verschraubungen

Beide Rohrenden tragen **M33×1 Rechtsgewinde, außen 6g**. Emitter und Pommel tragen passende Innengewinde **6H**. Die vier großen Gewinde sind als echte modellierte Fusion-Gewindefeatures angelegt. Die Ausläufe und Anlauffasen sind im Drehprofil enthalten.

| Gewinde | Voller zylindrischer Gewindebereich im Profil |
|---|---|
| Rohr unten, außen | Z −42,5 bis −34,0 |
| Pommel innen | Z −42,5 bis −33,5 |
| Rohr oben, außen | Z +144,0 bis +154,5 |
| Emitter innen | Z +143,5 bis +154,4 |

Die Montageanschläge sind die Rohrschultern bei Z −33 und +143. Beim Fertigen die tatsächliche Gewindepassung am jeweiligen Gegenstück prüfen; die CAD-Toleranz ersetzt diesen Versuch nicht. Gewinde und Freistiche entgraten. Das endgültige Gewindeende so ausführen, dass die Schulter erreicht wird, bevor ein unvollständiger Gewindegang blockiert. Eine Oberflächenbeschichtung muss bei der Passung berücksichtigt werden.

Der obere innere Gewindeauslauf wurde bis Z154,4 vorgezogen und anschließend bis Z155,7 auf Ø33,4 freigedreht. Damit kollidiert die Anlauffase des Rohr-Außengewindes nicht mit dem letzten Innengewindegang. Im CAD sind Emitter und Pommel in einer überschneidungsfreien Gewindephase montiert; die spätere Winkelstellung der M4-Schraube hängt vom tatsächlich geschnittenen Gewinde ab.

Die M4×0,7-Bohrung ist als Ø3,3-Kernloch durch **eine** Emitterwand mit kosmetischem Fusion-Gewindefeature angelegt. Die Klemmschraube gehört noch nicht zum Modell. Eine M4-Schraube mit geeigneter, möglichst kunststoffschonender Druckspitze auswählen und ihre Länge am fertigen Teil bestimmen. Nicht durch die gegenüberliegende Wand bohren.

## Druckteile

| Kennung | Anzahl | Material / Montage |
|---|---:|---|
| D01–D07 | 7 | TPU-Griffringe; Innen-Ø33,72, außen Ø34,8; elastisch über das Rohr schieben und in die umlaufenden Nuten setzen |
| D08 | 1 | Bedienmanschette, z. B. PETG; innen Ø35,0, außen Ø36,6, Länge 39; vom Rohrende aufschieben |
| D09–D10 | 2 | Akzentringe, z. B. PETG; innen Ø35,0, außen maximal Ø36,4; farblich frei wählbar |
| D11 | 1 | TPU-Stützring; axialer Schallkanal Ø25; stützt den Rand des Lautsprecherträgers und hält das Gitter |
| D12 | 1 | TPU-Anschlagring vorne; Kontaktstack und tatsächliche Schraubenköpfe vor endgültiger Verwendung prüfen |
| D13 | 1 | PETG-Lautsprechergitter; Ø26 ×1,8; 21 Öffnungen Ø2,4 plus zentrale Öffnung |

STL-Dateien liegen in `exports/`. Sie sind in Millimetern exportiert und für den Druck auf Z0 gesetzt; Abmessungen im Slicer kontrollieren. Gleiche TPU-Griffringe müssen nur einmal geslicet und siebenmal gedruckt werden. Die unterschiedlichen Dateinamen entsprechen ihren Montagepositionen im Fusion-Modell.

D08–D10 haben 0,20 mm nominelles Durchmesserspiel zum Ø34,8-Rohr. Druckerabhängig kann Nacharbeit erforderlich sein. Die Bedienmanschette wird vorläufig mit wenigen Punkten wieder lösbarem Klebstoff fixiert; ihre endgültige Befestigung wird zusammen mit dem Schalter festgelegt. Die Manschette bleibt vollständig geschlossen, damit später Position und Form der Schalteröffnung gewählt werden können.

## Montage und Core-Ausbau

1. Rohrbohrung und Core zunächst allein auf freie Verschiebbarkeit über die gesamte Länge prüfen. Sämtliche Grate entfernen.
2. Griffringe, Bedienmanschette und Akzentringe vor Montage des Emitters aufschieben.
3. Emitter auf die obere Rohrschulter schrauben. Den vorderen TPU-Ring einlegen und den Core von der Pommel-Seite einschieben. Die exakte elektrische Kontaktlage ist dabei noch abzustimmen.
4. Gitter in die innere Stufe des Pommels legen. TPU-Stützring einsetzen. Pommel vorsichtig aufschrauben und die axiale Klemmung prüfen; keine Vorspannung auf eine Lautsprechermembran übertragen.
5. Blade einsetzen, tatsächlichen Kontaktweg kontrollieren und mit der M4-Klemmung sichern.

Zum Ausbau zuerst Blade entnehmen und dann den Pommel abschrauben. Der hintere TPU-Stützring ist lose herausnehmbar. Der Core kann anschließend nach hinten durch die durchgehend freie Ø28,3-Bohrung herausgezogen werden. Die Außengewinde verengen diesen Weg nicht. Bei der späteren Schalterverdrahtung eine trennbare Verbindung oder einen mit dem Core ausbaubaren Schalter vorsehen.

## Vor dem Fertigen noch abzustimmen

- Tatsächlicher Außendurchmesser der Blade und verfügbare Klemm-/Druckspitzenschraube.
- Axialer Weg und Federhub des Blade-Verbinders: Der Blade-Sitz endet bei Z156, das Core-Modell bei Z155. Die elektrische Kontaktfunktion lässt sich aus der vorhandenen Geometrie nicht vollständig prüfen.
- Vollständig bestückter Core inklusive Kabel, Schraubenköpfen und Steckern: Aktuell ist der modellierte Core die Passungsreferenz; versteckte PCB-Modelle sind kein Nachweis des montierten Hardwarevolumens.
- Axiale Länge der TPU-Stützringe und gewünschte Vorspannung. Der vorhandene Lautsprecherträger soll nur am Rand abgestützt werden.
- Schalterloch, Schalterbefestigung und lösbare Verdrahtung; bewusst offen gelassen.
- Funktionstest von Schallauslass und Gitter; die akustische Wirkung wurde nicht simuliert.

## Dateien und Bearbeitung

Die neue Baugruppe heißt in Fusion **HILT_01 – Drehteile und Druckteile**. Jede Komponente enthält eine bemaßte Profilskizze und ein 360°-Drehfeature; Gewinde und die M4-Bohrung sind eigene Features. Die Original-Core-Körper bleiben im Wurzelbauteil. Die Parameter `LS_tube_OD`, `LS_core_bore`, `LS_blade_bore` und `LS_grip_root` treiben die damit verknüpften Profilkoordinaten. Nicht jede Profilstation ist mit einem globalen Parameter verknüpft; Längen und weitere Stufen können über ihre Skizzenmaße bearbeitet werden. `LS_head_OD` und `LS_thread_D` sind dokumentierende Nennwerte; die zugehörigen Profile und Gewindefeatures bei Änderungen gemeinsam bearbeiten.

`HiltDesign.py` dokumentiert die Generierung. `CoreInspect/CoreInspect.py` liest standardmäßig nur die Geometrie aus. Ein Aufbau wird nur bei `build-request.json` mit `mode: build` ausgelöst. Ein bereits vollständig erzeugter Hilt wird nicht automatisch überschrieben. `build-report.json` enthält die Ergebnisse der CAD-Prüfung und Exporte; der Bericht ist für den tatsächlich erzeugten Stand maßgeblich.

Fusion-API-Grundlagen: [Drehfeature](https://help.autodesk.com/cloudhelp/ENU/Fusion-360-API/files/revolveFeatures_add_Sample.htm), [Gewindefeatures](https://help.autodesk.com/cloudhelp/ENU/Fusion-360-API/files/fusion_ThreadFeatures_createInput.htm).

## Durchgeführte CAD-Prüfung

- 16 neue Komponenten: drei Aluminiumteile und 13 Druckteile.
- Exakte BRep-Schnittmengenprüfung sämtlicher axial überlappender Hilt-Teile: keine Überschneidung über 0,001 mm³.
- Schnittmengenprüfung gegen beide vorhandenen Core-Körper: keine Überschneidung über 0,001 mm³.
- Durchgehender Ø28-Prüfzylinder über die gesamte Rohrlänge: Schnittvolumen mit dem Griffrohr 0 mm³; der axiale Ausbauweg ist nach Entfernen des losen hinteren Stützrings frei.
- Alle neuen Fusion-Features ohne Fehler oder Warnzustand. Die Profilskizzen sind bemaßt, jedoch nicht vollständig zwangsbeschränkt; bei späteren Änderungen gezielt Maße bearbeiten.
- Die geöffnete bearbeitbare Fusion-Kopie wurde gespeichert. Die lokale F3D-Datei enthält die eigenständige neue Hilt-Baugruppe; der Original-Core bleibt in der bereitgestellten Fusion-Kopie erhalten.
- STEP und 13 STL-Dateien exportiert. Die STL-Kantenprüfung und Abmessungen werden in `exports/mesh-report.json` dokumentiert.

Diese Prüfungen betreffen den modellierten Geometriestand. Die oben aufgeführten tatsächlichen Bauteilmaße und Funktionspassungen müssen am Prototyp abgestimmt werden.
