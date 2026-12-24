"""Aperçu du butin et du coffre sans Unreal : modèles exportés (.glb), gestes du jeu (poses.cpp), étiquette du jeu (ArcHUDButin.cpp).
   python apercu.py planche sortie.png [police]
   python apercu.py film dossier poses.txt ouverture n pas [police]     une image sur <pas>, à partir de la n-ième (plusieurs à la fois)"""
import sys, os, math, random
ICI = os.path.dirname(os.path.abspath(__file__)); ART = os.path.join(ICI, '..', '..', 'Art')
sys.path.insert(0, os.path.join(ART, 'source'))
from chars import *
from PIL import Image, ImageDraw, ImageFont
from bpy_extras.object_utils import world_to_camera_view

# textes de ArcAbilities.cpp (BuildItems), chiffres d'un mage de niveau 1
T = {'lame_orage': ('Arme de foudre', 'Étourdit les ennemis mouillés.', '', (1, .95, .3)), 'eclat_nord': ('Arme de glace', 'Ralentit, puis gèle au 2e coup.', '', (.35, .88, 1)),
     'lame_venin': ('Arme de poison', '6 dégâts par seconde pendant 5 s.', '', (.42, 1, .2)), 'eventail_cimes': ('Arme de vent', 'Repousse les ennemis volants.', '', (.72, .96, .88)),
     'trident': ("Arme d'eau", '+25 % de dégâts. Mouille les ennemis.', '', (.1, .8, .75)), 'croc_vorgath': ('Arme de feu', '+25 % de dégâts. Brûle pendant 4 s.', '', (1, .35, .05)),
     'cuirasse': ("Armure d'acier", '-35 % de dégâts subis, +50 % par la foudre.', '', (.7, .74, .8)), 'ecailles': ('Armure de dragon', 'Le feu ne te blesse plus.', '', (.9, .3, .1)),
     'noye': ('Bottes rapides', '+10 % de vitesse.', '', (.2, .4, .7)), 'robe_orage': ("Armure d'orage", "Ta foudre : +30 %. Elle ne t'étourdit plus.", '', (.95, .9, .4)),
     'relique_tentacules': ('Pouvoir : tentacules', 'Un tentacule frappe chaque ennemi.', 'Touche D : 97 dégâts par coup pendant 4,5 s', (.45, .2, .55)),
     'relique_souffle': ('Pouvoir : souffle de feu', 'Brûle tout devant toi.', 'Touche D : 137 dégâts', (1, .32, .04)),
     'relique_glas': ('Pouvoir : onde de glace', 'Ralentit les ennemis autour de toi.', 'Touche D : 74 dégâts', (.35, .88, 1)),
     'relique_tonnerre': ('Pouvoir : éclair', "Rebondit d'ennemi en ennemi.", 'Touche D : 86 dégâts, touche 7 ennemis', (1, .95, .3))}
BOSS = {'trident', 'croc_vorgath', 'relique_tentacules', 'relique_souffle'}
srgb = lambda c: tuple(int(255 * (12.92 * x if x <= .0031308 else 1.055 * x ** (1 / 2.4) - .055)) for x in (min(1, max(0, v)) for v in c))

def police(dossier, nom, px):
    for p in (os.path.join(dossier or '', 'Roboto-%s.ttf' % nom), '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'):
        if os.path.exists(p): return ImageFont.truetype(p, max(6, round(px)))
FICHE = None
def etiquette(im, x, y, id, U, dossier, alpha=1., dernier=None):
    """même mise en page que AArcHUD::DrawLoot ; (x, y) = milieu du bas de la plaque"""
    global FICHE
    nom, eff, der, c = T[id]; der = dernier or der; W, H = 440 * U, (114 if der else 86) * U; x -= W / 2; y -= H
    FICHE = FICHE or Image.open(os.path.join(ART, 'ath', 'T_Ath_fiche.png')).convert('RGBA'); P = 12  # HudPad
    tw, th = FICHE.width / 2, FICHE.height / 2; px, py = P * W / (tw - 2 * P), P * H / (th - 2 * P)
    ov = Image.new('RGBA', im.size); ov.paste(FICHE.resize((round(W + 2 * px), round(H + 2 * py)), Image.LANCZOS), (round(x - px), round(y - py))); d = ImageDraw.Draw(ov); m = max(c)
    for s, cy, k, col, f in ((nom, 29, 31, srgb([v / m * .72 + .28 for v in c]), 'Black'), (eff, 56, 22, srgb((1, .93, .8)), 'Bold'), (der, 85, 18, srgb((.72, .66, .6)), 'Bold')):
        if not s: continue
        fo = police(dossier, f, k * U); l = d.textlength(s, fo); lim = W - 48 * U
        if l > lim: fo = police(dossier, f, k * U * lim / l)
        d.text((x + W / 2, y + cy * U), s, col, fo, anchor='mm')
    if alpha < 1: ov.putalpha(ov.getchannel('A').point(lambda a: int(a * alpha)))
    im.alpha_composite(ov)

