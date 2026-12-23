import sys; sys.path.insert(0,'/home/user/art')
from chars import *
out,w,sel,L=sys.argv[1],int(sys.argv[2]),sys.argv[3]=='1',float(sys.argv[4])
reset(); R.seed(6)
m=mat('#a8502a' if sel else '#4a565c',.85,scale=2.2,bump=.45)
o=box((0,0,0),(L,.3,1.),m,bevel=.13,sub=2,wob=.05)
if sel:
    for s in(-1,1): skull(None,bone(),(s*(L/2-.12),-.2,-.02),(0,0,s*12),.42)
else:
    for s in(-1,1):
        for z in(-.28,.28): sph((s*(L/2-.24),-.16,z),(.06,.05,.06),gold())
area((-L*.4,-5,4),(0,0,0),'#ffe8cc',420,2.5); area((L*.5,-3,-3),(0,0,0),'#ff8430',160 if not sel else 300,2); area((0,3,4),(0,0,0),'#6a9bd0',250,3)
c=camera((0,-12,0),(0,0,0)); c.data.type='ORTHO'; c.data.ortho_scale=L+.5
bpy.context.scene.render.film_transparent=True
render(out,w,int(w*1.25/(L+.5)),24,amb='#33485a',ambs=.45,glare=False)
