"""Icônes des sorts ajoutés au guerrier et au clerc le 25 décembre 2026 : les sorts (T_Sort_<id>), leurs cartes (T_Amel_<id>),
et T_Sort_hasard, le sort de départ tiré au sort.
Usage : python renforts.py [--brouillon] [id ...]   (sans id : tout)"""
from necromancien import *
from necromancien import plus, rendre, sang
ICO.clear()
SORTS_={}
def sort_(nom,tint,cam=1.):
    def d(f): SORTS_[nom]=f; ICO['T_Sort_'+nom]=('sorts',f,tint,.013,512,cam); return f
    return d
def s_(nom,**k): return bloc(SORTS_[nom],**k)
JAUNE=lambda:clay('#ffd257','#ffb52e','#fff0b0',emit=.25)
ORANGE=lambda:clay('#ff9a4a','#ffbf6a','#ffe0a0',emit=.2)
ROCHE=lambda:clay('#8a6a4a','#a88660','#6b4f35')
PEAU=lambda:clay('#e8a878','#f4c49a','#c98658')
SARCELLE=lambda:clay('#1fae9a','#35d0b8','#158a80',emit=.06)
def casque(x,z,s,y=0.,m=None):
    """le guerrier : heaume d'acier à fente et plumet rouge"""
    M=m or steel(); g=grp(0,(x,y,z),s=s)
    par(lathe([(.0005,.62),(.3,.56),(.5,.3),(.54,-.1),(.5,-.5),(.0005,-.5)],M,None,seg=30,wob=.02),g); par(box((0,-.47,.04),(.66,.16,.13),dark(),bevel=.04),g); par(bow([(0,-.53,-.04),(0,-.52,-.44)],[.05,.05],dsteel()),g); par(torus((0,0,-.46),.5,.06,gold()),g)
    par(bow([(0,0,.6),(-.12,.02,.92),(-.46,.05,1.02),(-.72,.08,.78)],[.1,.17,.17,.03],red(),wob=.04),g)
def crevasses(n=8,r=.94,y=.1,m=None):
    for i in range(n): x,z=pol(r,i*360/n+20); box((x,y,z*.42-.62),(.22,.2,.18),m or ROCHE(),rot=(0,i*37,0),bevel=.05,wob=.05,sub=1)
def crochet(g,m,L=.9):
    """grappin à deux pointes, au bout de sa tige"""
    par(bow([(0,0,-L),(0,0,.42)],[.075,.085],m),g); par(sph((0,0,.5),(.15,.15,.15),m),g)
    for q in(-1,1): par(bow([(0,0,.5),(q*.36,0,.42),(q*.52,0,.08),(q*.42,0,-.22)],[.12,.12,.1,.012],m),g)
    par(torus((0,0,-L-.1),.12,.045,m,rot=(90,0,0)),g)
def chaine(a,b,n,m,m2,y=.1,s=1.):
    for i in range(n):
        u=(i+.5)/n; x=a[0]+(b[0]-a[0])*u; z=a[1]+(b[1]-a[1])*u; ang=math.degrees(math.atan2(b[0]-a[0],b[1]-a[1])); g=grp(ang,(x,y,z))
        o=torus((0,0,0),.11*s,.036*s,[m,m2][i%2],rot=(90,0,0) if i%2==0 else (90,0,72)); o.scale=(1,1,1); par(o,g)
def bulle_(x,z,r,y=0.,m=None):
    B=m or clay('#62b8ff','#8ed2ff','#3f9af0',rough=.2,emit=.12)
    sph((x,y,z),(r,r*.9,r),B,wob=.015); arcband(r*.72,105,170,r*.11,foam(),y=y-r*.72,c=(x,z)); sph((x+r*.38,y-r*.78,z-r*.36),(r*.12,r*.05,r*.09),foam())
