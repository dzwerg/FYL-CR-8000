"""Offline JUCE/Pedalboard host, measure onset after silence."""
from pedalboard import load_plugin
import numpy as np

notes = [36,38,45,50,64,63,62,56,75,37,49,42,46,39]
for rate in [44100,48000,96000]:
    plugin=load_plugin('bin/FYL-CR-8000.vst3')
    events=[(bytes([144,note,110]),i+0.01) for i,note in enumerate(notes)]
    audio=plugin(events,duration=len(notes),sample_rate=rate,num_channels=2,buffer_size=128)
    assert np.isfinite(audio).all()
    for i,note in enumerate(notes):
        part=audio[0,i*rate:(i+1)*rate]
        assert np.abs(part).max()>.01,note
        onset=np.flatnonzero(part)[0]
        assert abs(onset-rate*.01)<3,(note,onset)
    print(rate,'VST3 OK',flush=True)
