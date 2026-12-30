#include "ArcVoix.h"
#include "ArcAbilities.h"
#include "ArcBandits.h"
#include "ArcHero.h"
#include "ArcMicacael.h"
#include "ArcMonster.h"
#include "ArcMonsterAnim.h"
#include "ArcSound.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace ArcVoix
{
	using K = EArcMonsterKind;

	/** Prepare : dès que le geste commence. Strike : à l'impact, avancé de Lead (certains sons commencent par un sifflement). */
	struct FActCue
	{
		const TCHAR* Prepare = nullptr;
		const TCHAR* Strike = nullptr;
		float Lead = 0.f;
	};

	FActCue Attack(K Kind)
	{
		switch (Kind)
		{
		case K::Gobelin: return { TEXT("gobelin_attaque") };
		case K::Squelette: return { nullptr, TEXT("squelette_attaque"), 0.17f };
		case K::Armure: return { nullptr, TEXT("armure_attaque"), 0.25f };
		case K::Follet: return { nullptr, TEXT("follet_attaque"), 0.03f };
		case K::Mutant: return { nullptr, TEXT("mutant_attaque"), 0.25f };
		case K::Anguille: return { nullptr, TEXT("anguille_attaque"), 0.02f };
		case K::Ogre: return { TEXT("ogre_attaque"), TEXT("choc") };
		case K::Tentacule: return { TEXT("tentacule_arme"), TEXT("tentacule_fouet"), 0.05f };
		// serviteurs relevés à partir d'un boss : ils frappent avec le geste commun
		case K::Pieuvre: return { TEXT("tentacule_arme"), TEXT("tentacule_fouet"), 0.05f };
		case K::Dragon: return { TEXT("dragon_arme"), TEXT("dragon_mord"), 0.02f };
		case K::Micacael: return { TEXT("mica_poing"), TEXT("mica_splat") };
		case K::Cavalier: return { nullptr, TEXT("cavalier_lance"), 0.25f };
		case K::Cri: return { TEXT("cri_touche") };
		case K::Copie: return { nullptr, TEXT("copie_coup"), 0.2f };
		case K::Peintre: return { nullptr, TEXT("peintre_coup"), 0.2f };
		case K::BanditRevolver: return { TEXT("bandit_arme"), TEXT("revolver") };
		case K::BanditFusil: return { TEXT("bandit_arme"), TEXT("tromblon") };
		case K::BanditDynamite: return { TEXT("bandit_rire"), TEXT("lance_lourd"), 0.1f };
		default: return {};
		}
	}

	FActCue Find(const AArcMonster& M, EArcMonsterAct Which)
	{
		using A = EArcMonsterAct;
		const AArcBossMicacael* Mica = Cast<AArcBossMicacael>(&M);
		const bool bRage = Mica && Mica->IsFurious();
		const bool bPainter = M.Kind == K::Peintre;
		switch (Which)
		{
		case A::Attaque:
			if (const AArcBandit* Fighter = Cast<AArcBandit>(&M); Fighter && Fighter->IsBare()) return { nullptr, TEXT("coup"), 0.02f };
			return Attack(M.IsDancer() ? K::Squelette : M.Kind);
		case A::Pouvoir: return { TEXT("anguille_attaque") };

		case A::PieuvreInvoque: return { TEXT("pieuvre_appel") };
		case A::PieuvreEncre: return { TEXT("pieuvre_encre") };
		case A::PieuvreCrache: return { TEXT("pieuvre_crache") };

		case A::DragonSouffleCiel:
		case A::DragonSouffleSol:
		case A::DragonBalaieG:
		case A::DragonBalaieD: return { TEXT("dragon_inspire") }; // le feu : AArcDragonBreath
		case A::DragonMorsure: return { TEXT("dragon_arme"), TEXT("dragon_mord"), 0.02f };
		case A::DragonGriffeG:
		case A::DragonGriffeD: return { TEXT("dragon_arme"), TEXT("dragon_griffe"), 0.16f };
		case A::DragonQueue: return { TEXT("dragon_arme"), TEXT("dragon_queue"), 0.3f };

		case A::MicaMerde: return { bRage ? TEXT("mica_merde_rage") : TEXT("mica_merde"), TEXT("bombe_vol") };
		case A::MicaNutella: return { bRage ? TEXT("mica_noupila_rage") : TEXT("mica_noupila"), TEXT("bombe_vol") };
		case A::MicaPoingG:
		case A::MicaPoingD: return { TEXT("mica_poing"), TEXT("mica_splat") };
		case A::MicaEcrase: return { TEXT("mica_ecrase"), TEXT("mica_splat") };
		case A::MicaCri: return { TEXT("mica_touche"), TEXT("mica_cri") };
		case A::MicaMue: return { TEXT("mica_mue") };
		case A::MicaTourbillon: return { TEXT("mica_ecrase"), TEXT("mica_tourbillon") };

		case A::CavCharge: return { TEXT("cavalier_arme"), TEXT("cavalier_galop") };
		case A::CavConeG:
		case A::CavConeD: return { nullptr, TEXT("cavalier_lance"), 0.25f };
		case A::CavChute: return { TEXT("cavalier_chute") };

		case A::CriHurle: return { TEXT("cri_arme"), TEXT("cri_hurle") };

		case A::PeintrePinceau: return { nullptr, bPainter ? TEXT("peintre_coup") : TEXT("copie_coup"), 0.2f };
		case A::PeintrePied: return { nullptr, TEXT("peintre_coup"), 0.2f };
		case A::PeintreMachoire: return { nullptr, TEXT("machoire") };
		case A::PeintreJet: return { TEXT("peinture_jet"), TEXT("peinture_splash") };
		case A::PeintreProtege: return { TEXT("copie_garde") };
		case A::PeintreAnime: return { TEXT("peintre_rire"), TEXT("peinture_jet") };
		case A::PeintreColere: return { TEXT("peintre_colere") };
		case A::PeintreSaut: return { TEXT("peintre_saut") };
		case A::ForgeBalaieG:
		case A::ForgeBalaieD: return { TEXT("forge_arme"), TEXT("forge_balaie") };
		case A::ForgeEcrase: return { TEXT("forge_arme"), TEXT("forge_frappe") };
		case A::ForgePied: return { TEXT("forge_bond"), TEXT("forge_pied") };
		case A::ForgeEnclume: return { nullptr, TEXT("forge_enclume") };
		case A::ForgeColere: return { nullptr, TEXT("forge_rage") };
		default: return {};
		}
	}

	/** Les serviteurs du nécromancien font moins de bruit que les ennemis : ce sont eux qu'il faut entendre. */
	float Loudness(const AArcMonster& M) { return M.IsServant() ? 0.45f : 1.f; }

	bool IsBandit(K Kind) { return Kind == K::BanditRevolver || Kind == K::BanditFusil || Kind == K::BanditDynamite; }

	/** Chaque bandit garde sa propre voix, plus grave ou plus aiguë : une bande, pas dix fois le même homme. */
	float Tone(const AArcMonster& M)
	{
		if (!IsBandit(M.Kind)) return 1.f;
		const float Own = FMath::Frac(float(M.GetUniqueID() % 1000) * 0.618f);
		return (M.Kind == K::BanditFusil ? 0.86f : 0.94f) + 0.16f * Own;
	}

	void Act(const AArcMonster& M, EArcMonsterAct Which, float HitIn)
	{
		UWorld* W = M.GetWorld();
		if (!W || W->GetNetMode() == NM_DedicatedServer) return;
		const FActCue C = Find(M, Which);
		const float Volume = Loudness(M);
		if (C.Prepare) ArcSound::Cue(&M, C.Prepare, M.GetActorLocation(), Volume, Tone(M));
		if (!C.Strike) return;
		const float Wait = HitIn - C.Lead;
		if (Wait <= 0.02f)
		{
			ArcSound::Cue(&M, C.Strike, M.GetActorLocation(), Volume);
			return;
		}
		// étourdi, gelé ou mort entre-temps : le coup ne part pas, son bruit non plus
		FTimerHandle Handle;
		W->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(const_cast<AArcMonster*>(&M), [&M, Strike = C.Strike, Volume]()
		{
			if (M.CanAct()) ArcSound::Cue(&M, Strike, M.GetActorLocation(), Volume);
		}), Wait, false);
	}

	const TCHAR* ArrivalCue(K Kind)
	{
		switch (Kind)
		{
		case K::Tentacule: return TEXT("tentacule_sort");
		case K::Pieuvre: return TEXT("pieuvre_appel");
		case K::Micacael: return TEXT("mica_arrive");
		case K::Dragon: return TEXT("dragon_rugit");
		case K::Forgeron: return TEXT("forge_arrive");
		case K::Peintre: return TEXT("peintre_rire");
		case K::Cavalier:
		case K::Cri:
		case K::Copie: return TEXT("toile_sort");
		default: return nullptr;
		}
	}

	const TCHAR* MoodCue(K Kind, ArcMAnim::EBoss Mood)
	{
		using B = ArcMAnim::EBoss;
		if (Kind == K::Pieuvre) return Mood == B::Surface ? TEXT("pieuvre_surface") : Mood == B::Immergee ? TEXT("pieuvre_plonge") : nullptr;
		if (Kind == K::Dragon) return Mood == B::Plonge ? TEXT("dragon_rugit") : Mood == B::Sol ? TEXT("dragon_pose") : Mood == B::Monte ? TEXT("dragon_envol") : nullptr;
		return nullptr;
	}

	/** Longueur d'un pas en cm ; 0 : on ne l'entend pas marcher. */
	float Stride(K Kind, ArcMAnim::EBoss Mood)
	{
		switch (Kind)
		{
		case K::Ogre: return 210.f;
		case K::Micacael: return Mood == ArcMAnim::EBoss::Colere ? 0.f : 190.f;
		case K::Cavalier:
		case K::Forgeron: return 200.f;
		case K::Dragon: return Mood == ArcMAnim::EBoss::Sol ? 260.f : 0.f;
		default: return 0.f;
		}
	}

	/** Ce qu'il marmonne entre deux attaques, et le temps entre deux fois. */
	const TCHAR* Words(K Kind, ArcMAnim::EBoss Mood, float& Min, float& Max)
	{
		using B = ArcMAnim::EBoss;
		switch (Kind)
		{
		case K::Peintre: Min = 6.f; Max = 12.f; return TEXT("peintre_bla");
		case K::Copie: Min = 9.f; Max = 16.f; return TEXT("copie_bla");
		case K::Cavalier: Min = 6.f; Max = 11.f; return Mood == B::APied ? TEXT("cavalier_pleure") : nullptr;
		case K::Dragon:
			if (Mood == B::Sol) { Min = 6.f; Max = 11.f; return TEXT("dragon_gronde"); }
			Min = 1.4f; Max = 2.8f; return Mood == B::Ciel ? TEXT("dragon_aile") : nullptr;
		case K::BanditRevolver:
		case K::BanditFusil:
		case K::BanditDynamite: Min = 6.f; Max = 16.f; return FMath::FRand() < 0.5f ? TEXT("bandit_parole") : TEXT("bandit_rire"); // peu de menaces enregistrées : il ricane aussi
		default: Min = Max = 5.f; return nullptr;
		}
	}

	void Live(const AArcMonster& M, FState& S, ArcMAnim::EBoss Mood, float Dt)
	{
		if (M.IsDead() || M.IsServant()) return;
		const FVector Here = M.GetActorLocation();
		if (!S.bMet)
		{
			S.bMet = true;
			S.Mood = Mood;
			S.NextWords = FMath::FRandRange(3.f, 6.f);
			if (const TCHAR* Cue = ArrivalCue(M.Kind)) ArcSound::Cue(&M, Cue, Here);
		}
		if (S.Mood != Mood)
		{
			S.Mood = Mood;
			S.NextWords = FMath::Max(S.NextWords, 3.f);
			if (const TCHAR* Cue = MoodCue(M.Kind, Mood)) ArcSound::Cue(&M, Cue, Here);
		}

		if (const float Step = Stride(M.Kind, Mood); Step > 0.f)
		{
			const float Speed = M.GetVelocity().Size2D();
			if (Speed > 40.f) S.Walked += Speed * Dt;
			if (S.Walked > Step)
			{
				S.Walked = 0.f;
				ArcSound::Cue(&M, TEXT("pas_lourd"), M.GetActorLocation(), M.Kind == K::Dragon ? 1.f : M.Kind == K::Ogre ? 0.35f : 0.6f, M.Kind == K::Dragon ? 0.85f : 1.1f);
			}
		}

		S.NextWords -= Dt;
		if (S.NextWords > 0.f) return;
		float Min = 5.f, Max = 5.f;
		const TCHAR* Cue = Words(M.Kind, Mood, Min, Max);
		S.NextWords = FMath::FRandRange(Min, Max);
		if (Cue && M.CanAct()) ArcSound::Cue(&M, Cue, Here, 1.f, Tone(M));
	}

	const TCHAR* DeathCue(K Kind)
	{
		switch (Kind)
		{
		case K::Gobelin: return TEXT("gobelin_mort");
		case K::Squelette: return TEXT("squelette_mort");
		case K::Armure: return TEXT("armure_mort");
		case K::Follet: return TEXT("follet_mort");
		case K::Mutant: return TEXT("mutant_mort");
		case K::Anguille: return TEXT("anguille_mort");
		case K::Ogre: return TEXT("ogre_mort");
		case K::Tentacule: return TEXT("tentacule_mort");
		case K::Pieuvre: return TEXT("pieuvre_mort");
		case K::Dragon: return TEXT("dragon_mort");
		case K::Micacael: return TEXT("mica_mort");
		case K::Cavalier: return TEXT("cavalier_mort");
		case K::Cri: return TEXT("cri_mort");
		case K::Copie: return TEXT("copie_mort");
		case K::Peintre: return TEXT("peintre_mort");
		case K::Forgeron: return TEXT("forge_mort");
		case K::BanditRevolver:
		case K::BanditFusil:
		case K::BanditDynamite: return TEXT("bandit_mort");
		default: return nullptr;
		}
	}

	const TCHAR* HurtCue(K Kind)
	{
		switch (Kind)
		{
		case K::Pieuvre: return TEXT("pieuvre_touche");
		case K::Dragon: return TEXT("dragon_touche");
		case K::Micacael: return TEXT("mica_touche");
		case K::Cavalier: return TEXT("cavalier_touche");
		case K::Cri: return TEXT("cri_touche");
		case K::Peintre: return TEXT("peintre_touche");
		case K::Forgeron: return TEXT("forge_touche");
		case K::BanditRevolver:
		case K::BanditFusil:
		case K::BanditDynamite: return TEXT("bandit_douleur");
		default: return nullptr;
		}
	}

	void Hurt(const AArcCharacterBase* Victim, const FVector& At, float Amount)
	{
		if (!Victim || Amount < 1.f) return;
		if (const AArcMonster* M = Cast<AArcMonster>(Victim))
		{
			// le coup lui-même s'entend déjà (ClientHitFeedback) ; seuls les boss et les bandits réagissent, et pas à chaque fois
			const TCHAR* Cue = M->IsServant() || M->IsDead() ? nullptr : HurtCue(M->Kind);
			if (Cue && FMath::FRand() < (IsBandit(M->Kind) ? 0.6f : 0.35f)) ArcSound::Cue(Victim, Cue, At, 1.f, Tone(*M));
			return;
		}
		if (const AArcHero* H = Cast<AArcHero>(Victim)) ArcSound::Cue(H, TEXT("heros_touche"), At, H->IsLocallyControlled() ? 1.2f : 0.6f);
	}

	// ----- Héros -----

	const TCHAR* SpellCue(const FArcAbility& A)
	{
		struct FSpell { const TCHAR* Id; const TCHAR* Cue; };
		static const FSpell Spells[] =
		{
			{ TEXT("poings"), TEXT("coup") }, { TEXT("epaule"), TEXT("charge") }, { TEXT("moulinet"), TEXT("tourbillon") },
			{ TEXT("coup_bouteille"), TEXT("masse") }, { TEXT("coup_verre"), TEXT("coup") }, { TEXT("coup_baguette"), TEXT("lance_lourd") }, { TEXT("coup_boule"), TEXT("coup") },
			// les armes fabriquées (ArcForge)
			{ TEXT("forge_epee"), TEXT("epee") }, { TEXT("forge_marteau"), TEXT("masse") }, { TEXT("forge_lance"), TEXT("epee") }, { TEXT("forge_hache"), TEXT("epee") }, { TEXT("forge_arc"), TEXT("arc") }, { TEXT("forge_bouclier"), TEXT("coup") },
			{ TEXT("forge_arbalete"), TEXT("arc") }, { TEXT("forge_lancepierre"), TEXT("arc") }, { TEXT("forge_baton"), TEXT("trait") }, { TEXT("forge_poings"), TEXT("coup") }, { TEXT("forge_pioche"), TEXT("masse") }, { TEXT("forge_truc"), TEXT("coup") },
			{ TEXT("taille"), TEXT("epee") }, { TEXT("charge"), TEXT("charge") }, { TEXT("tourbillon"), TEXT("tourbillon") }, { TEXT("marteau"), TEXT("lance_lourd") }, { TEXT("cri"), TEXT("cri_guerre") },
			{ TEXT("bond"), TEXT("charge") }, { TEXT("harpon"), TEXT("lance_lourd") }, { TEXT("represailles"), TEXT("cri_guerre") }, { TEXT("coup_de_grace"), TEXT("epee") },
			{ TEXT("trait"), TEXT("trait") }, { TEXT("chaine"), nullptr }, { TEXT("orage"), TEXT("orage") }, { TEXT("boule_feu"), TEXT("feu_lance") }, { TEXT("pas_foudre"), TEXT("eclair") },
			{ TEXT("masse"), TEXT("masse") }, { TEXT("vague"), TEXT("vague") }, { TEXT("priere"), TEXT("soin") }, { TEXT("marteau_sacre"), TEXT("sacre") }, { TEXT("sanctuaire"), TEXT("soin") },
			{ TEXT("surf"), TEXT("vague") }, { TEXT("bulles"), TEXT("vague") }, { TEXT("ange"), TEXT("sacre") }, { TEXT("arme_benie"), TEXT("sacre") }, { TEXT("vin_messe"), TEXT("huile") },
			{ TEXT("tir"), TEXT("arc") }, { TEXT("givre"), TEXT("givre") }, { TEXT("explosive"), TEXT("arc") }, { TEXT("huile"), TEXT("huile") }, { TEXT("pluie"), TEXT("pluie_fleches") },
			{ TEXT("drain"), TEXT("drain") }, { TEXT("relever"), TEXT("relever") }, { TEXT("lance_sang"), TEXT("sang") }, { TEXT("mare_sang"), TEXT("sang") }, { TEXT("sacrifice"), TEXT("sacrifice") },
			{ TEXT("morsure"), TEXT("morsure") }, { TEXT("vol_livre"), TEXT("livre_vol") }, { TEXT("festin"), TEXT("festin") },
			{ TEXT("revolver"), TEXT("revolver") }, { TEXT("akimbo"), TEXT("revolver") }, { TEXT("barillet"), TEXT("revolver") }, { TEXT("ricochet"), TEXT("revolver") }, { TEXT("midi_pile"), TEXT("tromblon") },
			{ TEXT("tromblon"), TEXT("tromblon") }, { TEXT("recul"), TEXT("tromblon") }, { TEXT("dynamite"), TEXT("lance_lourd") }, { TEXT("lasso"), TEXT("lance_lourd") },
			{ TEXT("tentacules"), TEXT("tentacule_sort") }, { TEXT("souffle"), TEXT("dragon_feu") }, { TEXT("glas"), TEXT("givre") }, { TEXT("tonnerre"), nullptr }, // les éclairs font déjà leur bruit (MulticastBeam)
		};
		for (const FSpell& S : Spells)
		{
			if (A.Id == FName(S.Id)) return S.Cue;
		}
		return nullptr; // le musicien : ses notes et ses musiques (ArcMusic)
	}

	void Release(const AArcHero& Hero, const FArcAbility& A)
	{
		if (const TCHAR* Cue = SpellCue(A)) ArcSound::Cue(&Hero, Cue, Hero.GetActorLocation(), Hero.IsLocallyControlled() ? 1.f : 0.6f);
	}
}