def dedans(x,z,r,y=0.,m=None):
    """un gobelin pris dans une bulle : un anneau brillant devant lui"""
    gobelin(x,z-.03*r,r*.68,y,ko=True); torus((x,y-.25*r,z),r*.95,r*.1,m or clay('#62b8ff','#a8dcff',rough=.2,emit=.2),rot=(90,0,0)); arcband(r*.72,110,168,r*.1,foam(),y=y-r*.8,c=(x,z))
def ange_(x,z,s,y=0.,robe=None,ailes=None,fache=False):
    R=robe or cream(); g0=(x,z)
    for q in(-1,1): aile(q,(x+q*.2*s,z-.02*s),1.05*s,ailes)
    lathe([(.0005,.5),(.2,.44),(.3,.0),(.5,-.62),(.42,-.74),(.0005,-.7)],R,None,seg=28,loc=(x,y-.12,z-.1*s),scale=(s,s*.85,s),wob=.03)
    sph((x,y-.2,z+.52*s),(.31*s,.29*s,.3*s),PEAU(),wob=.02); sph((x,y-.1,z+.64*s),(.33*s,.29*s,.24*s),clay('#e0a040','#f4c060'),wob=.06)
    yeux(x,z+.5*s,.12*s,.075*s,y-.2-.26*s,.5 if fache else 0.,dark() if not fache else None)
    torus((x,y-.12,z+1.05*s),.25*s,.055*s,JAUNE(),rot=(18,-6,0),wob=.02)
def masse_(g,m=None,p=None):
    par(bow([(0,0,-.95),(.012,0,-.4),(0,0,.3)],[.085,.075,.085],wood()),g); par(torus((0,0,.08),.12,.05,gold()),g); par(sph((0,0,-.95),(.12,.11,.1),gold()),g); par(sph((0,0,.45),(.38,.38,.38),m or steel(),wob=.05),g)
    for a in range(0,360,45): x,z=pol(.33,a); par(lathe([(1,0),(.62,.5),(.0005,1)],p or gold(),None,seg=16,loc=(x,0,.45+z),rot=(0,90-a,0),scale=(.11,.11,.25)),g)
def rayons(x,z,r0,r1,m,n=12,y=.4,w=.075):
    for i in range(n): a=i*360/n+8; p,q=pol(r0,a,(x,z)); u,v=pol(r1 if i%2 else r1*.84,a,(x,z)); bow([(p,y,q),(u,y,v)],[w,.01],m)
# ================================================================ SORTS DU GUERRIER
@sort_('bond','#ffb060',1.12)
def _():
    # deux bottes d'acier qui retombent et fendent le sol
    crevasses(); star(0,-.6,.78,ORANGE(),y=.3,n=11,k=.66,th=.1)
    S=steel(); T=dsteel()
    for q in(-1,1):
        g=grp(q*-7,(q*.34,-.15,-.02)); par(bow([(0,0,.62),(0,0,.1),(0,0,-.3)],[.25,.22,.24],S,wob=.02),g); par(sph((0,-.16,-.42),(.29,.4,.2),S,wob=.03),g); par(torus((0,0,.6),.24,.07,gold()),g); par(torus((0,0,.12),.225,.045,T),g); par(box((0,-.12,-.6),(.5,.72,.1),leath(),bevel=.04,sub=1),g)
    for x in(-.78,0,.78): bow([(x,.2,.98),(x*.95,.2,.42)],[.006,.07],cream())
@sort_('harpon','#8fa8ff',1.14)
def _():
    chaine((-.98,-.98),(-.28,-.28),6,dsteel(),steel(),s=1.25); crochet(grp(45,(.18,-.1,.18)),steel(),.5)
    for a in(18,45,72): x,z=pol(1.02,a,(.0,.0)); u,v=pol(1.24,a); bow([(x,.2,z),(u,.2,v)],[.05,.008],zap())
