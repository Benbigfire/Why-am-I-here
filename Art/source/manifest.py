import json,glob,os
O='/home/user/why-am-i-here/Art/'
f=[json.load(open(p)) for p in sorted(glob.glob('/home/user/art/man_*.json')) ]
neufs={x['fichier'] for x in f}; f+=[x for x in json.load(open(O+'manifest.json'))['fichiers'] if x['fichier'] not in neufs]  # garde ce qui n'a pas été refait ici
f=sorted([x for x in f if os.path.exists(O+x['fichier'])],key=lambda x:x['fichier'])
json.dump({'version':1,'unites':'mètres dans les .glb (glTF 2.0, Y vers le haut)','avant':'+Z dans le .glb (le visage regarde vers +Z) ; le perso a son arme dans sa main droite',
 'pivots':'repère des pivots ci-dessous : X = vers la droite du modèle vu de face, Y = vers l\'arrière (le visage regarde -Y), Z = haut, en mètres. pivot_parent_m est relatif au parent.',
 'couleurs':'COLOR_0, 16 bits, LINEAIRE : RGB = couleur (ombrage doux déjà cuit), A = lueur (0 à 1). Emissif = RGB * A * intensité',
 'texture':'argile_normal.png : normale répétable (convention OpenGL, Y+ : inverser le canal vert dans Unreal), à poser sur UV0 (1 répétition = 0,5 m) ',
 'expressions':'un seul objet visage_* visible à la fois : neutre, attaque, touche, mort (+ content et peur en bonus)',
 'animation':{'marche':'jambes en opposition (avance 17 cm, lève 15 cm), corps penché de 13 degrés et rebond de 9 cm, tête en retard d\'un quart de temps',
  'attaque':'armer lentement (30 % du temps, corps en arrière), frapper très vite (8 %), tenir la pose (18 %), revenir ; corps écrasé de 9 % à l\'impact',
  'touche':'visage_touche 0,3 s + corps écrasé puis étiré','attente':'respiration de 1 à 2 % ; tête penchée vers le haut d\'environ 16 degrés pour montrer le visage à la caméra'},
 'fichiers':f},open(O+'manifest.json','w'),ensure_ascii=False,indent=1)
print(len(f))
