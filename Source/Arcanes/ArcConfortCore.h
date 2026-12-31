// Confort de jeu et plaisir des combats : les réglages du joueur, ce qui fait un bon combo, ce qu'il rapporte, l'esquive parfaite,
// les vibrations, les flèches vers les derniers ennemis et l'aide au bon moment. Calcul en C++ pur, sans Unreal :
// Outils/VerifConfort le vérifie et a servi à choisir les valeurs (hill climb, voir son LISEZMOI.md). Côté Unreal : ArcConfort.h.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ArcConfort
{
	// ----- Ce que le joueur choisit (Options, Confort) -----

	enum EVision : int { Usual, RedGreen, NumVisions };
	enum EKeys : int { Mouse, Wasd, Zqsd, NumKeys };

	struct FSet
	{
		int Shake = 4;        // secousses de l'écran, par quarts
		int Rumble = 3;       // vibration de la manette, par quarts
		int Text = 0;         // taille des petits textes : 0 normale, 1 grande, 2 très grande
		int Vision = Usual;   // couleurs du danger et des barres de vie
		int Help = 0;         // dégâts reçus : 0 normaux, 1 un quart de moins, 2 moitié moins, 3 un quart de plus, 4 moitié plus
		int Keys = Mouse;     // clavier : clic droit pour bouger, ou les touches
		bool bCalm = false;   // éclairs, clignotements et voiles adoucis
		bool bToggle = false; // un clic attaque, un autre arrête : rien à maintenir
		bool bGuide = true;   // sorts qui réagissent, flèches, conseils du début

		void Settle()
		{
			Shake = std::clamp(Shake, 0, 4);
			Rumble = std::clamp(Rumble, 0, 4);
			Text = std::clamp(Text, 0, 2);
			Vision = std::clamp(Vision, 0, NumVisions - 1);
			Help = std::clamp(Help, 0, 4);
			Keys = std::clamp(Keys, 0, NumKeys - 1);
		}
		float ShakeScale() const { return Shake * 0.25f * (bCalm ? 0.5f : 1.f); }
		float RumbleScale() const { return Rumble * 0.25f; }
		/** Part des dégâts reçus. */
		float HurtScale() const { constexpr float By[] = { 1.f, 0.75f, 0.5f, 1.25f, 1.5f }; return By[Help]; }
	};

	/** Le réglage en cours sur cette machine. */
	inline FSet& Now() { static FSet S; return S; }

	/** Petit texte agrandi, gros titre presque inchangé : c'est ce qui est petit qui se lit mal. Px : taille pour un écran de 1080 de haut. */
	inline float TextPx(float Px, int Choice)
	{
		const float More = Choice == 2 ? 0.32f : Choice == 1 ? 0.16f : 0.f;
		return Px * (1.f + More * std::clamp((64.f - Px) / 34.f, 0.f, 1.f));
	}

	// ----- Couleurs -----

	struct FRgb { float R, G, B; }; // linéaires, comme FLinearColor

	/** Tout ce qui vient d'un ennemi. La première est celle choisie en décembre ; le violet vient de VerifConfort (écart 17,9 au lieu de 11,4 quand on
	    distingue mal le rouge du vert). Pour une vue bleu-jaune rare, le rose était déjà presque le meilleur : pas de choix de plus. */
	inline FRgb DangerOf(int Vision)
	{
		return Vision == RedGreen ? FRgb{ 0.43f, 0.02f, 1.f } : FRgb{ 1.f, 0.02f, 0.3f };
	}
	/** Barres au-dessus des têtes. */
	inline FRgb FriendOf(int Vision) { return Vision == RedGreen ? FRgb{ 0.1f, 0.55f, 1.f } : FRgb{ 0.35f, 0.9f, 0.4f }; }
	inline FRgb FoeOf(int Vision) { return Vision == RedGreen ? FRgb{ 1.f, 0.42f, 0.02f } : FRgb{ 0.85f, 0.2f, 0.15f }; }

	// ----- Combos d'éléments : les règles sont dans AArcCharacterBase::ApplyElement et ReceiveHit -----

	enum EEl : int { ElNone, ElFire, ElCold, ElLightning, ElWater, ElOil, ElOther };
	enum EOn : uint32_t { OnWet = 1, OnBurning = 2, OnChilled = 4, OnFrozen = 8, OnOiled = 16, OnImmune = 32 }; // OnImmune : ni gel ni étourdissement

	/** Vrai si ce coup, sur une cible dans cet état, déclenche un vrai combo (et pas une réaction qui gâche l'effet : feu sur mouillé, feu sur gelé). */
	inline bool IsCombo(EEl El, bool bHeavy, uint32_t On)
	{
		if (bHeavy && (On & OnFrozen) && El != ElFire) return true;                          // brisé : 1,8 fois les dégâts
		if (El == ElFire) return (On & OnOiled) && !(On & (OnWet | OnFrozen));               // explosion
		if (El == ElOil) return (On & OnBurning) != 0;                                       // explosion
		if (On & OnImmune) return false;
		if (El == ElCold) return (On & (OnWet | OnChilled)) && !(On & (OnBurning | OnFrozen)); // gelé
		if (El == ElLightning) return (On & OnWet) != 0;                                     // étourdi
		return false;
	}

	// ----- Récompenses : choisies par hill climb, pour qu'un joueur qui combine lance un dixième de sorts en plus, pas davantage.
	// Seul un sort est récompensé, jamais l'attaque de base : avec elle, taper au hasard rapportait autant que combiner -----

	constexpr float ComboRefund = 0.26f; // part de la recharge restante rendue, sur chaque sort
	constexpr float ComboDelay = 0.8f;   // au plus une récompense par ce temps : cinq ennemis gelés d'un coup comptent pour un
	constexpr float DodgeRefund = 1.0f;  // esquive parfaite : secondes rendues sur chaque sort
	constexpr float DodgeMana = 0.12f;   // et part de la ressource
	constexpr float DodgeRest = 0.55f;   // la prochaine roulade revient ce temps après le coup esquivé (1,1 s après la roulade sinon) ; plus court, on resterait intouchable

	/** Recharge restante après un combo. */
	inline double AfterCombo(double Now, double ReadyAt, float Refund = ComboRefund) { return ReadyAt <= Now ? ReadyAt : Now + (ReadyAt - Now) * (1.0 - Refund); }
	inline double AfterDodge(double Now, double ReadyAt, float Refund = DodgeRefund) { return ReadyAt <= Now ? ReadyAt : std::max(Now, ReadyAt - Refund); }

	// ----- Vibrations : courtes, et jamais en continu -----

	enum EBuzz : int { BuzzHit, BuzzHeavy, BuzzKill, BuzzHurt, BuzzDodge, BuzzCombo, NumBuzz };
	struct FBuzz { float Force, Time; bool bBig; int Rank; }; // bBig : gros moteur ; Rank : un événement plus fort coupe un plus faible, jamais l'inverse

	inline FBuzz BuzzOf(int What)
	{
		switch (What)
		{
		case BuzzHit: return { 0.16f, 0.05f, false, 0 };
		case BuzzHeavy: return { 0.34f, 0.08f, false, 1 };
		case BuzzKill: return { 0.42f, 0.10f, true, 2 };
		case BuzzCombo: return { 0.55f, 0.14f, true, 3 };
		case BuzzDodge: return { 0.45f, 0.10f, false, 3 };
		default: return { 0.75f, 0.18f, true, 4 }; // coup reçu
		}
	}

	/** Décide si une vibration part : jamais plus de MostPart du temps, sinon la manette bourdonne. */
	struct FBuzzer
	{
		static constexpr float MostPart = 0.35f;
		double Until = -10.0, At = -10.0;
		int Rank = -1;
		float Load = 0.f; // part récente du temps passé à vibrer, qui s'oublie en une seconde
		bool Ask(double T, int What)
		{
			const FBuzz B = BuzzOf(What);
			if (T < At) *this = FBuzzer(); // nouvelle partie : l'horloge repart
			if (T < Until && B.Rank <= Rank) return false;
			const float Kept = Load * float(std::exp(-(T - At)));
			if (B.Rank < 3 && Kept + B.Time > MostPart) return false;
			Load = Kept + B.Time;
			At = T;
			Until = T + B.Time;
			Rank = B.Rank;
			return true;
		}
	};

	// ----- Flèches vers ce qui reste, hors de l'image -----

	constexpr int ArrowMost = 3; // seulement les derniers ennemis : au début d'une salle, il y en a partout

	struct FArrow { bool bShow = false; float X = 0, Y = 0, Angle = 0; };

	/** Sx, Sy : place de l'ennemi à l'écran (bBehind : derrière la caméra). La flèche glisse sur un cadre intérieur, sans couvrir les sorts ni le haut. */
	inline FArrow ArrowTo(float Sx, float Sy, bool bBehind, float W, float H, float U)
	{
		FArrow A;
		const float Left = 70 * U, Right = W - 70 * U, Top = 110 * U, Bottom = H - 300 * U;
		if (!bBehind && Sx > 20 * U && Sx < W - 20 * U && Sy > 20 * U && Sy < H - 20 * U) return A;
		const float Cx = W * 0.5f, Cy = (Top + Bottom) * 0.5f;
		float Dx = Sx - Cx, Dy = Sy - Cy;
		if (bBehind) { Dx = -Dx; Dy = std::fabs(Dy) + H; } // derrière : la projection est retournée, et il est vers le bas de l'image
		const float Len = std::sqrt(Dx * Dx + Dy * Dy);
		if (Len < 1.f) { Dx = 0; Dy = 1; } else { Dx /= Len; Dy /= Len; }
		const float Kx = std::fabs(Dx) > 1e-4f ? (Dx > 0 ? Right - Cx : Cx - Left) / std::fabs(Dx) : 1e9f;
		const float Ky = std::fabs(Dy) > 1e-4f ? (Dy > 0 ? Bottom - Cy : Cy - Top) / std::fabs(Dy) : 1e9f;
		const float K = std::min(Kx, Ky);
		A.bShow = true;
		A.X = Cx + Dx * K;
		A.Y = Cy + Dy * K;
		A.Angle = std::atan2(Dy, Dx);
		return A;
	}

	// ----- Vie basse -----

	constexpr float LowLife = 0.3f;
	/** Force du voile rouge au bord de l'image, de 0 à 1 ; il bat lentement, sauf en mode calme. */
	inline float LowGlow(float Life, double T, bool bCalm)
	{
		if (Life <= 0.f || Life >= LowLife) return 0.f;
		const float Deep = std::min(1.f, (LowLife - Life) / 0.2f);
		const float Beat = bCalm ? 0.7f : 0.7f + 0.3f * float(std::sin(T * 5.0));
		return (0.35f + 0.65f * Deep) * Beat;
	}

	// ----- L'aide du début : une chose à la fois, qui part dès qu'on l'a faite, et ne revient plus -----

	enum ELesson : int { Move, Attack, Spell, Dodge, Sheet, NumLessons };
	struct FLessons
	{
		uint32_t Done = 0;
		int Shown = -1;
		float Age = 0.f, Gone = 1.f, Quiet = 0.f; // depuis quand elle est là ; depuis qu'elle est réussie ; silence avant la suivante
		bool bAll() const { return (Done & ((1u << NumLessons) - 1)) == (1u << NumLessons) - 1; }
		bool Has(int L) const { return (Done >> L) & 1; }
		/** Did : ce que le joueur vient de faire ; bFight : des ennemis sont là. Rend vrai s'il faut enregistrer. */
		bool Step(float Dt, uint32_t Did, bool bFight)
		{
			const uint32_t Before = Done;
			Done |= Did;
			Age += Dt;
			Gone += Dt;
			Quiet = std::max(0.f, Quiet - Dt);
			if (Shown >= 0 && Has(Shown)) { if (Gone > 900.f) Gone = 0.f; if (Gone > 0.6f) { Shown = -1; Quiet = 1.2f; } }
			if (Shown >= 0 && !Has(Shown) && Age > 20.f) { Done |= 1u << Shown; Gone = 0.f; } // il a eu le temps de la lire : on n'insiste pas
			if (Shown < 0 && Quiet <= 0.f)
			{
				for (int L = 0; L < NumLessons; ++L)
				{
					if (Has(L)) continue;
					// attaquer, lancer un sort et rouler s'apprennent quand il y a quelqu'un devant ; la fiche, au calme
					if (L == Move || (L == Sheet ? !bFight : bFight)) { Shown = L; Age = 0.f; Gone = 1000.f; }
					break; // toujours dans l'ordre
				}
			}
			return Done != Before;
		}
		/** De 0 à 1. */
		float Alpha() const { return Shown < 0 ? 0.f : Has(Shown) ? std::clamp(1.f - Gone / 0.6f, 0.f, 1.f) : std::clamp(Age * 3.f, 0.f, 1.f); }
	};
	inline FLessons& Lessons() { static FLessons L; return L; }
}
