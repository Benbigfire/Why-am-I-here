from lib import *
EXPR=['neutre','attaque','touche','mort','content','peur']
SHOW='neutre'
def surf(S,x,z,off=0.):
    if S[0]=='plan': return S[1]-off
    cx,cy,cz,rx,ry,rz=S; k=1-((x-cx)/rx)**2-((z-cz)/rz)**2
    return cy-ry*math.sqrt(max(.02,k))-off
def disc(S,pts,m,parent,off=.006,bulge=.012,rings=4):
    """forme pleine (x,z) collée à la surface, légèrement bombée comme une pastille de pâte"""
    cx=sum(p[0] for p in pts)/len(pts); cz=sum(p[1] for p in pts)/len(pts); n=len(pts); v=[(cx,surf(S,cx,cz,off+bulge),cz)]; f=[]
    for r in range(1,rings+1):
        k=r/rings
        for x,z in pts: X=cx+(x-cx)*k; Z=cz+(z-cz)*k; v.append((X,surf(S,X,Z,off+bulge*(1-k**4)),Z))
    for x,z in pts: v.append((x,surf(S,x,z,-.012),z))
    for i in range(n): f.append((0,1+i,1+(i+1)%n))
    for r in range(rings):
        for i in range(n): a=1+r*n+i;b=1+r*n+(i+1)%n; f.append((a,a+n,b+n,b))
    return link(mesh(v,f),m,parent)
def oval(cx,cz,rx,rz,n=22,cut=None,low=None):
    """cut=(z relatif au centre, pente) : paupière droite qui coupe le haut ; low : idem pour le bas"""
    o=[]
    for i in range(n):
        a=2*math.pi*i/n; x=rx*math.cos(a); z=rz*math.sin(a)
        if cut: z=min(z,cut[0]+cut[1]*x)
        if low: z=max(z,low[0]+low[1]*x)
        o.append((cx+x,cz+z))
    return o
def line(S,pts,t,m,parent,off=.008): 
    n=len(pts); rad=[t*(.55+.45*math.sin(math.pi*min(1,max(0,i/(n-1))))) for i in range(n)]
    return tube([(x,surf(S,x,z,off),z) for x,z in pts],rad,m,parent,res=3)
def mouth(S,k,zc,w,col,p,teeth=None,tongue=None,t=.012,xc=0.):
    X=lambda u:xc+u*w
    if k=='attaque':        # hurle : grande bouche, coins vers le bas
        o=[(X(math.cos(a)),zc-.01+w*(.62*math.sin(a) if math.sin(a)<0 else .42*math.sin(a))-w*.18*abs(math.cos(a))**3) for a in [2*math.pi*i/26 for i in range(26)]]
        disc(S,o,col,p)
        if tongue: disc(S,oval(xc,zc-w*.42,w*.42,w*.2),tongue,p,off=.016)
        if teeth:
            for i in range(5): u=(i-2)*.3; x=X(u); z=zc+w*(.36-.45*u*u); box((x,surf(S,x,z-.03,.02),z-w*.12),(w*.24,.022,w*.24),teeth,p,bevel=.006,taper=1.15)
    elif k=='content':      # grand sourire
        o=[(X(math.cos(a)),zc+(w*.12+w*.14*abs(math.cos(a))**2 if math.sin(a)>=0 else w*.75*math.sin(a)+w*.26*abs(math.cos(a))**2)) for a in [2*math.pi*i/26 for i in range(26)]]
        disc(S,o,col,p)
        if tongue: disc(S,oval(xc+w*.1,zc-w*.38,w*.42,w*.2),tongue,p,off=.016)
        if teeth:
            for u in(-.18,.18): box((X(u),surf(S,X(u),zc,.02),zc+w*.02),(w*.3,.022,w*.26),teeth,p,bevel=.006)
    elif k=='peur':         # petite bouche ronde
        disc(S,oval(xc,zc-w*.1,w*.3,w*.42),col,p)
    elif k=='touche':       # grimace ondulée
        line(S,[(X(-1+i/4),zc+(w*.2 if i%2 else -w*.16)) for i in range(9)],t*1.35,col,p)
    elif k=='mort':         # langue pendante
        line(S,[(X(-.8),zc-w*.1),(X(0),zc+w*.05),(X(.8),zc-w*.1)],t*1.2,col,p)
        g=tongue or col; tube([(X(.3),surf(S,X(.3),zc,.01),zc+.005),(X(.36),surf(S,X(.36),zc-w*.4,.035),zc-w*.4),(X(.38),surf(S,X(.38),zc-w*.85,.03),zc-w*.85)],[w*.2,w*.24,w*.16],g,p,res=4)
    else: return False
    return True
def brow(S,s,dx,z,l,t,m,p,ang,off=.02,curve=.0):
    """ang>0 = fâché (vers le nez), <0 = inquiet"""
    a=math.radians(ang); pts=[]
    for i in range(5): u=(i-2)/2; pts.append((s*(dx+u*l*math.cos(a)),z+u*l*math.sin(a)+curve*(1-u*u)))
    return line(S,pts,t,m,p,off)
