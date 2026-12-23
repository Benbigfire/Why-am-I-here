"""Pose le titre sur une capsule et sort l'image a la taille exacte : promo_titre.py capsule|large|hero rendu.png titre.png sortie.png"""
import sys
from PIL import Image, ImageFilter
fmt,src,tit,out=sys.argv[1:]
W,H={'capsule':(600,900),'large':(920,430),'hero':(1920,620)}[fmt]
im=Image.open(src).convert('RGB').resize((W,H),Image.LANCZOS)
def shade(im,g,col=(5,9,14)):          # g : petit masque etire a l'image
    return Image.composite(Image.new('RGB',im.size,col),im,g.resize(im.size,Image.BICUBIC))
def ramp(n,f,vert):
    g=Image.new('L',(1,n) if vert else (n,1)); g.putdata([max(0,min(255,int(255*f(i/(n-1))))) for i in range(n)]); return g
T=Image.open(tit).convert('RGBA')
if fmt=='capsule':                     # deux lignes : Why Am I / Here?
    im=shade(im,ramp(64,lambda t:.72*(1-t/.42),True))
    why=T.crop((50,0,605,274)); why.paste((0,0,0,0),(450,272,555,274)); am=T.crop((85,300,412,485)); os_=T.crop((500,275,612,486)); he=T.crop((0,512,690,734))
    w1=555+30+327+34+112; t=Image.new('RGBA',(w1,560))
    t.alpha_composite(why,(0,0)); t.alpha_composite(am,(585,48)); t.alpha_composite(os_,(585+327+34,24))
    k=1.36; he=he.resize((int(690*k),int(222*k)),Image.LANCZOS); t.alpha_composite(he,((w1-he.width)//2,256))
    t=t.crop(t.getbbox()); w=500; pos=((W-w)//2,30)
elif fmt=='large':
    im=shade(im,ramp(64,lambda t:.7*(1-t/.48),False)); t=T; w=318; pos=(30,46)
if fmt!='hero':
    t=t.resize((w,round(t.height*w/t.width)),Image.LANCZOS)
    a=Image.new('L',(W,H)); a.paste(t.getchannel('A'),(pos[0]+3,pos[1]+6))
    for rad,f in((14,1.),(4,.8)): im=Image.composite(Image.new('RGB',(W,H),(4,5,9)),im,a.filter(ImageFilter.GaussianBlur(rad)).point(lambda v,f=f:int(v*f)))
    im.paste(t,pos,t)
im.save(out); print(out,im.size)
