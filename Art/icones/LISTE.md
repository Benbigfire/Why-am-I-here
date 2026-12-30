# Icônes

Images en pâte à modeler, PNG transparents. `icones.json` contient la même liste pour le code.

Refaire une image : `pip install bpy pillow`, puis `python source/icones.py boule_feu` ou `python source/portraits.py T_Portrait_mage`. Les huit sorts ajoutés au guerrier et au clerc, leurs cartes et le sort au hasard : `python source/renforts.py bond`. Le pistolero : `python source/western.py dynamite`.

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
| Endormi | `Asleep` | `#A8A8FF` | `effets/T_Effet_Asleep.png` |
| Soûl | `Drunk` | `#F2C14A` | `effets/T_Effet_Drunk.png` |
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
| Bond écrasant | guerrier | Push | `sorts/T_Sort_bond.png` |
| Harpon | guerrier | Stunned | `sorts/T_Sort_harpon.png` |
| Représailles | guerrier | Shielded | `sorts/T_Sort_represailles.png` |
| Coup de grâce | guerrier | - | `sorts/T_Sort_coup_de_grace.png` |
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
| Surf | clerc | Wet, Heal | `sorts/T_Sort_surf.png` |
| Bulles | clerc | Wet, Stunned | `sorts/T_Sort_bulles.png` |
| Ange gardien | clerc | Heal | `sorts/T_Sort_ange.png` |
| Arme bénie | clerc | Haste, Heal | `sorts/T_Sort_arme_benie.png` |
| Vin de messe | clerc | Drunk, Heal | `sorts/T_Sort_vin_messe.png` |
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
| Danse macabre | musicien | Dancing | `sorts/T_Sort_danse_macabre.png` |
| Écho | musicien | - | `sorts/T_Sort_echo.png` |
| Berceuse | musicien | Asleep | `sorts/T_Sort_berceuse.png` |
| Boléro | musicien | Push | `sorts/T_Sort_bolero.png` |
| Revolver | pistolero | - | `sorts/T_Sort_revolver.png` |
| Tromblon | pistolero | Push | `sorts/T_Sort_tromblon.png` |
| Deux revolvers | pistolero | - | `sorts/T_Sort_akimbo.png` |
| Dynamite | pistolero | - | `sorts/T_Sort_dynamite.png` |
| Vide-barillet | pistolero | - | `sorts/T_Sort_barillet.png` |
| Lasso | pistolero | Stunned | `sorts/T_Sort_lasso.png` |
| Coup de recul | pistolero | Push | `sorts/T_Sort_recul.png` |
| Balle folle | pistolero | - | `sorts/T_Sort_ricochet.png` |
| Midi pile | pistolero | - | `sorts/T_Sort_midi_pile.png` |
| Rayon de vie | necromancien | Heal | `sorts/T_Sort_drain.png` |
| Levée des morts | necromancien | - | `sorts/T_Sort_relever.png` |
| Lance de sang | necromancien | Bleeding, Heal | `sorts/T_Sort_lance_sang.png` |
| Mare de sang | necromancien | Heal | `sorts/T_Sort_mare_sang.png` |
| Sacrifice | necromancien | - | `sorts/T_Sort_sacrifice.png` |
| Le livre croque | necromancien | Heal | `sorts/T_Sort_morsure.png` |
| Vol sur le livre | necromancien | Heal | `sorts/T_Sort_vol_livre.png` |
| Festin des titans | necromancien | Heal | `sorts/T_Sort_festin.png` |
| Ordre aux serviteurs (LT) | necromancien | - | `sorts/T_Sort_commander.png` |
| Appel des Profondeurs | relique | Wet, Stunned | `sorts/T_Sort_tentacules.png` |
| Souffle de Vorgath | relique | Burning | `sorts/T_Sort_souffle.png` |
| Glas de givre | relique | Chilled | `sorts/T_Sort_glas.png` |
| Orbe du tonnerre | relique | Shocked | `sorts/T_Sort_tonnerre.png` |
| Coup de bouteille | bagarre | Stunned | `sorts/T_Sort_coup_bouteille.png` |
| Coup de chope | bagarre | Drunk | `sorts/T_Sort_coup_verre.png` |
| Coup de baguette | bagarre | Push | `sorts/T_Sort_coup_baguette.png` |
| Coup de boule | bagarre | - | `sorts/T_Sort_coup_boule.png` |
| Un sort au hasard (départ) | toutes | - | `sorts/T_Sort_hasard.png` |

## Améliorations et variantes

Une image par choix d’`ArcUpgrades.cpp`. Refaire : `python source/ameliorations.py echo_givre`.

