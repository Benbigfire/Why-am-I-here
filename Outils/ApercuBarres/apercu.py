"""Compose l'aperçu sur une image du jeu. Usage : python apercu.py <boss 1-5> <fond.png> <sortie.mp4 ou .png> [instants...]
Avec BANDE=1, la vidéo ne montre que le haut de l'écran, autour de la barre.
Le programme apercu (apercu.cpp + ArcBossBarCore.cpp, g++) doit être dans /tmp/apercu_barres."""
import sys,os,json,math,subprocess
from PIL import Image,ImageDraw,ImageFont,ImageChops
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..'); ART=os.environ.get('BARRES',os.path.join(R,'Art','barres_boss')); FPS=30
b,fond,out=int(sys.argv[1]),sys.argv[2],sys.argv[3]; ts=[float(x) for x in sys.argv[4:]]
NOM=['','La Matriarche des égouts','Micacaël','Le Maître de forge','Le Conservateur','Vorgath, Fléau de Cendre'][b]
F=[json.loads(l) for l in subprocess.run(['/tmp/apercu_barres',str(b),str(FPS)],capture_output=True,text=True,check=True).stdout.splitlines()]
W,H=1920,1080; CX,CY=W//2,152; bg=Image.open(fond).convert('RGB').resize((W,H)); IM={}
import glob
pol=[p for p in glob.glob(os.path.join(R,'Content/Arc/Police/Titre.ttf'))+glob.glob('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf')][0]; f1,f2=ImageFont.truetype(pol,24),ImageFont.truetype(pol,17)
def tint(im,k):
    if k>.995: return im
    g=[round(255*((v/255)**2.2*k)**(1/2.2)) for v in range(256)]; r,gr,bl,a=im.split(); return Image.merge('RGBA',(r.point(g),gr.point(g),bl.point(g),a))
def dessine(C,q):
    n,x,y,w,h,u0,v0,u1,v1,ang,px,py,k,a=q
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
def texte(C,s,y,f,col,al):
    if al<.02: return
    L=Image.new('L',(700,60)); ImageDraw.Draw(L).text((350,30),s,font=f,fill=255,anchor='mm',stroke_width=3); C.paste((18,12,20),(CX-350,y-30),L.point(lambda v:int(v*al)))
    L=Image.new('L',(700,60)); ImageDraw.Draw(L).text((350,30),s,font=f,fill=255,anchor='mm'); C.paste(col,(CX-350,y-30),L.point(lambda v:int(v*al)))
def plaque(C,al):
    w=len(NOM)*23*.56+56; im=Image.open(os.path.join(R,'Art/ath/T_Ath_barre_boss.png')).convert('RGBA'); kx,ky=w/(im.width/2-48),34/(im.height/2-48)
    im=im.resize((round(im.width/2*kx),round(im.height/2*ky)),Image.LANCZOS); C.paste(im,(round(CX-im.width/2),round(CY+50-im.height/2)),im.getchannel('A').point(lambda v:int(v*al)))
def etat(e):
    x,fu=e&1,e>>1
    return {1:'À découvert' if x else 'Immergée : presque invulnérable',2:'Version extrême' if fu else 'Mi-homme, mi-merde',5:'Au sol : vulnérable !' if x else 'En vol'}.get(b,'')
def image(f):
    al,e,p,Q=f; C=bg.copy(); [dessine(C,q) for q in Q]; plaque(C,al); texte(C,NOM,CY+50,f1,(255,225,175),al); p>.041 and texte(C,etat(e),CY+80,f2,(205,198,186),al); return C
if out.endswith('.png'):
    V=[image(F[int(t*FPS)]).crop((400,0,1520,260)) for t in ts]; S=Image.new('RGB',(1120,260*len(V))); [S.paste(v,(0,260*i)) for i,v in enumerate(V)]; S.save(out)
else:
    bande=bool(os.environ.get('BANDE')); w,h=(1120,260) if bande else (W,H)
    p=subprocess.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','rgb24','-s',f'{w}x{h}','-r',str(FPS),'-i','-',*([] if bande else ['-vf','scale=1280:720']),'-c:v','libx264','-crf','20','-preset','veryfast','-pix_fmt','yuv420p',out],stdin=subprocess.PIPE)
    for f in F: i=image(f); p.stdin.write((i.crop((400,0,1520,260)) if bande else i).tobytes())
    p.stdin.close(); p.wait()
print('OK',out)
