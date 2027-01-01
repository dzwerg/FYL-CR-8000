"""Check SDK previews against the WebView button assets for each MPC bank."""
import json
import os
from pathlib import Path
import subprocess
import sys
from PIL import Image

sdk = Path(os.environ['MPC_SDK'])
rects = json.loads(Path('mpc/rects.json').read_text())
for bank, bass in enumerate((0x1141, 0x4109, 0x8421, 0x1001, 0x1101)):
    out = Path(f'mpc/build/preview-{bank+1}')
    subprocess.run([sys.executable, str(sdk/'tools/preview_ui.py'), 'mpc',
                    '--file', 'TUI.json', '--no-states', '--out', str(out),
                    '--set', f'58={bank/4}'], check=True)
    page = Image.open(out/'TUI-6-STEPS.png').convert('RGB')
    for step in range(32):
        key = 16 + step
        x, y, w, h = map(int, rects[key].split())
        state = (bass >> (step % 16)) & 1
        expected = Image.open(f'mpc/assets/key{key}-{state}.png').convert('RGB')
        actual = page.crop((x, y, x+w, y+h))
        assert actual.tobytes() == expected.tobytes(), (bank+1, step+1)
