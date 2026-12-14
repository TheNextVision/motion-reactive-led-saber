"""Normalize native STL exports to the print bed and verify closed triangle meshes."""
from pathlib import Path
import json,struct,collections,zipfile,ast

base=Path(__file__).resolve().parent
out=base/'exports'
validation=json.loads((base/'validation-report.json').read_text(encoding='utf-8'))
assert validation['status']=='complete'
assert validation['save_succeeded']
assert not validation['pairs'] and not validation['core_collisions']
assert not validation['unhealthy_features']
assert validation['core_extraction_envelope_tube_intersection_mm3']<.001
reports=[]
for path in sorted(out.glob('D*.stl')):
    buf=bytearray(path.read_bytes())
    n=struct.unpack_from('<I',buf,80)[0]
    assert len(buf)==84+50*n
    vertices=[]
    for i in range(n):
        vertices.extend(struct.unpack_from('<9f',buf,84+i*50+12)[k:k+3] for k in [0,3,6])
    lo=[min(p[j] for p in vertices) for j in range(3)]
    hi=[max(p[j] for p in vertices) for j in range(3)]
    shift=[(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]]
    edges=collections.Counter()
    for i in range(n):
        points=[]
        for k in range(3):
            offset=84+i*50+12+k*12
            p=struct.unpack_from('<3f',buf,offset)
            q=tuple(p[j]-shift[j] for j in range(3))
            struct.pack_into('<3f',buf,offset,*q)
            points.append(tuple(round(v,5) for v in q))
        for a,b in [(0,1),(1,2),(2,0)]:edges[tuple(sorted([points[a],points[b]]))]+=1
    nonmanifold=sum(v!=2 for v in edges.values())
    assert nonmanifold==0,(path.name,nonmanifold)
    path.write_bytes(buf)
    reports.append({'file':path.name,'triangles':n,'dimensions_mm':[round(hi[j]-lo[j],5) for j in range(3)],'z_min_mm':0,'nonmanifold_edges':nonmanifold})
assert len(reports)==13
(out/'mesh-report.json').write_text(json.dumps(reports,indent=2),encoding='utf-8')
for p in [base/'HiltDesign.py',base/'HiltFinish.py',base/'CoreInspect/CoreInspect.py',base/'make_drawing.py']:
    ast.parse(p.read_text(encoding='utf-8'))
archive=base/'Hilt_01_Paket.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for p in sorted(out.iterdir()):
        if p.is_file():z.write(p,'exports/'+p.name)
    for name in ['FERTIGUNG_HILT_01.md','validation-report.json','build-report.json','HiltDesign.py','HiltFinish.py','make_drawing.py','package_hilt.py','build-request.json','CoreInspect/CoreInspect.py','CoreInspect/CoreInspect.manifest']:
        z.write(base/name,name)
print(json.dumps({'package':str(archive),'stl_count':len(reports),'all_closed':True,'parts':reports},indent=2))
