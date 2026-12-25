"""Petits ennemis en une seule couleur : tout le corps et l'équipement deviennent des tons d'une même argile froide ; seuls les yeux et l'élément gardent leur couleur.
En jeu, une couleur vive = un joueur, ce qu'il lance, ou un champion. Même géométrie, mêmes morceaux : seules les couleurs changent.
Les champions, les zombies et les boss n'y passent pas (champions.py et necro.py repartent des couleurs de chars.py). Export : python3 export_ue.py gobelin,squelette,..."""
import lib, chars
from lib import lin
MARBRURE=.5   # force des taches de couleur de l'argile, par rapport aux autres modèles
# nom : (argile, couleur d'origine qui devient exactement cette argile, contraste entre les morceaux : 0 aucun, 1 celui d'origine)
# Claire et froide, gardée après essai contre plus foncé (se perd sur le sol), charbon, beige, et chacun sa teinte ternie (le gobelin reste vert comme l'archer).
PALETTE={
 'gobelin':('#869bbb','#6f8a3a',.4),'squelette':('#bccae0','#d9cba6',.4),'armure':('#6f86a8','#6f8599',.4),
 'mutant':('#7a9a92','#5d6a52',.4),'anguille':('#6a88ac','#2f5a63',.35),'ogre':('#8595b2','#a08074',.4),
}
NOIRS={'#07060a','#3a0f16'}   # orbites et bouches : elles portent l'expression
lum=lambda c:sum(a*b for a,b in zip(lin(c),(.21,.72,.07)))
def ton(c,argile,peau,contraste):
    k=(lum(c)/lum(peau))**contraste
    s=[max(0,min(1,x*k)) for x in lin(argile)]
    return '#'+''.join('%02x'%round(255*(x*12.92 if x<=.0031308 else 1.055*x**(1/2.4)-.055)) for x in s)
def sobre(nom):
    def f(**k):
        m0=lib.mat
        chars.mat=lambda c,rough=.75,metal=0.,emit=0.,*a,**q: m0(c if emit or c in NOIRS else ton(c,*PALETTE[nom]),rough,metal,emit,*a,**q)
        try: return getattr(chars,nom)(**k)
        finally: chars.mat=m0
    return f
