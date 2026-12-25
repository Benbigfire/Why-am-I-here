"""Compose l'aperçu sur une image du jeu. Usage : python apercu.py <boss 1-5> <fond.png> <sortie.mp4 ou .png> [instants...]
TAILLE=1280x800 change l'écran, JOUEURS=2 à 4 met les panneaux du couch coop, SANS_ATH=1 enlève les sorts.
Avec BANDE=1, la vidéo ne montre que le bas de l'écran, autour de la barre.
Le programme apercu (apercu.cpp + ArcBossBarCore.cpp, g++) doit être dans /tmp/apercu_barres."""
import sys,os,json,math,subprocess
from PIL import Image,ImageDraw,ImageFont,ImageOps
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'); ART=os.environ.get('BARRES',os.path.join(R,'Art','barres_boss')); FPS=30
b,fond,out=int(sys.argv[1]),sys.argv[2],sys.argv[3]; ts=[float(x) for x in sys.argv[4:]]
NOM=['','La Matriarche des égouts','Micacaël','Le Maître de forge','Le Conservateur','Vorgath, Fléau de Cendre'][b]
F=[json.loads(l) for l in subprocess.run(['/tmp/apercu_barres',str(b),str(FPS)],capture_output=True,text=True,check=True).stdout.splitlines()]
W,H=map(int,os.environ.get('TAILLE','1920x1080').split('x')); U=H/1080; S=min(U*.65,W/960)   # comme AArcHUD::DrawBossBar
CX,NY=W/2,H-212*U; CY=H-247*U; SOL=int(os.environ.get('JOUEURS','1')); IM={}
bg=ImageOps.fit(Image.open(fond).convert('RGB'),(W,H))
import glob
pol=[p for p in glob.glob(os.path.join(R,'Content/Arc/Police/Titre.ttf'))+glob.glob('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')][0]; f1=ImageFont.truetype(pol,round(17.5*U))
def tint(im,k):
    if k>.995: return im
    g=[round(255*((v/255)**2.2*k)**(1/2.2)) for v in range(256)]; r,gr,bl,a=im.split(); return Image.merge('RGBA',(r.point(g),gr.point(g),bl.point(g),a))
def dessine(C,q):
    n,x,y,w,h,u0,v0,u1,v1,ang,px,py,k,a=q; x,y,w,h=x*S,y*S,w*S,h*S
    if n not in IM: IM[n]=Image.open(f'{ART}/{n}.png').convert('RGBA')
    im=IM[n]; iw,ih=im.size
    if w<1 or h<1: return
    if n.endswith('_vie'):                                     # l'image se répète
        L=Image.new('RGBA',(iw*3,ih)); [L.paste(im,(iw*i,0)) for i in range(3)]; s=L.crop((round(u0*iw),0,max(round(u0*iw)+1,round(u1*iw)),ih))
    else:
        s=im.transpose(Image.FLIP_LEFT_RIGHT) if u0>u1 else im
        if v1<.999: s=s.crop((0,0,iw,max(1,round(v1*ih))))
    s=tint(s,k)
    if a<.995: s.putalpha(s.getchannel('A').point(lambda v:int(v*a))) if s is not im else None
    if a<.995 and s is im: s=im.copy(); s.putalpha(im.getchannel('A').point(lambda v:int(v*a)))
    # rotation autour du pivot, sens horaire, avec placement au sous-pixel
    X,Y=CX+x,CY+y; t=math.radians(ang); c,sn=math.cos(t),math.sin(t); ox,oy=X+px*w,Y+py*h; P=[(ox+c*(qx-ox)-sn*(qy-oy),oy+sn*(qx-ox)+c*(qy-oy)) for qx,qy in((X,Y),(X+w,Y),(X+w,Y+h),(X,Y+h))]
    x0,y0=math.floor(min(p[0] for p in P)),math.floor(min(p[1] for p in P)); x1,y1=math.ceil(max(p[0] for p in P)),math.ceil(max(p[1] for p in P))
    sx,sy=s.width/w,s.height/h
    if sx>1.5: s=s.reduce(2) if min(s.size)>3 else s; sx,sy=s.width/w,s.height/h
    # écran -> image
    A=(c*sx,sn*sx,(-px*-1*w+c*(x0-ox)+sn*(y0-oy))*sx, -sn*sy,c*sy,(py*h-sn*(x0-ox)+c*(y0-oy))*sy)
    s=s.transform((max(1,x1-x0),max(1,y1-y0)),Image.AFFINE,A,Image.BILINEAR); C.paste(s,(x0,y0),s)
