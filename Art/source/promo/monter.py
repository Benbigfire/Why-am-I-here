"""monter.py fixes | monter.py film piste format  : pose le logo fixe, puis fabrique les images et les boucles"""
import sys, os, glob, subprocess, shutil
from PIL import Image
V = '/mnt/project-files/images-promo/v2/'; IPS = 12
LOGO = Image.open('logo_large.png')
# largeur du logo, haut du logo
OU = dict(pistolero=(556, 26), guerrier=(556, 34), mage=(556, 24), vorgath=(500, 16), page=(500, 26), train=(556, 20))
def pose(im, p, w=0, y=0, x=None):
    im = im.convert('RGB').convert('RGBA'); w, y = (w, y) if w else OU[p]; l = LOGO.resize((w, round(LOGO.height * w / LOGO.width)), Image.LANCZOS); im.alpha_composite(l, ((im.width - w) // 2 if x is None else x, y)); return im.convert('RGB')
def fixes():
    os.makedirs(V + 'fixes', exist_ok=True)
    for q in sorted(glob.glob('fixe/*_*.png')):
        if 'part' in q: continue
        n = os.path.basename(q)[:-4]; p, f = n.split('_'); i = Image.open(q).convert('RGB'); i = pose(i, p) if f == 'capsule' else pose(i, p, 500, 95, 22) if f == 'large' else i; i.save(f'{V}fixes/{n}.png', optimize=True); print(n, i.size)
def film(p, f):
    L = sorted(glob.glob(f'film/{p}_{f}/[0-9][0-9][0-9].png')); t = f'/tmp/film_{p}_{f}'; shutil.rmtree(t, ignore_errors=True); os.makedirs(t); os.makedirs(V + 'animes', exist_ok=True)
    for i, q in enumerate(L): im = Image.open(q).convert('RGB'); (pose(im, p) if f == 'capsule' else im).save(f'{t}/{i:03d}.png')
    o = f'{V}animes/{p}_{f}'; ff = ['ffmpeg', '-v', 'error', '-y', '-framerate', str(IPS)]
    subprocess.run(ff + ['-stream_loop', '2', '-i', f'{t}/%03d.png', '-vf', 'fps=24', '-c:v', 'libx264', '-crf', '15', '-preset', 'slow', '-pix_fmt', 'yuv420p', '-movflags', '+faststart', o + '.mp4'], check=True)
    subprocess.run(ff + ['-i', f'{t}/%03d.png', '-plays', '0', '-pred', 'mixed', '-f', 'apng', '/tmp/a.png'], check=True); shutil.copy('/tmp/a.png', o + '.png')
    print(p, f, len(L), 'images', *(f'{x} {os.path.getsize(o + x) / 1e6:.1f} Mo' for x in ('.mp4', '.png')))
fixes() if sys.argv[1] == 'fixes' else film(*sys.argv[2:])
