"""Fusion native design generator. All lengths in mm; API coordinates in cm.

Run via CoreInspect with build-request.json mode=build. Refuses duplicate builds.
Original core bodies and PCB remain unmodified. Profile sketches are dimensioned.
"""
import adsk.core as C
import adsk.fusion as F
import os, json, math, traceback

HERE = os.path.dirname(__file__)
P = C.Point3D.create
V = C.ValueInput.createByString

def build():
    app=C.Application.get()
    design=F.Design.cast(app.activeProduct)
    root=design.rootComponent
    previous={}
    if os.path.exists(os.path.join(HERE,'build-report.json')):
        with open(os.path.join(HERE,'build-report.json'),encoding='utf-8') as fp: previous=json.load(fp)
    report={'status':'started','warnings':[], 'parts':[], 'threads':[]}
    def log():
        with open(os.path.join(HERE,'build-report.json'),'w',encoding='utf-8') as fp:
            json.dump(report,fp,indent=2)
    log()
    try:
        assert 'AI editable file' in app.activeDocument.name, 'Select the authorized editable core document.'
        existing=[o for o in root.occurrences if o.component.name.startswith('HILT_01')]
        if existing:
            assert previous.get('status')=='failed', 'Completed hilt already exists; do not overwrite.'
            for occurrence in existing: occurrence.deleteMe()
            design.computeAll()
            for name in ['LS_tube_OD','LS_core_bore','LS_blade_bore','LS_head_OD','LS_thread_D','LS_grip_root']:
                parameter=design.userParameters.itemByName(name)
                if parameter: parameter.deleteMe()
        core=root.bRepBodies.itemByName('Core main')
        speaker=root.bRepBodies.itemByName('Core speaker section')
        assert core and speaker, 'Expected source bodies missing.'
        for name,expr,comment in [
            ('LS_tube_OD','34.8 mm','Finish OD from 35 mm stock'),
            ('LS_core_bore','28.3 mm','Finished sliding bore; raw tube ID 28 is too tight'),
            ('LS_blade_bore','25.6 mm','Provisional: measure the actual 1 inch blade before boring'),
            ('LS_head_OD','39.4 mm','Finish OD from 40 mm bar'),
            ('LS_thread_D','33 mm','M33x1 RH, tube has external threads'),
            ('LS_grip_root','33.6 mm','Minimum grip recess diameter'),
        ]:
            assert not design.userParameters.itemByName(name), 'Parameter collision: '+name
            design.userParameters.add(name,V(expr),'mm',comment)
        m=C.Matrix3D.create()
        m.translation=C.Vector3D.create(-1.037177/10,-0.649232/10,0)
        assembly=root.occurrences.addNewComponent(m)
        assembly.component.name='HILT_01 - Drehteile und Druckteile'
        ass=assembly.component
        # Use a copy of an existing appearance, retaining a useful metallic base where available.
        appearances={}
        for key,color,keyword in [('alu',(181,189,199),'aluminum'),('dark',(25,30,38),'plastic'),('gold',(166,121,51),'brass')]:
            source=None
            for lib in app.materialLibraries:
                for a in lib.appearances:
                    if any(word in a.name.lower() for word in {'aluminum':['aluminium - satiniert'],'plastic':['abs (wei'],'brass':['brass','messing']}[keyword]): source=a; break
                if source: break
            if not source and design.appearances.count: source=design.appearances.item(0)
            if source:
                a=design.appearances.itemByName('LS_'+key+'_v2') or design.appearances.addByCopy(source,'LS_'+key+'_v2')
                for prop_id in ['generic_diffuse','surface_albedo','opaque_albedo'] + (['metal_f0'] if key!='dark' else []):
                    prop=a.appearanceProperties.itemById(prop_id)
                    if prop and isinstance(prop,C.ColorProperty): prop.value=C.Color.create(*color,255)
                appearances[key]=a
        def comp(name):
            o=ass.occurrences.addNewComponent(C.Matrix3D.create())
            o.component.name=name
            return o.component
        def revolve(c,name,coords,color='alu',expressions=None):
            """coords contains (radius,z) stations forming a closed material section."""
            sk=c.sketches.add(c.xZConstructionPlane)
            sk.name=name+' - Drehprofil mm'
            sk.isComputeDeferred=True
            lines=sk.sketchCurves.sketchLines
            pts=[sk.modelToSketchSpace(P(r/10,0,z/10)) for r,z in coords]
            first=lines.addByTwoPoints(pts[0],pts[1])
            endpoints=[first.startSketchPoint,first.endSketchPoint]
            last=first
            for pt in pts[2:]:
                last=lines.addByTwoPoints(last.endSketchPoint,pt)
                endpoints.append(last.endSketchPoint)
            lines.addByTwoPoints(last.endSketchPoint,first.startSketchPoint)
            sk.isComputeDeferred=False
            # Coordinate dimensions retain the profile and drive critical diameters via parameters.
            failures=[]
            for i,((r,z),pt) in enumerate(zip(coords,endpoints)):
                for orient,value,offset in [(F.DimensionOrientations.HorizontalDimensionOrientation,r,(0.2,0.1)),
                                             (F.DimensionOrientations.VerticalDimensionOrientation,abs(z),(0.1,0.2))]:
                    if value < 1e-8: continue
                    try:
                        g=pt.geometry
                        d=sk.sketchDimensions.addDistanceDimension(sk.originPoint,pt,orient,P(g.x+offset[0],g.y+offset[1],0))
                        if orient==F.DimensionOrientations.HorizontalDimensionOrientation:
                            d.parameter.expression=(expressions or {}).get(i,str(r)+' mm')
                        else: d.parameter.expression=str(abs(z))+' mm'
                    except Exception as e: failures.append(str(e))
            if failures: report['warnings'].append({'sketch':sk.name,'coordinate_dimensions_skipped':len(failures)})
            assert sk.profiles.count==1, name+' invalid profile: '+str(sk.profiles.count)
            ri=c.features.revolveFeatures.createInput(sk.profiles.item(0),c.zConstructionAxis,F.FeatureOperations.NewBodyFeatureOperation)
            ri.setAngleExtent(False,V('360 deg'))
            feature=c.features.revolveFeatures.add(ri)
            feature.name=name+' - 360 Grad'
            body=feature.bodies.item(0)
            body.name=name
            if color in appearances: body.appearance=appearances[color]
            sk.isVisible=False
            report['parts'].append({'name':c.name,'body':name,'stations_radius_z_mm':coords,'volume_mm3':body.volume*1000})
            log()
            return body
        def thread(c,body,internal,zlo,zhi,radius,designation='M33x1',modeled=True):
            candidates=[]
            for f in body.faces:
                cy=C.Cylinder.cast(f.geometry)
                if cy and abs(cy.radius*10-radius)<0.03 and abs(cy.axis.z)>.99:
                    bb=f.boundingBox
                    if abs(bb.minPoint.z*10-zlo)<.05 and abs(bb.maxPoint.z*10-zhi)<.05: candidates.append(f)
            assert len(candidates)==1, 'Thread face selection '+c.name+str((zlo,zhi,radius,len(candidates)))
            info=F.ThreadInfo.create(False,internal,'ISO Metric profile',designation,'6H' if internal else '6g',True)
            ti=c.features.threadFeatures.createInput(candidates[0],info)
            ti.isModeled=modeled
            tf=c.features.threadFeatures.add(ti)
            tf.name=designation+' '+('6H innen' if internal else '6g aussen')
            report['threads'].append({'component':c.name,'designation':designation,'internal':internal,'modeled':tf.isModeled,'z_mm':[zlo,zhi]})
            log()
            return tf
        # MAIN TUBE. External end threads preserve an unobstructed removal bore.
        tube=comp('01 Griffrohr - Alu 35x28 - L198')
        outer=[(16.0,-43),(16.5,-42.5),(16.5,-34),(15.9,-34),(15.9,-33),
               (17.1,-33),(17.4,-32.7),(17.4,-20),(17.0,-19.6),(17.0,-18.4),(17.4,-18),
               (17.4,-10)]
        for z in [-10,2,14,26,38,50,62]:
            if outer[-1]!=(17.4,z): outer.append((17.4,z))
            outer.extend([(16.8,z+.6),(16.8,z+7.4),(17.4,z+8),(17.4,z+12)])
        outer.extend([(17.4,79),(17.0,79.4),(17.0,80.6),(17.4,81),
                      (17.4,125),(17.0,125.4),(17.0,126.6),(17.4,127),
                      (17.4,131),(16.9,131.5),(16.9,139),(17.4,139.5),(17.4,142.7),
                      (17.1,143),(15.9,143),(15.9,144),(16.5,144),(16.5,154.5),(16.0,155)])
        coords=outer+[(14.45,155),(14.15,154.7),(14.15,-42.7),(14.45,-43)]
        exp={i:'LS_tube_OD/2' for i,(r,z) in enumerate(coords) if r==17.4}
        exp.update({i:'LS_core_bore/2' for i,(r,z) in enumerate(coords) if r==14.15})
        exp.update({i:'LS_grip_root/2' for i,(r,z) in enumerate(coords) if r==16.8})
        tb=revolve(tube,'Griffrohr',coords,expressions=exp)
        thread(tube,tb,False,-42.5,-34,16.5)
        thread(tube,tb,False,144,154.5,16.5)
        # Emitter screws OVER the tube, with a separate 45 mm blade socket above the core.
        emitter=comp('02 Emitter - Alu 40 - L58')
        eo=[(18.9,143),(19.7,143.8),(19.7,148),(19.1,148.6),(19.1,150),
            (18.0,151.1),(18.0,161),(18.8,161.8),(18.8,177),
            (19.7,177.9),(19.7,181),(18.8,181.9),(18.8,186),
            (19.7,186.9),(19.7,190),(18.8,190.9),(18.8,196),
            (19.7,196.9),(19.7,200.2),(18.9,201)]
        ei=[(13.2,201),(12.8,200.6),(12.8,156),(14.3,156),(14.3,155.7),
            (16.7,155.7),(16.7,154.4),(16.0,154.4),(16.0,143.5),(16.5,143)]
        ec=eo+ei
        eb=revolve(emitter,'Emitter',ec,expressions={i:'LS_blade_bore/2' for i,(r,z) in enumerate(ec) if r==12.8})
        thread(emitter,eb,True,143.5,154.4,16.0)
        # Radial M4 grub screw, pilot 3.3 mm, only the near wall. No opposite-wall hole.
        plane_in=emitter.constructionPlanes.createInput()
        plane_in.setByOffset(emitter.xZConstructionPlane,V('-22 mm'))
        plane=emitter.constructionPlanes.add(plane_in)
        sk=emitter.sketches.add(plane)
        sk.name='M4 Blade-Klemmung - Kernloch 3.3 - Z172'
        center=sk.modelToSketchSpace(P(0,2.2,17.2))
        sk.sketchCurves.sketchCircles.addByCenterRadius(center,.165)
        ext=emitter.features.extrudeFeatures.createInput(sk.profiles.item(0),F.FeatureOperations.CutFeatureOperation)
        # XZ normal points -Y. Offset -22 is +Y; positive cut travels inward.
        ext.setSymmetricExtent(V('22 mm'),True)
        cut=emitter.features.extrudeFeatures.add(ext)
        cut.name='M4 Kernloch - nur eine Wand'
        sk.isVisible=False
        plane.isLightBulbOn=False
        # Thread the small radial bore cosmetically; the internal M4 callout remains editable.
        small=[]
        for f in eb.faces:
            cy=C.Cylinder.cast(f.geometry)
            if cy and abs(cy.radius-.165)<.001 and abs(cy.axis.y)>.99: small.append(f)
        assert len(small)==1, 'M4 pilot selection failed'
        info=F.ThreadInfo.create(False,True,'ISO Metric profile','M4x0.7','6H',True)
        tin=emitter.features.threadFeatures.createInput(small[0],info)
        tin.isModeled=False
        emitter.features.threadFeatures.add(tin).name='M4x0.7 - 6H - Blade-Klemmschraube'
        # Pommel: central sound opening is turned; grille is printed separately.
        pommel=comp('03 Pommel - Alu 40 - L28')
        pc=[(16.8,-61),(18.2,-59.6),(19.7,-57),(19.7,-54),
            (19.0,-53.3),(19.0,-51.7),(19.7,-51),(19.7,-46),
            (19.0,-45.3),(19.0,-43.7),(19.7,-43),(19.7,-34),
            (18.7,-33),(16.5,-33),(16.0,-33.5),(16.0,-42.5),
            (16.7,-42.5),(16.7,-44),(14.2,-44),(14.2,-55),
            (13.1,-55),(13.1,-58),(11.5,-58),(11.0,-58.5),(11.0,-60.5),(11.5,-61)]
        pb=revolve(pommel,'Pommel mit axialem Schallauslass',pc)
        thread(pommel,pb,True,-42.5,-33.5,16.0)
        # TPU bands stretch over the tube, then recover into the shallow grip recesses.
        for index,z in enumerate([-10,2,14,26,38,50,62],1):
            c=comp('D%02d TPU-Griffring'%index)
            revolve(c,'TPU-Griffring %d'%index,[(16.86,z+.8),(17.2,z+.8),(17.4,z+1.0),
                     (17.4,z+7),(17.2,z+7.2),(16.86,z+7.2)],'dark')
        sleeve=comp('D08 Bedienmanschette - Druckteil - Schalter offen')
        revolve(sleeve,'Abnehmbare Bedienmanschette',[(17.5,84),(18.0,84),(18.3,84.5),(18.3,122.5),(18.0,123),(17.5,123)],'dark')
        # Retained between slide-on accent rings with removable adhesive. No switch cut yet.
        for n,z in enumerate([81.5,123.5],9):
            c=comp('D%02d Akzentring - Druckteil'%n)
            revolve(c,'Akzentring',[(17.5,z),(18.0,z),(18.2,z+.2),(18.2,z+1.8),(18,z+2),(17.5,z+2)],'gold')
        # Pommel support stops on the speaker carrier rim, leaving a 25 mm sound passage.
        support=comp('D11 Core-Stuetzring - TPU - axial abstimmen')
        revolve(support,'Core-Stuetzring',[(12.5,-56.2),(13,-56.2),(13,-55),(14.0,-55),(14.0,-44.2),(13.9,-44.2),(13.9,-37),(12.5,-37)],'dark')
        # Front washer avoids loading the connector. Its axial dimension is provisional.
        front=comp('D12 Core-Anschlagring - TPU - Kontaktstack pruefen')
        revolve(front,'Core-Anschlagring',[(10.8,155),(13.8,155),(13.8,156),(10.8,156)],'dark')
        grille=comp('D13 Lautsprechergitter - PETG')
        gb=revolve(grille,'Lautsprechergitter',[(0.5,-58),(13,-58),(13,-56.2),(0.5,-56.2)],'dark')
        pi=grille.constructionPlanes.createInput()
        pi.setByOffset(grille.xYConstructionPlane,V('-58 mm'))
        gp=grille.constructionPlanes.add(pi)
        gs=grille.sketches.add(gp)
        gs.name='Schalloeffnungen - axial druckbar'
        for ring,count in [(4,7),(8,14)]:
            for k in range(count):
                a=2*math.pi*k/count
                gs.sketchCurves.sketchCircles.addByCenterRadius(P(ring*math.cos(a)/10,ring*math.sin(a)/10,0),.12)
        profiles=C.ObjectCollection.create()
        for p in gs.profiles: profiles.add(p)
        xi=grille.features.extrudeFeatures.createInput(profiles,F.FeatureOperations.CutFeatureOperation)
        xi.setDistanceExtent(False,V('1.8 mm'))
        grille.features.extrudeFeatures.add(xi).name='21 Schallbohrungen D2.4'
        gs.isVisible=False
        gp.isLightBulbOn=False
        # Nominal blade envelope remains hidden and is excluded from hilt exports.
        # A short removable reference is enough to inspect insertion clearance.
        design.computeAll()
        app.activeViewport.fit()
        report['status']='geometry_complete'
        report['overall_length_mm']=262
        report['tube_length_mm']=198
        report['solid_stock_finished_lengths_mm']=[58,28]
        report['core_diametral_clearance_mm']=.3
        report['blade_diametral_clearance_mm']=.2
        report['assembly_token']=assembly.entityToken
        report['warnings'].extend([
            'Blade OD25.4 is nominal: finish bore to actual blade, test fit before final machining.',
            'Connector contact height and speaker preload are provisional; original model contains no full installed hardware verification.',
            'M33 threads modeled; manufacturing fit still requires matching the actual machined pair.',
            'Control sleeve has no switch opening; removable adhesive fastening is provisional.'
        ])
        # Verify core-to-hilt and interpart intersections using exact BRep booleans.
        manager=F.TemporaryBRepManager.get()
        core_collisions=[]
        for occurrence in ass.occurrences:
            for body in occurrence.bRepBodies:
                for ref in [core,speaker]:
                    # Hilt geometry is local to the common offset; source core is in root space.
                    a=manager.copy(body)
                    manager.transform(a,m)
                    b=manager.copy(ref)
                    if manager.booleanOperation(a,b,F.BooleanTypes.IntersectionBooleanType):
                        if a.volume>1e-7:
                            core_collisions.append({'part':occurrence.component.name,'core':ref.name,'volume_mm3':a.volume*1000})
        report['core_collisions']=core_collisions
        report['feature_health']=[{'name':design.timeline.item(i).name,
            'state':int(design.timeline.item(i).healthState),
            'message':design.timeline.item(i).errorOrWarningMessage}
            for i in range(design.timeline.count)
            if design.timeline.item(i).healthState != F.FeatureHealthStates.HealthyFeatureHealthState]
        log()
        export=design.exportManager
        out=os.path.join(HERE,'exports')
        os.makedirs(out,exist_ok=True)
        for kind in ['step','f3d']:
            try:
                filename=os.path.join(out,'Hilt_01.'+kind)
                options=export.createSTEPExportOptions(filename,ass) if kind=='step' else export.createFusionArchiveExportOptions(filename,ass)
                assert export.execute(options), 'Export returned false'
                report.setdefault('exports',[]).append(filename)
            except: report['warnings'].append({'export':kind,'error':traceback.format_exc()})
        for o in ass.occurrences:
            if o.component.name.startswith('D'):
                try:
                    opt=export.createSTLExportOptions(o.component)
                    opt.meshRefinement=F.MeshRefinementSettings.MeshRefinementHigh
                    opt.filename=os.path.join(out,o.component.name.split(' ')[0]+'.stl')
                    export.execute(opt)
                except: report['warnings'].append({'stl':o.component.name,'error':traceback.format_exc()})
        report['status']='complete'
        log()
    except:
        report['status']='failed'
        report['error']=traceback.format_exc()
        log()
        app.userInterface.messageBox('Hilt-Aufbau angehalten. Details: cad/build-report.json')