@sort_('represailles','#ffb050')
def _():
    # un bouclier où sont plantées des flèches, qui rend tout
    rayons(0,0,.55,1.02,clay('#ff6a2a','#ffae3a',emit=.25),14,w=.12); puff([(a,b) for a,b in shield_pts(.74,.86)],.24,red(),bevel=.09,wob=.02); puff([(a*.7,b*.7) for a,b in shield_pts(.74,.86)],.2,steel(),loc=(0,-.13,0),bevel=.07); sph((0,-.28,.02),(.2,.15,.2),gold())
    for x,z,r in((-.34,.34,-28),(.36,.12,34),(-.16,-.42,-12)):
        g=grp(r,(x,-.55,z),tilt=-52); par(bow([(0,0,0),(0,0,.62)],[.045,.045],wood()),g)
        for q in(-1,1): par(puff([(0,.36),(q*.15,.44),(q*.15,.66),(0,.6)],.06,cream(),bevel=.02),g)
@sort_('coup_de_grace','#ff5040')
def _():
    # la grande épée qui tombe, avec une entaille rouge
    arcband(.92,60,200,.16,clay('#ff5a3a','#ff8a5a','#ffb08a',emit=.2),y=.35,n=13); bloc(lambda:epee(grp()),loc=(.06,-.1,-.02),s=1.08,rot=152)
    bow([(-.86,.1,-.8),(-.3,.0,-.9),(.4,.0,-.9),(.94,.1,-.76)],[.01,.1,.1,.01],sang())
    for x,z,s in((-.62,-.42,.11),(-.8,-.1,.08),(.78,-.44,.1)): drop(x,z,s,sang())
# ================================================================ CARTES DU GUERRIER
@amel('seisme','#ffa050')
def _():
    crevasses(10,1.0); T=ROCHE(); puff([(-.98,-.72),(-.5,-.62),(-.3,-.2),(0,-.66),(.3,-.1),(.52,-.6),(.98,-.72),(.8,-.9),(-.8,-.9)],.4,T,bevel=.08,wob=.05)
    K=clay('#ff7a1a','#ffc23a',emit=.4); zig([(-.9,-.62),(-.42,-.74),(-.16,-.5),(.2,-.78),(.5,-.52),(.92,-.66)],.06,K,y=-.42)
    s_('bond',loc=(0,-.05,.26),s=.66); etincelles(((-.8,.3,.17),(.82,.34,.15)),zapW())
@amel('double_bond','#ffc060')
def _():
    s_('bond',loc=(-.36,.25,.34),s=.58); s_('bond',loc=(.32,-.3,-.24),s=.68); bow([(-.66,-.1,-.42),(-.5,-.2,-.74),(-.16,-.3,-.8)],[.02,.09,.07],JAUNE()); pointe(-.02,-.78,0,.17,JAUNE(),y=-.3)
@amel('meteore','#ff5a20')
def _():
    for q,l,w,m,y in((0,1.5,.3,fireD(),.4),(.26,1.2,.2,fire(),.3),(-.26,1.2,.2,fire(),.3),(.08,1.1,.15,fireY(),.2)):
        n=(-.6,.8); d=(.55,.84); bow([(-.12+d[0]*l*u+n[0]*q*(1-.4*u),y,-.3+d[1]*l*u+n[1]*q*(1-.4*u)) for u in(0,.35,.7,1)],[w,w,w*.55,.004],m,wob=.05)
    casque(-.14,-.12,.62,-.3,clay('#e06a3a','#ff9a4a','#b83a1a',emit=.15)); flammes(-.9,.9,-.98,.46,6,y=-.5)
@amel('trois_crochets','#8fa8ff')
def _():
    for a,l in((-38,.62),(38,.62),(0,.7)): x,z=pol(1.,90-a); chaine((0,-.95),(x*.3,-.95+z*.72),4,dsteel(),steel(),s=1.); bloc(lambda:crochet(grp(),steel(),.35),loc=(x*.62,-.1,-.42+z*.85),s=l*1.15,rot=a)
    sph((0,-.1,-.92),(.17,.15,.15),gold())
