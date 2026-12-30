"""L'arbre avec son panneau d'aperçu, en film (maquette). python3 ecran.py <Roboto-Bold.ttf> <dossier des captures> <images de rendu.js> <sortie.mp4> [les vues à montrer, « 67 » par exemple, jouées deux fois]"""
import sys, os, subprocess, textwrap
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
ROB, CAP, CLIPS, OUT = sys.argv[1:5]; SEULES = [int(c) for c in sys.argv[5]] if len(sys.argv) > 5 else None
sys.argv = [sys.argv[0], ROB, CAP, '.']; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../VerifConfort')); sys.dont_write_bytecode = True
import images as I
# s : sort, p : passif, 2 : au choix, f : grand pouvoir ; de bas en haut
V = [("L'orage", (.12, .3, .75), [('s', 'chaine', 'Éclair en chaîne'), ('p', 'surcharge', 'Conducteur'), ('s', 'orage', "Nuage d'orage"), ('2', ('arc_fourchu', 'deluge'), 'Fourchu ou Déluge'), ('p', 'nuage_chasseur', 'Après la pluie'), ('f', 'nuage_fidele', "L'œil de la tempête")]),
     ('Le brasier', (.8, .2, .03), [('s', 'boule_feu', 'Boule de feu'), ('p', 'detonateur', 'Traînée de poudre'), ('s', 'huile', "Flèche d'huile"), ('2', ('eclats_feu', 'sol_ardent'), 'Éclats ou Sol ardent'), ('p', 'cracheur_feu', 'Retour de flamme'), ('f', 'meteore', 'Le volcan')]),
     ('La mêlée', (.55, .06, .05), [('s', 'charge', 'Charge'), ('p', 'elan', 'Sur ma lancée'), ('s', 'tourbillon', 'Tourbillon'), ('2', ('belier', 'tempete_lames'), 'Onde ou Tempête'), ('p', 'bastion', 'Dur à cuire'), ('f', 'seisme', 'La boule de pâte')]),
     ('La troupe', (.05, .42, .2), [('s', 'relever', 'Levée des morts'), ('p', 'ralliement', 'La meute'), ('s', 'danse_macabre', 'Danse macabre'), ('2', ('legion', 'archers_os'), "Légion ou Archers"), ('p', 'eclats_os', 'Rien ne se perd'), ('f', 'heros_dechu', 'Le colosse')])]
VUES = [(0, 0, 'Sort', "Un éclair saute d'un ennemi à l'autre, trois fois.", 'Bien plus fort sur un ennemi mouillé.'),
        (0, 1, 'Passif, toujours actif', "Ta foudre passe à tous les ennemis qui ont les pieds dans l'eau.", "Va avec le Nuage d'orage, qui laisse des flaques."),
        (0, 5, 'Grand pouvoir', 'Tu deviens la tempête. Le nuage te suit et la foudre tombe sur tout ce qui approche.', 'Se charge avec tes combos eau et foudre.'),
        (1, 5, 'Grand pouvoir', 'Un volcan sort de terre et sa lave court vers les ennemis.', 'Se charge avec tes combos huile et feu.'),
        (2, 5, 'Grand pouvoir', "Tu roules en boule de pâte. Les ennemis se collent à toi, puis tout explose.", 'Se charge avec tes coups de près.'),
        (3, 5, 'Grand pouvoir', "Tes morts se collent ensemble en un seul géant qui se bat pour toi.", 'Plus tu as de serviteurs, plus il est gros.'),
        (0, 6, 'Pour explorer', "Hors combat, tu sautes sur un petit nuage et tu files bien plus vite.", "Gratuit, à la moitié de la voie.", 'Le nuage-monture'),
        (1, 6, 'Pour explorer', "Une petite flamme vivante te suit. Près d'une cachette, elle s'énerve et te montre où creuser.", "Gratuit, à la moitié de la voie.", 'La petite flamme')]
W, X0, GAP, STEP = 226, 40, 12, 137
CX, CY, CW, CH = 1030, 168, 832, 468
y = lambda i: 916 - i * STEP + (8 if i == 5 else 0)
def noeud(e, kind, name, cx, cy, etat, col, k=1.):
    r = {'s': 43, 'p': 38, '2': 31, 'f': 48}[kind] * k; n = {'s': 'losange', 'p': 'hexa_fond', '2': 'bille', 'f': 'pentagone'}[kind]
    if etat != 'loin': b = r + (11 if etat == 'vise' else 5); e.piece(n, cx - b, cy - b, 2 * b, 2 * b, (4.5, 3.6, 1.6) if etat == 'vise' else (1, .6, .1))
    e.piece(n, cx - r, cy - r, 2 * r, 2 * r, col if etat != 'loin' else tuple(.1 + c * .22 for c in col))
    im = Image.open(f"{I.ROOT}/Art/icones/" + (f'sorts/T_Sort_{name}.png' if kind == 's' else f'ameliorations/T_Amel_{name}.png')); d = r * 1.45
    e.tile(im, cx - d / 2, cy - d / 2, d, d, (1, 1, 1) if etat != 'loin' else (.55, .55, .57))
