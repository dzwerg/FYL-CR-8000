"""Run only on a private Xvfb display with SDL's dummy audio driver."""
from PIL import ImageGrab
from subprocess import Popen,run
from time import sleep,monotonic
import os

assert os.environ['SDL_AUDIODRIVER']=='dummy'
app=Popen(['bin/editor/FYL-CR-8000'])
try:
    def wait_for(color):
        end=monotonic()+35
        while monotonic()<end:
            assert app.poll() is None, 'Standalone exited'
            sleep(.4)
            shot=ImageGrab.grab(xdisplay=os.environ['DISPLAY']).convert('RGB')
            # The first wide solid area in this colour is the transport key.
            for y in range(0,shot.height,3):
                for x in range(0,shot.width-28,3):
                    if shot.getpixel((x,y))==color and shot.getpixel((x+27,y))==color:
                        return x+15,y+4
        shot.save('build/standalone-failure.png')
        raise AssertionError('Transport colour absent: '+str(color))
    x,y=wait_for((235,99,47))
    run(['xdotool','mousemove',str(x),str(y),'click','1','mousemove','0','0'],check=True)
    wait_for((118,195,170))
    print('Standalone WebView displayed and transport switched')
finally:
    if app.poll() is None:
        app.terminate()
        app.wait(timeout=10)