def piece(C,nom,x,y,w,h,al=1,teinte=None,dossier='Art/ath/T_Ath_'):                   # x, y, w, h en pixels ; le bord de l'image déborde, comme AArcHUD::Piece
    im=Image.open(os.path.join(R,dossier+nom+'.png')).convert('RGBA'); m=48 if 'Ath' in dossier else 0; kx,ky=w/(im.width-2*m),h/(im.height-2*m)
    if teinte: g=im.split(); im=Image.merge('RGBA',tuple(c.point(lambda v,t=t:int(v*t)) for c,t in zip(g,teinte))+(g[3],))
    im=im.resize((max(1,round(im.width*kx)),max(1,round(im.height*ky))),Image.LANCZOS); C.paste(im,(round(x-m*kx),round(y-m*ky)),im.getchannel('A').point(lambda v:int(v*al)))
def texte(C,s,x,y,f,col,al):
    if al<.02: return
    w,h=round(960*U),round(60*U)
    for c,b in(((18,12,20),max(1,round(2*U))),(col,0)):
        L=Image.new('L',(w,h)); ImageDraw.Draw(L).text((w/2,h/2),s,font=f,fill=255,anchor='mm',stroke_width=b); C.paste(c,(round(x-w/2),round(y-h/2)),L.point(lambda v:int(v*al)))
def ath(C):                                                                         # approché : la place et la taille viennent de DrawSlots et de DrawCouchPanel
    ic=sorted(glob.glob(os.path.join(R,'Art/icones/**/T_Sort_*.png'),recursive=True)); ic=[os.path.relpath(p,R)[:-4] for p in ic][:4]
    if SOL<2:
        y=H-98*U; piece(C,'barre_mana',CX-195*U,y-96*U,390*U,18*U); ImageDraw.Draw(C).rectangle((CX-191*U,y-93*U,CX+150*U,y-81*U),fill=(79,140,255))
        for i,x in enumerate((-221,-79,71,221)):
            q=(66 if i==0 else 74)*U; piece(C,'losange' if i else 'pentagone',CX+x*U-q,y-q,2*q,2*q,1,(.32,.26,.4)); piece(C,'',CX+x*U-50*U,y-50*U,100*U,100*U,1,None,ic[i])
        return
    u=min(U,W/SOL/464)
    for k in range(SOL):
        x,y=W*(k+.5)/SOL-222*u,H-196*u; bx=x+122*u
        piece(C,'hexa_fond',x-6*u,y+20*u,116*u,131*u,1,[(.4,.7,1),(1,.5,.4),(.6,1,.6),(1,.85,.4)][k]); piece(C,'hexa_fond',x,y+26*u,104*u,119*u)
        texte(C,'Ta fiche',bx+95*u,y+15*u,f1,(243,232,207),1); piece(C,'barre_vie',bx,y+30*u,322*u,36*u); ImageDraw.Draw(C).rectangle((bx+7*u,y+36*u,bx+300*u,y+60*u),fill=(224,56,44)); piece(C,'barre_mana',bx,y+71*u,322*u,14*u)
        for i in range(4): sx=bx+(34+64*i)*u; piece(C,'losange' if i else 'pentagone',sx-32*u,y+90*u,64*u,64*u,1,(.32,.26,.4)); piece(C,'',sx-23*u,y+99*u,46*u,46*u,1,None,ic[i])
def nom(C,e,p,al):
    s=NOM+('  ·  '+etat(e) if p>.041 and etat(e) else ''); w=min(W-12*U,len(s)*18*U*.56+48*U); piece(C,'barre_boss',CX-w/2,NY-13*U,w,26*U,al); texte(C,s,CX,NY,f1,(255,225,175),al)
def etat(e):
    x,fu=e&1,e>>1
    return {1:'À découvert' if x else 'Immergée : presque invulnérable',2:'Version extrême' if fu else 'Mi-homme, mi-merde',5:'Au sol : vulnérable !' if x else 'En vol'}.get(b,'')
def image(f):
    al,e,p,Q=f; C=bg.copy(); [dessine(C,q) for q in Q]; nom(C,e,p,al); os.environ.get('SANS_ATH') or ath(C); return C
BAS=(round(max(0,CX-560*U)),round(H-420*U),round(min(W,CX+560*U)),H)
if out.endswith('.png'):
    V=[image(F[int(t*FPS)]) for t in ts]; V=[v.crop(BAS) for v in V] if os.environ.get('BANDE') else V; w,h=V[0].size; P=Image.new('RGB',(w,h*len(V))); [P.paste(v,(0,h*i)) for i,v in enumerate(V)]; P.save(out)
else:
    bande=bool(os.environ.get('BANDE')); BAS=tuple(v-v%2 for v in BAS); w,h=(BAS[2]-BAS[0],BAS[3]-BAS[1]) if bande else (W,H)
    p=subprocess.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-r',str(FPS),'-i','-',*([] if bande else ['-vf','scale=1280:-2']),'-c:v','libx264','-crf','20','-preset','veryfast','-pix_fmt','yuv420p',out],stdin=subprocess.PIPE)
    for f in F: i=image(f); p.stdin.write((i.crop(BAS) if bande else i).tobytes())
    p.stdin.close(); p.wait()
print('OK',out)
