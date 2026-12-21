"""Writes the demo's .yy files and GMAccessibility.yyp by hand (never gm-cli resourcetool): python tools/gen_demo_yy.py"""
import os, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
G = os.path.join(ROOT, 'source', 'GMAccessibility_gml')
sys.path.insert(0, os.path.join(ROOT, 'tools'))
from demo_templates import *

# event file -> (number, type)
EV = {"Create_0": (0, 0), "Step_0": (0, 3), "Draw_0": (0, 8), "Draw_64": (64, 8), "Draw_75": (75, 8), "CleanUp_0": (0, 12)}
d = os.path.join(G, 'objects', 'obj_ac_app')
write(os.path.join(d, 'obj_ac_app.yy'), object_yy('obj_ac_app', [EV[f[:-4]] for f in sorted(os.listdir(d)) if f.endswith('.gml')], None))
SCRIPTS = ["scr_ac_demo", "scr_ac_tests"]
for s in SCRIPTS:
    write(os.path.join(G, 'scripts', s, s + '.yy'), script_yy(s))
write(os.path.join(G, 'rooms', 'rm_ac_demo', 'rm_ac_demo.yy'), room_yy('rm_ac_demo', ['obj_ac_app']))

res = [("ExtensionCore", "extensions/ExtensionCore/ExtensionCore.yy"), ("GMAccessibility", "extensions/GMAccessibility/GMAccessibility.yy")]
res += [(s, f"scripts/{s}/{s}.yy") for s in ["ExtensionCore_api", "ExtensionCore_exports", "GMAccessibility_API"] + SCRIPTS]
res += [("fnt_ac_demo", "fonts/fnt_ac_demo/fnt_ac_demo.yy")]
res += [("obj_ac_app", "objects/obj_ac_app/obj_ac_app.yy"), ("rm_ac_demo", "rooms/rm_ac_demo/rm_ac_demo.yy")]
write(os.path.join(G, 'GMAccessibility.yyp'), project_yy('GMAccessibility', res, ['rm_ac_demo']))
print('ok', len(res), 'resources')