@amel('crochets_barbeles','#ff4050')
def _():
    g=grp(28,(.02,-.1,.0),s=1.08); crochet(g,steel(),.8)
    for q in(-1,1):
        for a,b,c,d in((.48,.2,.82,.34),(.42,-.02,.72,-.1),(.2,.5,.34,.84)): par(bow([(q*a,0,b),(q*c,0,d)],[.075,.008],dsteel()),g)
    for x,z,s in((-.5,-.3,.13),(.74,-.36,.17),(.6,-.76,.1)): drop(x,z,s,sang(),y=-.3)
@amel('grappin','#a0c0ff')
def _():
    for z,l in((.3,.62),(-.02,.8),(-.36,.62)): bow([(-1.0,.3,z-.3),(-1.0+l,.3,z-.08)],[.006,.07],cream())
    casque(-.24,-.26,.72,-.1); chaine((.14,-.02),(.52,.4),3,dsteel(),steel(),y=-.3); bloc(lambda:crochet(grp(),steel(),.35),loc=(.68,-.3,.58),s=.58,rot=45)
@amel('defi','#ff6040')
def _():
    casque(0,-.02,.72,.1); O=clay('#ff4a2a','#ff8a3a',emit=.25)
    for a in(0,180,58,122): x,z=pol(.98,a); u,v=pol(.76,a); bow([(x,-.1,z),(u,-.1,v)],[.07,.07],O); x,z=pol(.66,a); pointe(x,z,a+180,.2,O,y=-.1)
    gobelin(-.72,-.7,.42,-.3); gobelin(.72,-.7,.42,-.3)
@amel('revanche','#ff9040')
def _():
    s_('represailles',loc=(-.1,.15,.12),s=.84); plus(.68,-.62,.42,JAUNE(),-.8)
@amel('sang_pour_sang','#ff4060')
def _():
    puff([(a,b) for a,b in shield_pts(.8,.92)],.24,sang(),bevel=.09,wob=.02); puff([(a*.76,b*.76) for a,b in shield_pts(.8,.92)],.2,dsteel(),loc=(0,-.12,0),bevel=.07); heart(clay('#ff4a5a','#ff8a94','#d02a40',emit=.15),.46,(0,-.36,.0),0,.6)
    plus(.66,.62,.3,clay('#5fe08a','#a0ffbc',emit=.3),-.6)
@amel('sentence','#ff6040')
def _():
    # un sablier d'exécution : le coeur à moitié vide sous l'épée
    heart(clay('#4a1a24','#6a2a34'),.74,(0,.1,-.3),0,.4); G=clay('#e02a3a','#ff5a5a','#b01828',emit=.1); puff([(-.62,-.26),(-.3,-.2),(0,-.28),(.3,-.2),(.62,-.26),(.4,-.62),(0,-.96),(-.4,-.62)],.36,G,loc=(0,-.12,0),bevel=.1); bloc(lambda:epee(grp()),loc=(0,-.45,.42),s=.72,rot=180)
@amel('exemple','#ff7030')
def _():
    boom(0,0,1.,m=(fireD(),fire(),fireY())); gobelin(0,.0,.66,-.35,ko=True)
    for a in(35,145,215,325): x,z=pol(.9,a); pointe(x,z,a,.2,clay('#ff4a2a','#ff8a3a',emit=.2),y=-.3)
@amel('fendoir','#ff8060')
def _():
    A=clay('#ff6a4a','#ff9a6a','#ffc0a0',emit=.25)
    for i,(x,r,w) in enumerate(((.05,.92,.2),(-.3,.7,.13),(-.56,.5,.08))): arcband(r,-72,72,w,A,y=.1*i,c=(x-.1,0))
    bloc(lambda:epee(grp()),loc=(-.34,-.4,-.06),s=.72,rot=70); 
