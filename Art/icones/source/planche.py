"""Planche de contrôle : chaque icône en grand, puis à la taille de l'ATH et du texte."""
import sys,glob,os
from PIL import Image,ImageDraw
src,out=sys.argv[1:3]; big=int(sys.argv[3]) if len(sys.argv)>3 else 200; cols=int(sys.argv[4]) if len(sys.argv)>4 else 7
F=[f for d in sys.argv[5:] or ['sorts','bonus','effets'] for f in sorted(glob.glob(f'{src}/{d}/*.png'))]
W=big+64; H=big+22; im=Image.new('RGB',(cols*W,-(-len(F)//cols)*H),(40,34,48)); dr=ImageDraw.Draw(im)
for i,f in enumerate(F):
    x,y=i%cols*W,i//cols*H; a=Image.open(f).convert('RGBA'); 
    for s,X,Y in((big,0,0),(48,big+6,10),(24,big+16,70),(16,big+20,104)): b=a.resize((s,s),Image.LANCZOS); im.paste(b,(x+X,y+Y),b)
    dr.text((x+6,y+big+4),os.path.basename(f)[2:-4],fill=(220,210,225))
im.save(out)
