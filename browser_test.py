from playwright.sync_api import sync_playwright
import wave,sys,shutil,os
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=shutil.which('chromium') if not os.getenv('CI') else None,args=['--no-sandbox'])
    p=browser.new_page()
    errors=[]
    p.on('pageerror',lambda e: errors.append(str(e)))
    p.on('console',lambda m:print(m.text) if m.type=='error' else None)
    if len(sys.argv)>1:
        url=sys.argv[1]
    else:
        from http.server import ThreadingHTTPServer, SimpleHTTPRequestHandler
        from functools import partial
        from threading import Thread
        server=ThreadingHTTPServer(('127.0.0.1',0),partial(SimpleHTTPRequestHandler,directory='web'))
        Thread(target=server.serve_forever,daemon=True).start()
        url=f'http://127.0.0.1:{server.server_port}/'
    assert p.goto(url).ok
    p.set_default_timeout(5000)
    p.wait_for_selector('#steps button')
    for w,h in [(1280,800),(1024,768),(960,600),(390,844)]:
        p.set_viewport_size(dict(width=w,height=h))
        size=p.evaluate('[document.documentElement.scrollWidth,document.documentElement.scrollHeight]')
        print(w,h,size)
        assert size[0]<=w and (w<740 or size[1]<=h)
    p.evaluate("""() => {document.querySelector('#rec').click(); document.querySelector('#play').click()}""")
    p.wait_for_selector('#steps .now')
    p.wait_for_timeout(600)
    with p.expect_download() as d:p.click('#rec')
    with wave.open(str(d.value.path())) as f:
        assert any(f.readframes(f.getnframes()))
    for id in ['mid','loop','kit','stems','save']:
        with p.expect_download() as d:p.click('#'+id)
        print(id,d.value.path().stat().st_size)
        if id in ['mid','save']:
            path='/tmp/'+d.value.suggested_filename
            d.value.save_as(path)
            p.set_input_files('#load',path)
            p.wait_for_timeout(100)
            assert p.inner_text('output')=='Import OK'
    p.evaluate('navigator.serviceWorker.ready.then(()=>true)')
    p.context.set_offline(True)
    p.reload()
    p.click('#play')
    p.wait_for_selector('#steps .now')
    assert not errors,errors
