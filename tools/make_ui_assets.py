#!/usr/bin/env python3
"""Plug-in UI images: Assets/panel.jpg (from tools/compose_panel_mock.py --panel) and the moving parts from
Assets/ui_src, scaled to their size on the 2544x992 panel (the plug-in shows the panel at up to that size)."""
from PIL import Image
import pathlib
root=pathlib.Path(__file__).resolve().parents[1]; src=root/'Assets'/'ui_src'; out=root/'Assets'
for name,w in [('knob',180),('fader',68),('key_up',140),('key_down',140),('start_up',144),('start_down',144)]:
    im=Image.open(src/f'{name}.png'); r=w/im.width; im.resize((w,round(im.height*r)),Image.LANCZOS).save(out/f'{name}.png',optimize=True)
print('ok')
