"""Taille des modèles de décor (cm, repère du jeu : X à droite du modèle, Y devant lui), pour verif.cpp"""
import glob, json, os, struct
for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Art', 'decor', '*.glb'))):
    b = open(f, 'rb').read(); j = json.loads(b[20:20 + struct.unpack('<I', b[12:16])[0]])
    a = [j['accessors'][p['attributes']['POSITION']] for m in j['meshes'] for p in m['primitives']]
    lo, hi = [min(x['min'][k] for x in a) * 100 for k in range(3)], [max(x['max'][k] for x in a) * 100 for k in range(3)]
    print(os.path.basename(f)[:-4], *('%.0f' % v for v in (lo[0], hi[0], lo[2], hi[2], lo[1], hi[1])))