def base():
    e = I.Ecran('train_combat.png', 1); e.im = Image.alpha_composite(e.im, Image.new('RGBA', e.im.size, (12, 9, 16, 218)))
    e.say('Choisis ta voie', 40, 62, 56, I.OS, 0, True); e.say('1 point à placer', 976, 66, 28, I.OR, 1, True)
    for v, (nom, col, N) in enumerate(V):
        x = X0 + v * (W + GAP); cx = x + W / 2; e.piece('choix', x, 112, W, 900)
        e.piece('onglet', x + 14, 126, W - 28, 46, tuple(c * .8 for c in col)); e.say(nom, cx, 149, 27, (255, 255, 255), .5, True)
        e.im.paste(Image.new('RGBA', (8, 5 * STEP), (70, 60, 82, 255)), (int(cx - 4), int(y(5))))
        for i, (k, n, t) in enumerate(N):
            if k == '2': noeud(e, k, n[0], cx - 40, y(i), 'loin', col); noeud(e, k, n[1], cx + 40, y(i), 'loin', col)
            else: noeud(e, k, n, cx, y(i), 'loin', col)
            e.say(t, cx, y(i) + (72 if k == 'f' else 58), 18, I.DOUX, .5, True, maxw=W - 24)
    e.piece('choix', 1004, 142, 884, 870)
    for i, (n, t) in enumerate((('losange', 'Sort'), ('hexa_fond', 'Passif'), ('bille', 'Au choix'), ('pentagone', 'Grand pouvoir'))):
        lx = 1030 + (0, 150, 318, 510)[i]; e.piece(n, lx, 72, 34, 34, (.5, .45, .55)); e.say(t, lx + 46, 90, 23, I.DOUX)
    return e.im
B = base()
def vue(j):
    v, s, tag, dit, combo = VUES[j][:5]; libre = s == 6; s = min(s, 2) if libre else s; nom, col, N = V[v]; e = I.Ecran('', 1, B.copy()); x = X0 + v * (W + GAP); cx = x + W / 2
    for q in range(s + 1):
        k, n, t = N[q]; st = 'vise' if q == s else 'pris'
        if q: e.im.paste(Image.new('RGBA', (8, 20), (255, 178, 46, 255)), (int(cx - 4), int(y(q) + (84 if q == 5 else 72))))
        if k == '2': noeud(e, k, n[0], cx - 40, y(q), st, col)
        else: noeud(e, k, n, cx, y(q), st, col, 1.06 if q == s else 1)
    for q in range(s + 1): e.say(N[q][2], cx, y(q) + (72 if q == 5 else 58), 18, I.OS, .5, True, maxw=W - 24)
    t = VUES[j][5] if libre else N[s][2]; big = s == 5 or libre
    e.say(t, CX + 4, 688, 50, I.OS, 0, True, maxw=560); w = e.font(23).getlength(tag) + 44
    e.piece('onglet', CX + CW - w, 666, w, 44, (.85, .5, .05) if big else tuple(c * .8 for c in col)); e.say(tag, CX + CW - w / 2, 688, 23, (255, 255, 255), .5, True)
    for i, l in enumerate(textwrap.wrap(dit, 56)): e.say(l, CX + 4, 752 + 38 * i, 29, I.OS)
    e.piece('bandeau', CX, 846, CW, 54); e.say(combo, CX + 24, 873, 24, I.OR, maxw=CW - 48)
    e.key('A', CX + 30, 956); e.say('Prendre', CX + 64, 956, 25, I.OS); e.key('B', CX + 230, 956); e.say('Fermer', CX + 264, 956, 25, I.OS)
    return e.im.convert('RGB')
with ThreadPoolExecutor(4) as ex: S = list(ex.map(vue, range(len(VUES))))
if OUT.endswith('.jpg'):
    im = S[2]; im.paste(Image.open(f'{CLIPS}/0322.jpg').resize((CW, CH), Image.LANCZOS), (CX, CY)); im.save(OUT, quality=93); sys.exit()
def image(n):
    im = S[n // 120].copy(); im.paste(Image.open(f'{CLIPS}/{n:04}.jpg').resize((CW, CH), Image.LANCZOS), (CX, CY)); return im.tobytes()
ff = subprocess.Popen(['ffmpeg', '-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '1920x1080', '-r', '30', '-i', '-', '-c:v', 'libx264', '-preset', 'veryfast', '-pix_fmt', 'yuv420p', '-crf', '19', '-movflags', '+faststart', OUT], stdin=subprocess.PIPE)
with ThreadPoolExecutor(4) as ex:
    L = list(range(720)) if SEULES is None else [v * 120 + n for v in SEULES for n in range(120)] * 2
    for a in range(0, len(L), 60):
        for b in ex.map(image, L[a:a + 60]): ff.stdin.write(b)
ff.stdin.close(); ff.wait()
