"""Écrit icones.json et LISTE.md : id du code -> fichier et couleur."""
import json,os
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..')
EFF=[('Wet','Mouillé','#4DA8FF'),('Burning','En feu','#FF6A1F'),('Chilled','Refroidi','#74DDF7'),('Frozen','Gelé','#D2F5FF'),('Shocked','Électrifié','#FFDC26'),('Stunned','Étourdi','#C79BFF'),('Oiled','Huilé','#C98A3F'),('Poisoned','Empoisonné','#A0E02A'),('Bleeding','Saignement','#F0344F'),('Marked','Marqué','#FFAE2B'),('Slowed','Ralenti','#A9B2D0'),('Drowning','Coule','#6F88FF'),('Shielded','Bouclier','#35D0B8'),('Frenzy','Frénésie','#FF4C93'),('Heal','Soin','#4FD983'),('Push','Recul','#F0DFC0')]
S=[('taille','guerrier','Taille',0,[],[]),('charge','guerrier','Charge',1,['Stunned'],['belier']),('tourbillon','guerrier','Tourbillon',2,['Bleeding'],['tempete_lames']),('marteau','guerrier','Marteau lancé',3,['Stunned'],['marteau_foudre']),('cri','guerrier','Cri de guerre',4,['Stunned','Frenzy'],[]),
('trait','mage','Trait arcanique',0,[],[]),('chaine','mage','Éclair en chaîne',1,['Shocked'],['arc_continu']),('orage','mage',"Nuage d'orage",2,['Wet','Shocked'],['deluge']),('boule_feu','mage','Boule de feu',3,['Burning'],['sol_ardent']),('pas_foudre','mage','Pas de foudre',4,['Shocked','Stunned'],[]),
('masse','clerc','Masse bénie',0,['Heal'],[]),('vague','clerc','Vague',1,['Wet','Push'],['raz_maree']),('priere','clerc','Prière de soin',2,['Heal'],['purification']),('marteau_sacre','clerc','Marteau sacré',3,['Stunned','Marked'],['marteau_percant']),('sanctuaire','clerc','Sanctuaire',4,['Heal'],[]),
('tir','archer','Tir',0,[],[]),('givre','archer','Flèche de givre',1,['Chilled','Frozen'],['salve_givre']),('explosive','archer','Flèche explosive',2,['Burning'],['napalm']),('huile','archer',"Flèche d'huile",3,['Oiled'],['incendiaire']),('pluie','archer','Pluie de flèches',4,[],[]),
('tentacules','relique','Appel des Profondeurs',5,['Wet','Stunned'],[]),('souffle','relique','Souffle de Vorgath',5,['Burning'],[]),('glas','relique','Glas de givre',5,['Chilled'],[]),('tonnerre','relique','Orbe du tonnerre',5,['Shocked'],[])]
B=[('vigueur','Vigueur','#F0484A'),('vivacite','Vivacité','#6FD8FF'),('puissance','Puissance','#FF8A3A'),('celerite','Célérité','#7FE0A8')]
C={'guerrier':'#D8443A','mage':'#9B6BFF','clerc':'#5F8FD0','archer':'#8FD04A'}
ELE={'Fire':'Burning','Cold':'Chilled','Lightning':'Shocked','Water':'Wet','Oil':'Oiled','Poison':'Poisoned'}
J={'note':"Couleurs sRGB pour l'interface seulement : Arc::ElementColor et Arc::StatusColor ne changent pas.",
'effets':{i:{'nom':n,'couleur':c,'fichier':f'effets/T_Effet_{i}.png'} for i,n,c in EFF},'elements':ELE,
'sorts':{i:{'nom':n,'classe':k,'emplacement':e,'effets':f,'fichier':f'sorts/T_Sort_{i}.png'} for i,k,n,e,f,u in S},
'ameliorations':{**{u:{'sort':i,'fichier':f'sorts/T_Sort_{i}.png'} for i,k,n,e,f,us in S for u in us},**{i:{'nom':n,'couleur':c,'fichier':f'bonus/T_Bonus_{i}.png'} for i,n,c in B}},
'portraits':{h:{'couleur':c,**{x or 'neutre':f'portraits/T_Portrait_{h}{"_"+x if x else ""}.png' for x in('','touche','content','mort')}} for h,c in C.items()},
'geometrie':{'portrait_hexagone':{'rayon':.80/2.2,'centre':[.5,.5],'pointe':'en haut'}}}
def fichiers(o):
    if isinstance(o,dict):
        for v in o.values(): yield from fichiers(v)
    elif isinstance(o,str) and o.endswith('.png'): yield o
if __name__=='__main__':
    json.dump(J,open(f'{R}/icones.json','w'),ensure_ascii=False,indent=1)
    L=['# Icônes','','Images en pâte à modeler, PNG transparents. `icones.json` contient la même liste pour le code.','','Refaire une image : `pip install bpy pillow`, puis `python source/icones.py boule_feu` ou `python source/portraits.py T_Portrait_mage`.','','## Effets','','| Effet | Code | Couleur | Fichier |','|---|---|---|---|']
    L+=[f'| {n} | `{i}` | `{c}` | `effets/T_Effet_{i}.png` |' for i,n,c in EFF]+['','`Heal` et `Push` ne sont pas dans `EArcStatus`.','','## Sorts et attaques de base','','| Sort | Classe | Effets à montrer | Fichier |','|---|---|---|---|']
    L+=[f"| {n} | {k} | {', '.join(f) or '-'} | `sorts/T_Sort_{i}.png` |" for i,k,n,e,f,u in S]+['','## Bonus','']+[f'- {n} : `bonus/T_Bonus_{i}.png` (`{c}`)' for i,n,c in B]
    L+=['','## Portraits','','`portraits/T_Portrait_<classe>.png`, plus `_touche`, `_content` et `_mort`. Le bas est découpé pour un hexagone pointe en haut, centré dans l’image, de rayon 0,364 fois sa largeur. Le chapeau et le plumet débordent en haut.']
    open(f'{R}/LISTE.md','w').write('\n'.join(L)+'\n')
    m=[f for f in set(fichiers(J)) if not os.path.exists(f'{R}/{f}')]; print(len(set(fichiers(J))),'fichiers listés, manquants :',m)