# ================================================================ SORTS DU CLERC
@sort_('surf','#40a0ff')
def _():
    sort('vague',loc=(-.04,.2,-.06),s=.98)
    # la planche : un vitrail en amande, posé sur la crête
    g=grp(62,(.04,-.5,.12),s=.9); par(puff([(0,-.92),(.2,-.6),(.27,0),(.2,.6),(0,.95),(-.2,.6),(-.27,0),(-.2,-.6)],.12,cream(),bevel=.05,wob=.01),g); par(bow([(0,-.09,-.76),(0,-.1,.0),(0,-.09,.78)],[.03,.045,.03],clay('#3f6fc0','#5f8fe0')),g); par(bow([(-.17,-.09,.22),(.17,-.09,.22)],[.045,.045],OR()),g); par(bow([(0,-.12,-.02),(0,-.12,.46)],[.045,.045],OR()),g)
@sort_('bulles','#60b8ff')
def _():
    dedans(-.2,-.16,.7,-.1); bulle_(.6,.5,.36,.05); bulle_(.7,-.6,.24,-.2); bulle_(-.56,.76,.18,.0); bulle_(.14,.84,.12)
@sort_('ange','#ffe080')
def _(): rayons(0,.02,.6,1.0,clay('#ffe9a0','#ffd060',emit=.35),12,y=.6); ange_(0,-.18,.92)
@sort_('arme_benie','#ffd060')
def _():
    Y=clay('#fff0b8','#ffd860',emit=.4); rayons(.22,.32,.35,.98,Y,14,y=.5,w=.13); torus((.22,.45,.32),.62,.05,JAUNE(),rot=(90,0,0)); masse_(grp(32,(-.04,-.05,-.08)),clay('#ffe9a8','#fff6d8','#ffd060',emit=.2),OR())
    for x,z,r in((-.6,.6,.16),(.84,-.36,.14)): spark(x,z,r,zapW())
# ================================================================ CARTES DU CLERC
@amel('grande_houle','#3090ff')
def _():
    sort('vague',loc=(-.3,.35,.22),s=.7); sort('vague',loc=(.08,-.1,-.12),s=.84)
    for q in(-1,1): x=q*.72; bow([(x-q*.34,-.7,-.88),(x,-.7,-.88)],[.06,.06],JAUNE()); pointe(x+q*.1,-.88,0 if q>0 else 180,.17,JAUNE(),y=-.7)
@amel('double_vague','#40b0ff')
def _():
    s_('surf',loc=(-.3,.3,.3),s=.62); s_('surf',loc=(.28,-.3,-.24),s=.72)
@amel('surf_givre','#60d8ff')
def _():
    teint(lambda:s_('surf',loc=(0,0,.02),s=.92),.525,.5,1.25)
    for x,h,r in((-.7,.5,-24),(-.42,.42,-10),(.52,.42,14),(.8,.5,26)): crystal(x,-.95,h,.13,iceW(),rot=r,y=-.6)
@amel('nuee_bulles','#60b8ff')
def _():
    for x,z,r,y in((-.42,.36,.42,.1),(.42,.46,.38,.15),(.06,-.24,.46,-.25),(-.66,-.46,.3,-.05),(.72,-.4,.32,-.05),(.02,.9,.14,0),(-.2,-.88,.15,-.1),(.36,-.86,.12,-.1)): bulle_(x,z,r,y)
@amel('bulles_fragiles','#70c0ff')
def _():
    E=clay('#8ed2ff','#d0efff',rough=.2,emit=.2)
    for i in range(8): a=i*45+10; arcband(.6,a,a+27,.075,E,y=-.1); x,z=pol(.76,a+12); u,v=pol(1.02,a+12); bow([(x,-.1,z),(u,-.1,v)],[.06,.01],E)
    gobelin(0,0,.46,.0,ko=True); dedans(-.72,.66,.27,-.3); dedans(.74,-.64,.29,-.3); drop(.78,.64,.09,water()); drop(-.76,-.62,.09,water())