| Sort | Images |
|---|---|
| Charge | `ameliorations/T_Amel_belier.png`, `ameliorations/T_Amel_elan.png`, `ameliorations/T_Amel_charge_ardente.png` |
| Tourbillon | `ameliorations/T_Amel_tempete_lames.png`, `ameliorations/T_Amel_lames_folles.png`, `ameliorations/T_Amel_cyclone.png` |
| Marteau lancé | `ameliorations/T_Amel_ricochet.png`, `ameliorations/T_Amel_retour.png`, `ameliorations/T_Amel_marteau_foudre.png` |
| Cri de guerre | `ameliorations/T_Amel_ralliement.png`, `ameliorations/T_Amel_soif_sang.png`, `ameliorations/T_Amel_cri_givre.png` |
| Bond écrasant | `ameliorations/T_Amel_seisme.png`, `ameliorations/T_Amel_double_bond.png`, `ameliorations/T_Amel_meteore.png` |
| Harpon | `ameliorations/T_Amel_trois_crochets.png`, `ameliorations/T_Amel_crochets_barbeles.png`, `ameliorations/T_Amel_grappin.png` |
| Représailles | `ameliorations/T_Amel_defi.png`, `ameliorations/T_Amel_revanche.png`, `ameliorations/T_Amel_sang_pour_sang.png` |
| Coup de grâce | `ameliorations/T_Amel_sentence.png`, `ameliorations/T_Amel_exemple.png`, `ameliorations/T_Amel_fendoir.png` |
| Éclair en chaîne | `ameliorations/T_Amel_arc_fourchu.png`, `ameliorations/T_Amel_surcharge.png`, `ameliorations/T_Amel_arc_givre.png` |
| Nuage d'orage | `ameliorations/T_Amel_deluge.png`, `ameliorations/T_Amel_nuage_chasseur.png`, `ameliorations/T_Amel_nuage_fidele.png` |
| Boule de feu | `ameliorations/T_Amel_sol_ardent.png`, `ameliorations/T_Amel_eclats_feu.png`, `ameliorations/T_Amel_soleil_lent.png` |
| Pas de foudre | `ameliorations/T_Amel_sillage.png`, `ameliorations/T_Amel_double_pas.png`, `ameliorations/T_Amel_pas_braise.png` |
| Vague | `ameliorations/T_Amel_raz_maree.png`, `ameliorations/T_Amel_ressac.png`, `ameliorations/T_Amel_vague_lumiere.png` |
| Prière de soin | `ameliorations/T_Amel_purification.png`, `ameliorations/T_Amel_armure_foi.png`, `ameliorations/T_Amel_resurrection.png`, `ameliorations/T_Amel_priere_vengeresse.png` |
| Marteau sacré | `ameliorations/T_Amel_trio_sacre.png`, `ameliorations/T_Amel_jugement.png`, `ameliorations/T_Amel_orbite.png` |
| Sanctuaire | `ameliorations/T_Amel_sanctuaire_errant.png`, `ameliorations/T_Amel_dernier_jugement.png`, `ameliorations/T_Amel_bastion.png` |
| Surf | `ameliorations/T_Amel_grande_houle.png`, `ameliorations/T_Amel_double_vague.png`, `ameliorations/T_Amel_surf_givre.png` |
| Bulles | `ameliorations/T_Amel_nuee_bulles.png`, `ameliorations/T_Amel_bulles_fragiles.png`, `ameliorations/T_Amel_bulles_lumiere.png` |
| Ange gardien | `ameliorations/T_Amel_ange_jumeau.png`, `ameliorations/T_Amel_bonne_nouvelle.png`, `ameliorations/T_Amel_ange_vengeur.png` |
| Arme bénie | `ameliorations/T_Amel_lumiere_vive.png`, `ameliorations/T_Amel_ferveur.png`, `ameliorations/T_Amel_arme_orage.png` |
| Vin de messe | `ameliorations/T_Amel_pas_titubant.png`, `ameliorations/T_Amel_encore_un_verre.png`, `ameliorations/T_Amel_cracheur_feu.png` |
| Flèche de givre | `ameliorations/T_Amel_salve_givre.png`, `ameliorations/T_Amel_echo_givre.png`, `ameliorations/T_Amel_trait_orage.png` |
| Flèche explosive | `ameliorations/T_Amel_grappe.png`, `ameliorations/T_Amel_napalm.png`, `ameliorations/T_Amel_aspirante.png` |
| Flèche d'huile | `ameliorations/T_Amel_trois_nappes.png`, `ameliorations/T_Amel_incendiaire.png`, `ameliorations/T_Amel_venin.png` |
| Pluie de flèches | `ameliorations/T_Amel_averse_errante.png`, `ameliorations/T_Amel_pluie_chasse.png`, `ameliorations/T_Amel_pluie_feu.png` |
| Danse endiablée | `ameliorations/T_Amel_bis.png`, `ameliorations/T_Amel_danse_errante.png`, `ameliorations/T_Amel_chenille.png` |
| Piñata | `ameliorations/T_Amel_bonbons.png`, `ameliorations/T_Amel_deux_pinatas.png`, `ameliorations/T_Amel_pinata_piment.png` |
| Grito | `ameliorations/T_Amel_courage.png`, `ameliorations/T_Amel_echo_montagne.png`, `ameliorations/T_Amel_a_tue_tete.png` |
| Fiesta | `ameliorations/T_Amel_buffet.png`, `ameliorations/T_Amel_fanfare.png`, `ameliorations/T_Amel_piste_folle.png` |
| Danse macabre | `ameliorations/T_Amel_cortege.png`, `ameliorations/T_Amel_chant_coq.png`, `ameliorations/T_Amel_bal_vampires.png` |
| Écho | `ameliorations/T_Amel_oreille_fine.png`, `ameliorations/T_Amel_double_reponse.png`, `ameliorations/T_Amel_a_toi.png` |
| Berceuse | `ameliorations/T_Amel_sommeil_plomb.png`, `ameliorations/T_Amel_doux_reves.png`, `ameliorations/T_Amel_cauchemar.png` |
| Boléro | `ameliorations/T_Amel_reprise.png`, `ameliorations/T_Amel_coup_final.png`, `ameliorations/T_Amel_bolero_ardent.png` |
| Revolver | `ameliorations/T_Amel_gros_barillet.png`, `ameliorations/T_Amel_triple_canon.png`, `ameliorations/T_Amel_akimbo.png` |
| Dynamite | `ameliorations/T_Amel_eclats.png`, `ameliorations/T_Amel_collante.png`, `ameliorations/T_Amel_detonateur.png`, `ameliorations/T_Amel_dynamite_ardente.png` |
| Vide-barillet | `ameliorations/T_Amel_dix_coups.png`, `ameliorations/T_Amel_balles_percantes.png`, `ameliorations/T_Amel_balles_ardentes.png` |
| Lasso | `ameliorations/T_Amel_grand_lasso.png`, `ameliorations/T_Amel_noeud_serre.png`, `ameliorations/T_Amel_rodeo.png` |
| Coup de recul | `ameliorations/T_Amel_double_canon.png`, `ameliorations/T_Amel_recul_charge.png`, `ameliorations/T_Amel_tir_au_sol.png` |
| Balle folle | `ameliorations/T_Amel_billard.png`, `ameliorations/T_Amel_encore_une.png`, `ameliorations/T_Amel_balle_givre.png` |
| Midi pile | `ameliorations/T_Amel_deuxieme_coup.png`, `ameliorations/T_Amel_pas_de_quartier.png`, `ameliorations/T_Amel_duel.png` |
| Levée des morts | `ameliorations/T_Amel_legion.png`, `ameliorations/T_Amel_heros_dechu.png`, `ameliorations/T_Amel_archers_os.png` |
| Lance de sang | `ameliorations/T_Amel_trident_sang.png`, `ameliorations/T_Amel_soif_sans_fin.png`, `ameliorations/T_Amel_lance_os.png` |
| Mare de sang | `ameliorations/T_Amel_mare_fidele.png`, `ameliorations/T_Amel_geyser_sang.png`, `ameliorations/T_Amel_mare_peste.png` |
| Sacrifice | `ameliorations/T_Amel_eclats_os.png`, `ameliorations/T_Amel_retour_tombe.png`, `ameliorations/T_Amel_offrande.png` |
| Le livre croque | `ameliorations/T_Amel_triple_croc.png`, `ameliorations/T_Amel_glouton.png`, `ameliorations/T_Amel_livre_fugueur.png` |
| Vol sur le livre | `ameliorations/T_Amel_vol_long.png`, `ameliorations/T_Amel_pique.png`, `ameliorations/T_Amel_vol_peste.png` |
| Festin des titans | `ameliorations/T_Amel_grand_appetit.png`, `ameliorations/T_Amel_longue_digestion.png`, `ameliorations/T_Amel_titan_matriarche.png`, `ameliorations/T_Amel_titan_micacael.png`, `ameliorations/T_Amel_titan_forge.png`, `ameliorations/T_Amel_titan_conservateur.png`, `ameliorations/T_Amel_titan_vorgath.png` |
| Glas de givre | `ameliorations/T_Amel_double_glas.png` |
| Orbe du tonnerre | `ameliorations/T_Amel_double_tonnerre.png` |

## Bonus

- Vigueur : `bonus/T_Bonus_vigueur.png` (`#F0484A`)
- Vivacité : `bonus/T_Bonus_vivacite.png` (`#6FD8FF`)
- Puissance : `bonus/T_Bonus_puissance.png` (`#FF8A3A`)
- Célérité : `bonus/T_Bonus_celerite.png` (`#7FE0A8`)

## Portraits

`portraits/T_Portrait_<classe>.png`, plus `_touche`, `_content` et `_mort`. Le bas est découpé pour un hexagone pointe en haut, centré dans l’image, de rayon 0,364 fois sa largeur. Le chapeau et le plumet débordent en haut.