def argile(t=(1, 1, 1), glow=0.):
    """M_Argile : couleur par sommet, lueur dans l'alpha, grain de la pâte"""
    m = D.materials.new('arg'); m.use_nodes = True; N, L = m.node_tree.nodes, m.node_tree.links; b = N['Principled BSDF']
    c = N.new('ShaderNodeVertexColor'); c.layer_name = 'Color'; k = N.new('ShaderNodeVectorMath'); k.operation = 'MULTIPLY'; k.inputs[1].default_value = t
    L.new(c.outputs[0], k.inputs[0]); L.new(k.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = .72; L.new(k.outputs[0], b.inputs['Emission Color'])
    q = N.new('ShaderNodeMath'); q.name = 'lueur'; q.operation = 'MULTIPLY_ADD'; q.inputs[1].default_value = 1.3; q.inputs[2].default_value = glow; L.new(c.outputs[1], q.inputs[0]); L.new(q.outputs[0], b.inputs['Emission Strength'])
    n = N.new('ShaderNodeTexImage'); n.image = D.images.load(os.path.join(ART, 'argile_normal.png'), check_existing=True); n.image.colorspace_settings.name = 'Non-Color'
    nm = N.new('ShaderNodeNormalMap'); nm.inputs[0].default_value = .8; L.new(n.outputs[0], nm.inputs[1]); L.new(nm.outputs[0], b.inputs['Normal']); return m
def charge(nom, m, loc=(0, 0, 0), yaw=0, s=1., ou='butin'):
    a = set(D.objects); bpy.ops.import_scene.gltf(filepath=os.path.join(ART, ou, nom + '.glb')); new = set(D.objects) - a; r = {}; e = empty('e', None, loc, (0, 0, yaw), s)
    for o in new:
        r[o.name.split('.')[0]] = o
        if o.parent is None: o.parent = e
        if o.type == 'MESH': o.data.materials.clear(); o.data.materials.append(m)
    r['_'] = e; return r
def objet(id, m, x, y, yaw=0):
    return charge('butin_' + id, m, (x, y, .34), yaw, 1.45 if id in BOSS else 1.2), charge('butin_socle', argile(T[id][3], .5), (x, y, .03))
def sol(nx, y0, y1):
    fl = [mat(c, .9, scale=2.) for c in ('#4c5557', '#465054', '#52595a')]; R.seed(3)
    for i in range(-nx, nx + 1):
        for j in range(y0, y1): box((i * 1. + (j % 2) * .5, j * .8, -.1), (.96, .76, .2), R.choice(fl), rot=(0, 0, R.uniform(-1.5, 1.5)), bevel=.035)
def ecran(o, w, h, z=0):
    s = bpy.context.scene; bpy.context.view_layer.update(); p = world_to_camera_view(s, s.camera, Vector(o) + Vector((0, 0, z))); return p.x * w, (1 - p.y) * h

if sys.argv[1] == 'planche':
    out, dossier = sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else ''
    reset(); sol(11, -9, 14); m = argile(); L = list(T); rang = [L[0:5], L[5:10], L[10:14]]; pos = {}
    for j, li in enumerate(rang):
        for i, id in enumerate(li): x, y = (i - (len(li) - 1) / 2) * 2.7, (1 - j) * 4.1 - .7; objet(id, m, x, y, -12); pos[id] = (x, y)
    area((-7, -12, 13), (0, 0, 0), '#ffe0c0', 1900, 8); area((9, -10, 8), (0, 0, 0), '#b8c8ff', 700, 8); area((-7, 9, 10), (0, 0, 0), '#7aa8e0', 1900, 6); area((7, 9, 10), (0, 0, 0), '#ffb070', 1500, 6)
    e = math.radians(42); d = 32; camera((0, -d * math.cos(e), .3 + d * math.sin(e)), (0, 0, .3), fov=25); w, h = 1920, 1330
    render(out, w, h, 12, amb='#2a4055', ambs=.4); im = Image.open(out).convert('RGBA')
    for id, (x, y) in pos.items(): px, py = ecran((x, y, 0), w, h, 2.4 if id in BOSS else 2.05); etiquette(im, px, py, id, .8, dossier)
    im.convert('RGB').save(out)
else:
    dossier, poses, ouv, n0, pas = sys.argv[2], [[float(a) for a in l.split()] for l in open(sys.argv[3])], float(sys.argv[4]), int(sys.argv[5]), int(sys.argv[6]); pol = sys.argv[7] if len(sys.argv) > 7 else ''
    reset(); sol(8, -8, 9); m, mc = argile(), argile(); C = charge('coffre', mc, yaw=-10); C['couvercle'].rotation_mode = 'XYZ'; w, h = 960, 540
    for x in (-3.2, 3.2): charge('brasero', m, (x, 2.2, 0), 0, 1.15, 'decor')
    charge('champignons', m, (-1.9, 1.5, 0), 20, 1.3, 'decor'); charge('relais', m, (4.6, .6, 0), 0, 1, 'decor')
    LOOT, VOL, G = .42, .72, 1800.; A2 = ('eclat_nord', 'cuirasse'); devant = math.radians(-90 - 10)
    but = [(id, objet(id, m, 0, 0), (2.5 * math.cos(devant + a), 2.5 * math.sin(devant + a))) for id, a in zip(A2, (math.radians(-48), math.radians(48)))]
    pet = [(charge(q, m), (r * math.cos(devant + math.radians(a)), r * math.sin(devant + math.radians(a)))) for q, a, r in [('butin_essence', a, 2.) for a in (-122, -88, 88, 122)] + [('butin_vie', 0, 1.9)]]
    R.seed(5); or_ = mat('#e0a81e', .4); pieces = [(cyl((0, 0, -.05), .085, .085, .05, or_, None, seg=14, bevel=.012), math.radians(i * 137.5), R.uniform(.7, 2.3), R.uniform(4.3, 7.2), R.uniform(300, 700), R.uniform(.75, 1.05)) for i in range(16)]
    lum = plight((0, -.1, 1.5), '#ffb52e', 1, .25); area((-5, -7, 9), (0, 0, 0), '#ffd2a0', 620, 5); area((6, -5, 7), (0, 0, 0), '#9cb4ff', 260, 5); area((-5, 6, 7), (0, 0, 0), '#7aa8e0', 700, 4)
    for x in (-3.2, 3.2): plight((x, 2.2, 1.9), '#ff8430', 160, .25)
    e = math.radians(38); d = 14.5; camera((0, -d * math.cos(e), .2 + d * math.sin(e)), (0, -.9, .2), fov=33); H = mage((.1, -3.1, 0), 90, 1.18); bpy.context.scene.render.use_persistent_data = True; sc = bpy.context.scene
    lumd = [o for o in D.objects if o.type == 'LIGHT' and abs(o.location.z - 1.5) < 1e-3 and abs(o.location.x) < 1e-3][0].data
    os.makedirs(dossier, exist_ok=True)
    for i in range(n0, len(poses), pas):
        t, lid, hop, wide, high, roll, glow = poses[i]; o = t - ouv; c = C['_']; c.location.z = max(hop, 0) / 100; c.scale = (wide, wide, max(high, .01)); c.rotation_euler[1] = math.radians(roll); C['couvercle'].rotation_euler[0] = -math.radians(lid)
        mc.node_tree.nodes['lueur'].inputs[2].default_value = .12 * glow; lumd.energy = 6 + 210 * glow; v = max(0, min(1, (o - LOOT) / VOL)); tf = o - LOOT
        def vol(p): z = (G * VOL / 2 * v * VOL - G / 2 * (v * VOL) ** 2) / 100; return p[0] * v, p[1] * v, z
        for k, (id, (ob, so), p) in enumerate(but):
            x, y, z = vol(p); vu = tf >= 0
            for q in (ob['_'], so['_']): q.scale = (1.2,) * 3 if q is ob['_'] and vu else (1,) * 3 if q is so['_'] and tf > VOL else (0, 0, 0)
            ob['_'].location = (x, y, z + .32 + .08 * math.sin(tf * 3)); ob['_'].rotation_euler[2] = math.radians(32 * math.sin(tf * 1.6)); so['_'].location = (x, y, z + .03); so['_'].rotation_euler[2] = math.radians(tf * 24)
        for ob, p in pet: x, y, z = vol(p); ob['_'].scale = (1,) * 3 if tf >= 0 else (0, 0, 0); ob['_'].location = (x, y, z + .5 + .08 * math.sin(tf * 3)); ob['_'].rotation_euler[2] = math.radians(32 * math.sin(tf * 1.6))
        for ob, a, vh, vz, sp, vie in pieces:
            u = o - .24; ok = 0 <= u < vie; ob.scale = (1,) * 3 if ok else (0, 0, 0)
            if ok: ob.location = (math.cos(a) * (.2 + vh * u), math.sin(a) * (.2 + vh * u), max(.05, .72 + vz * u - 7.5 * u * u)); ob.rotation_euler = (math.radians(sp * u), math.radians(-sp * .4 * u), 0)
        f = '%s/%04d.png' % (dossier, i); render(f, w, h, 4, amb='#223448', ambs=.4, expo=.25); im = Image.open(f).convert('RGBA')
        if tf > VOL:  # une seule plaque : l'objet le plus proche du héros ; on montre l'autre quand il se tourne vers lui
            k = 0 if tf < 2.4 else 1; id, _, p = but[k]; px, py = ecran((p[0], p[1], 0), w, h, 2.05); etiquette(im, px, py, id, .66, pol, min(1, (tf - VOL) * 6))
        im.convert('RGB').save(f)
