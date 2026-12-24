"""Les petits danseurs morts de la Danse macabre : un couple de la fête des Morts, à hauteur de hanche d'un héros.
Tout ce qui les distingue des squelettes ennemis se voit d'en haut : un rond de couleurs vives, des fleurs, l'âme verte dessous."""
from lib import *
from chars import rig,shoulder,skull,hands,bone,void,gold,DARK
from faces import faces,disc
AME='#3dff80'  # la couleur du sort et des serviteurs
sucre=lambda:mat('#f1e8d2',.6); orange=lambda:mat('#ff8a12',.8); jaune=lambda:mat('#ffc62e',.8); turq=lambda:mat('#12b8a6',.8); creme=lambda:mat('#fff0cf',.85); nuit=lambda:mat('#3a2466',.85)
ame=lambda e=1.1:mat(AME,emit=e)
def volant(prof,m,p,plis=9,creux=.1,arc=(0,360),seg=54,th=.02,phase=0.,dechire=0.,**k):
    """tissu froncé : une surface de révolution dont les plis se creusent vers le bas (premier point du profil)"""
    v=[];f=[];n=len(prof); plein=arc[1]-arc[0]>=360; c=seg if plein else seg+1
    for j,(r,z) in enumerate(prof):
        w=creux*(1-j/(n-1))
        for i in range(c):
            a=math.radians(arc[0]+(arc[1]-arc[0])*i/seg); q=1+w*math.sin(plis*a+phase)
            v.append((r*q*math.cos(a),r*q*math.sin(a),z+.35*w*r*math.cos(plis*a+phase)+(dechire*R.random() if j==0 and i%3==0 else 0)))
    for j in range(n-1):
        for i in range(seg):
            a=j*c+i;b=j*c+(i+1)%c; f.append((a,b,b+c,a+c))
    o=mesh(v,f); s=o.modifiers.new('t','SOLIDIFY'); s.thickness=th; s.offset=0
    return link(o,m,p,**k)
def petale(loc,sc,m,p,rot=(0,0,0)): return lathe([(.0005,-1),(.8,-.5),(1,.1),(.6,.8),(.0005,1)],m,p,seg=7,loc=loc,rot=rot,scale=sc)
def fleur(p,loc,rot,s,m,coeur=None,n=7):
    """œillet d'Inde : deux rangs de pétales"""
    g=empty('fleur',p,loc,rot,s)
    for r,z,q,nn in((.62,.0,.42,n),(.32,.2,.34,n-2)):
        for i in range(nn): a=2*math.pi*i/nn+z*3; petale((r*math.cos(a),r*math.sin(a),z),(q,q*.8,.2),m,g,(0,-22,math.degrees(a)))
    petale((0,0,.34),(.24,.24,.16),coeur or m,g); return g
def tete(r,b,z,dx=.145):
    """crâne en sucre : pétales autour des orbites, cœur sur le front, points sur les joues"""
    h=skull(b,sucre(),(0,-.02,z),(0,0,0),1.,8,None); r['head']=h; r['jaw']=[c for c in h.children if c.name.startswith('jaw')][0]
    for s in(-1,1):
        for i in range(8): a=2*math.pi*i/8; petale((s*dx+.108*math.cos(a),-.352+.05*abs(s*dx+.108*math.cos(a)),-.035+.118*math.sin(a)),(.04,.02,.04),turq() if i%2 else orange(),h)
        petale((s*.215,-.295,-.225),(.03,.02,.03),turq(),h)
    poly([(0,.13),(.05,.19),(.045,.235),(.015,.24),(0,.22),(-.015,.24),(-.045,.235),(-.05,.19)],.03,orange(),h,loc=(0,-.335,0),rot=(-14,0,0),bevel=.006)
    faces(r,h,('plan',-.385),glow=ame(3),dx=dx,z=-.035,rx=.05,rz=.066,bcol=nuit(),bz=.135,bl=.075,bt=.02,Sb=(0,0,0,.37,.4,.37))
    return h
def pieds(r,m,dx=.1):
    for s,n in((-1,'footL'),(1,'footR')):
        e=empty(n,r.root,(s*dx,0,0)); r[n]=e
        if m[s>0]: lathe([(.0,.0),(.95,.0),(1.,.4),(.7,.9),(.0005,1.05)],m[s>0],e,scale=(.085,.14,.09),loc=(0,-.04,0),bevel=.01)
        else:  # une chaussure perdue : on voit les orteils
            sph((0,-.04,.035),(.06,.09,.035),sucre(),e,seg=14)
            for i in range(3): sph(((i-1)*.045,-.14,.025),(.022,.035,.022),sucre(),e,seg=8)
        cyl((0,0,.07),.03,.027,.26,sucre(),e)
def cotes(b,z):
    cyl((0,.02,z-.12),.035,.032,.34,sucre(),b)
    for i in range(2): torus((0,0,z+.02+i*.085),.125+.02*i,.024,sucre(),b,rot=(8,0,0),scale=(1,.75,1))
