// Combats lisibles à plusieurs : tous les réglages au même endroit.
//   - les sorts des héros partent moins souvent et sont plus petits (appliqué à la fin de ArcData::BuildKit, donc aussi aux améliorations et aux sorts à venir) ;
//   - nos attaques ne dessinent rien au sol : elles se voient sur le héros et sur l'ennemi touché ;
//   - tout ce qui vient d'un ennemi porte une seule couleur, Danger, et une seule forme hérissée ;
//   - plus il y a de joueurs, moins chaque effet et chaque texte prend de place.
#pragma once

#include "ArcAbilities.h"
#include "ArcJeuCore.h"

namespace ArcLisible
{
	constexpr float SpellRate = 0.35f;   // demande de Benjamin (24 décembre) : nos sorts partent 65 % moins souvent, donc une recharge 2,9 fois plus longue
	constexpr float SpellSize = 0.5f;   // taille de nos projectiles : la moitié (100, 65, 50 et 35 % comparés en images ; à 35 % les flèches se perdent quand la caméra recule)
	constexpr float AreaRadius = 0.6f;   // rayon des sorts de zone : 64 % de surface en moins
	constexpr float SkyRadius = 0.75f;   // orage et pluie de flèches : plus larges, leur zone se lit par ce qui tombe (Benjamin, 24 décembre)
	constexpr float MinHitRadius = 22.f; // un petit tir touche quand même facilement

	/** Couleur de tout ce qui vient d'un ennemi. Aucun sort de héros ne l'utilise. Le joueur peut la changer (Options, Confort) : ne pas la garder en copie. */
	inline FLinearColor Danger(1.f, 0.02f, 0.3f);

	/** Rayon réduit, sans descendre sous Least ni dépasser la valeur d'origine. */
	inline float Area(float R, float Least = 0.f, float Part = AreaRadius) { return R <= 0.f ? R : FMath::Min(R, FMath::Max(R * Part, Least)); }

	/** Rend un sort de héros lisible. À appeler une seule fois, une fois toutes les améliorations appliquées. */
	inline void Calm(FArcAbility& A, bool bBasicAttack)
	{
		if (!A.IsValid()) return;
		if (!bBasicAttack) A.Cooldown *= ArcJeu::SpellCooldown / SpellRate; // l'attaque de base garde sa cadence : sans elle, on ne ferait qu'attendre
		if (A.Form == EArcForm::Projectile)
		{
			A.Size *= SpellSize;
			A.ExplodeRadius = Area(A.ExplodeRadius, 220.f);
		}
		// soins, accords et relève : leur rayon dit seulement qui est assez près, rien n'est dessiné
		else if (A.Form == EArcForm::Nova || A.Form == EArcForm::Leap || A.Form == EArcForm::Stance || A.Form == EArcForm::Decoy) A.Radius = Area(A.Radius, 300.f); // au moins l'allonge d'une épée
		else if (A.Form == EArcForm::Zone && (A.ZoneKind == EArcZoneKind::StormCloud || A.ZoneKind == EArcZoneKind::ArrowRain)) A.Radius = Area(A.Radius, 220.f, SkyRadius);
		else if (A.Form == EArcForm::Zone || A.Form == EArcForm::Blink || A.Form == EArcForm::Sacrifice || A.Form == EArcForm::Bomb) A.Radius = Area(A.Radius, 220.f);
		else if (A.Form == EArcForm::Cone) A.Range = Area(A.Range, 440.f);

		A.LeaveRadius = Area(A.LeaveRadius, 120.f);
		A.Perk.PulseRadius = Area(A.Perk.PulseRadius, 160.f);
		A.Perk.KillBlastRadius = Area(A.Perk.KillBlastRadius, 200.f);
		A.Perk.EndBlastRadius = Area(A.Perk.EndBlastRadius, 260.f);
	}
}
