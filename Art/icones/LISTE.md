# Icônes

Images en pâte à modeler, PNG transparents. `icones.json` contient la même liste pour le code.

Refaire une image : `pip install bpy pillow`, puis `python source/icones.py boule_feu` ou `python source/portraits.py T_Portrait_mage`.

## Effets

| Effet | Code | Couleur | Fichier |
|---|---|---|---|
| Mouillé | `Wet` | `#4DA8FF` | `effets/T_Effet_Wet.png` |
| En feu | `Burning` | `#FF6A1F` | `effets/T_Effet_Burning.png` |
| Refroidi | `Chilled` | `#74DDF7` | `effets/T_Effet_Chilled.png` |
| Gelé | `Frozen` | `#D2F5FF` | `effets/T_Effet_Frozen.png` |
| Électrifié | `Shocked` | `#FFDC26` | `effets/T_Effet_Shocked.png` |
| Étourdi | `Stunned` | `#C79BFF` | `effets/T_Effet_Stunned.png` |
| Huilé | `Oiled` | `#C98A3F` | `effets/T_Effet_Oiled.png` |
| Empoisonné | `Poisoned` | `#A0E02A` | `effets/T_Effet_Poisoned.png` |
| Saignement | `Bleeding` | `#F0344F` | `effets/T_Effet_Bleeding.png` |
| Marqué | `Marked` | `#FFAE2B` | `effets/T_Effet_Marked.png` |
| Ralenti | `Slowed` | `#A9B2D0` | `effets/T_Effet_Slowed.png` |
| Coule | `Drowning` | `#6F88FF` | `effets/T_Effet_Drowning.png` |
| Bouclier | `Shielded` | `#35D0B8` | `effets/T_Effet_Shielded.png` |
| Frénésie | `Frenzy` | `#FF4C93` | `effets/T_Effet_Frenzy.png` |
| Rythme | `Haste` | `#FFE9A8` | `effets/T_Effet_Haste.png` |
| Danse | `Dancing` | `#FF9AE0` | `effets/T_Effet_Dancing.png` |
| Soin | `Heal` | `#4FD983` | `effets/T_Effet_Heal.png` |
| Recul | `Push` | `#F0DFC0` | `effets/T_Effet_Push.png` |

`Heal` et `Push` ne sont pas dans `EArcStatus`.

## Sorts et attaques de base

| Sort | Classe | Effets à montrer | Fichier |
|---|---|---|---|
| Taille | guerrier | - | `sorts/T_Sort_taille.png` |
| Charge | guerrier | Stunned | `sorts/T_Sort_charge.png` |
| Tourbillon | guerrier | Bleeding | `sorts/T_Sort_tourbillon.png` |
| Marteau lancé | guerrier | Stunned | `sorts/T_Sort_marteau.png` |
| Cri de guerre | guerrier | Stunned, Frenzy | `sorts/T_Sort_cri.png` |
| Trait arcanique | mage | - | `sorts/T_Sort_trait.png` |
| Éclair en chaîne | mage | Shocked | `sorts/T_Sort_chaine.png` |
| Nuage d'orage | mage | Wet, Shocked | `sorts/T_Sort_orage.png` |
| Boule de feu | mage | Burning | `sorts/T_Sort_boule_feu.png` |
| Pas de foudre | mage | Shocked, Stunned | `sorts/T_Sort_pas_foudre.png` |
| Masse bénie | clerc | Heal | `sorts/T_Sort_masse.png` |
| Vague | clerc | Wet, Push | `sorts/T_Sort_vague.png` |
| Prière de soin | clerc | Heal | `sorts/T_Sort_priere.png` |
| Marteau sacré | clerc | Stunned, Marked | `sorts/T_Sort_marteau_sacre.png` |
| Sanctuaire | clerc | Heal | `sorts/T_Sort_sanctuaire.png` |
| Tir | archer | - | `sorts/T_Sort_tir.png` |
| Flèche de givre | archer | Chilled, Frozen | `sorts/T_Sort_givre.png` |
| Flèche explosive | archer | Burning | `sorts/T_Sort_explosive.png` |
| Flèche d'huile | archer | Oiled | `sorts/T_Sort_huile.png` |
| Pluie de flèches | archer | - | `sorts/T_Sort_pluie.png` |
| Accord entraînant | musicien | Haste | `sorts/T_Sort_accord.png` |
| Notes piquantes | musicien | - | `sorts/T_Sort_notes.png` |
| Danse endiablée | musicien | Dancing | `sorts/T_Sort_danse.png` |
| Piñata | musicien | Heal | `sorts/T_Sort_pinata.png` |
| Grito | musicien | Marked, Push | `sorts/T_Sort_grito.png` |
| Fiesta | musicien | Frenzy, Haste | `sorts/T_Sort_fiesta.png` |
| Appel des Profondeurs | relique | Wet, Stunned | `sorts/T_Sort_tentacules.png` |
| Souffle de Vorgath | relique | Burning | `sorts/T_Sort_souffle.png` |
| Glas de givre | relique | Chilled | `sorts/T_Sort_glas.png` |
| Orbe du tonnerre | relique | Shocked | `sorts/T_Sort_tonnerre.png` |

## Bonus

- Vigueur : `bonus/T_Bonus_vigueur.png` (`#F0484A`)
- Vivacité : `bonus/T_Bonus_vivacite.png` (`#6FD8FF`)
- Puissance : `bonus/T_Bonus_puissance.png` (`#FF8A3A`)
- Célérité : `bonus/T_Bonus_celerite.png` (`#7FE0A8`)

## Portraits

`portraits/T_Portrait_<classe>.png`, plus `_touche`, `_content` et `_mort`. Le bas est découpé pour un hexagone pointe en haut, centré dans l’image, de rayon 0,364 fois sa largeur. Le chapeau et le plumet débordent en haut.