def danseuse_morte(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('danseuse_morte',loc,yaw,scale); b=r.body; pieds(r,(turq(),None)); cotes(b,.5)
    lathe([(.17,-.1),(.15,0),(.2,.13),(.17,.17)],turq(),b,loc=(0,0,.47),wob=.01)                                # corsage
    volant([(.3,.52),(.24,.6),(.13,.645)],creme(),b,plis=8,creux=.1,seg=40)                                     # collerette
    # la grande jupe, un morceau à part : elle tourne et se soulève toute seule
    j=empty('mid',b,(0,0,.46)); r['mid']=j; J=lambda z:z-.46
    volant([(.66,J(.13)),(.57,J(.21)),(.47,J(.28))],turq(),j,plis=9,creux=.1,dechire=.05)
    volant([(.56,J(.2)),(.45,J(.29)),(.35,J(.36))],creme(),j,plis=9,creux=.085,phase=1.)
    volant([(.47,J(.27)),(.33,J(.38)),(.2,J(.46)),(.14,J(.49))],orange(),j,plis=9,creux=.08,phase=2.)
    volant([(.6,J(.105)),(.5,J(.14))],ame(.9),j,plis=9,creux=.1)                                              # l'âme dépasse sous l'ourlet
    torus((0,0,J(.485)),.155,.03,jaune(),j)
    h=tete(r,b,.98)
    for i,(a,s) in enumerate(((-90,.125),(-48,.11),(-132,.11),(-8,.1),(188,.1))):                               # couronne de fleurs
        t=math.radians(a); fleur(h,(.27*math.cos(t),.25*math.sin(t)+.02,.27-(.02 if i<3 else .05)),(0 if i==9 else -math.degrees(math.sin(t))*-.6,math.degrees(math.cos(t))*.6,0),s*1.15,(orange,jaune,jaune,turq,turq)[i](),(jaune,orange,orange,creme,creme)[i]())
    sph((0,.04,.06),(.375,.36,.32),nuit(),h,wob=.02,seg=18); 
    for s in(-1,1):                                                                                             # deux tresses, un ruban
        tube([(s*.3,.08,-.02),(s*.42,.05,-.2),(s*.4,.02,-.4)],[.09,.075,.05],nuit(),h,wob=.03); sph((s*.4,.02,-.4),(.06,.06,.04),orange(),h,seg=10)
    hands(r,sucre(),(-.5,-.12,.55),(.5,-.12,.55),.07)
    for s,k in((-1,'handL'),(1,'handR')):
        shoulder(r,k,(s*.17,0,.6),[tube([(s*.17,0,.6),(s*.36,.02,.6),(s*.5,-.12,.55)],[.03,.03,.026],sucre(),b)])
        g=empty('pan',r['main_'+k],(0,0,0),(0,0,0))                                                            # elle tient un pan de jupe dans chaque main
        n=11; v=[(0,0,0)]
        for q,rr in((0,.2),(1,.4)):
            for i in range(n): a=math.radians(-150+i*16); v.append((s*rr*math.cos(a),.05*math.sin(i*2.2)*(q+.4),rr*math.sin(a)))
        f=[(0,1+i,2+i) for i in range(n-1)]
        o=mesh(v,f); link(o,orange(),g).modifiers.new('t','SOLIDIFY').thickness=.022
        o=mesh(v,[(1+i,1+n+i,2+n+i,2+i) for i in range(n-1)]); link(o,turq(),g).modifiers.new('t','SOLIDIFY').thickness=.022
    return r
def danseur_mort(loc=(0,0,0),yaw=0,scale=1.):
    r=rig('danseur_mort',loc,yaw,scale); b=r.body; pieds(r,(nuit(),nuit())); cotes(b,.5)
    sph((0,0,.33),(.14,.1,.07),sucre(),b)
    # sarape : trois bandes, le bas en franges
    j=empty('mid',b,(0,0,.62)); r['mid']=j; P=((.5,.26),(.43,.36),(.35,.45),(.26,.54),(.13,.63)); cs=(orange,creme,turq,jaune)
    for i in range(4): volant([(P[i][0],P[i][1]-.62),(P[i+1][0],P[i+1][1]-.62)],cs[i](),j,plis=6,creux=.05*(1-i/4),seg=42,th=.03)
    for i in range(16): a=2*math.pi*i/16; tube([(.49*math.cos(a),.49*math.sin(a),-.35),(.53*math.cos(a),.53*math.sin(a),-.45)],[.024,.016],ame(.9) if i%2 else orange(),j,res=2)
    h=tete(r,b,.98)
    for s in(-1,1): tube([(0,-.375,-.165),(s*.1,-.37,-.15),(s*.17,-.34,-.19),(s*.215,-.31,-.13)],[.03,.034,.022,.008],nuit(),h)     # moustache peinte
    c=empty('crown',h,(.03,.02,.24),(-8,10,0)); r['crown']=c                                                   # haut-de-forme cabossé, trop petit : il saute à chaque pas
    lathe([(.0005,-.02),(1.,-.02),(1.05,.02),(.98,.05),(.0005,.06)],nuit(),c,scale=(.38,.36,1),wob=.02)
    lathe([(.23,.03),(.215,.2),(.25,.38),(.0005,.4)],nuit(),c,wob=.03); lathe([(.24,.05),(.235,.13)],orange(),c)
    fleur(c,(-.17,-.2,.13),(62,0,-38),.13,jaune(),orange())
    hands(r,sucre(),(-.46,-.16,.6),(.46,-.16,.6),.07)
    for s,k in((-1,'handL'),(1,'handR')):
        shoulder(r,k,(s*.17,0,.6),[tube([(s*.17,0,.58),(s*.38,.03,.52),(s*.46,-.16,.6)],[.03,.03,.026],sucre(),b)])
        w=empty('maracas',r['main_'+k],(0,0,0),(18,s*14,0)); 
        if s>0: r['weapon']=w
        cyl((0,0,-.1),.022,.022,.26,gold(),w); lathe([(.0005,-1),(.6,-.8),(1,0),(.8,.65),(.0005,1)],orange() if s>0 else turq(),w,loc=(0,0,.27),scale=(.12,.12,.14)); torus((0,0,.27),.12,.018,ame(.9),w)
    return r
