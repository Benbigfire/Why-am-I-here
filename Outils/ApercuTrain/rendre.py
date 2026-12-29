"""Rend la scène de construire.py.  python3 rendre.py scene.blend sortie.png|dossier largeur qualité vue image[-fin]   vue : affiche | jeu | tete | wagons | rasante"""
import sys, os
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Art', 'source'))
import bpy; bpy.ops.wm.open_mainfile(filepath=os.path.abspath(sys.argv[1]))
import lib; from lib import *; from math import sin, pi; from PIL import Image; import numpy as np, time
sortie, w, spp, vue, im = sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), sys.argv[5], sys.argv[6]; rad = math.radians; S = bpy.context.scene
def soleil(d, c, e, ang): l = bpy.data.lights.new('s', 'SUN'); l.color = lin(c); l.energy = e; l.angle = rad(ang); o = bpy.data.objects.new('s', l); S.collection.objects.link(o); o.rotation_euler = Vector(d).to_track_quat('Z', 'Y').to_euler()
soleil((.62, -.66, .46), '#ffc08a', 3.0, 3); soleil((-.6, .7, .5), '#6f94ff', 1.8, 10)
l = bpy.data.lights.new('phare', 'SPOT'); l.color = lin('#ffd893'); l.energy = 2600; l.spot_size = rad(46); l.spot_blend = .7; l.shadow_soft_size = .2; o = bpy.data.objects.new('phare', l); S.collection.objects.link(o); o.location = (12.1, 0, 4.25); o.rotation_euler = Vector((-1, .05, .28)).to_track_quat('Z', 'Y').to_euler()
VUES = {'affiche': ((20.5, -19.5, 13.2), (.2, .5, 1.6), 49), 'jeu': ((-2.5, -15.5, 24.5), (-2.5, .8, 1.3), 50), 'tete': ((19.5, -9.5, 5.6), (7.5, .4, 2.5), 40), 'wagons': ((-1.5, -15, 11.5), (-6.6, .6, 2.6), 50), 'rasante': ((19, -15, 3.4), (0, 3, 4.4), 52)}
a, b, fov = VUES[vue]; cam = camera(a, b, fov=fov); cam.data.clip_end = 500; r0 = cam.rotation_euler.copy(); H = w * 9 // 16 // 2 * 2
S.render.use_motion_blur = True; S.render.motion_blur_shutter = .5; S.render.use_persistent_data = True
yy, xx = np.mgrid[-1:1:H * 1j, -1:1:w * 1j]; VG = (1 - .26 * np.clip(xx ** 2 * .8 + yy ** 2 * .7 - .35, 0, 1))[..., None]
def une(f, p):
    t = 2 * pi * f / 96; cam.rotation_euler = (r0.x + rad(.10) * sin(9 * t) + rad(.07) * sin(17 * t), r0.y + rad(.12) * sin(7 * t), r0.z + rad(.08) * sin(5 * t)); S.frame_set(f)
    render(p, w, H, spp, amb='#6a6aa8', ambs=.7, expo=.3, glare=False); Image.fromarray((np.asarray(Image.open(p).convert('RGB')) * VG).astype(np.uint8)).save(p); bloom(p)

f0, _, f1 = im.partition('-'); t0 = time.time()
if not f1: une(int(f0), sortie)
else:
    os.makedirs(sortie, exist_ok=True)
    for f in range(int(f0), int(f1) + 1):
        p = '%s/%03d.png' % (sortie, f)
        if not os.path.exists(p): une(f, p); print('image', f, round(time.time() - t0), flush=True)
