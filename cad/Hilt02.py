import adsk.core as C
import adsk.fusion as F
import os,json,math,traceback
HERE=os.path.dirname(__file__)
OUT=os.path.join(HERE,'exports_02')
CX,CY=-1.037177,-.649232
P=lambda x,y,z:C.Point3D.create(x/10,y/10,z/10)
V=C.ValueInput.createByString

def write(name,obj):
    with open(os.path.join(HERE,name),'w',encoding='utf-8') as fp:json.dump(obj,fp,indent=2)

def inspect():
    try:
        app=C.Application.get();d=F.Design.cast(app.activeProduct);root=d.rootComponent
        mgr=F.TemporaryBRepManager.get()
        core=root.bRepBodies.itemByName('Core main')
        result=[]
        for z in [-10,0,20,40,55,60,76,84,100,116,136,147]:
            for angle in range(0,360,45):
                a=math.radians(angle);x,y=math.cos(a),math.sin(a)
                tool=mgr.createCylinderOrCone(P(CX+21*x,CY+21*y,z),.2,P(CX+11.5*x,CY+11.5*y,z),.2)
                body=mgr.copy(core)
                ok=mgr.booleanOperation(body,tool,F.BooleanTypes.IntersectionBooleanType)
                result.append({'z_mm':z,'angle_deg':angle,'core_wall_intersection_mm3':body.volume*1000 if ok else 0})
        write('hilt02-inspection.json',{'status':'complete','cable_bores':result})
    except:write('hilt02-inspection.json',{'status':'failed','error':traceback.format_exc()})