@amel('bulles_lumiere','#ffd870')
def _():
    G=lambda:clay('#ffe08a','#fff2c0','#ffc84a',rough=.25,emit=.25)
    bulle_(-.16,-.08,.66,.05,G()); heart(clay('#ff6f86','#ff9aa8','#e84a68',emit=.12),.34,(-.16,-.66,-.1),0,.5); bulle_(.64,.58,.28,.0,G()); bulle_(.7,-.6,.2,-.1,G()); bulle_(-.7,.76,.15,0,G())
@amel('ange_jumeau','#ffe080')
def _(): ange_(-.36,.14,.6,.25); ange_(.36,-.3,.68,-.35)
@amel('bonne_nouvelle','#60e0c8')
def _():
    ange_(0,.12,.76,.2); T2=clay('#7ff0dc','#4fe0c8','#c8fff4',emit=.14)
    puff([(a*.52,b*.52) for a,b in shield_pts(.8,.95)],.18,SARCELLE(),loc=(0,-.55,-.44),bevel=.06); puff([(a*.32,b*.32) for a,b in shield_pts(.8,.95)],.13,T2,loc=(0,-.68,-.44),bevel=.04)
@amel('ange_vengeur','#ff7040')
def _():
    rayons(0,.0,.6,1.02,clay('#ff6a2a','#ffae3a',emit=.3),12,y=.6); ange_(0,-.18,.88,0.,clay('#c8281f','#e85a3a'),clay('#ffb060','#ffe0a0',emit=.15),True); bloc(lambda:epee(grp(),fireY()),loc=(.5,-.7,-.28),s=.5,rot=24)
@amel('lumiere_vive','#ffe080')
def _():
    boom(0,.02,1.0,m=(OR(),JAUNE(),clay('#fff6d8','#ffe9a0',emit=.6))); masse_(grp(28,(-.02,-.45,-.1),s=.8),clay('#ffe9a8','#fff6d8','#ffd060',emit=.2),OR())
@amel('ferveur','#ffb040')
def _():
    ronde(.84,110,400,.09,JAUNE(),y=.2)
    for x,z,h,w,m,y in((0,-.62,1.34,.42,OR(),.0),(0,-.6,.92,.27,JAUNE(),-.3),(0,-.58,.52,.15,clay('#fff6d8','#ffe9a0',emit=.6),-.5)): flame(x,z,h,w,m,y=y)
    sph((0,.0,-.6),(.42,.34,.26),OR(),wob=.03); sph((0,-.3,-.6),(.27,.16,.18),JAUNE())
@amel('arme_orage','#ffe040')
def _():
    for a in(20,100,170,250,310): x,z=pol(.68,a,(.1,.12)); bolt(zap(),th=.2,loc=(x,.3,z),rot=(0,90-a,0),scale=.34)
    masse_(grp(30,(-.04,-.1,-.1),s=.88),clay('#5a4ab0','#7a68d8','#403088',rough=.4,metal=.15),zap()); etincelles(((-.62,.44,.16),(.84,-.44,.14)),zapW(),y=-.6)
@sort_('hasard','#ffc060')
def _():
    # un dé d'argile et son point d'interrogation
    g=grp(-14,(0,0,-.02),tilt=0,yaw=-18); par(box((0,0,0),(1.24,1.0,1.24),cream(),bevel=.2,wob=.04,sub=2),g)
    par(bow([(-.26,-.56,.24),(-.18,-.6,.44),(.04,-.6,.5),(.26,-.6,.36),(.22,-.6,.14),(.02,-.6,-.02),(.0,-.58,-.18)],[.09,.1,.1,.1,.1,.1,.09],red()),g); par(sph((0,-.58,-.42),(.12,.09,.12),red()),g)
    etincelles(((-.86,.62,.17),(.86,.56,.14),(.84,-.66,.12)),zapW())
if __name__=='__main__': rendre()
