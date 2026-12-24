"""Vérifie que chaque amélioration de sort a sa parure et que chaque arme a ses 5 éléments. Usage : python3 verif_parures.py"""
import json,os,re,sys
ICI=os.path.dirname(os.path.abspath(__file__)); SRC=os.path.join(ICI,'..','..','Source','Arcanes'); lire=lambda f:open(os.path.join(SRC,f),encoding='utf-8').read()
T=lire('ArcUpgrades.cpp'); M={e['fichier']:e for e in json.load(open(os.path.join(ICI,'..','manifest.json'),encoding='utf-8'))['fichiers']}
classes=re.findall(r'ClassId == TEXT\("(\w+)"\)\) ArcUpgradeTable::(Add\w+)\(O\)',T); assert classes
def ameliorations(fonction):
    corps=re.search(r'void '+fonction+r'\(TArray<FArcUpgradeDef>& O\)\s*\{(.*?)\n\t\}\n',T,re.S).group(1)
    return re.findall(r'(?:Better|Variant)\(TEXT\("(\w+)"\), TEXT\("(\w+)"\)',corps)
famille=lambda n:re.sub(r'_\d$','',n); fautes=0; total=set(); pivots=lire('ArcModelData.inl'); bouge=set(re.findall(r'\{ TEXT\("(\w+)"\), -?\d',lire('ArcParures.cpp')))
for classe,fonction in classes:
    e=M.get(f'parures/parures_{classe}.glb'); A=ameliorations(fonction)+ameliorations('AddCommon'); total|={i for _,i in A}
    if not e: print(classe,': aucune parure'); fautes+=1; continue
    P=[o['nom'] for o in e['objets']]; F={famille(n) for n in P}
    manque=[i for _,i in A if i not in F]+[a for a in('arme_feu','arme_froid','arme_foudre','arme_eau','arme_poison') if a not in P]
    trop=F-{i for _,i in A}-{s for s,_ in A}-{n for n in F if n.startswith('arme_')}; perdu=[n for n in P if f'TEXT("parures_{classe}"), TEXT("{n}")' not in pivots]
    bouge-=F; fautes+=len(manque)+len(trop)+len(perdu)
    print(f'{classe} : {len(A)} améliorations, {len(P)} morceaux, {max(o["triangles"] for o in e["objets"])} triangles au plus ; manque {manque}, inconnu {sorted(trop)}, hors de ArcModelData.inl {perdu}')
# tenues : un maillage par morceau, sort et palier, pour chaque sort de la classe qui a des améliorations
PAL=int(re.search(r'TenueMaxTier = (\d+)',lire('ArcParures.cpp')).group(1))
for classe,fonction in classes:
    e=M.get(f'parures/tenues_{classe}.glb')
    if not e: continue
    P={o['nom'] for o in e['objets']}; mo={n.split('_')[0] for n in P}; S={s for s,_ in ameliorations(fonction)}; att={f'{m}_{s}_{k}' for m in mo for s in S for k in range(1,PAL+1)}
    fautes+=len(att^P); print(f'{classe} : tenues de {len(S)} sorts, {len(P)} maillages ; manque {sorted(att-P)}, en trop {sorted(P-att)}')
if bouge: print('mouvement sans pièce :',sorted(bouge)); fautes+=1
print(len(total),'améliorations en tout,',fautes,'faute(s)'); sys.exit(fautes>0)
