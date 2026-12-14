"""Validate assembly, align modeled screw threads, export and save the editable file."""
import adsk.core as C
import adsk.fusion as F
import os,json,math,traceback
HERE=os.path.dirname(__file__)

def finish():
    app=C.Application.get()
    d=F.Design.cast(app.activeProduct)
    root=d.rootComponent
    out=os.path.join(HERE,'exports')
    report={'status':'started','pairs':[]}
    def log():
        with open(os.path.join(HERE,'validation-report.json'),'w',encoding='utf-8') as fp: json.dump(report,fp,indent=2)
    log()
    try:
        assemblies=[o for o in root.occurrences if o.component.name.startswith('HILT_01')]
        assert len(assemblies)==1
        ass=assemblies[0].component
        for name,color in [('LS_dark_v2',(25,30,38)),('LS_alu_v2',(215,221,229)),('LS_gold_v2',(190,144,65))]:
            appearance=d.appearances.itemByName(name)
            for prop_id in ['opaque_albedo'] if 'dark' in name else ['metal_f0']:
                prop=appearance.appearanceProperties.itemById(prop_id)
                if prop and isinstance(prop,C.ColorProperty): prop.value=C.Color.create(*color,255)
        occurrences=[o.createForAssemblyContext(assemblies[0]) for o in ass.occurrences]
        tube=next(o for o in occurrences if o.component.name.startswith('01 '))
        mgr=F.TemporaryBRepManager.get()
        def intersection(a,b):
            aa=mgr.copy(a); bb=mgr.copy(b)
            ok=mgr.booleanOperation(aa,bb,F.BooleanTypes.IntersectionBooleanType)
            return aa.volume*1000 if ok else 0
        def set_angle(o,angle):
            rot=C.Matrix3D.create()
            rot.setToRotation(math.radians(angle),C.Vector3D.create(0,0,1),C.Point3D.create(0,0,0))
            rot.translation=assemblies[0].transform2.translation
            o.transform2=rot
        # Complete the provisional front support stack up to the emitter shoulder.
        front=next(o.component for o in occurrences if o.component.name.startswith('D12'))
        for dim in front.sketches.item(0).sketchDimensions:
            if abs(dim.parameter.value-15.57)<1e-6: dim.parameter.expression='156 mm'
        emitter=next(o.component for o in occurrences if o.component.name.startswith('02 '))
        for dim in emitter.sketches.item(0).sketchDimensions:
            if abs(dim.parameter.value-15.48)<1e-6: dim.parameter.expression='154.4 mm'
        build_path=os.path.join(HERE,'build-report.json')
        with open(build_path,encoding='utf-8') as fp: built=json.load(fp)
        for part in built['parts']:
            if part['name'].startswith('D12'):
                for point in part['stations_radius_z_mm']:
                    if point[1]==155.7: point[1]=156
            if part['name'].startswith('02 '):
                for point in part['stations_radius_z_mm']:
                    if point[1]==154.8:point[1]=154.4
        for thread in built['threads']:
            if thread['component'].startswith('02 '):thread['z_mm'][1]=154.4
        with open(build_path,'w',encoding='utf-8') as fp:json.dump(built,fp,indent=2)
        d.computeAll()
        # Both mating thread features use a local start plane. Rotate the two symmetric
        # caps by a half-turn where needed to assemble their real helical geometry.
        for prefix in ['02 ','03 ']:
            o=next(o for o in occurrences if o.component.name.startswith(prefix))
            original=o.transform2
            trials=[]
            for angle in [0,180,90,270]:
                set_angle(o,angle)
                volume=intersection(tube.bRepBodies.item(0),o.bRepBodies.item(0))
                trials.append((volume,angle))
                if volume < .001: break
            best=min(trials)
            for window,step in [(30,5),(5,1),(1,.2)]:
                if best[0]<.001: break
                center=best[1]
                for k in range(-round(window/step),round(window/step)+1):
                    angle=center+k*step
                    set_angle(o,angle)
                    volume=intersection(tube.bRepBodies.item(0),o.bRepBodies.item(0))
                    trials.append((volume,angle))
                    if volume<.001:break
                best=min(trials)
            set_angle(o,best[1])
            aa=mgr.copy(tube.bRepBodies.item(0));bb=mgr.copy(o.bRepBodies.item(0))
            if mgr.booleanOperation(aa,bb,F.BooleanTypes.IntersectionBooleanType) and aa.volume>1e-7:
                box=aa.boundingBox
                report.setdefault('thread_overlap_bounds_mm',[]).append({'part':o.component.name,'min':[box.minPoint.x*10,box.minPoint.y*10,box.minPoint.z*10],'max':[box.maxPoint.x*10,box.maxPoint.y*10,box.maxPoint.z*10]})
            report.setdefault('thread_alignment',[]).append({'part':o.component.name,'angle_deg':best[1],'overlap_mm3':best[0],'trials':trials})
            log()
        # All hilt bodies now share the assembly coordinate system via occurrence proxies.
        if d.snapshots.hasPendingSnapshot: d.snapshots.add()
        for i,one in enumerate(occurrences):
            for two in occurrences[i+1:]:
                b1=one.bRepBodies.item(0); b2=two.bRepBodies.item(0)
                a=b1.boundingBox; b=b2.boundingBox
                if (a.maxPoint.z<=b.minPoint.z+1e-6 or b.maxPoint.z<=a.minPoint.z+1e-6): continue
                vol=intersection(b1,b2)
                if vol>.001: report['pairs'].append({'one':one.component.name,'two':two.component.name,'overlap_mm3':vol})
        # Verify the extraction envelope in the metal tube: the core fits through it
        # continuously, including both threaded ends (rear loose support removed).
        axis=assemblies[0].transform2.translation
        envelope=mgr.createCylinderOrCone(C.Point3D.create(axis.x,axis.y,-4.3),1.4,C.Point3D.create(axis.x,axis.y,15.5),1.4)
        report['core_extraction_envelope_tube_intersection_mm3']=intersection(envelope,tube.bRepBodies.item(0))
        # Actual core reference to final hilt geometry in the root coordinate system.
        report['core_collisions']=[]
        for o in occurrences:
            for body in o.bRepBodies:
                for name in ['Core main','Core speaker section']:
                    moved=mgr.copy(body)
                    vol=intersection(moved,root.bRepBodies.itemByName(name))
                    if vol>.001: report['core_collisions'].append({'part':o.component.name,'core':name,'overlap_mm3':vol})
        report['sketches']=[{'part':o.component.name,'name':s.name,'fully_constrained':s.isFullyConstrained,'dimensions':s.sketchDimensions.count} for o in occurrences for s in o.component.sketches]
        report['unhealthy_features']=[]
        for o in occurrences:
            for f in o.component.features:
                if f.healthState!=F.FeatureHealthStates.HealthyFeatureHealthState:
                    report['unhealthy_features'].append({'part':o.component.name,'feature':f.name,'message':f.errorOrWarningMessage})
        exp=d.exportManager
        os.makedirs(out,exist_ok=True)
        for kind in ['step','f3d']:
            filename=os.path.join(out,'Hilt_01.'+kind)
            options=exp.createSTEPExportOptions(filename,ass) if kind=='step' else exp.createFusionArchiveExportOptions(filename,ass)
            assert exp.execute(options)
        for o in occurrences:
            if o.component.name.startswith('D'):
                opt=exp.createSTLExportOptions(o.component)
                opt.meshRefinement=F.MeshRefinementSettings.MeshRefinementHigh
                opt.filename=os.path.join(out,o.component.name.split(' ')[0]+'.stl')
                assert exp.execute(opt)
        # Align the image with the hilt axis vertical. The source core remains visible
        # inside the metal housing, in its existing position.
        viewport=app.activeViewport
        camera=viewport.camera
        camera.cameraType=C.CameraTypes.OrthographicCameraType
        camera.eye=C.Point3D.create(24,-40,20)
        camera.target=C.Point3D.create(-.1037177,-.0649232,7)
        camera.upVector=C.Vector3D.create(0,0,1)
        camera.isFitView=True
        viewport.camera=camera
        viewport.fit()
        viewport.refresh()
        assert viewport.saveAsImageFile(os.path.join(out,'Hilt_01_Ansicht.png'),1400,1800)
        # Saving the expressly provided editable document is within the requested scope.
        report['save_succeeded']=app.activeDocument.save('Hilt 01: drei Aluminium-Drehteile, M33x1-Pommel, Emitter und Druckteile; Schalter folgt.')
        report['status']='complete'
        log()
    except:
        report['status']='failed'
        report['error']=traceback.format_exc()
        log()