class Builder:
    def __init__(self,d):
        self.d=d;self.m=F.TemporaryBRepManager.get()
        self.colors={k:d.appearances.itemByName(v) for k,v in [('silver','LS_alu_v2'),('gold','LS_gold_v2'),('black','LS_dark_v2')]}
    def cyl(self,a,b,r):return self.m.createCylinderOrCone(P(*a),r/10,P(*b),r/10)
    def box(self,x0,x1,y0,y1,z0,z1):
        return self.m.createBox(C.OrientedBoundingBox3D.create(P((x0+x1)/2,(y0+y1)/2,(z0+z1)/2),C.Vector3D.create(1,0,0),C.Vector3D.create(0,1,0),(x1-x0)/10,(y1-y0)/10,(z1-z0)/10))
    def op(self,a,b,kind):
        assert self.m.booleanOperation(a,b,kind),'Temporary Boolean failed'
        return a
    def union(self,a,b):return self.op(a,b,F.BooleanTypes.UnionBooleanType)
    def cut(self,a,b):return self.op(a,b,F.BooleanTypes.DifferenceBooleanType)
    def intersect(self,a,b):return self.op(a,b,F.BooleanTypes.IntersectionBooleanType)
    def copy(self,b):return self.m.copy(b)
    def rotate(self,b,angle):
        m=C.Matrix3D.create();m.setToRotation(math.radians(angle),C.Vector3D.create(0,0,1),P(0,0,0));self.m.transform(b,m);return b
    def annulus(self,ro,ri,z0,z1):return self.cut(self.cyl((0,0,z0),(0,0,z1),ro),self.cyl((0,0,z0-1),(0,0,z1+1),ri))
    def hex(self,af,axis,start,end,center):
        # Intersect six half-spaces to obtain a true hexagonal prism.
        r=af/math.sqrt(3)
        b=self.box(-r,r,-r,r,start,end)
        for ang in [0,60,120]:
            tool=self.box(-af/2,af/2,-r*3,r*3,start-1,end+1)
            self.rotate(tool,ang);self.intersect(b,tool)
        if axis=='x':
            t=C.Matrix3D.create();t.setToRotation(math.pi/2,C.Vector3D.create(0,1,0),P(0,0,0));self.m.transform(b,t)
        elif axis=='y':
            t=C.Matrix3D.create();t.setToRotation(-math.pi/2,C.Vector3D.create(1,0,0),P(0,0,0));self.m.transform(b,t)
        t=C.Matrix3D.create();t.translation=C.Vector3D.create(center[0]/10,center[1]/10,center[2]/10);self.m.transform(b,t)
        return b
    def octagon(self,halfwidth,halflength,y0,y1,zc,corner=2):
        b=self.box(-halfwidth,halfwidth,y0,y1,zc-halflength,zc+halflength)
        # Plane equation abs(x)+abs(z-zc)<=halfwidth+halflength-corner.
        limit=halfwidth+halflength-corner
        for sx in [-1,1]:
            for sz in [-1,1]:
                # A rotated box whose near face clips one rectangular corner.
                n=C.Vector3D.create(sx/math.sqrt(2),0,sz/math.sqrt(2))
                center=P(sx*(limit/2+25/math.sqrt(2)),(y0+y1)/2,zc+sz*(limit/2+25/math.sqrt(2)))
                cut=self.m.createBox(C.OrientedBoundingBox3D.create(center,n,C.Vector3D.create(0,1,0),5,(y1-y0+4)/10,10))
                self.cut(b,cut)
        return b
    def capsule(self,angle,zc,length,width,r0=16,r1=27):
        h=length/2-width/2
        tool=self.box(r0,r1,-width/2,width/2,zc-h,zc+h)
        for z in [zc-h,zc+h]:self.union(tool,self.cyl((r0,0,z),(r1,0,z),width/2))
        return self.rotate(tool,angle)
    def component(self,parent,name,transform=None):
        o=parent.occurrences.addNewComponent(transform or C.Matrix3D.create());o.component.name=name;return o
    def put(self,c,b,name,color):
        bf=c.features.baseFeatures.add();bf.name=name;bf.startEdit()
        try:
            source=c.bRepBodies.add(b,bf);source.name=name
            if self.colors.get(color):source.appearance=self.colors[color]
        finally:bf.finishEdit()
        result=bf.bodies.item(0);result.name=name
        if self.colors.get(color):result.appearance=self.colors[color]
        return result
    def native_cylinder(self,c,name,r,z,h,operation=F.FeatureOperations.NewBodyFeatureOperation,diameter_expression=None):
        pi=c.constructionPlanes.createInput();pi.setByOffset(c.xYConstructionPlane,V(str(z)+' mm'))
        plane=c.constructionPlanes.add(pi);plane.isLightBulbOn=False
        sk=c.sketches.add(plane);sk.name=name+' - Profil'
        circle=sk.sketchCurves.sketchCircles.addByCenterRadius(P(0,0,0),r/10)
        sk.geometricConstraints.addCoincident(circle.centerSketchPoint,sk.originPoint)
        dim=sk.sketchDimensions.addDiameterDimension(circle,P(r+3,0,0))
        dim.parameter.expression=diameter_expression or str(2*r)+' mm'
        xi=c.features.extrudeFeatures.createInput(sk.profiles.item(0),operation);xi.setDistanceExtent(False,V(str(h)+' mm'))
        f=c.features.extrudeFeatures.add(xi);f.name=name;sk.isVisible=False
        return f.bodies.item(0)

