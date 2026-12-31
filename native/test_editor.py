"""Contract test. Chromium substitutes a DPF host for the local HTML editor."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import shutil
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=shutil.which("chromium"),args=['--no-sandbox'])
    p=browser.new_page(viewport=dict(width=1000,height=680))
    p.set_default_timeout(30000)
    p.on('pageerror',lambda e: print(e))
    p.evaluate('''
      window.values={};window.notes=[];
      window.editParameter=()=>{};
      window.setParameterValue=(i,x)=>values[i]=x;
      window.sendNote=(ch,n,v)=>notes.push([n,v]);void 0;
    ''')
    p.set_content(Path('bin/editor/resources/index.html').read_text())
    p.click('#pads button')
    assert p.evaluate('window.notes[0][0]')==36
    p.click('#steps button')
    assert p.evaluate('values[65]')==0x1140
    p.click('#play')
    assert p.evaluate('values[57]')==1
    p.evaluate('parameterChanged(225, 7);parameterChanged(59, 132)')
    p.wait_for_selector('#steps button:nth-child(7).now')
    p.wait_for_function('document.querySelector("#tempo").value==="132"')
    assert p.evaluate('values[59]===undefined')
    p.click('#song')
    p.evaluate('parameterChanged(225,32);parameterChanged(225,1);parameterChanged(225,32)')
    assert p.evaluate('values[226]===1 && values[58]===undefined')
    p.fill('#order','3 5')
    p.click('#fill')
    assert p.evaluate('values[227]===2 && values[228]===3 && values[229]===5 && notes.at(-2)[0]===25')
    p.evaluate('parameterChanged(228,4);parameterChanged(260,5)')
    assert p.input_value('#order')=='4 5'
    p.click('#play')
    p.click('#intro')
    assert p.evaluate('values[57]===1 && notes.at(-2)[0]===24 && values[228]===3')
    assert p.evaluate('document.documentElement.scrollHeight<=680')
    p.click('#sync')
    assert p.evaluate('values[261]===1')
    p.evaluate('parameterChanged(261,0)')
    assert p.inner_text('#sync')=='DAW off'
    p.click('#learn')
    p.evaluate('parameterChanged(276,152)')
    assert p.evaluate('values[262]===undefined')
    p.evaluate('parameterChanged(276,166)')
    assert p.evaluate('values[262]===38 && values[263]===36')
    p.click('#pads button')
    assert p.evaluate('notes.at(-2)[0]===38')
    p.click('#undo')
    assert p.evaluate('values[262]===36 && values[263]===38')
    p.evaluate('parameterChanged(262,81)')
    p.click('#pads button')
    assert p.evaluate('notes.at(-2)[0]===81 && values[262]===36')
    assert p.evaluate('document.documentElement.scrollHeight<=680')
    clap=Path("bin/editor/FYL-CR-8000.clap/resources/index.html")
    if clap.exists():
        p.set_content(clap.read_text())
        p.click('#sync')
        p.click('#sync')
        assert p.inner_text('#sync')=='Clock In'
        assert p.evaluate('values[277]===1 && values[261]===0')
        p.click('#sync')
        assert p.evaluate('values[277]===2')
        p.click('#sync')
        assert p.evaluate('values[277]===0')
    print("Editor bridge OK")
