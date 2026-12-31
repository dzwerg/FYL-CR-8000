"""Bundle the existing web instrument as one file for DPF file:// WebViews."""
import base64
from pathlib import Path
w=Path('web')
html=(w/'index.html').read_text(encoding="utf-8")
css=(w/'style.css').read_text(encoding="utf-8")
html=html.replace('<link rel="stylesheet" href="style.css" />','<style>'+css+'#rec{display:none}</style>')
wasm=base64.b64encode((w/'core.wasm').read_bytes()).decode()
js='\n'.join((w/(name+'.mjs')).read_text(encoding="utf-8").replace('export ','') for name in ['config','midi','archive','wav'])
app=(w/'app.mjs').read_text(encoding="utf-8")
js+='\nconst $ = id=>document.getElementById(id); const pcm=a=>Int16Array.from(a,x=>Math.round(x*32767));'
js+='\nconst module = new WebAssembly.Module(Uint8Array.from(atob("'+wasm+'"),c=>c.charCodeAt(0)));\n'
js+=app[app.index('const { factory }'):app.index('const post =')]
js+=Path('native/adapter.js').read_text(encoding="utf-8")
js+=app[app.index('function list()'):app.index('async function connect()')]
js+=app[app.index('function bounce('):app.index('if ("serviceWorker"')]
js=js[:js.index('  if (on && song')] + js[js.index('  draw();',js.index('  if (on && song')):]
js+= """
$("song").onclick=()=>{
  $("song").classList.toggle("on",song=!song);
  flush();
};
$("order").onchange=()=>{
  const seq=list();
  $("order").value=seq.slice(0,32).map(n=>n+1).join(" ");
  if(seq.length>32)$("msg").textContent="Max. 32 Patterns";
  flush();
};
for(const [id,n] of [["intro",24],["fill",25]])
  $(id).onclick=async()=>{
    if(!running)await start(true);
    window.sendNote(0,n,127);
    window.sendNote(0,n,0);
  };
"""
html=html.replace('<script type="module" src="app.mjs"></script>','<script>(()=>{\n'+js+'\n})();</script>')
for bundle in ['FYL-CR-8000.vst3/Contents/Resources','FYL-CR-8000.clap/resources','FYL-CR-8000.component/Contents/Resources','FYL-CR-8000.app/Contents/Resources','resources']:
    path=Path('bin/editor')/bundle
    if not path.parent.is_dir(): continue
    path.mkdir(exist_ok=True)
    clock='true' if '.clap/' in bundle else 'false'
    page=html.replace('<html ', f'<html data-clock="{clock}" ', 1)
    (path/'index.html').write_text(page, encoding="utf-8")
