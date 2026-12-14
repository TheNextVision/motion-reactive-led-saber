"""Orient native meshes for printing, check closed edges, and bundle Hilt 02."""
from pathlib import Path
import ast,json,struct,collections,zipfile

base=Path(__file__).resolve().parent
out=base/'exports_02'
validation=json.loads((base/'hilt02-validation.json').read_text(encoding='utf-8'))
assert validation['status']=='complete'
assert validation['save_succeeded']
assert not validation['collisions'],validation['collisions']
assert not validation['core_collisions'],validation['core_collisions']
assert not validation['new_feature_warnings']
assert validation['core_extraction_intersection_mm3']<.001
assert validation['cable_path_core_intersection_mm3']<.001
mesh_reports=[]
for part in validation['stls']:
    path=out/(part['id']+'.stl')
    buf=bytearray(path.read_bytes());n=struct.unpack_from('<I',buf,80)[0]
    assert len(buf)==84+50*n
    # Prevent a repeated packaging run from applying the orientation twice.
    already=bytes(buf[:24]).startswith(b'Hilt02 print-oriented')
    rotate=part['id'] in ['D24','D27'] and not already
    vertices=[];normals=[]
    def transform(p):return (p[0],-p[2],p[1]) if rotate else tuple(p)
    for i in range(n):
        offset=84+i*50
        normals.append(transform(struct.unpack_from('<3f',buf,offset)))
        for k in [0,1,2]:vertices.append(transform(struct.unpack_from('<3f',buf,offset+12+k*12)))
    lo=[min(p[j] for p in vertices) for j in range(3)]
    hi=[max(p[j] for p in vertices) for j in range(3)]
    shift=[(lo[0]+hi[0])/2,(lo[1]+hi[1])/2,lo[2]]
    edges=collections.Counter()
    for i in range(n):
        offset=84+i*50
        struct.pack_into('<3f',buf,offset,*normals[i])
        points=[]
        for k in range(3):
            q=tuple(vertices[3*i+k][j]-shift[j] for j in range(3))
            struct.pack_into('<3f',buf,offset+12+k*12,*q)
            points.append(tuple(round(v,5) for v in q))
        for a,b in [(0,1),(1,2),(2,0)]:edges[tuple(sorted([points[a],points[b]]))]+=1
    bad=sum(count!=2 for count in edges.values())
    assert bad==0,(path.name,bad)
    header=b'Hilt02 print-oriented STL millimetres'
    buf[:80]=header.ljust(80,b'\x00')
    path.write_bytes(buf)
    mesh_reports.append({'id':part['id'],'name':part['name'],'triangles':n,'dimensions_mm':[round(hi[j]-lo[j],5) for j in range(3)],'nonmanifold_edges':bad,'z_min_mm':0})
assert len(mesh_reports)==17,len(mesh_reports)
(out/'mesh-report.json').write_text(json.dumps(mesh_reports,indent=2),encoding='utf-8')
for name in ['Hilt02.py','package_hilt02.py','CoreInspect/CoreInspect.py']:
    ast.parse((base/name).read_text(encoding='utf-8'))
archive=base/'Hilt_02_Paket.zip'
with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED) as z:
    for path in sorted(out.iterdir()):
        if path.is_file():z.write(path,'exports_02/'+path.name)
    for name in ['WEITERARBEITEN.md','FERTIGUNG_HILT_02.md','FERTIGUNG_HILT_01.md','Hilt02.py','HiltDesign.py','HiltFinish.py','make_drawing.py','build-report.json','validation-report.json','hilt02-build.json','hilt02-validation.json','hilt02-inspection.json','package_hilt02.py','build-request.json','CoreInspect/CoreInspect.py','CoreInspect/CoreInspect.manifest']:
        z.write(base/name,name)
    for path in sorted((base/'references').iterdir()):
        if path.is_file():z.write(path,'references/'+path.name)
print(json.dumps({'package':str(archive),'meshes':mesh_reports,'all_closed':True},indent=2))
