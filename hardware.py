"""Generate matching parameter maps and render MPC panels with the actual web stylesheet."""
import json
from pathlib import Path
from playwright.sync_api import sync_playwright

voices='Bass Snare Tom-L Tom-H CongaL CongaM CongaH Bell Claves Rim Cymbal Closed Open Clap'.split()
notes=[36,38,45,50,64,63,62,56,75,37,49,42,46,39]
params=[]
def add(key,name,lo,hi,value,kind='float'):
    params.append(dict(key=key,name=name,type=kind,min=lo,max=hi,default=value))
for i,v in enumerate(voices):
    for k,lo,hi,val in [('Level',0,1,.72),('Pan',-1,1,0),('Tone',.5,2,1),('Decay',.3,3,1)]:
        add('v%d_%s'%(i,k.lower()),v+' '+k,lo,hi,val)
add('modern','CR-8000',0,1,1,'int')
add('play','Sequencer',0,1,0,'int')
add('pattern','Pattern',1,5,1,'int')
add('tempo','Tempo',33,375,116)
add('swing','Swing',0,.4,.08)
for k in ['Tolerance','Age','Hum','Supply']:add(k.lower(),k,0,1,0)
def keys(group):return [p['key'] for p in group]
root=dict(knobs=keys(params[57:]+params[56:57])[:8],params=[dict(key=k) for k in keys(params[56:])])
levels={'root':root}
for i,v in enumerate(voices):
    key='drum%d'%i
    root['params'].append(dict(level=key,label=v))
    knobs=keys(params[i*4:i*4+4])
    levels[key]=dict(name=v,note=notes[i],knobs=knobs,params=[dict(key=k) for k in knobs])
def write(file,data): Path(file).write_text(json.dumps(data,indent=2)+'\n')
write('move/module.json',dict(id='fyl-cr-8000',name='FYL CR-8000',version='0.3.0',abbrev='FYL8',
  author='DATENZWERGS EDELSCHROTT',api_version=2,component_type='sound_generator',dsp='dsp.so',
  description='14 drum voices and five 32-step grooves',
  capabilities=dict(chainable=True,midi_in=True,audio_out=True,chain_params=params,
    ui_hierarchy=dict(pad_layout='drums',focus_param='cur_voice',levels=levels))))
with open('move/params.inc','w') as f,open('mpc/src/params.inc','w') as m:
    for p in params:
        k,n,t,a,b,d=p.values()
        print('{"%s",%s,%s,%s},'%(k,a,b,d),file=f)
        if t=='int' and b==1: print('addParam(boolParam("%s","%s",%s));'%(k,n,d),file=m)
        elif t=='int':print('addParam(intParam("%s","%s",1,5,1));'%(k,n),file=m)
        else:print('addParam(floatParam("%s","%s",%s,%s,%s,"",2));'%(k,n,a,b,d),file=m)
pages=[]
for title,group in [('GROOVE',params[56:])]+[('KIT '+x,params[i:i+16]) for i,x in zip(range(0,56,16),'ABCD')]:
    controls=[dict(param=p['name'],widget='switch' if p['type']=='int' and p['max']==1 else 'fader') for p in group]
    pages.append(dict(name=title,background='panel.png',controls=controls))
write('mpc/ui.json',dict(kit='amber',pages=pages,style=dict(background='ff292c2b',text='ffeee5cf',accent='ffeb632f',muted='ffdbcfae')))
Path('mpc/assets').mkdir(exist_ok=True)
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
    p=browser.new_page(viewport=dict(width=1280,height=628))
    header=Path('web/index.html').read_text().split('<header>')[1].split('<select')[0]
    p.set_content('<style>'+Path('web/style.css').read_text()+'''
    main{width:1280px;height:628px;border-width:9px;padding:0 12px}
    header{height:39px;padding:0} header div{display:flex;align-items:center;gap:22px}
    h1{font-size:30px}section{height:120px;margin:0 0 30px;background:#1c1e1d}
    </style><main><header>'''+header+'</header>'+'<section></section>'*4+'</main>')
    p.screenshot(path='mpc/assets/panel.png')
caps=json.loads(Path('move/module.json').read_text())['capabilities']
with open('move/controls.inc','w') as f:
    for key in ['ui_hierarchy','chain_params']:
        payload=json.dumps(caps[key],separators=(',',':'))
        print('static constexpr char %s[]=R"json(%s)json";'%(key,payload),file=f)