class F: pass
def faces(r,h,S,glow=None,ball=None,dx=.1,z=0.,rx=.05,rz=.08,mz=-.12,mw=.09,mcol=None,teeth=None,tongue=None,bcol=None,bz=.11,bl=.06,bt=.02,Sm=None,Sb=None,
          neutral=None,asym=1.,lid=None,exprs=EXPR,by=None,nm=True,ey=None,nang=0):
    """glow : yeux lumineux posés sur le visage ; ball : globes avec pupille (couleur) et paupières (lid)"""
    Sm=Sm or S; Sb=Sb or S
    for k in exprs:
        p=empty('visage_'+k,h); r['visage_'+k]=p; before=set(D.objects)
        ang={'neutre':nang,'attaque':32,'touche':-24,'mort':-12,'content':-8,'peur':-34}[k]; up={'neutre':0,'attaque':-.35,'touche':.1,'mort':.1,'content':.35,'peur':.5}[k]
        if bcol:
            for s in(-1,1): brow(Sb,s,dx,z+bz+up*rz*.8+(.02 if (k=='neutre' and s>0 and asym!=1) else 0),bl,bt,bcol,p,ang,curve=bt*.8 if k in('content','neutre','peur') else 0)
        for s in(-1,1):
            q=asym if s>0 else 1.; X=s*dx; a,b=rx*q,rz*q
            if glow:
                T=min(rx,rz)*.32
                if k=='neutre':
                    if neutral=='zen': line(S,[(X-a*1.1,z),(X,z-b*.42),(X+a*1.1,z)],T,glow,p)
                    elif neutral=='determine': disc(S,oval(X,z,a*1.05,b,cut=(b*.5,s*.35)),glow,p)
                    else: disc(S,oval(X,z,a,b),glow,p)
                elif k=='attaque': disc(S,oval(X,z,a*1.3,b*1.12,cut=(b*.22,s*.75)),glow,p)
                elif k=='touche': line(S,[(X-s*a*-1.1,z+b*.55),(X-s*a*.9,z),(X-s*a*-1.1,z-b*.55)],T*1.1,glow,p)
                elif k=='mort':
                    for d in(-1,1): line(S,[(X-a*.95,z-d*b*.55),(X,z),(X+a*.95,z+d*b*.55)],T,glow,p)
                elif k=='content': line(S,[(X-a*1.25,z-b*.3),(X-a*.5,z+b*.3),(X+a*.5,z+b*.3),(X+a*1.25,z-b*.3)],T*1.25,glow,p)
                elif k=='peur': 
                    disc(S,oval(X,z,a*1.3,b*1.22),glow,p); disc(S,oval(X+.006,z-b*.05,a*.34,b*.3),mat('#07060a',.95,wear=0,bump=0),p,off=.018)
            else:
                Y=ey if ey is not None else surf(S,X,z)+rx*.35
                w={'peur':1.22,'attaque':1.1}.get(k,1.)*(1.3 if k=='touche' and s>0 else 1); R0=(a*w,a*.8*w,b*w); B=(X,Y,z,*R0)
                shut=k=='content' or (k=='touche' and s<0)
                sph((X,Y,z),R0,ball,p,seg=20)
                dk=mat('#07060a',.6,wear=0,bump=0)
                if k=='mort':
                    for d in(-1,1): line(B,[(X-a*.55,z-d*b*.55),(X,z),(X+a*.55,z+d*b*.55)],a*.17,dk,p,.004)
                elif not shut:
                    ps={'peur':.2,'touche':.18,'attaque':.3}.get(k,.4); px=X-s*a*(.18 if k=='attaque' else .08); pz=z-b*(.12 if k=='attaque' else .05); disc(B,oval(px,pz,a*ps,b*ps*1.1,14),dk,p,off=.004,bulge=.006)
                if lid:
                    th,ti={'neutre':(-32,6),'attaque':(-2,-26),'touche':(-60,0),'mort':(-22,12),'content':(0,0),'peur':(-75,0)}[k]
                    if shut: 
                        sph((X,Y,z),[c*1.05 for c in R0],lid,p,seg=20)
                        c=1 if k=='content' else 0; B2=(X,Y,z,*[c_*1.05 for c_ in R0])
                        pts=[(X-a*.75,z-b*.2),(X,z+b*.28),(X+a*.75,z-b*.2)] if c else [(X+a*.6,z+b*.45),(X-a*.45,z),(X+a*.6,z-b*.45)]
                        line(B2,pts,a*.13,dk,p,.004+a*.07)
                    elif k!='peur':
                        prof=[(math.cos(math.pi/2*i/6),math.sin(math.pi/2*i/6)) for i in range(7)]; prof[-1]=(.0005,1)
                        L_=lathe(prof,lid,p,seg=20,sub=0,loc=(X,Y,z),scale=[c*1.1 for c in R0]); L_.data.transform(Euler((math.radians(th),math.radians(s*ti),0)).to_matrix().to_4x4())
        if mcol:
            if not mouth(Sm,k,mz,mw,mcol,p,teeth,tongue,t=mw*.13) and nm:
                c={'zen':.12,'determine':-.18}.get(neutral,.2 if asym==1 else .3); line(Sm,[(-mw*.6,mz+c*mw*.6),(0,mz-c*mw*.4),(mw*(.6 if asym==1 else .8),mz+c*mw*(.6 if asym==1 else 1.3))],mw*.12,mcol,p)
        if k!=SHOW:
            for o in set(D.objects)-before: o.hide_render=True
