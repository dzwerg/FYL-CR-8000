"""Connect the 32 keys of each voice tab to its saved MPC parameters."""
import json
from pathlib import Path
from gen_ui import Obj, dump_json, entry, button_data

skin=Path('mpc/build/dzwerg - VST - FYL CR-8000/Plugin Skins')
path=skin/'TUI.json'
data=json.loads(path.read_text(),object_pairs_hook=Obj)
tabs=dict(dict(data)['pageData'])['tabs']
assert len(tabs)==6
rects=json.loads(Path('mpc/rects.json').read_text())
def children(tab):
    return dict(dict(tab)['componentDefinition'])['componentsData']

def key(i,handle,button=1,count=1,visible=None,name=None,rect=None):
    return entry(name or f'key{i}', 'Button',
        button_data(f'key{i}-1.png',f'key{i}-0.png',button,count),
        rect or rects[i],'No','Hide','Always',remap=[('Data',handle)],invalidating=visible)

# Only six function keys. Select a row locally on the steps page.
selector='Local/16/voice'
for i in range(16):
    children(tabs[5]).append(key(i,selector,i,16))
    if i<14:
        x,y,w,h=map(int,rects[i].split())
        children(tabs[0]).append(key(i,'ResetOnGestureEnd/Parameter '+str(65+i),
            rect=f'{x} {y+121} {w} {h}'))
    for bank in range(5):
        for step in range(32):
            index=79+512*bank+32*i+step
            children(tabs[5]).append(key(16+step,f'Parameter {index}',
                visible=[f'IndexedEnabling/{i}/16/{selector}',
                         f'IndexedEnabling/{bank}/5/Parameter 58'],
                name=f'bank{bank}row{i}step{step}'))
path.write_text(dump_json(data)+'\n')
