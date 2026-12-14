import adsk.core, adsk.fusion, json, os, traceback

def run(context):
    app = adsk.core.Application.get()
    out = os.path.join(os.path.dirname(__file__), 'core-inspection.json')
    try:
        design = adsk.fusion.Design.cast(app.activeProduct)
        def vec(p): return [round(v * 10, 6) for v in (p.x,p.y,p.z)]
        def body(b):
            cylinders=[]
            for f in b.faces:
                c=adsk.core.Cylinder.cast(f.geometry)
                if c:
                    cylinders.append({'origin':vec(c.origin),'axis':[c.axis.x,c.axis.y,c.axis.z],'radius_mm':c.radius*10})
            bb=b.boundingBox
            return {'name':b.name,'visible':b.isVisible,'min_mm':vec(bb.minPoint),'max_mm':vec(bb.maxPoint),'volume_mm3':b.volume*1000,'cylinders':cylinders}
        root=design.rootComponent
        data={'document':app.activeDocument.name,'root_bodies':[body(b) for b in root.bRepBodies], 'occurrences':[]}
        for o in root.allOccurrences:
            data['occurrences'].append({'name':o.fullPathName,'visible':o.isVisible,'bodies':[body(b) for b in o.bRepBodies]})
        data['parameters']=[{'name':p.name,'expression':p.expression} for p in design.userParameters]
        data['appearance_libraries']=[{'name':lib.name,'sample':[lib.appearances.item(i).name for i in range(min(8,lib.appearances.count))]} for lib in app.materialLibraries]
        data['appearances']=[{'name':a.name,'properties':[p.id for p in a.appearanceProperties]} for a in design.appearances]
        with open(out,'w',encoding='utf-8') as fp: json.dump(data,fp,indent=2)
        request = os.path.join(os.path.dirname(__file__), '..', 'build-request.json')
        if os.path.exists(request):
            with open(request, encoding='utf-8') as fp: mode = json.load(fp).get('mode')
            if mode == 'build':
                with open(request, 'w', encoding='utf-8') as fp: json.dump({'mode':'inspect'},fp)
                import runpy
                ns = runpy.run_path(os.path.join(os.path.dirname(__file__), '..', 'HiltDesign.py'))
                ns['build']()
            elif mode == 'finish':
                with open(request, 'w', encoding='utf-8') as fp: json.dump({'mode':'inspect'},fp)
                import runpy
                ns=runpy.run_path(os.path.join(os.path.dirname(__file__),'..','HiltFinish.py'))
                ns['finish']()
            elif mode in ['hilt02_inspect','hilt02_build','hilt02_finish']:
                with open(request,'w',encoding='utf-8') as fp:json.dump({'mode':'inspect'},fp)
                import runpy
                ns=runpy.run_path(os.path.join(os.path.dirname(__file__),'..','Hilt02.py'))
                ns[mode.replace('hilt02_','')]()
    except:
        with open(out,'w',encoding='utf-8') as fp: fp.write(traceback.format_exc())