def build():
    report={'status':'started','parts':[]};write('hilt02-build.json',report)
    try:
        app=C.Application.get();d=F.Design.cast(app.activeProduct);root=d.rootComponent;b=Builder(d)
        main=next(o for o in root.occurrences if o.component.name.startswith('HILT_01'))
        ass=main.component
        existing=[o for o in ass.occurrences if o.component.name.startswith('HILT_02')]
        if existing:
            for o in existing:o.deleteMe()
        rot=C.Matrix3D.create();rot.setToRotation(math.pi/2,C.Vector3D.create(0,0,1),P(0,0,0))
        ext=b.component(ass,'HILT_02 - Schalter und verschraubte Fensterverkleidungen',rot)
        e=ext.component
        def part(name,temp,color='silver'):
            o=b.component(e,name);body=b.put(o.component,temp,name,color)
            report['parts'].append({'name':name,'volume_mm3':body.volume*1000});write('hilt02-build.json',report)
            return o
        # Separate supplier-based switch part: local Z is its actuation axis,
        # Z0 the underside of the flange. Only published dimensions are exact.
        for name,expr,note in [('SW19_flange_D','21.8 mm','Supplier drawing'),('SW19_thread_D','19 mm','Supplier M19x1'),('SW19_flange_T','2 mm','Supplier drawing'),('SW19_thread_L','6.2 mm','Drawing axial dimension'),('SW19_rear_L','9.9 mm','Overall rear envelope from flange underside')]:
            if not d.userParameters.itemByName(name):d.userParameters.add(name,V(expr),'mm',note)
        pose=C.Matrix3D.create();pose.setWithCoordinateSystem(P(0,-30,103.5),C.Vector3D.create(1,0,0),C.Vector3D.create(0,0,1),C.Vector3D.create(0,-1,0))
        sw=b.component(e,'KAUFTEIL Schalter 19mm - M19x1 - Lieferantenreferenz',pose);c=sw.component
        case=b.native_cylinder(c,'Kopf D21.8 T2',10.9,0,2,diameter_expression='SW19_flange_D')
        case=b.native_cylinder(c,'Gewindeschaft D19 L6.2',9.5,-6.2,6.2,F.FeatureOperations.JoinFeatureOperation,'SW19_thread_D')
        case=b.native_cylinder(c,'Rueckgehaeuse - angenaehert D17',8.5,-8.9,2.7,F.FeatureOperations.JoinFeatureOperation)
        case.appearance=b.colors['silver'];case.name='Schalter-Metallgehaeuse - M19x1'
        face=next(f for f in case.faces if (C.Cylinder.cast(f.geometry) and abs(C.Cylinder.cast(f.geometry).radius-.95)<1e-6))
        # M19x1 is a supplier size absent from Fusion's installed ISO table.
        # Keep the exact nominal shaft and persistent thread callout rather than
        # substituting an incorrect standard size on a purchased reference part.
        face.attributes.add('SupplierThread','designation','M19x1 RH; nominal envelope; no modeled helix')
        # Front push surface diameter is visual only; exclude it from supplier dimensions.
        b.native_cylinder(c,'Tasterflaeche - rein optisch',8.5,1.9,.2,F.FeatureOperations.CutFeatureOperation)
        button=b.native_cylinder(c,'Tastflaeche - D16.8 angenaehert',8.4,1.9,.1);button.appearance=b.colors['black']
        b.put(c,b.box(-4.2,4.2,-5.05,5.05,-9.9,-8.9),'Anschlussblock 8.4x10.1 - Anschluesse schematisch','black')
        nut=b.hex(22,'z',-4.5,-2.5,(0,0,0));b.cut(nut,b.cyl((0,0,-5),(0,0,-2),9.6))
        b.put(c,nut,'Schalter-Kontermutter - SW22 T2 angenommen','gold')
        c.attributes.add('Hilt02','supplier_dimensions','D21.8; M19x1; head2; rear9.9; thread6.2; terminal8.4x10.1')
        c.attributes.add('Hilt02','assumptions','Nut AF22 thickness2; tail diameter17; button face16.8; electrical contacts not defined')
        os.makedirs(OUT,exist_ok=True)
        export=d.exportManager
        for kind in ['f3d','step']:
            fn=os.path.join(OUT,'Schalter_19mm_M19x1.'+kind)
            options=export.createFusionArchiveExportOptions(fn,c) if kind=='f3d' else export.createSTEPExportOptions(fn,c)
            assert export.execute(options)
        report['switch_exported']=True;write('hilt02-build.json',report)
        # Lower six-window collar. End rings clamp to the bare aluminium; black
        # backing is a separate TPU part between the shoulders.
        lower=b.annulus(20.2,17.45,-31,1)
        b.union(lower,b.annulus(22.8,17.45,-31,-26));b.union(lower,b.annulus(22.8,17.45,-4,1))
        b.cut(lower,b.cyl((0,0,-26),(0,0,-4),18.15))
        for angle in range(0,360,60):b.cut(lower,b.capsule(angle,-16,16,5.4))
        # Upper sculpted armor: two long side windows, one rear window, a clipped
        # octagonal switch pod, and an external protected cable channel to Z84.
        upper=b.annulus(20.2,17.45,78,131)
        b.union(upper,b.annulus(22.8,17.45,78,83));b.union(upper,b.annulus(22.8,17.45,126,131))
        b.cut(upper,b.cyl((0,0,83),(0,0,126),18.15))
        for angle in [0,90,180]:b.cut(upper,b.capsule(angle,104,29,7.5))
        pod=b.octagon(17,19.5,-27.5,-12,103.5,2)
        b.union(upper,pod)
        b.cut(upper,b.cyl((0,0,77),(0,0,132),17.45))
        b.cut(upper,b.cyl((0,0,83),(0,0,126),18.15))
        b.cut(upper,b.octagon(13,15.5,-28,-18.3,103.5,2))
        b.cut(upper,b.box(-3.2,3.2,-20.6,-16,86,105))
        b.cut(upper,b.cyl((0,-19,88),(0,-16,88),3.7))
        # Four cover screws into accessible anti-rotation hex pockets, never into aluminium.
        for x in [-13,13]:
            for z in [87.7,119.3]:
                b.cut(upper,b.cyl((x,-29,z),(x,-21,z),1.4))
                b.cut(upper,b.hex(5.3,'y',-24.5,-22.3,(x,0,z)))
                # Nut insertion from the opened pod cavity, after removing the cover.
                sign=1 if x>0 else -1
                xa,xb=sorted([sign*9.0,sign*13.1])
                b.cut(upper,b.box(xa,xb,-24.6,-22.2,z-2.65,z+2.65))
        # Tangential clamp bolts are recessed in the end bands. Pocket openings are
        # accessible from outside; the mating nuts sit against the X=-2 shoulder.
        for shell,zs in [(lower,[-28.5,-1.5]),(upper,[80.5,128.5])]:
            for z in zs:
                for y in [-20,20]:
                    b.cut(shell,b.cyl((-15,y,z),(15,y,z),1.15))
                    b.cut(shell,b.cyl((3.6,y,z),(15,y,z),2.1))
                    b.cut(shell,b.hex(4.2,'x',-15,-2,(0,y,z)))
        for prefix,shell in [('D20 Fensterkragen unten',lower),('D22 Steuerpanzer oben',upper)]:
            for offset,label,x0,x1 in [(0,'L',-50,-.15),(1,'R',.15,50)]:
                half=b.intersect(b.copy(shell),b.box(x0,x1,-50,50,-40,140))
                part(prefix.split(' ')[0][0] + str(int(prefix[1:3])+offset)+' '+prefix[4:]+' '+label,half,'silver')
        cover=b.octagon(17,19.5,-30,-27.5,103.5,2)
        b.cut(cover,b.cyl((0,-31,103.5),(0,-26,103.5),9.7))
        for x in [-13,13]:
            for z in [87.7,119.3]:b.cut(cover,b.cyl((x,-31,z),(x,-26,z),1.4))
        part('D24 Schalterdeckel - 19.4 Durchgang - T2.5',cover,'gold')
        liner=b.annulus(18.05,17.45,83.1,125.9)
        b.cut(liner,b.box(-4,4,-23,-16,82,107))
        part('D25 Dunkle Unterlage oben - TPU',liner,'black')
        part('D26 Dunkle Unterlage unten - TPU',b.annulus(18.05,17.45,-25.9,-4.1),'black')
        bush=b.cyl((0,-17.4,88),(0,-18.2,88),3.5)
        b.union(bush,b.cyl((0,-14.3,88),(0,-17.4,88),2.45))
        b.cut(bush,b.cyl((0,-14,88),(0,-18.5,88),1.6))
        part('D27 Kabeltülle - TPU - Loch5 Kanal3.2',bush,'black')
        # Purchased bolts/nuts as clearance references, grouped by assembly.
        hw=b.component(e,'KAUFTEILE - 8xM2x8 und 4xM2.5x8 - schematisch').component
        n=0
        for zs in [[-28.5,-1.5],[80.5,128.5]]:
            for z in zs:
                for y in [-20,20]:
                    n+=1
                    bolt=b.cyl((-4.4,y,z),(3.6,y,z),1)
                    b.union(bolt,b.cyl((3.6,y,z),(5.6,y,z),1.9))
                    b.put(hw,bolt,'M2x8 %d'%n,'gold')
                    nut=b.hex(4,'x',-3.6,-2,(0,y,z));b.cut(nut,b.cyl((-4,y,z),(-1,y,z),1.05))
                    b.put(hw,nut,'M2 Mutter %d'%n,'gold')
        for x in [-13,13]:
            for z in [87.7,119.3]:
                bolt=b.cyl((x,-30,z),(x,-22,z),1.25)
                b.union(bolt,b.cyl((x,-32.5,z),(x,-30,z),2.25))
                b.put(hw,bolt,'M2.5x8 Deckelschraube','gold')
                nut=b.hex(5,'y',-24.4,-22.4,(x,0,z));b.cut(nut,b.cyl((x,-25,z),(x,-22,z),1.3))
                b.put(hw,nut,'M2.5 Deckelmutter','gold')
        # Bore only the outer tube, facing the existing core opening (+X). The grommet
        # ends at R14.3, outside the Ø28 extraction envelope.
        tube=next(o.component for o in ass.occurrences if o.component.name.startswith('01 '))
        old_tool=next((f for f in tube.features.baseFeatures if f.name=='HILT02 D5 Bohrwerkzeug'),None)
        old_cut=next((f for f in tube.features.combineFeatures if f.name.startswith('HILT02 Kabeldurchgang')),None)
        if old_tool and old_cut and old_cut.name!='HILT02 Kabeldurchgang D5 Z88':
            old_tool.startEdit()
            try:assert old_tool.updateBody(old_tool.bodies.item(0),b.cyl((12,0,88),(22,0,88),2.5))
            finally:old_tool.finishEdit()
            old_cut.name='HILT02 Kabeldurchgang D5 Z88'
        elif not old_cut:
            tool=b.put(tube,b.cyl((12,0,88),(22,0,88),2.5),'HILT02 D5 Bohrwerkzeug','silver')
            target=tube.bRepBodies.itemByName('Griffrohr')
            tools=C.ObjectCollection.create();tools.add(tool)
            ci=tube.features.combineFeatures.createInput(target,tools);ci.operation=F.FeatureOperations.CutFeatureOperation
            cf=tube.features.combineFeatures.add(ci);cf.name='HILT02 Kabeldurchgang D5 Z88'
        # Previous undecorated sleeve is retained in the file as a hidden baseline.
        for o in ass.occurrences:
            if o.component.name.startswith(('D01 ','D08 ','D09 ','D10 ')):o.isLightBulbOn=False
        if d.snapshots.hasPendingSnapshot:d.snapshots.add()
        d.computeAll();app.activeViewport.fit()
        report['status']='complete';write('hilt02-build.json',report)
    except:
        report['status']='failed';report['error']=traceback.format_exc();write('hilt02-build.json',report)

