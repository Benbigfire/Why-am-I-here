"""Écrit Source/Arcanes/ArcBossBarData.inl à partir des places_<boss>.json. Usage : python places.py [dossier [sortie]]"""
import sys,os,json,glob
I=os.path.dirname(os.path.abspath(__file__)); d=sys.argv[1] if len(sys.argv)>1 else os.path.join(I,'..'); s=sys.argv[2] if len(sys.argv)>2 else os.path.join(I,'..','..','..','Source','Arcanes','ArcBossBarData.inl')
J={}
for f in sorted(glob.glob(os.path.join(d,'places_*.json'))): J.update(json.load(open(f)))
with open(s,'w',encoding='utf-8',newline='\n') as o:
    o.write("// Généré par Art/barres_boss/source/places.py : ne pas modifier à la main.\n// image, puis sa place autour de son origine (pixels d'un écran de 1080) : gauche, haut, largeur, hauteur.\n")
    for k,v in sorted(J.items()): o.write('{ "%s", %s },\n'%(k,', '.join(f'{float(x):.1f}f' for x in v)))
print(len(J),'images')
