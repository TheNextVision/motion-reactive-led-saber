"""Create an SVG assembly section directly from generated lathe stations."""
import json,html,csv
from pathlib import Path

base=Path(__file__).resolve().parent
data=json.loads((base/'build-report.json').read_text(encoding='utf-8'))
assert len(data['parts'])==16
out=base/'exports'
out.mkdir(exist_ok=True)
W,H=1450,950
items=['<svg xmlns="http://www.w3.org/2000/svg" width="1450" height="950" viewBox="0 0 1450 950">',
 '<defs><pattern id="h" width="7" height="7" patternUnits="userSpaceOnUse"><path d="M-1,1 L1,-1 M0,7 L7,0 M6,8 L8,6" stroke="#9cabb9" stroke-width=".65"/></pattern><marker id="arrow" markerWidth="8" markerHeight="8" refX="4" refY="4" orient="auto-start-reverse"><path d="M0 0 L8 4 L0 8" fill="none" stroke="#34475b"/></marker></defs>',
 '<rect width="1450" height="950" fill="#fafbfd"/>',
 '<style>text{font-family:Arial,sans-serif;fill:#23374b}.title{font-size:28px;font-weight:bold}.sub{font-size:16px}.dim{font-size:14px}.note{font-size:15px}</style>',
 '<text x="65" y="55" class="title">HILT 01 · Längsschnitt und Drehkonturen</text>',
 '<text x="65" y="85" class="sub">23.10.2026 · Entwurf für vorhandenen Core · Maße in mm · Fertigungsstand gemäß Begleittext</text>']
S=4.4; X0=110; Y0=280
def x(z):return X0+(z+61)*S
def y(r):return Y0-r*S
def poly(coords,color,mirror=False):
    sign=-1 if mirror else 1
    points=' '.join(f'{x(z):.2f},{y(sign*r):.2f}' for r,z in coords)
    return f'<polygon points="{points}" fill="{color}" stroke="#24394d" stroke-width="1.1"/>'
for i,p in enumerate(data['parts']):
    color='#dce3ea' if i<3 else ('#b38c50' if i in [11,12] else '#46515d')
    for mirror in [False,True]:
        items.append(poly(p['stations_radius_z_mm'],color,mirror))
items.append(f'<path d="M70,{Y0} H1320" stroke="#91a1b1" stroke-dasharray="14 4 3 4"/>')
# Core shown as a clearance envelope, never as an invented reconstruction.
items.append(f'<rect x="{x(-37)}" y="{y(14)}" width="{192*S}" height="{28*S}" fill="#5d9eaf" opacity=".16" stroke="#3d8b9c" stroke-dasharray="5 4"/>')
items.append(f'<rect x="{x(156)}" y="{y(12.7)}" width="{45*S}" height="{25.4*S}" fill="#4baacf" opacity=".18" stroke="#2186af" stroke-dasharray="5 3"/>')
def dim(z1,z2,Y,text):
    items.append(f'<path d="M{x(z1)},{Y0+100} V{Y+8} M{x(z2)},{Y0+100} V{Y+8} M{x(z1)},{Y} H{x(z2)}" stroke="#53677b" fill="none"/>')
    items.append(f'<path d="M{x(z1)},{Y} H{x(z2)}" stroke="#53677b" marker-start="url(#arrow)" marker-end="url(#arrow)"/>')
    items.append(f'<text x="{(x(z1)+x(z2))/2}" y="{Y-9}" text-anchor="middle" class="dim">{text}</text>')
dim(-61,201,465,'262 · Gesamtlänge ohne Blade')
dim(-43,155,418,'198 · Griffrohr')
def label(z,r,tx,ty,text):
    items.append(f'<path d="M{x(z)},{y(r)} L{tx},{ty+7}" stroke="#718396" fill="none"/>')
    items.append(f'<text x="{tx}" y="{ty}" class="note">{html.escape(text)}</text>')
label(-50,19.7,66,150,'Pommel Ø39,4 · L28 · M33×1')
label(25,17.4,385,140,'7 TPU-Ringe · Rohr Ø34,8 / fertig innen Ø28,3')
label(101,18.3,750,150,'Bedienmanschette · Schalter noch offen')
label(180,19.7,1085,125,'Emitter Ø39,4 · L58')
label(173,-12.8,1085,390,'Blade Ø25,4 · Sitz Ø25,6 ×45')
items.extend([
 '<text x="65" y="540" class="title" style="font-size:21px">Fertigung und Montage</text>',
 '<text x="65" y="579" class="note">01 · Rohr 35×28: auf 198 planen, Innenbohrung auf Passung bearbeiten, Außenkontur drehen.</text>',
 '<text x="65" y="610" class="note">02 · Emitter und Pommel aus Ø40: rotationssymmetrisch drehen und passend zu M33×1 verschrauben.</text>',
 '<text x="65" y="641" class="note">03 · Eine radiale M4×0,7-Klemmbohrung im Emitter bei Z172; nur die nahe Wand bohren.</text>',
 '<text x="65" y="672" class="note">04 · Core-Ausbau nach hinten: Pommel und losen TPU-Stützring abnehmen; Rohrbohrung bleibt frei.</text>',
 '<text x="65" y="718" class="note" style="font-weight:bold">Noch abzustimmen: tatsächliche Blade-Passung, Kontaktfederweg, axiale TPU-Vorspannung, Schalter.</text>',
 '<text x="65" y="758" class="note">Blau gestrichelt: Core-Hüllraum bzw. nominale Blade. Gewinde hier als vereinfachte Kontur.</text>',
 '<text x="65" y="788" class="note">Die Konturen stammen aus den erzeugten Drehprofilen. M4-Bohrung und Gitteröffnungen sind in diesem Schnitt ausgelassen.</text>',
 '<path d="M65 830 H1385" stroke="#c4ced8"/>',
 '<text x="65" y="862" class="dim">Referenz: Z −37 … +155 = Core mit Lautsprecherträger. Ursprung und vollständige Stationswerte: Drehprofile.csv.</text>',
 '<text x="65" y="891" class="dim">Konstruktionsübersicht · keine vollständig tolerierte Werkstattzeichnung · Begleittext FERTIGUNG_HILT_01.md beachten</text>',
 '</svg>'])
svg='\n'.join(items)
for cls,size in [('title',28),('sub',16),('dim',14),('note',15)]:
    svg=svg.replace('class="'+cls+'"','font-family="Arial,sans-serif" font-size="'+str(size)+'" fill="#23374b"'+(' font-weight="bold"' if cls=='title' else ''))
(out/'Hilt_01_Schnitt.svg').write_text(svg,encoding='utf-8')
with (out/'Drehprofile.csv').open('w',newline='',encoding='utf-8-sig') as fp:
    w=csv.writer(fp,delimiter=';'); w.writerow(['Teil','Punkt','Radius_mm','Durchmesser_mm','Z_mm'])
    for p in data['parts']:
        for i,(r,z) in enumerate(p['stations_radius_z_mm'],1):w.writerow([p['name'],i,r,2*r,z])
print('SVG-Schnitt und Drehprofile.csv erzeugt.')