def finish():
    report={'status':'started','collisions':[],'core_collisions':[],'new_feature_warnings':[]}
    write('hilt02-validation.json',report)
    try:
        app=C.Application.get();d=F.Design.cast(app.activeProduct);root=d.rootComponent;b=Builder(d)
        main=next(o for o in root.occurrences if o.component.name.startswith('HILT_01'))
        ext=next(o for o in main.component.occurrences if o.component.name.startswith('HILT_02'))
        visible=[]
        for o in root.allOccurrences:
            if not o.fullPathName.startswith(main.component.name) or not o.isVisible:continue
            for body in o.bRepBodies:
                if body.isVisible:visible.append((o,body))
        report['visible_bodies']=len(visible)
        def intersect_volume(a,bb):
            result=b.copy(a)
            ok=b.m.booleanOperation(result,b.copy(bb),F.BooleanTypes.IntersectionBooleanType)
            return result.volume*1000 if ok else 0
        def overlap_boxes(a,bb):
            aa=a.boundingBox;bc=bb.boundingBox
            return all(getattr(aa.maxPoint,k)>getattr(bc.minPoint,k)+1e-6 and getattr(bc.maxPoint,k)>getattr(aa.minPoint,k)+1e-6 for k in ['x','y','z'])
        for i,(one,a) in enumerate(visible):
            for two,bb in visible[i+1:]:
                if not overlap_boxes(a,bb):continue
                v=intersect_volume(a,bb)
                if v>.001:report['collisions'].append({'one':one.component.name+'/'+a.name,'two':two.component.name+'/'+bb.name,'mm3':v})
            for name in ['Core main','Core speaker section']:
                ref=root.bRepBodies.itemByName(name)
                if overlap_boxes(a,ref):
                    v=intersect_volume(a,ref)
                    if v>.001:report['core_collisions'].append({'part':one.component.name+'/'+a.name,'core':name,'mm3':v})
        tube=next(o for o in main.component.occurrences if o.component.name.startswith('01 ')).createForAssemblyContext(main)
        envelope=b.cyl((CX,CY,-43),(CX,CY,155),14)
        report['core_extraction_intersection_mm3']=intersect_volume(envelope,tube.bRepBodies.item(0))
        cable=b.cyl((CX+11.5,CY,88),(CX+20,CY,88),1.6)
        report['cable_path_core_intersection_mm3']=intersect_volume(cable,root.bRepBodies.itemByName('Core main'))
        for o in ext.component.allOccurrences:
            for f in o.component.features:
                if f.healthState!=F.FeatureHealthStates.HealthyFeatureHealthState:report['new_feature_warnings'].append({'part':o.component.name,'feature':f.name,'message':f.errorOrWarningMessage})
        write('hilt02-validation.json',report)
        # A reproducible native archive retains both new direct BRep parts and
        # dimensioned supplier switch features. STEP excludes hidden baseline parts.
        os.makedirs(OUT,exist_ok=True);export=d.exportManager
        f3=export.createFusionArchiveExportOptions(os.path.join(OUT,'Hilt_02.f3d'),main.component)
        assert export.execute(f3)
        st=export.createSTEPExportOptions(os.path.join(OUT,'Hilt_02.step'),main.component)
        st.isIncludingInvisibleBodies=False;st.isIncludingInvisibleComponents=False
        assert export.execute(st)
        report['stls']=[]
        for o in root.allOccurrences:
            if not o.fullPathName.startswith(main.component.name) or not o.isVisible or not o.component.name.startswith('D'):continue
            key=o.component.name.split(' ')[0]
            options=export.createSTLExportOptions(o.component);options.meshRefinement=F.MeshRefinementSettings.MeshRefinementHigh
            options.filename=os.path.join(OUT,key+'.stl');assert export.execute(options)
            report['stls'].append({'id':key,'name':o.component.name})
        view=app.activeViewport
        cam=view.camera;cam.cameraType=C.CameraTypes.OrthographicCameraType
        cam.eye=C.Point3D.create(45,-32,20);cam.target=P(CX,CY,70);cam.upVector=C.Vector3D.create(0,0,1);cam.isFitView=True
        view.camera=cam;view.fit();view.refresh()
        assert view.saveAsImageFile(os.path.join(OUT,'Hilt_02_Ansicht.png'),1400,1800)
        # Detail view: temporarily hide the core and other components. Restore every
        # visibility afterwards, and do not persist a dismantled presentation state.
        changes=[]
        def hide(obj):
            changes.append((obj,obj.isLightBulbOn));obj.isLightBulbOn=False
        try:
            for body in root.bRepBodies:hide(body)
            for o in main.component.occurrences:
                if o.component!=ext.component:hide(o)
            for o in ext.component.occurrences:
                if o.component.name.startswith(('D20 ','D21 ','D26 ')):hide(o)
                if o.component.name.startswith('KAUFTEILE'):
                    for body in o.component.bRepBodies:
                        if body.boundingBox.maxPoint.z*10<70:hide(body)
            view.fit();view.refresh()
            assert view.saveAsImageFile(os.path.join(OUT,'Schaltermodul_Detail.png'),1300,1100)
        finally:
            for obj,state in reversed(changes):obj.isLightBulbOn=state
            view.camera=cam;view.fit();view.refresh()
        report['save_succeeded']=app.activeDocument.save('Hilt 02: separater M19x1-Schalter, abnehmbare Fensterschalen, gefangene Muttern und Kabeldurchführung.')
        report['status']='complete';write('hilt02-validation.json',report)
    except:
        report['status']='failed';report['error']=traceback.format_exc();write('hilt02-validation.json',report)
