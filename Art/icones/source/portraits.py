"""Portraits des héros (modèles du jeu). Usage : python portraits.py [--brouillon] [nom ...]"""
from argile import *
import argile
_mat=lib.mat
def mat2(h,rough=.75,metal=0.,emit=0.,wear=1.,bump=.25,scale=6.,alpha=1.): return _mat(h,rough,metal,min(emit,2.),wear,bump*2.2 if bump else 0,scale,alpha)
lib.mat=mat2
import chars, faces as FC
chars.mat=mat2; FC.mat=mat2
import necro
if hasattr(necro,'mat'): necro.mat=mat2
from icones import *
import icones
RH=.80; TH=.085     # rayon et épaisseur du cadre hexagonal (demi-image = 1.1)
HEX=[(math.sin(math.radians(60*i)),math.cos(math.radians(60*i))) for i in range(6)]
def masque(path,bas=-.12):
    """le bas du portrait suit l'intérieur de l'hexagone, le haut (chapeau, plumet) déborde du cadre"""
    from PIL import Image,ImageDraw,ImageChops
    im=Image.open(path).convert('RGBA'); n=im.width; k=4; M=Image.new('L',(n*k,n*k),0); d=ImageDraw.Draw(M); r=RH-TH*.55; P=lambda x,z:((x/2.2+.5)*n*k,(.5-z/2.2)*n*k)
    d.polygon([P(x*r,z*r) for x,z in HEX],fill=255); w=.866*r; d.rectangle([*P(-1.1,1.1),*P(1.1,bas)],fill=255)
    im.putalpha(ImageChops.multiply(im.getchannel('A'),M.resize((n,n),Image.LANCZOS))); im.save(path)
#        échelle, x, z des yeux, lacet, teinte
HER={'guerrier':(1.42,.03,-1.42,-14,'#b8b0c8'),'mage':(1.42,-.02,-1.5,14,'#a070ff'),'clerc':(1.5,.03,-1.44,-14,'#6090ff'),'archer':(1.42,-.02,-1.42,14,'#80ff70'),'necromancien':(1.42,.02,-1.5,-14,'#40ff80'),'musicien':(1.36,.02,-1.36,-14,'#50d8ff'),'pistolero':(1.5,.02,-1.46,-14,'#ffb050')}
EX={'':'neutre','_touche':'touche','_content':'content','_mort':'mort'}
def heros(h,loc,yaw,s):
    if h!='pistolero': return (necro if h=='necromancien' else chars).__dict__[h](loc,yaw,s)
    import pistolero as P; r=P.pistolero(); r['root'].location=loc; r['root'].rotation_euler.z=math.radians(yaw); r['root'].scale=(s,)*3
    for n in('tromblon_dos','revolver_etui','banane','revolver_g','tromblon_main'):
        for o in [r[n],*r[n].children_recursive]: o.hide_render=True
    return r
def portrait(h,e):
    s,x,z,yaw,t=HER[h]; FC.SHOW=EX[e]; lights(t,1.05,1.2); r=heros(h,(x,0,z),yaw,s); r['head'].rotation_euler.x+=math.radians(-6)
    def cache(o): o.hide_render=True; [cache(c) for c in o.children]
    cache(r['handL']); cache(r['handR'])
    if h=='musicien': cache(r['weapon'])  # la guitare tient au corps, pas à la main
    if e=='_mort': r['head'].rotation_euler.y+=math.radians(12)
if __name__=='__main__':
    a=sys.argv[1:]; br='--brouillon' in a; a=[x for x in a if x[0]!='-']; base='/home/user/out/br' if br else RACINE
    T=[('portraits','T_Portrait_'+h+e,(h,e)) for e in EX for h in HER]
    for d,n,k in T:
        if a and n not in a: continue
        reset_(); p=os.path.join(base,d,n+'.png'); os.makedirs(os.path.dirname(p),exist_ok=True)
        portrait(*k); shoot(p,256 if br else 512,24 if br else 72,outline=.008,tilt=.13); masque(p,-.36 if k in(("mage","_mort"),("musicien","_mort"),("pistolero","_mort")) else -.12)
        print('OK',n,flush=True)
