"""Generate touch targets from the same styled DOM as the web instrument."""
from pathlib import Path
import json
from playwright.sync_api import sync_playwright
base=Path('mpc')
labels='Bass Snare Tom-L Tom-H Conga-L Conga-M Conga-H Bell Claves Rim Cymbal Closed Open Clap Accent Flam'.split()
ui=json.loads((base/'ui.json').read_text())
ui['pages']=ui['pages'][:5]
groove=ui['pages'][0]['controls']
ui['pages'].append(dict(name='STEPS',background='pattern.png',controls=groove[1:9]))
(base/'ui.json').write_text(json.dumps(ui,indent=2)+'\n')
assets=base/'assets'
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
    p=browser.new_page(viewport=dict(width=1280,height=628))
    header=Path('web/index.html').read_text().split('<header>')[1].split('<select')[0]
    p.set_content('<style>'+Path('web/style.css').read_text()+'''
    main{width:1280px;height:628px;border-width:9px;padding:0 12px}
    header{height:39px;padding:0} header div{display:flex;align-items:center;gap:22px}
    h1{font-size:30px}section{height:120px;margin:0 0 30px;background:#1c1e1d}
    #pads button,#steps button{font-size:19px;height:59px}
    #pads,#steps{margin:8px 0}
    </style><main><header>'''+header+'''<span>STEP EDIT · PATTERN 1–5</span></header>
    <section></section><section></section><div id="pads"></div><div id="steps"></div></main>''')
    for key,names in [('pads',labels),('steps',list(range(1,33)))]:
        p.locator('#'+key).evaluate('(el,labels)=>el.innerHTML=labels.map(x=>"<button>"+x+"</button>").join("")',names)
    rects=p.evaluate('''Array.from(document.querySelectorAll("button"),b=>{
      const {x,y,width,height}=b.getBoundingClientRect();
      return [x,y,width,height].map(Math.round).join(" ")
    })''')
    (base/'rects.json').write_text(json.dumps(rects)+'\n')
    # One atlas per state. The SDK needs individual on/off PNGs.
    from PIL import Image
    from io import BytesIO
    for active in (0,1):
        p.evaluate('v=>document.querySelectorAll("button").forEach(b=>b.classList.toggle("on",!!v))',active)
        atlas=Image.open(BytesIO(p.screenshot()))
        for i,r in enumerate(rects):
            x,y,w,h=map(int,r.split())
            atlas.crop((x,y,x+w,y+h)).save(assets/f'key{i}-{active}.png')
    p.add_style_tag(content='button{visibility:hidden}')
    p.screenshot(path=str(assets/'pattern.png'))
