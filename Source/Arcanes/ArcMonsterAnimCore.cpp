#include "ArcMonsterAnimCore.h"
#include "ArcRideCore.h"
#include <cmath>

namespace ArcMAnim
{
	namespace
	{
		constexpr float Tau = 6.28318531f;

		float Sat(float V) { return V < 0.f ? 0.f : (V > 1.f ? 1.f : V); }
		float Mix(float A, float B, float K) { return A + (B - A) * K; }
		float Max0(float V) { return V > 0.f ? V : 0.f; }
		float MinOf(float A, float B) { return A < B ? A : B; }
		/** 0 avant A, 1 après B, départ et arrivée doux. */
		float Ramp(float T, float A, float B)
		{
			const float K = Sat((T - A) / (B - A));
			return K * K * (3.f - 2.f * K);
		}
		/** Une bosse douce de A à B. */
		float Bump(float T, float A, float B)
		{
			return (T <= A || T >= B) ? 0.f : std::sin((T - A) / (B - A) * Tau * 0.5f);
		}
		/** Chute avec rebonds : rend la hauteur restante, de H à 0. */
		float Drop(float T, float H, float Bounce)
		{
			if (T <= 0.f || H <= 0.f) return H > 0.f ? H : 0.f;
			const float G = 1500.f;
			const float T0 = std::sqrt(2.f * H / G);
			if (T < T0) return H - 0.5f * G * T * T;
			float V = G * T0 * Bounce;
			float U = T - T0;
			for (int I = 0; I < 3; ++I)
			{
				const float D = 2.f * V / G;
				if (U < D) return V * U - 0.5f * G * U * U;
				U -= D;
				V *= Bounce;
			}
			return 0.f;
		}
		/** Oscillation qui s'éteint : la pâte tremblote. */
		float Wobble(float T, float Freq, float Decay)
		{
			return T < 0.f ? 0.f : std::sin(T * Freq) * std::exp(-T * Decay);
		}
		float Fract(float V) { return V - std::floor(V); }

		const char* const PieceNames[NbPieces] = {
			"racine", "corps", "tete", "machoire", "casserole", "heaume", "couronne",
			"bras_g", "bras_d", "arme", "jambe_g", "jambe_d",
			"cou", "jambe_avg", "jambe_avd", "jambe_arg", "jambe_ard", "queue_1", "queue_2", "queue_3",
			"aile_g", "aile_g_bout", "aile_d", "aile_d_bout",
			"milieu", "bout",
			"lunette", "mouches"
		};
		const char* const FaceNames[NbFaces] = {
			"visage_neutre", "visage_attaque", "visage_touche", "visage_mort", "visage_content", "visage_peur"
		};
	}

	const char* PieceName(EPiece P) { return PieceNames[int(P)]; }
	const char* FaceName(EFace F) { return FaceNames[int(F)]; }

	void FAnimator::FSpring::Step(float Target, float Stiffness, float Damping, float Dt)
	{
		V += ((Target - X) * Stiffness - V * Damping) * Dt;
		X += V * Dt;
	}

	void FAnimator::FLayer::Squash(float K)
	{
		const float Z1 = K < 0.05f ? 0.05f : K;
		const float W = 1.f / std::sqrt(Z1);
		SX *= W; SY *= W; SZ *= Z1;
	}

	void FAnimator::Init(EKind InKind, unsigned int Seed)
	{
		*this = FAnimator();
		Kind = InKind;
		SeedA = Fract(float(Seed % 9973u) * 0.61803f);
		SeedB = Fract(float(Seed % 7919u) * 0.75487f);
		Time = SeedA * 40.f;
		Phase = SeedB;
		FlapPhase = SeedB;
	}

	bool Belongs(EAct Act, EKind Kind)
	{
		const EAct A = Act;
		switch (Kind)
		{
		case EKind::Pieuvre: return A >= EAct::PieuvreInvoque && A <= EAct::PieuvreCrache;
		case EKind::Dragon: return (A >= EAct::DragonSouffleCiel && A <= EAct::DragonSouffleSol) || (A >= EAct::DragonGriffeG && A <= EAct::DragonBalaieD);
		case EKind::Micacael: return A >= EAct::MicaMerde && A <= EAct::MicaTourbillon;
		case EKind::Cavalier: return A >= EAct::CavCharge && A <= EAct::CavChute;
		case EKind::Cri: return A == EAct::CriHurle;
		case EKind::Copie: case EKind::Peintre: return A >= EAct::PeintrePinceau && A <= EAct::PeintrePied;
		case EKind::Forgeron: return A >= EAct::ForgeBalaieG && A <= EAct::ForgeColere;
		default: return A == EAct::Attaque || (A == EAct::Pouvoir && (Kind == EKind::Mutant || Kind == EKind::Anguille));
		}
	}

	bool SameOwner(EAct A, EAct B)
	{
		for (int K = 0; K < NbKinds; ++K) if (Belongs(A, EKind(K)) && Belongs(B, EKind(K))) return true;
		return false;
	}

	void FAnimator::Play(EAct InAct, float Windup, float Age, const FStyle& InStyle)
	{
		if (Dead >= 0.f) return;
		Act = InAct;
		ActWindup = Windup > 0.01f ? Windup : 0.01f;
		ActAge = Age;
		Style = InStyle;
	}

	bool FAnimator::ImpactWithin(float Dt) const
	{
		return Act != EAct::Aucun && ActAge < ActWindup && ActAge + Dt >= ActWindup;
	}

	void FAnimator::Hurt(float Strength)
	{
		// Les petits coups répétés (poison, feu) ne relancent pas un gros recul en cours.
		if (HurtAge < 0.12f && Strength <= HurtPower) return;
		HurtAge = 0.f;
		HurtPower = Mix(0.45f, 1.f, Sat(Strength));
		Hat.V += 340.f * HurtPower;
		HatTilt.V += (SeedA > 0.5f ? 260.f : -260.f) * HurtPower;
		Jelly.V += 9.f * HurtPower;
	}

	float FAnimator::Noise(float Speed, float Offset) const
	{
		const float T = Time * Speed + Offset * 7.3f + SeedB * 20.f;
		return (std::sin(T) + std::sin(T * 1.71f + 1.3f) * 0.6f + std::sin(T * 2.93f + 4.1f) * 0.3f) / 1.9f;
	}

	/** Petite manie : rend le temps écoulé dans le gag (0 à 1), ou -1 hors du gag. */
	float FAnimator::Gag(float Period, float Length, float Offset) const
	{
		if (bNoGag) return -1.f;
		const float T = Fract((Time + SeedB * 11.f) / Period + Offset) * Period;
		return T < Length ? T / Length : -1.f;
	}

	FAnimator::FStrike FAnimator::Strike(EAct Which, float Hold, float Recover) const
	{
		FStrike S;
		if (Act != Which) return S;
		const float Snap = MinOf(0.09f, ActWindup * 0.3f); // le coup part juste avant l'impact
		const float T = ActAge;
		if (T < ActWindup - Snap)
		{
			const float K = Sat(T / (ActWindup - Snap));
			S.Arm = 1.f - (1.f - K) * (1.f - K) * (1.f - K); // monte vite puis retient
		}
		else if (T < ActWindup)
		{
			const float K = (T - (ActWindup - Snap)) / Snap;
			S.Arm = 1.f - K;
			S.Hit = K * K;
		}
		else
		{
			S.After = T - ActWindup;
			S.Hit = S.After < Hold ? 1.f : 1.f - Ramp(S.After, Hold, Hold + Recover);
		}
		return S;
	}

	void FAnimator::Update(const FInput& In)
	{
		const float Dt = In.Dt < 0.f ? 0.f : (In.Dt > 0.1f ? 0.1f : In.Dt);
		FInput Step = In;
		// Ressorts stables même à basse cadence : pas de 1/60 s au plus.
		float Left = Dt;
		while (Left > 0.0001f)
		{
			Step.Dt = MinOf(Left, 1.f / 60.f);
			Simulate(Step);
			Left -= Step.Dt;
		}
		Evaluate(In);
	}

	void FAnimator::Simulate(const FInput& In)
	{
		const float Dt = In.Dt;
		if (In.bDead)
		{
			if (Dead < 0.f)
			{
				Dead = 0.f;
				FallFrom = In.GroundDist;
				Act = EAct::Aucun;
				Hat.V += 420.f;
			}
			else Dead += Dt;
		}
		else if (Dead >= 0.f)
		{
			Dead = -1.f;
			Life = 0.f;
		}

		HurtAge += Dt;
		if (In.bFrozen && Dead < 0.f) return; // statue : seul le coup reçu continue de vibrer

		SimulateFling(In);
		Time += Dt;
		Life += Dt;
		if (Act != EAct::Aucun)
		{
			// après l'impact seulement, et jamais pour ce qui dure autant que ses dégâts (tourbillon, souffles)
			const bool bLasting = Act == EAct::MicaTourbillon || Act == EAct::DragonBalaieG || Act == EAct::DragonBalaieD || Act == EAct::DragonSouffleCiel;
			ActAge += ActAge >= ActWindup && !bLasting ? Dt * Style.Back : Dt;
			const bool bBreath = Act == EAct::DragonBalaieG || Act == EAct::DragonBalaieD;
			if (ActAge > ActWindup + (Act == EAct::MicaTourbillon ? WhirlTime + 0.8f : bBreath ? BreathTime + 1.6f : 2.5f)) Act = EAct::Aucun;
			if ((In.bStunned || In.bDancing || In.bAsleep || In.bFlung) && ActAge < ActWindup) Act = EAct::Aucun; // le coup est interrompu
		}
		const float K = Sat(Dt * 9.f);
		Move += ((In.Speed > 25.f ? 1.f : 0.f) - Move) * K;
		TurnW += ((std::fabs(In.Turn) > 12.f ? 1.f : 0.f) - TurnW) * K;
		StunW += ((In.bStunned ? 1.f : 0.f) - StunW) * K;
		BurnW += ((In.bBurning ? 1.f : 0.f) - BurnW) * K;
		ShockW += ((In.bShocked ? 1.f : 0.f) - ShockW) * Sat(Dt * 16.f);
		Water += ((In.bInWater ? 1.f : 0.f) - Water) * Sat(Dt * 4.f);
		StunAge = In.bStunned ? StunAge + Dt : 0.f;
		DanceW += ((In.bDancing ? 1.f : 0.f) - DanceW) * K;
		SleepW += ((In.bAsleep ? 1.f : 0.f) - SleepW) * Sat(Dt * (In.bAsleep ? 4.f : 14.f)); // il glisse dans le sommeil, il en sort d'un bond
		DrunkW += ((In.bDrunk && !In.bStunned && !In.bAsleep && !In.bDancing && !In.bFlung ? 1.f : 0.f) - DrunkW) * Sat(Dt * 5.f);
		DanceAge = In.bDancing || DanceW > 0.01f ? DanceAge + Dt : 0.f;

		if (In.Boss != Boss) { Boss = In.Boss; BossAge = 0.f; }
		else BossAge += Dt;
		Emerge += ((Boss == EBoss::Surface ? 1.f : 0.f) - Emerge) * Sat(Dt * 3.f);
		AirW += ((Boss == EBoss::Sol ? 0.f : 1.f) - AirW) * Sat(Dt * (Boss == EBoss::Sol ? 9.f : 6.f));

		float StrideLen = 100.f, MaxC = 3.f;
		switch (Kind)
		{
		case EKind::Gobelin: StrideLen = 135.f; MaxC = 3.6f; break;
		case EKind::Squelette: StrideLen = 160.f; MaxC = 2.6f; break;
		case EKind::Armure: StrideLen = 200.f; MaxC = 1.8f; break;
		case EKind::Mutant: StrideLen = 190.f; MaxC = 2.3f; break;
		case EKind::Ogre: StrideLen = 280.f; MaxC = 1.25f; break;
		case EKind::Anguille: StrideLen = 260.f; MaxC = 2.1f; break;
		case EKind::Micacael: StrideLen = 230.f; MaxC = 1.5f; break;
		case EKind::Cavalier: StrideLen = Boss == EBoss::APied ? 95.f : 430.f; MaxC = Boss == EBoss::APied ? 1.5f : 3.f; break;
		case EKind::Cri: StrideLen = 190.f; MaxC = 3.1f; break;
		case EKind::Dragon: StrideLen = 300.f; MaxC = 1.7f; break;
		case EKind::Copie: StrideLen = 235.f; MaxC = 1.9f; break;
		case EKind::Peintre: StrideLen = 150.f; MaxC = 3.f; break;
		case EKind::Forgeron: StrideLen = 260.f; MaxC = 1.9f; break;
		case EKind::BanditRevolver: case EKind::BanditFusil: case EKind::BanditDynamite: StrideLen = 165.f; MaxC = 2.7f; break;
		case EKind::Danseur: StrideLen = 150.f; MaxC = 3.2f; break;
		default: break;
		}
		float Steps = In.Speed / StrideLen;
		if (Kind == EKind::Dragon) Steps = Steps > 0.9f * TurnW ? Steps : 0.9f * TurnW; // il piétine en pivotant
		Phase = Fract(Phase + MinOf(Steps, MaxC) * (1.f + BurnW * 0.35f) * Dt);

		const float FlapHz = Boss == EBoss::Monte ? 1.9f : (Boss == EBoss::Plonge ? 0.4f : (Boss == EBoss::Sol ? 0.25f : 1.05f));
		FlapPhase = Fract(FlapPhase + FlapHz * Dt);

		// Chapeaux et gelée : des ressorts qui réagissent aux pas et aux coups.
		const float Beat = std::sin(Phase * Tau * 2.f);
		Hat.Step(Move * Max0(Beat) * 5.f, 420.f, 13.f, Dt);
		if (Hat.X < 0.f) { Hat.X = 0.f; if (Hat.V < 0.f) Hat.V *= -0.35f; } // retombe sur la tête
		HatTilt.Step(Move * std::sin(Phase * Tau) * 5.f, 160.f, 9.f, Dt);
		HeadLag.Step(Move * std::sin(Phase * Tau) * 6.f, 90.f, 9.f, Dt);
		Jelly.Step(0.f, 260.f, 7.f, Dt);
	}

	/** Le geste et la démarche de cette espèce, tels qu'ils ont été dessinés. */
	void FAnimator::Gesture(const FInput& In)
	{
		switch (Kind)
		{
		case EKind::Gobelin: Gobelin(In); break;
		case EKind::Squelette: Squelette(In); break;
		case EKind::Armure: Armure(In); break;
		case EKind::Follet: Follet(In); break;
		case EKind::Mutant: Mutant(In); break;
		case EKind::Anguille: Anguille(In); break;
		case EKind::Ogre: Ogre(In); break;
		case EKind::Tentacule: Tentacule(In); break;
		case EKind::Pieuvre: Pieuvre(In); break;
		case EKind::Dragon: Dragon(In); break;
		case EKind::Micacael: Micacael(In); break;
		case EKind::Cavalier: Cavalier(In); break;
		case EKind::Cri: Cri(In); break;
		case EKind::Copie: case EKind::Peintre: Peintre(In); break;
		case EKind::Forgeron: Forgeron(In); break;
		case EKind::BanditRevolver: case EKind::BanditFusil: case EKind::BanditDynamite: Bandit(In); break;
		case EKind::Danseur: Danseur(In); break;
		}
	}

	/** Le même, avec ce que Benjamin y a changé. */
	void FAnimator::Restyle(const FInput& In)
	{
		if (Act == EAct::Aucun || Dead >= 0.f || (Style.Reach == 1.f && Style.Face < 0 && Style.Keys.empty()))
		{
			Gesture(In);
			return;
		}
		const EFace Wanted = Face;
		if (Style.Reach != 1.f)
		{
			// le corps sans le geste, puis avec : la différence est le geste, qu'on amplifie ou qu'on retient
			const EAct Real = Act;
			Act = EAct::Aucun; bNoGag = true;
			Gesture(In);
			FLayer Calm[NbPieces];
			for (int I = 0; I < NbPieces; ++I) { Calm[I] = Layers[I]; Layers[I] = FLayer(); }
			Act = Real; bNoGag = false; Face = Wanted;
			Gesture(In);
			const float K = Style.Reach;
			auto Push = [K](float From, float& To) { To = From + (To - From) * K; };
			auto Size = [K](float From, float& To) { To = From + (To - From) * K; if (To < 0.1f) To = 0.1f; };
			for (int I = 0; I < NbPieces; ++I)
			{
				const FLayer& C = Calm[I];
				FLayer& A = Layers[I];
				Push(C.X, A.X); Push(C.Y, A.Y); Push(C.Z, A.Z);
				Push(C.Pitch, A.Pitch); Push(C.Roll, A.Roll);
				if (I != int(EPiece::Racine)) Push(C.Yaw, A.Yaw); // un tour complet doit rester un tour complet
				Size(C.SX, A.SX); Size(C.SY, A.SY); Size(C.SZ, A.SZ);
			}
		}
		else Gesture(In);
		if (Style.Face >= 0 && Style.Face < NbFaces && ActAge < ActWindup + 0.3f && Wanted == EFace(Style.Face)) Face = Wanted;

		// les poses ajoutées
		const float T = ActAge / ActWindup;
		if (T >= 2.f) return;
		for (int I = 0; I < NbPieces; ++I)
		{
			FKey From, To;
			From.At = 0.f; To.At = 2.f;
			bool bAny = false;
			for (const FKey& Key : Style.Keys)
			{
				if (int(Key.Piece) != I) continue;
				bAny = true;
				if (Key.At <= T && Key.At >= From.At) From = Key;
				if (Key.At > T && Key.At <= To.At) To = Key;
			}
			if (!bAny) continue;
			const float K = To.At > From.At ? Ramp(T, From.At, To.At) : 1.f;
			FLayer& A = Layers[I];
			A.Move(Mix(From.X, To.X, K), Mix(From.Y, To.Y, K), Mix(From.Z, To.Z, K));
			A.Rot(Mix(From.Pitch, To.Pitch, K), Mix(From.Yaw, To.Yaw, K), Mix(From.Roll, To.Roll, K));
			A.Scale(Mix(From.Size, To.Size, K));
		}
	}

	void FAnimator::Evaluate(const FInput& In)
	{
		for (FLayer& X : Layers) X = FLayer();

		// ----- Visage : du plus urgent au plus calme -----
		const bool bBusy = Act != EAct::Aucun && ActAge < ActWindup + 0.3f;
		const bool bGloat = Act != EAct::Aucun && ActAge >= ActWindup + 0.3f && ActAge < ActWindup + 1.1f;
		if (Dead >= 0.f) Face = Dead < 0.12f ? EFace::Touche : EFace::Mort;
		else if (HurtAge < 0.32f) Face = EFace::Touche;
		else if (In.bFrozen) Face = EFace::Peur;
		else if (In.bStunned || bFling) Face = EFace::Touche;
		else if (In.bDancing) Face = EFace::Content; // il ne peut pas s'en empêcher
		else if (In.bAsleep) Face = EFace::Content; // les yeux fermés, il sourit
		else if (bBusy) Face = Style.Face >= 0 && Style.Face < NbFaces ? EFace(Style.Face) : EFace::Attaque;
		else if (In.bBurning) Face = EFace::Peur;
		else if (bGloat) Face = EFace::Content; // fier de son coup
		else if (In.HealthPct < 0.25f) Face = EFace::Peur;
		else Face = EFace::Neutre;

		Restyle(In);

		if (Dead < 0.f)
		{
			// La caméra est haute : tout le monde lève un peu le menton pour montrer son visage.
			static const float LookUp[] = { -24.f, -20.f, -20.f, 0.f, 0.f, -22.f, -20.f, 0.f, 0.f, -12.f, -16.f, -10.f, -14.f, -14.f, -14.f, -15.f, -16.f, -16.f, -16.f, -24.f };
			L(EPiece::Tete).Pitch += LookUp[int(Kind)];
			if (Kind == EKind::Follet) L(EPiece::Corps).Pitch -= 24.f;
			if (Kind == EKind::Mutant) L(EPiece::Corps).Pitch -= 13.f;
			if (Kind == EKind::Pieuvre) L(EPiece::Corps).Pitch -= 17.f;
			if (Kind == EKind::Micacael && Boss == EBoss::Colere) L(EPiece::Corps).Pitch -= 12.f;
			// Étourdi : la tête roule et le corps chavire.
			if (StunW > 0.01f)
			{
				const float A = StunAge * 7.f;
				L(EPiece::Tete).Rot(14.f * std::sin(A) * StunW, 0.f, 14.f * std::cos(A) * StunW);
				L(EPiece::Corps).Rot(5.f * std::sin(A - 0.8f) * StunW, 0.f, 6.f * std::cos(A - 0.8f) * StunW);
			}
			// Soûl : tout le corps tangue lentement autour des pieds, et la tête suit en retard.
			if (DrunkW > 0.01f)
			{
				const float A = Time * 2.3f + 6.f * SeedA;
				L(EPiece::Racine).Rot(0.f, 0.f, 7.f * std::sin(A) * DrunkW);
				L(EPiece::Corps).Rot(5.f * std::sin(A * 0.7f) * DrunkW, 0.f, 6.f * std::sin(A - 0.5f) * DrunkW);
				L(EPiece::Tete).Rot((8.f + 6.f * std::sin(A * 0.7f - 0.9f)) * DrunkW, 0.f, 15.f * std::sin(A - 1.1f) * DrunkW);
			}
			// Danse : il saute en rythme, se déhanche et lève les bras l'un après l'autre.
			if (DanceW > 0.01f)
			{
				const float Side = std::sin(DanceAge * Tau * 1.1f), Hop = std::fabs(std::cos(DanceAge * Tau * 1.1f));
				L(EPiece::Racine).Move(0.f, 9.f * Side * DanceW, 16.f * Hop * DanceW);
				L(EPiece::Racine).Rot(0.f, 32.f * std::sin(DanceAge * Tau * 0.55f) * DanceW, 0.f);
				L(EPiece::Corps).Rot(0.f, 0.f, 13.f * Side * DanceW);
				L(EPiece::Corps).Squash(1.f + (0.10f * Hop - 0.05f) * DanceW);
				L(EPiece::Tete).Rot(0.f, 0.f, -20.f * Side * DanceW);
				L(EPiece::BrasG).Move(0.f, 0.f, (14.f + 22.f * Side) * DanceW);
				L(EPiece::BrasD).Move(0.f, 0.f, (14.f - 22.f * Side) * DanceW);
				L(EPiece::JambeG).Move(0.f, 0.f, 10.f * Max0(Side) * DanceW);
				L(EPiece::JambeD).Move(0.f, 0.f, 10.f * Max0(-Side) * DanceW);
			}
			// Endormi : tassé sur lui-même, la tête tombe, tout le corps respire lentement.
			if (SleepW > 0.01f)
			{
				const float Breath = std::sin(Time * 2.1f);
				L(EPiece::Corps).Squash(1.f - (0.20f - 0.07f * Breath) * SleepW);
				L(EPiece::Corps).Rot(9.f * SleepW, 0.f, 7.f * SleepW);
				L(EPiece::Tete).Move(0.f, 0.f, (-7.f + 3.f * Breath) * SleepW);
				L(EPiece::Tete).Rot((17.f - 5.f * Breath) * SleepW, 0.f, 26.f * SleepW);
				L(EPiece::BrasG).Move(0.f, 0.f, -12.f * SleepW);
				L(EPiece::BrasD).Move(0.f, 0.f, -12.f * SleepW);
			}
			// Électrifié : il vibre de partout, bras en l'air.
			if (ShockW > 0.01f)
			{
				const float J = std::sin(Time * 95.f);
				L(EPiece::Racine).Move(0.f, 3.f * J * ShockW, 0.f);
				L(EPiece::Corps).Squash(1.f + 0.06f * J * ShockW);
				L(EPiece::BrasG).Rot(0.f, 0.f, 25.f * ShockW);
				L(EPiece::BrasD).Rot(0.f, 0.f, -25.f * ShockW);
			}
			// Gelé et frappé : la statue grelotte.
			if (In.bFrozen) L(EPiece::Racine).Move(0.f, 4.f * Wobble(HurtAge, 90.f, 9.f), 0.f);
			// Naissance : une boule de pâte qui se déplie d'un coup.
			const bool bPops = Kind != EKind::Tentacule && Kind != EKind::Pieuvre && Kind != EKind::Dragon && Kind != EKind::Danseur;
			if (bPops && !In.bRiding && Life < 0.9f)
			{
				const float G = Ramp(Life, 0.f, 0.16f);
				L(EPiece::Racine).Scale(Mix(0.15f, 1.f, G));
				L(EPiece::Racine).Squash(1.f - 0.55f * std::cos(Life * 21.f) * std::exp(-Life * 5.5f));
			}
		}
		FlingLayer(); // en dernier : la culbute commande, même sur les gestes de la mort
		Finish();
	}

	/** Un corps mou lancé en l'air : il tourne sur lui-même, s'écrase à plat, puis se redresse. Un mort reste où il tombe. */
	void FAnimator::SimulateFling(const FInput& In)
	{
		const float Dt = In.Dt;
		const bool bDead = Dead >= 0.f;
		if (In.bFlung && (!bFling || (In.bAirborne && !bFlingAir && FlingGround > 0.05f)))
		{
			if (!bFling) FlingTurn = FSpring();
			bFling = bFlingAir = true;
			FlingAge = FlingGround = 0.f;
			bFlingRoll = std::fabs(In.FlyY) > std::fabs(In.FlyX) * 1.3f;
			// vers l'arrière, il bascule sur le dos ; vers l'avant, tête la première
			const float Way = bFlingRoll ? In.FlyY : In.FlyX;
			FlingRate = (Way < 0.f ? -1.f : 1.f) * (430.f + 220.f * SeedA);
		}
		if (!bFling) return;
		if (!In.bFlung && !bDead)
		{
			bFling = false;
			FlingW = 0.f;
			return;
		}
		FlingAge += Dt;
		// le mode de déplacement arrive parfois une image après le statut
		if (bFlingAir && !In.bAirborne && FlingAge > 0.12f)
		{
			bFlingAir = false;
			Jelly.V -= 9.f; // il s'écrase
			Hat.V += 260.f;
		}
		if (bFlingAir)
		{
			FlingTurn.V = FlingRate;
			FlingTurn.X += FlingRate * Dt;
			FlingW += (1.f - FlingW) * Sat(Dt * 18.f);
			return;
		}
		FlingGround += Dt;
		// à plat : le quart de tour le plus proche dans le sens de la culbute, sans repasser debout
		const float Lying = 180.f * std::floor(FlingTurn.X / 180.f) + 90.f;
		FlingTurn.Step(Lying, 190.f, 15.f, Dt);
		if (!bDead && In.FlungLeft < 0.35f) FlingW = Sat(In.FlungLeft / 0.35f);
		else FlingW = 1.f;
	}

	void FAnimator::FlingLayer()
	{
		if (!bFling || FlingW <= 0.001f) return;
		// hauteur du milieu du corps, et demi-épaisseur une fois couché ; même ordre que EKind
		static const float Middle[] = { 48.f, 80.f, 88.f, 42.f, 62.f, 78.f, 130.f };
		static const float Flat[] = { 24.f, 18.f, 34.f, 36.f, 40.f, 26.f, 66.f };
		const bool bKnown = int(Kind) < 7;
		const float Mid = bKnown ? Middle[int(Kind)] : 70.f, Thick = bKnown ? Flat[int(Kind)] : 28.f;
		const float W = Ramp(FlingW, 0.f, 1.f);
		// il se relève par le plus court chemin
		const float Turn = FlingTurn.X;
		const float Near = Turn - 360.f * std::floor((Turn + 180.f) / 360.f);
		const float Angle = bFlingAir ? Turn : Near * W;
		const float Down = bFlingAir ? 0.f : Ramp(FlingGround, 0.f, 0.08f) * W;

		FLayer& R = L(EPiece::Racine);
		R.X = R.Y = R.Yaw = 0.f;
		R.PivotZ = Mid;
		R.Pitch = bFlingRoll ? 0.f : Angle;
		R.Roll = bFlingRoll ? Angle : 0.f;
		R.Z = (Thick - Mid) * std::fabs(std::sin(Angle / 360.f * Tau)) * Down;
		// bras et jambes ballants : vifs en l'air, un dernier sursaut au sol
		const float Limp = W * (bFlingAir ? 1.f : std::exp(-FlingGround * 5.f));
		const float A = FlingAge * 15.f + SeedB * 6.f;
		L(EPiece::BrasG).Rot(38.f * std::sin(A) * Limp, 0.f, 62.f * W);
		L(EPiece::BrasD).Rot(38.f * std::sin(A + 1.9f) * Limp, 0.f, -62.f * W);
		L(EPiece::JambeG).Rot(42.f * std::sin(A * 0.8f + 0.6f) * Limp, 0.f, 12.f * W);
		L(EPiece::JambeD).Rot(42.f * std::sin(A * 0.8f + 3.4f) * Limp, 0.f, -12.f * W);
		L(EPiece::Tete).Rot(20.f * std::sin(A * 0.9f + 1.f) * Limp, 0.f, 16.f * std::sin(A * 0.7f) * Limp);
		if (!bFlingAir) L(EPiece::Corps).Squash(1.f - 0.32f * Wobble(FlingGround, 24.f, 7.f) * W);
	}

	void FAnimator::Finish()
	{
		const float Rad = Tau / 360.f * 0.5f;
		for (int I = 0; I < NbPieces; ++I)
		{
			const FLayer& A = Layers[I];
			FPieceDelta& D = Pose.Pieces[I];
			const float SP = std::sin(A.Pitch * Rad), CP = std::cos(A.Pitch * Rad);
			const float SY = std::sin(A.Yaw * Rad), CY = std::cos(A.Yaw * Rad);
			const float SR = std::sin(-A.Roll * Rad), CR = std::cos(-A.Roll * Rad);
			// quaternion lacet (Z) * tangage (Y) * roulis (X)
			D.QX = CY * CP * SR - SY * SP * CR;
			D.QY = CY * SP * CR + SY * CP * SR;
			D.QZ = SY * CP * CR - CY * SP * SR;
			D.QW = CY * CP * CR + SY * SP * SR;
			D.X = A.X; D.Y = A.Y; D.Z = A.Z;
			if (A.PivotZ != 0.f)
			{
				// tourne autour d'un point situé à PivotZ au-dessus de l'origine
				const float H = A.PivotZ;
				D.X -= 2.f * (D.QX * D.QZ + D.QW * D.QY) * H;
				D.Y -= 2.f * (D.QY * D.QZ - D.QW * D.QX) * H;
				D.Z += H - (1.f - 2.f * (D.QX * D.QX + D.QY * D.QY)) * H;
			}
			D.SX = A.SX; D.SY = A.SY; D.SZ = A.SZ;
		}
		Pose.Face = Face;
	}

	// ---------------------------------------------------------------------------------------------
	// Briques communes
	// ---------------------------------------------------------------------------------------------

	/** Marche à deux jambes ; W = importance (0 à l'arrêt). */
	void FAnimator::Biped(const FGait& G, float W)
	{
		const float P = Phase * Tau;
		const float S = std::sin(P), C = std::cos(P);
		L(EPiece::JambeG).Move(G.Stride * C * W, 0.f, G.Lift * Max0(-S) * W);
		L(EPiece::JambeD).Move(-G.Stride * C * W, 0.f, G.Lift * Max0(S) * W);
		L(EPiece::JambeG).Rot(26.f * -S * W, 0.f, 0.f);
		L(EPiece::JambeD).Rot(26.f * S * W, 0.f, 0.f);
		const float Up = std::fabs(S); // 1 quand une jambe passe, 0 quand les deux pieds touchent
		FLayer& B = L(EPiece::Corps);
		B.Move(0.f, G.Sway * 0.35f * S * W, G.Bounce * Up * W);
		B.Rot(G.Lean * W, G.Twist * C * W, G.Sway * S * W);
		B.Squash(1.f + (0.10f * Up - 0.06f) * W);
		L(EPiece::Tete).Rot(-G.Lean * 0.7f * W, -G.Twist * 0.8f * C * W, -HeadLag.X * 0.9f);
	}

	void FAnimator::HurtLayer(float W, float Power)
	{
		if (HurtAge > 0.9f || Dead >= 0.f) return;
		const float H = std::exp(-HurtAge * 7.f) * HurtPower * Power * W;
		FLayer& R = L(EPiece::Racine);
		R.Move(-16.f * H, 0.f, 0.f);
		R.Rot(-17.f * H, 0.f, 0.f);
		L(EPiece::Corps).Squash(1.f - 0.30f * std::cos(HurtAge * 26.f) * H);
		L(EPiece::Tete).Rot(-22.f * H, 0.f, 18.f * Wobble(HurtAge, 24.f, 6.f) * HurtPower * W);
		L(EPiece::BrasG).Rot(-35.f * H, 0.f, 45.f * H);
		L(EPiece::BrasD).Rot(-35.f * H, 0.f, -45.f * H);
	}

	/** Fin de mort commune : la pâte fond et s'étale avant de disparaître. */
	void FAnimator::Melt(const FInput& In, float Length)
	{
		const float K = Ramp(Dead, In.DeathTime - Length, In.DeathTime - 0.05f);
		if (K <= 0.f) return;
		FLayer& R = L(EPiece::Racine);
		R.SZ *= Mix(1.f, 0.03f, K);
		R.SX *= 1.f + 0.35f * K - 0.9f * Ramp(K, 0.75f, 1.f);
		R.SY *= 1.f + 0.35f * K - 0.9f * Ramp(K, 0.75f, 1.f);
	}

	void FAnimator::Breathe(float Amount, float Speed, float W)
	{
		L(EPiece::Corps).Squash(1.f + Amount * std::sin(Time * Speed) * W);
		L(EPiece::Tete).Rot(1.5f * std::sin(Time * Speed - 0.9f) * W, 0.f, 0.f);
	}

	// ---------------------------------------------------------------------------------------------
	// Les sept monstres
	// ---------------------------------------------------------------------------------------------

	/** Gobelin : petit nerveux qui trottine ; sa casserole ne tient pas en place. */
	void FAnimator::Gobelin(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Fork = L(EPiece::Arme);
		FLayer& Pot = L(EPiece::Casserole);
		if (Dead >= 0.f)
		{
			// Bond de surprise, salto arrière, à plat dos ; la casserole retombe sur la figure.
			const float T = Dead;
			R.PivotZ = 45.f * (1.f - Ramp(T, 0.35f, 0.5f));
			R.Pitch = -Mix(0.f, 450.f, Ramp(T, 0.f, 0.48f));
			R.Pitch += T > 0.48f ? 360.f : 0.f;
			R.Move(-60.f * Ramp(T, 0.f, 0.5f), 0.f, 95.f * Bump(T, 0.f, 0.5f) + 26.f * Ramp(T, 0.35f, 0.5f));
			B.Squash(1.f - 0.35f * Wobble(T - 0.48f, 26.f, 6.f));
			const float Kick = T > 0.55f ? std::exp(-(T - 0.55f) * 2.2f) : 0.f;
			L(EPiece::JambeG).Rot(28.f * std::sin(T * 30.f) * Kick, 0.f, 0.f);
			L(EPiece::JambeD).Rot(-28.f * std::sin(T * 30.f) * Kick, 0.f, 0.f);
			AG.Move(-6.f, -22.f * Ramp(T, 0.3f, 0.5f), 0.f);
			AD.Move(-6.f, 22.f * Ramp(T, 0.3f, 0.5f), 0.f);
			Fork.Rot(0.f, 0.f, 70.f * Ramp(T, 0.3f, 0.55f));
			const float PotFly = Bump(T, 0.05f, 1.0f);
			Pot.Move(75.f * PotFly + 16.f * Ramp(T, 0.6f, 1.f), 0.f, 70.f * PotFly - 14.f * Ramp(T, 0.7f, 1.f));
			Pot.Rot(80.f * Ramp(T, 0.6f, 1.f) + 720.f * Ramp(T, 0.05f, 1.f), 0.f, 0.f);
			Melt(In, 0.7f);
			return;
		}
		const float I = 1.f - Move;
		Biped({17.f, 15.f, 14.f, 9.f, 7.f, 8.f}, Move);
		Breathe(0.03f, 4.2f, I);
		// en courant, les poings pompent et la fourchette pointe devant
		const float C = std::cos(Phase * Tau);
		AG.Move(-13.f * C * Move, 0.f, (6.f + 5.f * std::fabs(C)) * Move);
		AD.Move(13.f * C * Move, 0.f, (9.f + 5.f * std::fabs(C)) * Move);
		Fork.Rot(35.f * Move + 6.f * std::sin(Phase * Tau * 2.f) * Move, 0.f, 0.f);
		// en feu : bras en l'air, il court partout
		AG.Move(0.f, 0.f, 38.f * BurnW); AD.Move(0.f, 0.f, 34.f * BurnW);
		AG.Move(0.f, 9.f * std::sin(Time * 26.f) * BurnW, 0.f); AD.Move(0.f, -9.f * std::sin(Time * 26.f) * BurnW, 0.f);
		R.Rot(0.f, 0.f, 7.f * std::sin(Time * 17.f) * BurnW);

		if (I > 0.5f && Act == EAct::Aucun)
		{
			// Manies : il guette à gauche et à droite, puis ricane en secouant les épaules.
			H.Rot(0.f, 26.f * Noise(1.1f, 1.f) * I, 6.f * Noise(0.8f, 2.f) * I);
			const float G = Gag(5.5f, 1.1f, 0.3f);
			if (G >= 0.f && Face == EFace::Neutre)
			{
				const float E = Bump(G, 0.f, 1.f);
				Face = EFace::Content;
				B.Move(0.f, 0.f, 4.f * std::fabs(std::sin(G * 26.f)) * E);
				H.Rot(-10.f * E, 0.f, 5.f * std::sin(G * 26.f) * E);
				AG.Move(24.f * E, 16.f * E, 16.f * E); // la main devant la bouche
			}
		}

		// Attaque : il recule la fourchette derrière lui, puis pique en bondissant.
		const FStrike S = Strike(EAct::Attaque, 0.14f, 0.3f);
		const float Q = S.Arm * std::sin(Time * 55.f) * 1.4f;
		R.Move(-20.f * S.Arm + 42.f * S.Hit, 0.f, 0.f);
		R.Z += S.Hit > 0.f && S.After < 0.f ? 14.f : 0.f;
		B.Rot(-17.f * S.Arm + 26.f * S.Hit, 30.f * S.Arm - 28.f * S.Hit, Q);
		B.Squash(1.f - 0.16f * S.Arm + 0.05f * S.Hit - 0.2f * Wobble(S.After, 28.f, 9.f));
		H.Rot(12.f * S.Arm - 18.f * S.Hit, -24.f * S.Arm + 20.f * S.Hit, 0.f);
		AD.Move(-30.f * S.Arm + 34.f * S.Hit, -4.f * S.Hit, 12.f * S.Arm + 4.f * S.Hit);
		Fork.Rot(50.f * S.Arm + 88.f * S.Hit - Fork.Pitch * MinOf(1.f, S.Arm + S.Hit), 0.f, 0.f);
		AG.Move(14.f * S.Arm - 18.f * S.Hit, 0.f, 10.f * S.Arm + 10.f * S.Hit);

		HurtLayer(1.f, 1.15f);
		Pot.Move(0.f, 0.f, MinOf(Hat.X, 42.f));
		Pot.Rot(HatTilt.X * 0.5f, 0.f, HatTilt.X);
	}

	/**
	 * Danseur mort : il danse sans arrêt, en marchant comme au repos, et frappe d'une pirouette.
	 * La mesure part de sa sortie de terre : ceux qui se lèvent ensemble dansent ensemble.
	 */
	void FAnimator::Danseur(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Skirt = L(EPiece::Milieu);
		FLayer& Jaw = L(EPiece::Machoire); FLayer& TopHat = L(EPiece::Couronne);
		if (Dead >= 0.f)
		{
			// Une dernière révérence, puis les os lâchent et la jupe retombe dessus.
			const float T = Dead;
			const float Bow = Bump(T, 0.f, 0.9f), Down = Ramp(T, 0.6f, 0.95f);
			B.Rot(48.f * Bow + 12.f * Down, 0.f, 0.f);
			B.Move(0.f, 0.f, -30.f * Down);
			AG.Rot(0.f, 0.f, 70.f * Bow); AD.Rot(-60.f * Bow, 0.f, 0.f);
			AG.Move(0.f, -16.f * Down, -14.f * Down); AD.Move(0.f, 16.f * Down, -14.f * Down);
			H.Move(14.f * Down, 0.f, 26.f * Bump(T, 0.6f, 1.f) - 22.f * Down);
			H.Rot(0.f, 0.f, 150.f * Ramp(T, 0.65f, 1.2f));
			Jaw.Rot(26.f * Down, 0.f, 0.f);
			TopHat.Move(18.f * Bow, 0.f, 40.f * Bump(T, 0.5f, 1.1f));
			Skirt.SX *= 1.f + 0.3f * Down; Skirt.SY *= 1.f + 0.3f * Down; Skirt.SZ *= 1.f - 0.4f * Down;
			L(EPiece::JambeG).Rot(0.f, 0.f, -80.f * Down); L(EPiece::JambeD).Rot(0.f, 0.f, 80.f * Down);
			Melt(In, 0.6f);
			return;
		}
		if (Face == EFace::Neutre) Face = EFace::Content; // c'est la fête

		const FStrike S = Strike(EAct::Attaque, 0.1f, 0.28f);
		const float W = 1.f - MinOf(1.f, S.Arm + S.Hit) * 0.85f; // la danse s'efface pendant le coup
		const float Beat = Life * Tau * 1.15f;
		const float Side = std::sin(Beat), Hop = std::fabs(std::cos(Beat));
		Biped({15.f, 16.f, 6.f, 4.f, 6.f, 8.f}, Move);

		// Pas de base : il saute d'un pied sur l'autre et se déhanche, les bras l'un après l'autre.
		R.Move(0.f, 7.f * Side * W, 13.f * Hop * W);
		B.Rot(0.f, 0.f, 12.f * Side * W);
		B.Squash(1.f + (0.09f * Hop - 0.05f) * W);
		H.Rot(0.f, 0.f, -19.f * Side * W);
		L(EPiece::JambeG).Move(0.f, 0.f, 13.f * Max0(Side) * W);
		L(EPiece::JambeD).Move(0.f, 0.f, 13.f * Max0(-Side) * W);
		AG.Rot(0.f, 0.f, (26.f + 30.f * Side) * W);
		AD.Rot(0.f, 0.f, -(26.f - 30.f * Side) * W);
		Skirt.Rot(0.f, 0.f, -10.f * Side * W);
		Jaw.Rot(9.f * Hop * W, 0.f, 0.f);

		// Toutes les quatre mesures, un tour complet : la jupe s'ouvre, les bras montent.
		const float Bar = Fract(Life * 1.15f / 4.f + 0.25f);
		const float Twirl = Move < 0.5f || Bar < 0.3f ? Ramp(Bar, 0.f, 0.3f) : 0.f;
		const float Open = Bump(Bar, 0.f, 0.36f) * W;
		if (Bar < 0.3f) R.Rot(0.f, 360.f * Twirl * (W > 0.6f ? 1.f : 0.f), 0.f);
		AG.Rot(0.f, 0.f, 45.f * Open); AD.Rot(0.f, 0.f, -45.f * Open);

		// Coup : il se ramasse et se tord, puis part en pirouette, jupe et maracas à l'horizontale.
		R.Rot(0.f, -70.f * S.Arm, 0.f);
		if (S.After >= 0.f) R.Rot(0.f, 360.f * Ramp(S.After, 0.f, 0.34f), 0.f);
		R.Move(-12.f * S.Arm + 34.f * S.Hit, 0.f, 16.f * S.Hit);
		B.Squash(1.f - 0.18f * S.Arm + 0.08f * S.Hit);
		AG.Rot(0.f, 0.f, -10.f * S.Arm + 40.f * S.Hit);
		AD.Rot(-60.f * S.Arm, 0.f, 10.f * S.Arm - 40.f * S.Hit);
		H.Rot(-8.f * S.Hit, 40.f * S.Arm, 0.f);

		const float Flare = Open > S.Hit ? Open : S.Hit;
		Skirt.SX *= 1.f + 0.3f * Flare; Skirt.SY *= 1.f + 0.3f * Flare; Skirt.SZ *= 1.f - 0.28f * Flare;
		TopHat.Move(0.f, 0.f, 9.f * Max0(-std::cos(Beat * 2.f)) * W + 14.f * Flare);
		TopHat.Rot(0.f, 0.f, 8.f * Side * W);

		// Naissance : il sort de terre en vrille et retombe sur ses pieds.
		if (Life < 0.75f)
		{
			const float G = Ramp(Life, 0.05f, 0.42f);
			R.Move(0.f, 0.f, -135.f * (1.f - G) + 34.f * Bump(Life, 0.34f, 0.72f));
			R.Rot(0.f, -540.f * (1.f - Ramp(Life, 0.05f, 0.6f)), 0.f);
			AG.Rot(0.f, 0.f, 60.f * (1.f - Ramp(Life, 0.4f, 0.75f))); AD.Rot(0.f, 0.f, -60.f * (1.f - Ramp(Life, 0.4f, 0.75f)));
		}
		HurtLayer(1.f, 1.1f);
	}

	/** Bandits : le revolver fanfaronne, le tromblon encaisse son propre recul, le dynamiteur s'amuse. À pied ou en selle. */
	void FAnimator::Bandit(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Gun = L(EPiece::Arme);
		FLayer& JG = L(EPiece::JambeG); FLayer& JD = L(EPiece::JambeD);
		const bool bGun = Kind == EKind::BanditRevolver, bBlunder = Kind == EKind::BanditFusil, bBoom = Kind == EKind::BanditDynamite;
		if (Dead >= 0.f)
		{
			// Il recule de deux pas en moulinant, puis tombe raide sur le dos, les bottes en l'air.
			const float T = Dead, Fall = Ramp(T, 0.32f, 0.62f), Down = Ramp(T, 0.56f, 0.66f);
			const float Spin = 1.f - Ramp(T, 0.3f, 0.6f);
			R.Rot(-90.f * Fall, 0.f, 0.f);
			R.Move(-46.f * Ramp(T, 0.f, 0.5f), 0.f, 24.f * Fall + 16.f * Bump(T, 0.62f, 0.86f));
			B.Rot(-14.f * Bump(T, 0.f, 0.5f), 0.f, 0.f);
			B.Squash(1.f - 0.3f * Wobble(T - 0.62f, 26.f, 6.f));
			AG.Rot(-520.f * Ramp(T, 0.f, 0.6f) * Spin, 0.f, 62.f * Down); AD.Rot(-460.f * Ramp(T, 0.05f, 0.6f) * Spin, 0.f, -62.f * Down);
			JG.Rot(34.f * std::sin(T * 24.f) * Spin - 62.f * Bump(T, 0.6f, 1.15f), 0.f, 0.f);
			JD.Rot(-34.f * std::sin(T * 24.f) * Spin - 48.f * Bump(T, 0.66f, 1.25f), 0.f, 0.f);
			H.Rot(24.f * Wobble(T - 0.62f, 20.f, 5.f), 0.f, 14.f * Down);
			Melt(In, 0.6f);
			return;
		}
		const float Foot = In.bRiding ? 0.f : 1.f;
		const float I = 1.f - Move * Foot;
		if (!In.bRiding)
		{
			if (bBlunder) Biped({19.f, 13.f, 9.f, 6.f, 10.f, 6.f}, Move);
			else if (bBoom) Biped({18.f, 17.f, 12.f, 11.f, 8.f, 10.f}, Move);
			else Biped({21.f, 15.f, 11.f, 7.f, 8.f, 9.f}, Move);
			const float C = std::cos(Phase * Tau);
			AG.Rot(28.f * C * Move, 0.f, 0.f);
			if (bGun) AD.Rot(-22.f * C * Move, 0.f, 0.f);
		}
		Breathe(0.025f, bBoom ? 4.6f : 3.f, I);
		AG.Rot(0.f, 0.f, 30.f * BurnW); AG.Rot(-120.f * BurnW, 0.f, 20.f * std::sin(Time * 24.f) * BurnW);

		if (I > 0.5f && Act == EAct::Aucun && In.Leap < 0.f)
		{
			// Manies : le revolver fait tourner son arme, le tromblon s'endort debout, le dynamiteur pouffe.
			H.Rot(0.f, 20.f * Noise(0.9f, 1.f) * I, 5.f * Noise(0.7f, 2.f) * I);
			const float G = Gag(6.5f, bBlunder ? 1.8f : 1.2f, 0.25f);
			if (G >= 0.f && Face == EFace::Neutre)
			{
				const float E = Bump(G, 0.f, 1.f);
				if (In.bBare) { AG.Rot(-70.f * E, 0.f, 0.f); AD.Rot(-70.f * E + 24.f * std::sin(G * 26.f) * E, 0.f, 0.f); Face = EFace::Content; } // il fait craquer ses doigts
				else if (bGun) { AD.Rot(-34.f * E, 0.f, 0.f); Gun.Rot(-720.f * Ramp(G, 0.1f, 0.8f), 0.f, 0.f); if (G > 0.6f) Face = EFace::Content; }
				else if (bBlunder) { H.Rot(26.f * Ramp(G, 0.f, 0.75f) * (1.f - Ramp(G, 0.78f, 0.84f)) - 14.f * Bump(G, 0.8f, 1.f), 0.f, 8.f * E); if (G > 0.8f) Face = EFace::Peur; }
				if (bBoom) { Face = EFace::Content; B.Move(0.f, 0.f, 4.f * std::fabs(std::sin(G * 24.f)) * E); H.Rot(-9.f * E, 0.f, 6.f * std::sin(G * 24.f) * E); AD.Rot(-24.f * E, 0.f, 0.f); }
			}
		}

		// Tir et lancer
		const FStrike S = Strike(EAct::Attaque, bBoom ? 0.12f : 0.34f, 0.4f);
		const float Aim = MinOf(1.f, S.Arm + S.Hit);
		if (In.bBare)
		{
			// Garde haute en marchant, tout le corps en arrière pour armer, puis il se jette derrière son poing.
			const float Guard = 1.f - Aim, Hop = std::sin(Time * 9.f) * Guard;
			AG.Rot((-58.f + 6.f * Hop) * Guard - 74.f * S.Arm + 38.f * S.Hit, 0.f, 0.f);
			AD.Rot((-52.f - 6.f * Hop) * Guard + 62.f * S.Arm - 88.f * S.Hit, 0.f, 0.f);
			AD.Move(-14.f * S.Arm + 34.f * S.Hit, 0.f, 6.f * S.Hit);
			B.Rot(-12.f * S.Arm + 20.f * S.Hit, 34.f * S.Arm - 40.f * S.Hit, 0.f);
			B.Squash(1.f + 0.1f * S.Arm - 0.12f * S.Hit);
			H.Rot(6.f * S.Arm - 14.f * S.Hit, -26.f * S.Arm + 30.f * S.Hit, 0.f);
			R.Move((-12.f * S.Arm + 24.f * S.Hit) * Foot, 0.f, 0.f);
			JG.Move(16.f * S.Hit * Foot, 0.f, 0.f);
		}
		else if (bGun)
		{
			// bras tendu, deux coups : l'arme saute à chaque fois
			const float Kick = S.After >= 0.f ? std::exp(-S.After * 13.f) + (S.After > 0.2f ? std::exp(-(S.After - 0.2f) * 13.f) : 0.f) : 0.f;
			AD.Rot(-60.f * Aim - 48.f * Kick, 0.f, 0.f);
			Gun.Rot(54.f * Aim, 0.f, 0.f); // au repos le canon est déjà vers l'avant : le poignet le garde droit quand le bras monte
			AG.Rot(24.f * Aim, 0.f, 16.f * Aim);
			B.Rot(4.f * Aim - 9.f * Kick, -14.f * Aim, 0.f);
			H.Rot(-4.f * Aim, 14.f * Aim, -7.f * Aim);
			R.Move(-7.f * Kick * Foot, 0.f, 0.f);
		}
		else if (bBlunder)
		{
			// il s'arc-boute, tremble, et le recul le soulève
			const float Kick = S.After >= 0.f ? std::exp(-S.After * 6.f) : 0.f;
			const float Q = S.Arm * std::sin(Time * 50.f) * 1.3f;
			AD.Rot(-22.f * Aim - 16.f * Kick, 0.f, 0.f);
			Gun.Rot(74.f * Aim - 46.f * Kick, 0.f, 0.f); // porté debout, il s'abaisse vers la cible
			AG.Rot(-46.f * Aim - 30.f * Kick, 0.f, -10.f * Aim);
			B.Rot(11.f * S.Arm - 30.f * Kick, 0.f, Q);
			B.Squash(1.f - 0.13f * S.Arm - 0.2f * Wobble(S.After, 26.f, 7.f));
			H.Rot(-8.f * S.Arm + 16.f * Kick, 0.f, 0.f);
			R.Move(-34.f * Kick * Foot, 0.f, 16.f * Bump(S.After, 0.f, 0.22f) * Foot);
			JG.Rot(-22.f * Kick * Foot, 0.f, 0.f); JD.Rot(-14.f * Kick * Foot, 0.f, 0.f);
		}
		else if (bBoom)
		{
			// moulinet par-dessus l'épaule ; la main reste vide le temps d'en rallumer une
			AD.Rot(-150.f * S.Arm - 58.f * S.Hit, 0.f, -10.f * S.Arm);
			AG.Rot(-62.f * S.Arm + 34.f * S.Hit, 0.f, 0.f);
			B.Rot(-15.f * S.Arm + 24.f * S.Hit, 20.f * S.Arm - 24.f * S.Hit, 0.f);
			B.Squash(1.f + 0.07f * S.Arm - 0.13f * S.Hit);
			H.Rot(-15.f * S.Hit, -14.f * S.Arm + 16.f * S.Hit, 0.f);
			R.Move((-9.f * S.Arm + 16.f * S.Hit) * Foot, 0.f, 0.f);
			JG.Move(12.f * S.Hit * Foot, 0.f, 0.f);
			if (Act == EAct::Attaque && S.After >= 0.f) Gun.Scale(Mix(0.02f, 1.f, Ramp(S.After, 0.9f, 1.2f)));
		}

		if (In.bRiding)
		{
			// Assis : il monte et descend avec le dos du cheval, avec un petit retard dans le buste.
			R.Move(0.f, 0.f, In.SeatZ + 0.12f * (In.SeatZ > 0.f ? In.SeatZ : 0.f));
			R.Rot(In.SeatPitch * 0.7f, 0.f, 0.f);
			B.Rot(7.f - In.SeatPitch * 0.9f, In.Twist * 0.85f, 0.f);
			H.Rot(-6.f, In.Twist * 0.15f, 0.f);
			AG.Rot(-26.f + 0.4f * In.SeatZ, 0.f, 0.f);
			// les jambes sont portées par le buste : on les ramène sur la selle
			const float A = B.Yaw / 360.f * Tau, C = std::cos(A), Sn = std::sin(A), Px = 6.75f, Py = 59.4f;
			auto Hold = [&](FLayer& J, float Side)
			{
				const float Y = Side * Py;
				J.Move(Px * C + Y * Sn - Px, -Px * Sn + Y * C - Y, 0.f);
				J.Rot(4.f * std::sin(Time * 12.f), -B.Yaw, 0.f);
			};
			Hold(JG, -1.f); Hold(JD, 1.f);
		}
		if (In.bInCart && In.Leap < 0.f)
		{
			// Debout sur des planches qui sautent : les genoux amortissent, un bras cherche l'équilibre.
			R.Move(0.f, 0.f, In.SeatZ);
			R.Rot(In.SeatPitch, 0.f, 4.f * std::sin(Time * 3.1f));
			B.Rot(5.f, 0.f, -6.f * std::sin(Time * 3.1f + 0.6f));
			B.Squash(1.f - 0.02f * In.SeatZ);
			AG.Rot(-18.f, 0.f, 34.f + 16.f * std::sin(Time * 3.1f));
		}
		if (In.Leap >= 0.f) Boarding(In);
		HurtLayer(1.f, In.bRiding ? 0.7f : 1.f);
	}

	/** Saut à bord. Haut : il s'agrippe des deux mains, en lâche une, gigote, et se hisse. Bas : il court en l'air, arrive du bout des bottes et mouline pour ne pas tomber. */
	void FAnimator::Boarding(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Gun = L(EPiece::Arme);
		FLayer& JG = L(EPiece::JambeG); FLayer& JD = L(EPiece::JambeD);
		const ArcRide::FBoard& Beat = ArcRide::Board(In.bHighBoard);
		const float T = In.Leap, Fly = Sat(T / Beat.Fly), Hold = Sat((T - Beat.Fly) / Beat.Hold), Over = Sat((T - Beat.Fly - Beat.Hold) / Beat.Over);
		const float Land = T - Beat.End();
		if (In.bHighBoard)
		{
			const float Hung = Ramp(Fly, 0.75f, 1.f) * (1.f - Ramp(Over, 0.f, 0.4f));
			const float Up = Ramp(Fly, 0.1f, 0.8f) * (1.f - Ramp(Over, 0.15f, 0.8f));
			const float Slip = Bump(Hold, 0.22f, 0.74f);
			const float Swing = Wobble(T - Beat.Fly, 9.f, 2.2f);
			R.PivotZ = ArcRide::HangLow * Hung; // il se balance sous ses mains
			R.Rot(20.f * Fly * (1.f - Ramp(Fly, 0.7f, 1.f)) + 20.f * Swing * Hung, 24.f * Slip, 15.f * Slip * Hung);
			AG.Rot(-172.f * Up, 0.f, -8.f * Up);
			AD.Rot(-172.f * Up * (1.f - Slip) + 60.f * std::sin(T * 19.f) * Slip, 0.f, 8.f * Up - 74.f * Slip);
			H.Rot(-20.f * Hung + 34.f * Slip, 0.f, 9.f * std::sin(T * 13.f) * Slip);
			const float Kick = Hung * (0.55f + 0.45f * Slip);
			JG.Rot(28.f * Bump(Fly, 0.f, 1.f) + 44.f * std::sin(T * 21.f) * Kick, 0.f, 0.f);
			JD.Rot(-34.f * Bump(Fly, 0.f, 1.f) - 44.f * std::sin(T * 21.f) * Kick, 0.f, 0.f);
			B.Squash(1.f + 0.13f * Hung - 0.2f * Bump(T - Beat.Fly, 0.f, 0.16f));
			// le rétablissement : le ventre sur le bord, une botte, puis l'autre
			const float Haul = Bump(Over, 0.1f, 0.95f);
			B.Rot(46.f * Haul, 0.f, 0.f); H.Rot(-34.f * Haul, 0.f, 0.f);
			AG.Rot(-46.f * Haul, 0.f, 0.f); AD.Rot(-46.f * Haul, 0.f, 0.f);
			JD.Rot(-88.f * Bump(Over, 0.25f, 0.8f), 0.f, -22.f * Haul); JG.Rot(38.f * Bump(Over, 0.1f, 0.7f) - 56.f * Bump(Over, 0.6f, 1.f), 0.f, 0.f);
			Gun.Scale(1.f - 0.98f * Ramp(Fly, 0.f, 0.3f) * (1.f - Ramp(Over, 0.75f, 1.f))); // il lui faut ses deux mains
			if (T > Beat.Fly * 0.8f && Over < 0.7f) Face = EFace::Peur;
		}
		else
		{
			const float Air = Bump(Fly, 0.f, 1.f), Run = std::sin(T * 24.f);
			const float Edge = Ramp(Fly, 0.85f, 1.f) * (1.f - Ramp(Over, 0.f, 0.35f));
			const float Tip = Edge * std::sin(Hold * Tau * 1.25f); // en arrière, en avant, et encore un peu en arrière
			R.Rot(16.f * Air - 17.f * Tip + 30.f * Bump(Over, 0.f, 1.f), 0.f, 0.f);
			B.Rot(-9.f * Tip, 0.f, 7.f * std::sin(T * 11.f) * Edge);
			H.Rot(-12.f * Air + 16.f * Tip, 0.f, 0.f);
			JG.Rot(52.f * Run * Air, 0.f, 0.f);
			JD.Rot(-52.f * Run * Air - 46.f * Edge * (0.5f + 0.5f * std::sin(T * 15.f)), 0.f, 0.f);
			AG.Rot(-95.f * Air - 620.f * Hold * Edge, 0.f, 34.f * Edge + 20.f * Air);
			AD.Rot(-95.f * Air - 560.f * Hold * Edge - 40.f * Edge, 0.f, -34.f * Edge - 20.f * Air);
			B.Squash(1.f - 0.16f * Bump(T - Beat.Fly, 0.f, 0.16f));
			if (T > Beat.Fly * 0.7f && Over < 0.6f) Face = EFace::Peur;
		}
		B.Squash(1.f - 0.3f * Bump(Land, -0.05f, 0.34f)); // il s'écrase un peu, puis se redresse
		if (Land > 0.05f) Face = EFace::Attaque;
	}

	/** Squelette : pantin raide ; sa tête tourne toute seule, il lance son os. */
	void FAnimator::Squelette(const FInput& In)
	{
		FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Bone = L(EPiece::Arme);
		FLayer& Jaw = L(EPiece::Machoire);
		if (Dead >= 0.f)
		{
			// Il se disloque : chaque os tombe de son côté, la tête rebondit et roule.
			const float T = Dead;
			B.Move(0.f, 0.f, Drop(T - 0.08f, 34.f, 0.3f) - 34.f);
			B.Rot(75.f * Ramp(T, 0.12f, 0.4f), 0.f, 14.f * Ramp(T, 0.1f, 0.4f));
			const float Down = Ramp(T, 0.12f, 0.4f);
			H.Move(-65.f * Down, 0.f, 40.f * Bump(T, 0.f, 0.4f) + 35.f * std::fabs(std::sin(T * 7.f)) * std::exp(-T * 2.6f) * (T > 0.35f ? 1.f : 0.f));
			H.Rot(0.f, 0.f, 330.f * Ramp(T, 0.2f, 1.3f));
			H.Y += 95.f * Ramp(T, 0.2f, 1.3f);
			Jaw.Rot(30.f * std::fabs(std::sin(T * 14.f)) * std::exp(-T * 1.5f), 0.f, 0.f);
			AG.Move(-30.f * Down, -42.f * Ramp(T, 0.f, 0.4f), -12.f * Down); AG.Rot(-60.f * Down, -70.f * Down, 0.f);
			AD.Move(-30.f * Down, 46.f * Ramp(T, 0.f, 0.4f), -12.f * Down); AD.Rot(-60.f * Down, 80.f * Down, 0.f);
			Bone.Rot(80.f * Down, 200.f * Down, 0.f);
			L(EPiece::JambeG).Rot(0.f, 0.f, -86.f * Ramp(T, 0.1f, 0.36f)); L(EPiece::JambeG).Move(0.f, -12.f * Down, 9.f * Down);
			L(EPiece::JambeD).Rot(-88.f * Ramp(T, 0.14f, 0.42f), 0.f, 0.f); L(EPiece::JambeD).Move(0.f, 10.f * Down, 9.f * Down);
			Melt(In, 0.6f);
			return;
		}
		const float I = 1.f - Move;
		Biped({22.f, 20.f, 5.f, 6.f, 9.f, 12.f}, Move);
		Breathe(0.012f, 2.4f, I);
		const float C = std::cos(Phase * Tau);
		AG.Rot(34.f * C * Move, 0.f, 6.f * Move);
		AD.Rot(-24.f * C * Move, 0.f, -6.f * Move);
		H.Rot(0.f, 0.f, 9.f * std::sin(Phase * Tau * 2.f) * Move);
		AG.Rot(-150.f * BurnW, 0.f, 20.f * std::sin(Time * 22.f) * BurnW);
		AD.Rot(-150.f * BurnW, 0.f, -20.f * std::sin(Time * 22.f) * BurnW);
		// la mâchoire claque sans arrêt
		Jaw.Rot(7.f * std::fabs(std::sin(Time * 9.f)) * Sat(Noise(0.9f, 5.f) * 3.f), 0.f, 0.f);

		if (I > 0.5f && Act == EAct::Aucun)
		{
			H.Rot(0.f, 14.f * Noise(0.8f, 1.f) * I, 7.f * Noise(0.7f, 3.f) * I);
			const float G = Gag(6.f, 0.9f, 0.55f);
			if (G >= 0.f)
			{
				// la tête fait un tour complet et se recale d'un coup sec
				H.Rot(0.f, 372.f * Ramp(G, 0.f, 0.72f) - 12.f * Ramp(G, 0.78f, 0.9f), 0.f);
				if (G > 0.95f) H.Yaw -= 360.f;
				H.Move(0.f, 0.f, 10.f * Bump(G, 0.f, 0.8f));
			}
		}

		// Attaque : grand moulinet, l'os part (celui du projectile), un nouveau repousse dans la main.
		const FStrike S = Strike(EAct::Attaque, 0.16f, 0.4f);
		B.Rot(-15.f * S.Arm + 20.f * S.Hit, 38.f * S.Arm - 40.f * S.Hit, 0.f);
		B.Squash(1.f + 0.05f * S.Arm - 0.08f * S.Hit);
		H.Rot(4.f * S.Arm - 12.f * S.Hit, -34.f * S.Arm + 36.f * S.Hit, 10.f * S.Arm);
		AD.Rot(-165.f * S.Arm - 75.f * S.Hit, 0.f, -62.f * S.Arm);
		AG.Rot(-70.f * S.Arm + 35.f * S.Hit, 0.f, 14.f * S.Arm);
		Bone.Rot(-30.f * S.Arm + 30.f * S.Hit, 0.f, 9.f * std::sin(Time * 40.f) * S.Arm);
		L(EPiece::JambeG).Move(14.f * S.Hit, 0.f, 10.f * S.Arm);
		Jaw.Rot(24.f * S.Hit, 0.f, 0.f);
		if (S.After >= 0.f) Bone.Scale(S.After < 0.45f ? 0.01f : Ramp(S.After, 0.45f, 0.62f) + 0.3f * Bump(S.After, 0.55f, 0.75f));

		HurtLayer(1.f, 1.f);
		if (HurtAge < 0.7f)
		{
			// la tête saute du cou, regarde de travers et retombe
			H.Move(0.f, 0.f, 34.f * Bump(HurtAge, 0.f, 0.34f) * HurtPower);
			H.Rot(0.f, 200.f * Ramp(HurtAge, 0.f, 0.3f) * (1.f - Ramp(HurtAge, 0.42f, 0.62f)) * HurtPower, 0.f);
			Jaw.Rot(28.f * Bump(HurtAge, 0.f, 0.4f), 0.f, 0.f);
		}
	}

	/** Armure creuse : lourde et solennelle, mais le casque flotte et n'en fait qu'à sa tête. */
	void FAnimator::Armure(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Axe = L(EPiece::Arme);
		if (Dead >= 0.f)
		{
			// Plus personne dedans : gants, plastron puis casque tombent l'un après l'autre et sonnent creux.
			const float T = Dead;
			const float Shake = T < 0.25f ? std::sin(T * 80.f) * 3.f : 0.f;
			R.Move(0.f, Shake, 0.f);
			AG.Move(0.f, -18.f * Ramp(T, 0.15f, 0.5f), Drop(T - 0.15f, 44.f, 0.45f) - 44.f);
			AD.Move(0.f, 18.f * Ramp(T, 0.22f, 0.6f), Drop(T - 0.22f, 44.f, 0.45f) - 44.f);
			Axe.Rot(0.f, 0.f, 84.f * Ramp(T, 0.25f, 0.6f));
			B.Move(0.f, 0.f, Drop(T - 0.3f, 22.f, 0.35f) - 22.f);
			B.Rot(0.f, 0.f, 7.f * Wobble(T - 0.45f, 17.f, 2.5f));
			// le casque reste suspendu, regarde en bas, puis tombe
			const float Fall = Ramp(T, 0.7f, 0.72f);
			H.Rot(28.f * Bump(T, 0.3f, 0.75f), 0.f, 0.f);
			H.Move(60.f * Ramp(T, 0.75f, 1.2f), 0.f, (Drop(T - 0.72f, 26.f, 0.55f) - 26.f) * Fall + 14.f * Bump(T, 0.3f, 0.7f));
			H.Move(12.f * Fall, 0.f, -92.f * Ramp(T, 0.85f, 1.1f));
			H.Rot(260.f * Ramp(T, 0.8f, 1.5f), 0.f, 0.f);
			L(EPiece::JambeG).Rot(0.f, -35.f * Ramp(T, 0.3f, 0.6f), 0.f);
			L(EPiece::JambeD).Rot(0.f, 35.f * Ramp(T, 0.3f, 0.6f), 0.f);
			Melt(In, 0.65f);
			return;
		}
		const float I = 1.f - Move;
		Biped({26.f, 17.f, 7.f, 7.f, 8.f, 10.f}, Move);
		Breathe(0.012f, 1.7f, I);
		// casque : flotte au-dessus du col et arrive toujours en retard
		H.Move(0.f, 0.f, 3.5f * std::sin(Time * 2.1f) + 4.f * std::sin(Phase * Tau * 2.f - 1.2f) * Move);
		H.Rot(0.f, 12.f * Noise(0.6f, 1.f) * I, HatTilt.X * 0.6f);
		const float C = std::cos(Phase * Tau);
		AG.Move(-16.f * C * Move, 0.f, 4.f * Move + 2.f * std::sin(Time * 1.7f + 1.f));
		AD.Move(14.f * C * Move, 0.f, 5.f * Move + 2.f * std::sin(Time * 1.7f));
		Axe.Rot(14.f * Move + 5.f * std::sin(Phase * Tau * 2.f) * Move, 0.f, 0.f);
		AG.Move(0.f, 0.f, (60.f + 10.f * std::sin(Time * 24.f)) * BurnW);

		if (I > 0.5f && Act == EAct::Aucun)
		{
			const float G = Gag(7.f, 1.3f, 0.2f);
			if (G >= 0.f)
			{
				// le casque glisse de travers ; il le redresse d'une tape
				const float Slip = Ramp(G, 0.f, 0.5f) * (1.f - Ramp(G, 0.72f, 0.78f));
				H.Rot(0.f, 0.f, 32.f * Slip + 9.f * Wobble((G - 0.75f) * 1.3f, 30.f, 6.f));
				H.Move(0.f, 9.f * Slip, -5.f * Slip);
				AG.Move(22.f * Bump(G, 0.45f, 0.95f), 26.f * Bump(G, 0.45f, 0.95f), 100.f * Bump(G, 0.45f, 0.95f));
			}
		}

		// Attaque : la hache monte très haut derrière, puis s'abat ; le casque suit avec un temps de retard.
		const FStrike S = Strike(EAct::Attaque, 0.22f, 0.45f);
		B.Rot(-15.f * S.Arm + 27.f * S.Hit, 20.f * S.Arm - 24.f * S.Hit, 0.f);
		B.Squash(1.f + 0.07f * S.Arm - 0.13f * S.Hit - 0.1f * Wobble(S.After, 30.f, 9.f));
		R.Move(-10.f * S.Arm + 24.f * S.Hit, 0.f, 0.f);
		AD.Move(-26.f * S.Arm + 62.f * S.Hit, -18.f * S.Arm - 38.f * S.Hit, 96.f * S.Arm - 16.f * S.Hit);
		Axe.Rot(-48.f * S.Arm + 98.f * S.Hit - Axe.Pitch * MinOf(1.f, S.Arm + S.Hit), 0.f, 4.f * std::sin(Time * 45.f) * S.Arm);
		AG.Move(26.f * S.Arm - 22.f * S.Hit, 0.f, 34.f * S.Arm);
		L(EPiece::JambeG).Move(24.f * S.Hit, 0.f, 22.f * S.Arm);
		const float Late = S.After >= 0.f ? 1.f - Ramp(S.After, 0.02f, 0.2f) : 0.f;
		H.Move(-20.f * Late * S.Hit, 0.f, 22.f * Late * S.Hit + 8.f * S.Arm);
		H.Rot(18.f * S.Arm - 20.f * S.Hit - 25.f * Late * S.Hit, 0.f, 0.f);

		HurtLayer(1.f, 0.6f);
		if (HurtAge < 0.75f)
		{
			// le casque tourne comme une toupie
			const float K = Ramp(HurtAge, 0.f, 0.6f);
			H.Rot(0.f, (HurtPower > 0.7f ? 720.f : 360.f) * (1.f - (1.f - K) * (1.f - K)), 0.f);
			H.Move(0.f, 0.f, 16.f * Bump(HurtAge, 0.f, 0.55f));
		}
	}

	/** Feu follet : tout en pâte molle ; il gonfle, il crache, il se dégonfle comme un ballon. */
	void FAnimator::Follet(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps);
		if (Dead >= 0.f)
		{
			// Ballon percé : il part en vrille, rapetisse et finit en « pouf ».
			const float T = Dead;
			const float K = Ramp(T, 0.1f, 1.15f);
			const float A = T * 15.f;
			R.Move(std::sin(A) * 75.f * Bump(T, 0.05f, 1.2f), std::cos(A * 0.8f) * 60.f * Bump(T, 0.05f, 1.2f), 85.f * Bump(T, 0.f, 1.2f));
			B.Rot(0.f, T * 900.f * (1.f - K * 0.4f), 60.f * std::sin(A));
			B.Squash(1.f + 0.35f * std::sin(T * 34.f) * (1.f - K));
			B.Scale(Mix(1.15f, 0.12f, K));
			if (T > 1.15f) R.Scale(T < 1.25f ? 2.2f : 0.001f);
			(void)In;
			return;
		}
		const float T = Time;
		R.Move(0.f, 7.f * std::sin(T * 1.6f), 13.f * std::sin(T * 2.6f));
		// flamme : elle s'étire en montant, s'écrase en descendant, et penche derrière quand il avance
		B.Squash(1.f + 0.09f * std::cos(T * 2.6f) + 0.05f * std::sin(T * 11.f));
		B.Rot(-6.f * std::sin(T * 2.1f), 5.f * std::sin(T * 1.3f), 8.f * std::sin(T * 1.9f));
		B.Rot(16.f * Move, 0.f, 0.f);
		B.SX *= 1.f + 0.12f * Move;
		if (Act == EAct::Aucun && Move < 0.5f)
		{
			const float G = Gag(5.f, 0.9f, 0.1f);
			if (G >= 0.f)
			{
				// pirouette de contentement
				B.Rot(0.f, 360.f * Ramp(G, 0.05f, 0.9f), 0.f);
				R.Move(0.f, 0.f, 26.f * Bump(G, 0.f, 1.f));
				if (Face == EFace::Neutre) Face = EFace::Content;
			}
		}
		const FStrike S = Strike(EAct::Attaque, 0.1f, 0.4f);
		B.Scale(1.f + 0.42f * S.Arm - 0.18f * S.Hit); // il inspire jusqu'à doubler
		B.Squash(1.f + 0.04f * std::sin(T * 60.f) * S.Arm - 0.35f * Wobble(S.After, 24.f, 6.f));
		B.Rot(-22.f * S.Arm + 34.f * S.Hit, 0.f, 0.f);
		R.Move(-22.f * S.Arm + 12.f * S.Hit - 45.f * Bump(S.After, 0.02f, 0.5f), 0.f, 10.f * S.Arm);
		HurtLayer(1.f, 1.5f);
		if (HurtAge < 0.5f) B.Rot(0.f, 0.f, 40.f * Wobble(HurtAge, 22.f, 6.f) * HurtPower);
	}

	/** Mutant toxique : un gros sac mou qui se dandine et a toujours un peu mal au ventre. */
	void FAnimator::Mutant(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD);
		if (Dead >= 0.f)
		{
			// Il gonfle, gonfle... et s'effondre en crêpe.
			const float T = Dead;
			const float Up = Ramp(T, 0.f, 0.5f) * (1.f - Ramp(T, 0.52f, 0.6f));
			B.Scale(1.f + 0.38f * Up + 0.03f * std::sin(T * 50.f) * Up);
			const float Flat = Ramp(T, 0.52f, 0.66f);
			B.SZ *= Mix(1.f, 0.2f, Flat) * (1.f + 0.9f * Wobble(T - 0.62f, 22.f, 4.5f) * Flat * 0.4f);
			B.SX *= Mix(1.f, 1.5f, Flat);
			B.SY *= Mix(1.f, 1.5f, Flat);
			AG.Rot(0.f, 0.f, 95.f * Up + 35.f * Flat); AD.Rot(0.f, 0.f, -95.f * Up - 35.f * Flat);
			L(EPiece::JambeG).Move(0.f, -16.f * Flat, 0.f); L(EPiece::JambeD).Move(0.f, 16.f * Flat, 0.f);
			Melt(In, 0.7f);
			return;
		}
		const float I = 1.f - Move;
		Biped({15.f, 14.f, 4.f, 7.f, 14.f, 9.f}, Move);
		Breathe(0.035f, 2.1f, I);
		const float P = Phase * Tau;
		// les bras ballants et le ventre arrivent après le reste
		AG.Rot(22.f * std::cos(P - 0.7f) * Move, 0.f, (14.f + 10.f * std::sin(P - 0.7f)) * Move);
		AD.Rot(-22.f * std::cos(P - 0.7f) * Move, 0.f, (-14.f + 10.f * std::sin(P - 0.7f)) * Move);
		B.Squash(1.f + Jelly.X * 0.35f);
		AG.Rot(-140.f * BurnW, 0.f, 25.f * std::sin(Time * 23.f) * BurnW);
		AD.Rot(-140.f * BurnW, 0.f, 25.f * std::sin(Time * 23.f) * BurnW);
		if (I > 0.5f && Act == EAct::Aucun)
		{
			B.Rot(0.f, 0.f, 4.f * std::sin(Time * 1.4f) * I);
			const float G = Gag(6.f, 1.2f, 0.7f);
			if (G >= 0.f)
			{
				// un rot : le ventre se serre, il se redresse, tout content
				const float Squeeze = Bump(G, 0.f, 0.55f);
				B.Squash(1.f - 0.14f * Squeeze + 0.22f * Bump(G, 0.5f, 0.72f));
				AG.Rot(-45.f * Squeeze, 0.f, -20.f * Squeeze); AD.Rot(-45.f * Squeeze, 0.f, 20.f * Squeeze);
				if (G > 0.5f && Face == EFace::Neutre) Face = EFace::Content;
			}
		}
		// Attaque : il se remplit, penche en arrière, puis vomit de tout son corps.
		const FStrike S = Strike(EAct::Attaque, 0.24f, 0.5f);
		B.Squash(1.f - 0.13f * S.Arm + 0.18f * S.Hit);
		B.Scale(1.f + 0.13f * S.Arm);
		B.Rot(-19.f * S.Arm + 33.f * S.Hit, 0.f, 3.f * std::sin(Time * 38.f) * S.Arm);
		R.Move(-8.f * S.Arm + 12.f * S.Hit, 0.f, 0.f);
		B.Squash(1.f - 0.25f * Wobble(S.After, 24.f, 7.f));
		AG.Rot(-40.f * S.Arm + 70.f * S.Hit, 0.f, -18.f * S.Arm + 22.f * S.Hit);
		AD.Rot(-40.f * S.Arm + 70.f * S.Hit, 0.f, 18.f * S.Arm - 22.f * S.Hit);
		// Pouvoir : bras au ciel, il saute à pieds joints dans l'eau.
		if (Act == EAct::Pouvoir && ActAge < 0.9f)
		{
			const float T = ActAge;
			const float U = Bump(T, 0.f, 0.36f);
			R.Move(0.f, 0.f, 52.f * U);
			AG.Rot(-20.f * U, 0.f, 150.f * U); AD.Rot(-20.f * U, 0.f, -150.f * U);
			B.Squash(1.f + 0.2f * U - 0.45f * Wobble(T - 0.34f, 20.f, 6.f));
		}
		HurtLayer(1.f, 0.9f);
	}

	/** Anguillard : un ressort ; il ondule, se love, et mord comme une tapette à souris. */
	void FAnimator::Anguille(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		if (Dead >= 0.f)
		{
			// Raide comme une planche, il bascule, puis deux petits sauts de poisson hors de l'eau.
			const float T = Dead;
			B.Squash(1.f + 0.2f * Ramp(T, 0.f, 0.1f) * (1.f - Ramp(T, 0.5f, 0.7f)));
			const float K = Sat((T - 0.22f) / 0.38f);
			R.Rot(0.f, 0.f, 88.f * K * K);
			const float Flop = Bump(T, 0.75f, 0.98f) + 0.6f * Bump(T, 1.12f, 1.3f);
			R.Move(0.f, 0.f, 22.f * Ramp(T, 0.3f, 0.6f) + 42.f * Flop);
			H.Rot(0.f, 0.f, -55.f * Flop);
			B.Squash(1.f - 0.18f * Wobble(T - 0.6f, 30.f, 9.f));
			Melt(In, 0.65f);
			return;
		}
		const float I = 1.f - Move;
		const float P = Phase * Tau;
		// il ondule : le corps part d'un côté, la tête compense avec un quart de temps de retard
		R.Rot(9.f * Move, 15.f * std::cos(P) * Move, 0.f);
		R.Move(0.f, 15.f * std::sin(P) * Move, 0.f);
		B.Rot(0.f, 0.f, 14.f * std::sin(P) * Move + 5.f * std::sin(Time * 1.8f) * I);
		B.Squash(1.f + 0.07f * std::sin(P * 2.f) * Move + 0.03f * std::sin(Time * 2.6f) * I);
		H.Rot(-8.f * Move, -13.f * std::cos(P - 0.8f) * Move, -20.f * std::sin(P - 0.8f) * Move - 8.f * std::sin(Time * 1.8f - 0.9f) * I);
		R.Move(0.f, 0.f, -16.f * Water * (0.5f + 0.5f * std::sin(P)) * Move);
		if (I > 0.5f && Act == EAct::Aucun)
		{
			H.Rot(0.f, 20.f * Noise(0.9f, 2.f) * I, 0.f);
			const float G = Gag(5.2f, 1.f, 0.45f);
			if (G >= 0.f)
			{
				// il se grandit pour voir par-dessus les autres
				const float E = Ramp(G, 0.f, 0.25f) * (1.f - Ramp(G, 0.75f, 1.f));
				B.Squash(1.f + 0.2f * E);
				H.Rot(8.f * E, 42.f * std::sin(G * 12.f) * E, 0.f);
			}
		}
		const float Panic = std::sin(Time * 21.f) * BurnW;
		R.Rot(0.f, 0.f, 13.f * Panic);
		H.Rot(0.f, 0.f, -20.f * Panic);

		const FStrike S = Strike(EAct::Attaque, 0.12f, 0.35f);
		B.Squash(1.f - 0.30f * S.Arm + 0.14f * S.Hit);
		R.Rot(-13.f * S.Arm + 44.f * S.Hit, 0.f, 0.f);
		R.Move(-18.f * S.Arm + 26.f * S.Hit, 0.f, 0.f);
		H.Rot(-6.f * S.Arm - 34.f * S.Hit, 0.f, 9.f * std::sin(Time * 34.f) * S.Arm);
		H.Move(16.f * S.Hit, 0.f, 0.f);
		B.Squash(1.f - 0.2f * Wobble(S.After, 30.f, 8.f));
		// Pouvoir : toute raide, elle se charge et grésille.
		if (Act == EAct::Pouvoir && ActAge < 0.9f)
		{
			const float E = 1.f - Ramp(ActAge, 0.55f, 0.9f);
			B.Squash(1.f + (0.22f + 0.07f * std::sin(ActAge * 100.f)) * E);
			R.Move(0.f, 4.f * std::sin(ActAge * 87.f) * E, 0.f);
			H.Rot(-26.f * E, 0.f, 9.f * std::sin(ActAge * 95.f) * E);
		}
		HurtLayer(1.f, 1.2f);
	}

	/** Ogre : chaque pas pèse une tonne ; il frappe si fort que sa massue reste coincée. */
	void FAnimator::Ogre(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Club = L(EPiece::Arme);
		if (Dead >= 0.f)
		{
			// Il chancelle en moulinant des bras, puis tombe assis et à la renverse, avec un rebond du ventre.
			const float T = Dead;
			const float Tot = Bump(T, 0.f, 0.75f);
			R.Rot(0.f, 0.f, 9.f * std::sin(T * 13.f) * Tot);
			const float K = Sat((T - 0.5f) / 0.45f);
			const float Bounce = T > 0.95f ? 7.f * std::fabs(std::sin((T - 0.95f) * 11.f)) * std::exp(-(T - 0.95f) * 4.5f) : 0.f;
			R.Rot(14.f * Bump(T, 0.05f, 0.5f) - 86.f * K * K + Bounce, 0.f, 0.f);
			R.Move(0.f, 0.f, 85.f * K * K);
			B.Squash(1.f - 0.18f * Wobble(T - 0.95f, 20.f, 5.f));
			const float Mill = T * 620.f * Tot;
			AG.Rot(-Mill - 70.f * K, 0.f, 30.f * Tot + 45.f * K); AD.Rot(-Mill * 0.8f - 70.f * K, 0.f, -30.f * Tot - 45.f * K);
			Club.Rot(0.f, 0.f, 45.f * K);
			H.Rot(-18.f * Tot + 14.f * Wobble(T - 0.95f, 16.f, 4.f), 0.f, 0.f);
			L(EPiece::JambeG).Rot(-24.f * Bump(T, 0.9f, 1.4f), 0.f, 0.f); L(EPiece::JambeD).Rot(-18.f * Bump(T, 0.95f, 1.5f), 0.f, 0.f);
			Melt(In, 0.7f);
			return;
		}
		const float I = 1.f - Move;
		const float P = Phase * Tau;
		Biped({42.f, 34.f, 8.f, 11.f, 9.f, 9.f}, Move);
		// à chaque pose de pied, tout le corps s'enfonce puis remonte
		const float Step = std::exp(-Fract(Phase * 2.f) * 7.f) * Move;
		B.Squash(1.f - 0.08f * Step);
		H.Move(0.f, 0.f, -9.f * Step);
		Breathe(0.022f, 1.5f, I);
		AG.Rot(24.f * std::cos(P) * Move, 0.f, 6.f * Move + 2.f * std::sin(Time * 1.5f));
		AD.Rot(-12.f * std::cos(P) * Move, 0.f, -2.f * std::sin(Time * 1.5f));
		H.Rot(0.f, 12.f * Noise(0.5f, 1.f) * I, 0.f);
		AG.Rot(-120.f * BurnW, 0.f, 25.f * std::sin(Time * 19.f) * BurnW);
		if (I > 0.5f && Act == EAct::Aucun)
		{
			const float G = Gag(7.5f, 1.8f, 0.35f);
			if (G >= 0.f)
			{
				// il se gratte le ventre, l'air satisfait
				const float E = Ramp(G, 0.f, 0.2f) * (1.f - Ramp(G, 0.8f, 1.f));
				AG.Rot((-48.f + 9.f * std::sin(G * 50.f)) * E, 0.f, -42.f * E);
				H.Rot(-8.f * E, 0.f, 11.f * E);
				if (Face == EFace::Neutre) Face = EFace::Content;
			}
		}
		// Attaque : il se cambre, la massue tout en haut, saute presque... et écrase.
		const FStrike S = Strike(EAct::Attaque, 0.5f, 0.55f);
		const float Q = std::sin(Time * 30.f) * S.Arm;
		B.Rot(-20.f * S.Arm + 34.f * S.Hit, 9.f * S.Arm, 1.5f * Q);
		B.Squash(1.f + 0.10f * S.Arm - 0.17f * S.Hit - 0.13f * Wobble(S.After, 22.f, 6.f));
		R.Move(-14.f * S.Arm + 26.f * S.Hit, 0.f, S.Hit > 0.f && S.After < 0.f ? 22.f : 0.f);
		AD.Rot(-178.f * S.Arm - 62.f * S.Hit, 0.f, 10.f * S.Arm + 14.f * S.Hit);
		AG.Rot(-165.f * S.Arm - 55.f * S.Hit, 0.f, -16.f * S.Arm - 22.f * S.Hit);
		Club.Rot(105.f * S.Arm + 125.f * S.Hit, 0.f, 0.f);
		H.Rot(12.f * S.Arm - 26.f * S.Hit, 0.f, 0.f);
		L(EPiece::JambeD).Move(26.f * S.Hit, 0.f, 30.f * S.Arm);
		if (S.After > 0.18f && S.After < 0.62f)
		{
			// la massue est coincée : deux coups secs pour l'arracher
			const float Tug = std::fabs(std::sin((S.After - 0.18f) / 0.44f * Tau * 0.5f * 2.f));
			B.Rot(-9.f * Tug, 0.f, 4.f * Tug);
			B.Squash(1.f + 0.07f * Tug);
			H.Rot(-6.f * Tug, 0.f, 0.f);
		}
		HurtLayer(1.f, 0.45f);
	}

	// ---------------------------------------------------------------------------------------------
	// Les boss
	// ---------------------------------------------------------------------------------------------

	/** Tentacule de la Matriarche : trois segments, chacun suit le précédent avec un temps de retard. */
	void FAnimator::Tentacule(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& A = L(EPiece::Corps); FLayer& M = L(EPiece::Milieu); FLayer& E = L(EPiece::Bout);
		if (Dead >= 0.f)
		{
			// Il se tend de douleur, devient tout mou, et glisse sous l'eau.
			const float T = Dead;
			const float Stiff = Bump(T, 0.f, 0.4f);
			const float Limp = Ramp(T, 0.25f, 0.9f);
			A.Squash(1.f + 0.2f * Stiff);
			A.Rot(6.f * std::sin(T * 40.f) * Stiff + 30.f * Limp, 0.f, 16.f * Limp);
			M.Rot(-20.f * Stiff + 34.f * Limp, 0.f, 18.f * Limp);
			M.Move(0.f, 0.f, -18.f * Limp);
			E.Rot(-40.f * Stiff + 48.f * Limp + 14.f * Wobble(T - 0.8f, 12.f, 2.f), 0.f, 0.f);
			R.Move(0.f, 0.f, -520.f * Ramp(T, 1.0f, In.DeathTime - 0.1f));
			return;
		}
		// Il jaillit en tire-bouchon, dépasse sa hauteur, puis se pose.
		const float Rise = Ramp(Life, 0.f, 0.38f);
		R.Move(0.f, 0.f, -470.f * (1.f - Rise) + 55.f * Bump(Life, 0.28f, 0.7f));
		R.Rot(0.f, -300.f * (1.f - Ramp(Life, 0.f, 0.7f)), 0.f);
		A.Squash(1.f + 0.30f * Wobble(Life - 0.25f, 15.f, 4.f));

		const float T = Time * 1.9f;
		const FStrike S = Strike(EAct::Attaque, 0.28f, 0.6f);
		const float Calm = 1.f - MinOf(1.f, S.Arm + S.Hit);
		A.Rot(7.f * std::sin(T) * Calm, 9.f * std::sin(T * 0.5f) * Calm, 8.f * std::cos(T * 0.8f) * Calm);
		M.Rot(13.f * std::sin(T - 0.9f) * Calm, 0.f, 12.f * std::cos(T * 0.8f - 0.9f) * Calm);
		E.Rot(24.f * std::sin(T - 1.9f) * Calm, 0.f, 20.f * std::cos(T * 0.8f - 1.9f) * Calm);
		if (Act == EAct::Aucun)
		{
			const float G = Gag(6.f, 1.5f, 0.6f);
			if (G >= 0.f)
			{
				// coucou !
				const float K = Bump(G, 0.f, 1.f);
				M.Rot(-10.f * K, 0.f, 0.f);
				E.Rot(-30.f * K, 0.f, 46.f * std::sin(G * 28.f) * K);
			}
		}
		// Coup de fouet : il se cabre en arrière, puis se couche sur toute sa longueur, la pointe en dernier.
		const float Tip = S.After >= 0.f ? Ramp(S.After, 0.f, 0.07f) * S.Hit : 0.f;
		A.Rot(-22.f * S.Arm + 54.f * S.Hit, 0.f, 0.f);
		M.Rot(-30.f * S.Arm + 30.f * S.Hit, 0.f, 0.f);
		M.Move(0.f, 0.f, -16.f * S.Hit - 8.f * S.Arm); // les segments restent emboîtés quand ils plient
		E.Rot(-58.f * S.Arm - 25.f * (S.Hit - Tip) + 12.f * Tip, 0.f, 0.f);
		A.Squash(1.f + 0.10f * S.Arm - 0.08f * S.Hit + 0.12f * Wobble(S.After, 22.f, 5.f));
		M.Squash(1.f + 0.06f * S.Arm + 0.10f * S.Hit);
		E.Rot(9.f * std::sin(Time * 36.f) * S.Arm, 0.f, 0.f);
		if (StunW > 0.01f) M.Rot(0.f, 0.f, 20.f * std::sin(StunAge * 8.f) * StunW);
		if (HurtAge < 0.8f)
		{
			const float H = std::exp(-HurtAge * 5.f) * HurtPower;
			A.Rot(-10.f * H, 0.f, 0.f);
			A.Squash(1.f - 0.18f * std::cos(HurtAge * 24.f) * H);
			M.Rot(-26.f * H, 0.f, 18.f * std::sin(HurtAge * 24.f) * H);
			E.Rot(50.f * std::sin(HurtAge * 22.f) * H, 0.f, 0.f);
		}
	}

	/** La Matriarche : une diva. Sous l'eau, seuls ses yeux et sa couronne dépassent. */
	void FAnimator::Pieuvre(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& Cr = L(EPiece::Couronne);
		const float Low = In.WaterLevel - 165.f;
		const float High = In.WaterLevel - 25.f;
		R.Move(0.f, 0.f, Mix(Low, High, Emerge));
		if (Dead >= 0.f)
		{
			// Grande scène : elle se dresse, chancelle, s'écrase, et coule. Sa couronne flotte une seconde de plus.
			const float T = Dead;
			R.Move(0.f, 0.f, 90.f * Ramp(T, 0.f, 0.3f) * (1.f - Emerge * 0.4f));
			B.Squash(1.f + 0.24f * Bump(T, 0.f, 0.7f) - 0.45f * Ramp(T, 0.7f, 0.85f) + 0.25f * Wobble(T - 0.82f, 18.f, 4.f));
			B.Rot(-12.f * Bump(T, 0.f, 0.8f), 0.f, 12.f * std::sin(T * 9.f) * Bump(T, 0.f, 1.1f));
			const float Sink = Ramp(T, 1.15f, In.DeathTime - 0.05f);
			R.Move(0.f, 0.f, -400.f * Sink);
			Cr.Move(0.f, 0.f, 150.f * Bump(T, 0.55f, 1.15f) + 330.f * Sink * (1.f - Ramp(Sink, 0.8f, 1.f)));
			Cr.Rot(0.f, 540.f * Ramp(T, 0.55f, 1.15f), 14.f * std::sin(T * 6.f));
			return;
		}
		// flottement et respiration lente ; tout son corps est un gros ressort
		R.Move(0.f, 0.f, 13.f * std::sin(Time * 1.3f));
		B.Rot(2.5f * std::sin(Time * 1.1f), 5.f * std::sin(Time * 0.45f), 3.5f * std::sin(Time * 0.8f));
		B.Squash(1.f + 0.035f * std::sin(Time * 1.7f));
		// change d'état : elle jaillit ou replonge avec une éclaboussure de pâte
		if (Boss == EBoss::Surface) B.Squash(1.f + 0.34f * std::cos(BossAge * 9.f) * std::exp(-BossAge * 2.8f));
		if (Boss == EBoss::Immergee && Life > 1.f) B.Squash(1.f - 0.20f * std::exp(-BossAge * 3.f) * std::cos(BossAge * 9.f));
		const float CrownUp = Boss == EBoss::Surface ? 95.f * Bump(BossAge, 0.08f, 0.62f) : 0.f;
		Cr.Move(0.f, 0.f, CrownUp + 3.f * std::sin(Time * 1.7f - 0.8f));
		Cr.Rot(0.f, 200.f * Ramp(BossAge, 0.08f, 0.62f) * (Boss == EBoss::Surface ? 1.f : 0.f), 3.f * std::sin(Time * 0.8f - 1.f));

		if (Act == EAct::Aucun)
		{
			const float G = Gag(8.f, 1.7f, 0.25f);
			if (G >= 0.f && Boss == EBoss::Surface && Face == EFace::Neutre)
			{
				// rire de diva
				const float E = Bump(G, 0.f, 1.f);
				Face = EFace::Content;
				B.Rot(-11.f * E, 0.f, 0.f);
				B.Squash(1.f + 0.06f * std::sin(G * 48.f) * E);
				Cr.Move(0.f, 0.f, 9.f * std::fabs(std::sin(G * 24.f)) * E);
			}
		}
		{
			// Invocation : elle gonfle en se levant, puis tape l'eau de tous ses bras.
			const FStrike S = Strike(EAct::PieuvreInvoque, 0.2f, 0.6f);
			R.Move(0.f, 0.f, 60.f * S.Arm - 30.f * S.Hit);
			B.Squash(1.f + 0.20f * S.Arm - 0.24f * S.Hit - 0.12f * Wobble(S.After, 18.f, 4.f));
			B.Rot(-8.f * S.Arm + 10.f * S.Hit, 0.f, 2.f * std::sin(Time * 40.f) * S.Arm);
			Cr.Move(0.f, 0.f, 45.f * Bump(S.After, 0.f, 0.5f));
		}
		{
			// Encre : le ventre se serre, elle tourne sur elle-même en se vidant.
			const FStrike S = Strike(EAct::PieuvreEncre, 0.3f, 0.7f);
			B.Scale(1.f + 0.13f * S.Arm);
			B.Squash(1.f - 0.18f * S.Hit + 0.04f * std::sin(Time * 45.f) * MinOf(1.f, S.Arm + S.Hit));
			if (S.After >= 0.f && S.After < 1.f) B.Rot(0.f, 360.f * Ramp(S.After, 0.f, 0.95f), 0.f);
		}
		{
			// Crachat : joues gonflées, puis recul de tout le corps.
			const FStrike S = Strike(EAct::PieuvreCrache, 0.12f, 0.45f);
			B.Squash(1.f - 0.12f * S.Arm + 0.10f * S.Hit - 0.12f * Wobble(S.After, 22.f, 6.f));
			B.Rot(-13.f * S.Arm + 21.f * S.Hit, 0.f, 0.f);
			R.Move(-24.f * S.Arm - 40.f * Bump(S.After, 0.f, 0.4f), 0.f, 0.f);
			Cr.Rot(16.f * S.Hit, 0.f, 0.f);
		}
		if (HurtAge < 0.9f)
		{
			// touchée : la couronne saute, elle est outrée
			const float H = std::exp(-HurtAge * 6.f) * HurtPower;
			B.Squash(1.f - 0.12f * std::cos(HurtAge * 25.f) * H);
			B.Rot(-7.f * H, 0.f, 0.f);
			Cr.Move(0.f, 0.f, 38.f * Bump(HurtAge, 0.f, 0.42f) * HurtPower);
			Cr.Rot(0.f, 0.f, 13.f * Wobble(HurtAge, 20.f, 5.f) * HurtPower);
		}
		if (StunW > 0.01f) Cr.Rot(10.f * std::sin(StunAge * 7.f) * StunW, 0.f, 10.f * std::cos(StunAge * 7.f) * StunW);
	}

	/** Vorgath : majestueux en l'air, un gros chien au sol. Le heaume coincé sur sa corne brinquebale. */
	void FAnimator::Dragon(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& N = L(EPiece::Cou); FLayer& H = L(EPiece::Tete);
		FLayer& Helm = L(EPiece::Heaume);
		FLayer& Q1 = L(EPiece::Queue1); FLayer& Q2 = L(EPiece::Queue2); FLayer& Q3 = L(EPiece::Queue3);
		FLayer& WG = L(EPiece::AileG); FLayer& WGB = L(EPiece::AileGBout);
		FLayer& WD = L(EPiece::AileD); FLayer& WDB = L(EPiece::AileDBout);
		FLayer& FL = L(EPiece::JambeAvG); FLayer& FR = L(EPiece::JambeAvD);
		FLayer& BL = L(EPiece::JambeArG); FLayer& BR = L(EPiece::JambeArD);
		// Aile levée de U degrés, repliée vers l'arrière de F ; le bout a sa propre levée.
		auto Wings = [&](float U, float F, float TipU, float TipF)
		{
			WG.Rot(0.f, -F, U);   WGB.Rot(0.f, -TipF, TipU);
			WD.Rot(0.f, F, -U);   WDB.Rot(0.f, TipF, -TipU);
		};

		if (Dead >= 0.f)
		{
			const float T = Dead;
			const float Fall = FallFrom > 1.f ? std::sqrt(2.f * FallFrom / 2600.f) : 0.f;
			R.Move(0.f, 0.f, -MinOf(FallFrom, 1300.f * T * T));
			const float U = T - Fall;            // temps depuis le contact avec le sol
			const float Air = U < 0.f ? 1.f : 0.f;
			R.Rot(26.f * Air * Ramp(T, 0.f, 0.4f), 0.f, 14.f * std::sin(T * 7.f) * Air);
			Wings(55.f * Air + 12.f * std::sin(T * 34.f) * Air, 0.f, 30.f * Air, 0.f);
			if (U >= 0.f)
			{
				// Le cou se dresse pour un dernier « aïe », vacille, puis tout s'étale : cou, menton, ailes.
				const float Flat = Ramp(U, 0.45f, 0.75f);
				const float Rear = Bump(U, 0.f, 0.65f);
				B.Move(0.f, 0.f, -100.f * Flat);
				B.Squash(1.f + 0.07f * Rear - 0.16f * Flat - 0.14f * Wobble(U - 0.72f, 19.f, 5.f));
				N.Rot(-26.f * Rear + 62.f * Flat, 0.f, 13.f * std::sin(U * 12.f) * Rear);
				H.Rot(-20.f * Rear - 52.f * Flat - 9.f * Wobble(U - 0.75f, 22.f, 5.f), 0.f, 13.f * Flat);
				N.Move(0.f, 0.f, -18.f * Flat);
				Wings(20.f * Rear - 26.f * Flat, 12.f * Flat, 12.f * Rear - 6.f * Flat, 0.f);
				FL.Rot(-72.f * Flat, 0.f, 12.f * Flat); FR.Rot(-72.f * Flat, 0.f, -12.f * Flat);
				BL.Rot(70.f * Flat, 0.f, 0.f); BR.Rot(70.f * Flat, 0.f, 0.f);
				Q1.Rot(4.f * Flat, 0.f, 0.f);
				Q3.Rot(-32.f * Bump(U, 0.95f, 1.35f), 0.f, 0.f); // la queue retombe en dernier
				// le heaume se décoince enfin, vole et roule devant lui
				const float Out = Ramp(U, 0.55f, 1.3f);
				Helm.Move(150.f * Out, 25.f * Out, 120.f * Bump(U, 0.55f, 1.05f) - 235.f * Ramp(U, 0.8f, 1.1f));
				Helm.Rot(560.f * Out, 0.f, 0.f);
			}
			Melt(In, 0.5f);
			return;
		}

		const float Air = AirW, Gr = 1.f - AirW;
		const float F = FlapPhase * Tau;
		// ----- En vol -----
		const float Power = Boss == EBoss::Monte ? 1.45f : (Boss == EBoss::Plonge ? 0.15f : 1.f);
		const float Dive = Boss == EBoss::Plonge ? Ramp(BossAge, 0.f, 0.3f) : 0.f;
		const float Beat = std::sin(F);
		Wings((8.f + 32.f * Beat * Power) * Air * (1.f - Dive) + 26.f * Dive,
			48.f * Dive, 24.f * std::sin(F - 0.9f) * Power * Air * (1.f - Dive), 28.f * Dive);
		R.Move(0.f, 0.f, -26.f * Beat * Power * Air * (1.f - Dive)); // l'aile descend, le corps monte
		B.Squash(1.f + 0.035f * std::cos(F) * Air);
		R.Rot(36.f * Dive, 0.f, 0.f);
		N.Rot((9.f + 5.f * std::sin(F - 0.6f)) * Air, 8.f * std::sin(Time * 0.9f) * Air, 0.f);
		H.Rot((-3.f - 6.f * std::sin(F - 1.1f)) * Air - 26.f * Dive, 0.f, 0.f);
		// pattes repliées, qui pédalent un peu : il est trop lourd pour ça
		const float Pad = 9.f * std::sin(F * 2.f) * Air;
		FL.Rot(34.f * Air + Pad, 0.f, 0.f); FR.Rot(34.f * Air - Pad, 0.f, 0.f);
		BL.Rot(46.f * Air - Pad, 0.f, 0.f); BR.Rot(46.f * Air + Pad, 0.f, 0.f);

		// ----- Au sol : ailes repliées, respiration, queue qui balaie comme celle d'un chien -----
		const float Br = std::sin(Time * 1.7f);
		Wings((22.f + 2.5f * Br) * Gr, 58.f * Gr, -14.f * Gr, 62.f * Gr);
		B.Squash(1.f + 0.022f * Br * Gr);
		N.Rot(3.f * std::sin(Time * 1.7f - 0.8f) * Gr, 11.f * Noise(0.6f, 1.f) * Gr, 0.f);
		H.Rot(0.f, 7.f * Noise(0.7f, 2.f) * Gr, 6.f * Noise(0.6f, 4.f) * Gr);
		const float Wag = Time * (Mix(2.3f, 1.5f, Air));
		const float WagA = Mix(15.f, 8.f, Air);
		Q1.Rot(4.f * std::sin(F - 1.4f) * Air, WagA * std::sin(Wag), 0.f);
		Q2.Rot(6.f * std::sin(F - 2.1f) * Air, WagA * 1.2f * std::sin(Wag - 0.8f), 0.f);
		Q3.Rot(8.f * std::sin(F - 2.8f) * Air - 6.f * Gr, WagA * 1.5f * std::sin(Wag - 1.6f), 0.f);
		// Marche : les pattes en diagonale vont ensemble, le corps roule d'une épaule à l'autre, la tête suit en retard.
		const float Gait = Gr * Move, Pivot = Gr * TurnW * (1.f - Move), P = Phase * Tau;
		auto Leg = [&](FLayer& A, float Off)
		{
			const float Up = Max0(std::cos(P + Off));
			A.Rot(-30.f * std::sin(P + Off) * Gait, 0.f, 0.f);
			A.Move(0.f, 0.f, 34.f * Up * Gait + 24.f * Up * Pivot);
		};
		Leg(FL, 0.f); Leg(BR, 0.35f); Leg(FR, 0.5f * Tau); Leg(BL, 0.5f * Tau + 0.35f);
		B.Move(0.f, 0.f, 9.f * std::fabs(std::sin(P)) * Gait);
		B.Rot(2.f * std::sin(P * 2.f) * Gait, 3.f * std::sin(P) * Gait, 4.5f * std::sin(P + 0.4f) * (Gait + 0.5f * Pivot));
		N.Rot((10.f + 5.f * std::sin(P * 2.f - 0.7f)) * Gait, -5.f * std::sin(P - 0.4f) * Gait, 0.f); // cou tendu vers sa proie
		H.Rot((-9.f - 4.f * std::sin(P * 2.f - 1.5f)) * Gait, 0.f, -3.f * std::sin(P) * Gait);
		Wings(3.f * std::sin(P * 2.f - 0.9f) * Gait, 0.f, 4.f * std::sin(P * 2.f - 1.6f) * Gait, 0.f);

		if (Boss == EBoss::Plonge) Face = HurtAge < 0.32f ? Face : EFace::Attaque;
		if (Boss == EBoss::Sol && BossAge < 1.3f)
		{
			// Atterrissage : il s'écrase sur ses pattes, puis s'ébroue ; le heaume claque.
			const float T = BossAge;
			B.Move(0.f, 0.f, -58.f * std::exp(-T * 5.f) * std::cos(T * 12.f));
			B.Squash(1.f - 0.26f * std::exp(-T * 5.f) * std::cos(T * 14.f));
			Wings(34.f * Bump(T, 0.f, 0.45f), 0.f, 20.f * Bump(T, 0.f, 0.45f), 0.f);
			const float Shake = Bump(T, 0.45f, 1.25f);
			H.Rot(6.f * Shake, 0.f, 24.f * std::sin(T * 32.f) * Shake);
			N.Rot(24.f * std::exp(-T * 5.f), 0.f, 6.f * std::sin(T * 32.f - 0.6f) * Shake);
		}
		if (Boss == EBoss::Monte && BossAge < 0.5f)
		{
			B.Squash(1.f - 0.2f * Bump(BossAge, 0.f, 0.16f) + 0.16f * Bump(BossAge, 0.16f, 0.5f));
			B.Rot(-14.f * Bump(BossAge, 0.1f, 0.5f), 0.f, 0.f);
		}

		// ----- Attaques -----
		{
			// Morsure : le cou se replie comme un ressort, puis se détend.
			const FStrike S = Strike(EAct::DragonMorsure, 0.16f, 0.5f);
			N.Rot(-32.f * S.Arm + 58.f * S.Hit, 0.f, 0.f);
			N.Move(-20.f * S.Arm + 45.f * S.Hit, 0.f, 0.f);
			H.Rot(20.f * S.Arm - 42.f * S.Hit, 0.f, 6.f * std::sin(Time * 34.f) * S.Arm);
			B.Rot(-7.f * S.Arm + 9.f * S.Hit, 0.f, 0.f);
			B.Move(-40.f * S.Arm + 55.f * S.Hit, 0.f, 0.f);
			B.Squash(1.f - 0.05f * S.Arm + 0.05f * Wobble(S.After, 24.f, 6.f));
			Wings(16.f * S.Hit, -24.f * S.Hit, 0.f, -20.f * S.Hit);
			if (S.After > 0.2f && S.After < 0.75f) H.Rot(7.f * std::sin(S.After * 34.f), 0.f, 0.f); // il mâchonne
		}
		if (Act == EAct::DragonQueue)
		{
			// Coup de queue : il regarde derrière lui, prend son élan, et fait un tour complet.
			const FStrike S = Strike(EAct::DragonQueue, 0.2f, 0.5f);
			const float Spin = Ramp(ActAge, ActWindup - 0.24f, ActWindup + 0.38f);
			R.Rot(0.f, -28.f * S.Arm * (1.f - Spin) + 360.f * Spin, 0.f);
			N.Rot(0.f, -38.f * S.Arm, 0.f); H.Rot(0.f, -26.f * S.Arm, 0.f);
			const float Out = Bump(ActAge, ActWindup - 0.24f, ActWindup + 0.55f);
			Q1.Rot(0.f, 26.f * S.Arm - 20.f * Out, 0.f); Q2.Rot(0.f, 30.f * S.Arm - 26.f * Out, 0.f); Q3.Rot(0.f, 34.f * S.Arm - 32.f * Out, 0.f);
			B.Squash(1.f - 0.08f * S.Arm);
			B.Rot(0.f, 0.f, -9.f * Out);
			// après le tour, la tête tourne encore un peu
			if (S.After > 0.4f && S.After < 1.3f)
			{
				const float D = Bump(S.After, 0.4f, 1.3f);
				H.Rot(9.f * std::sin(S.After * 14.f) * D, 0.f, 13.f * std::cos(S.After * 14.f) * D);
			}
		}
		for (int J = 0; J < 2; ++J)
		{
			// Coup de griffes : il se dresse, patte ouverte sur le côté, puis fauche devant lui de tout son poids.
			const float Side = J ? 1.f : -1.f;
			const FStrike S = Strike(J ? EAct::DragonGriffeD : EAct::DragonGriffeG, 0.14f, 0.45f);
			FLayer& Paw = J ? FR : FL; FLayer& Stay = J ? FL : FR;
			B.Rot(-15.f * S.Arm + 9.f * S.Hit, Side * (17.f * S.Arm - 26.f * S.Hit), Side * (-9.f * S.Arm + 10.f * S.Hit));
			B.Move(-20.f * S.Arm + 45.f * S.Hit, 0.f, 26.f * S.Arm);
			Paw.Rot(-88.f * S.Arm - 58.f * S.Hit, Side * (34.f * S.Arm - 52.f * S.Hit), Side * (-26.f * S.Arm));
			Paw.Move(18.f * S.Arm + 55.f * S.Hit, Side * 20.f * S.Arm, 34.f * S.Arm);
			Paw.Scale(1.f + 0.2f * S.Arm + 0.24f * S.Hit); // la patte grossit : le coup se lit de loin
			Stay.Rot(14.f * S.Arm - 8.f * S.Hit, 0.f, 0.f); Stay.Move(0.f, 0.f, -22.f * S.Arm);
			BL.Rot(14.f * S.Arm - 9.f * S.Hit, 0.f, 0.f); BR.Rot(14.f * S.Arm - 9.f * S.Hit, 0.f, 0.f);
			N.Rot(6.f * S.Arm - 10.f * S.Hit, Side * (12.f * S.Arm + 14.f * S.Hit), 0.f);
			H.Rot(0.f, Side * 10.f * S.Arm, Side * 8.f * S.Arm);
			Wings(20.f * S.Arm + 8.f * S.Hit, -22.f * S.Arm, 12.f * S.Arm, 0.f);
			Q1.Rot(0.f, Side * (-14.f * S.Arm + 22.f * S.Hit), 0.f);
			B.Squash(1.f + 0.05f * S.Arm - 0.06f * Wobble(S.After, 24.f, 7.f));
		}
		for (int J = 0; J < 2; ++J)
		{
			// Grand souffle : il se remplit d'air, tête du côté où le feu va commencer, puis tout l'avant du corps suit le jet jusqu'au bout.
			const float Side = J ? 1.f : -1.f;
			const EAct Which = J ? EAct::DragonBalaieD : EAct::DragonBalaieG;
			const FStrike S = Strike(Which, BreathTime, 0.35f);
			if (Act != Which) continue;
			const float Aim = Side * BreathHalf * (S.After < 0.f ? -(S.Arm + S.Hit) : 2.f * Sat(S.After / BreathTime) - 1.f) * (S.After < 0.f ? 1.f : S.Hit);
			B.Rot(-6.f * S.Arm + 3.f * S.Hit, 0.26f * Aim, 0.f);
			N.Rot(-30.f * S.Arm + 34.f * S.Hit, 0.42f * Aim, 0.f);
			H.Rot(-6.f * S.Arm - 14.f * S.Hit + 2.f * std::sin(Time * 70.f) * S.Hit, 0.32f * Aim, 0.f);
			B.Scale(1.f + 0.09f * S.Arm);
			B.Squash(1.f + 0.05f * S.Arm - 0.05f * S.Hit);
			B.Move(-20.f * S.Arm - 12.f * S.Hit, 0.f, 0.f); // il recule sous la poussée
			Q1.Rot(0.f, -0.3f * Aim, 0.f); Q2.Rot(0.f, -0.3f * Aim, 0.f);
			Wings(18.f * S.Hit, -14.f * S.Hit, 10.f * S.Hit, 0.f);
			if (S.After >= 0.f && S.After < BreathTime) Face = HurtAge < 0.2f ? Face : EFace::Attaque;
			// à bout de souffle : tête basse, flancs qui battent
			const float Tired = Bump(S.After, BreathTime + 0.1f, BreathTime + 1.55f), Pant = std::sin(S.After * 13.f);
			N.Rot((24.f + 3.f * Pant) * Tired, 0.f, 0.f);
			H.Rot(6.f * Tired, 0.f, 0.f);
			B.Squash(1.f + 0.045f * Pant * Tired);
			B.Move(0.f, 0.f, -16.f * Tired);
			if (S.After > BreathTime + 0.2f && HurtAge >= 0.32f) Face = EFace::Peur;
		}
		{
			// Souffle au sol : grande inspiration qui gonfle le ventre, puis il balaie de gauche à droite.
			const FStrike S = Strike(EAct::DragonSouffleSol, 0.75f, 0.5f);
			N.Rot(-30.f * S.Arm + 36.f * S.Hit, 0.f, 0.f);
			H.Rot(-6.f * S.Arm - 26.f * S.Hit, 0.f, 0.f);
			B.Scale(1.f + 0.07f * S.Arm);
			B.Squash(1.f + 0.05f * S.Arm - 0.06f * S.Hit);
			if (S.After >= 0.f)
			{
				N.Rot(0.f, 24.f * std::sin(S.After * 6.5f) * S.Hit, 0.f);
				H.Rot(2.5f * std::sin(Time * 70.f) * S.Hit, 0.f, 0.f);
				B.Move(-14.f * S.Hit, 0.f, 0.f);
				if (S.After < 0.75f) Face = HurtAge < 0.2f ? Face : EFace::Attaque;
			}
		}
		{
			// Souffle du ciel : même chose, tête vers le bas.
			const FStrike S = Strike(EAct::DragonSouffleCiel, SkyBreathTime, 0.5f);
			// le jet commence près de lui et s'éloigne : la tête se relève avec lui
			N.Rot(-24.f * S.Arm + (58.f - 30.f * Sat(S.After / SkyBreathTime)) * S.Hit, 0.f, 0.f);
			H.Rot(-5.f * S.Arm + 12.f * S.Hit + 2.5f * std::sin(Time * 70.f) * S.Hit, 0.f, 0.f);
			B.Rot(-9.f * S.Arm + 7.f * S.Hit, 0.f, 0.f);
			B.Scale(1.f + 0.06f * S.Arm);
		}
		if (HurtAge < 0.8f)
		{
			const float K = std::exp(-HurtAge * 7.f) * HurtPower;
			N.Rot(-15.f * K, 0.f, 0.f);
			H.Rot(-12.f * K, 0.f, 13.f * Wobble(HurtAge, 24.f, 6.f) * HurtPower);
			B.Squash(1.f - 0.07f * std::cos(HurtAge * 24.f) * K);
		}
		if (In.HealthPct < 0.25f) B.Squash(1.f + 0.02f * std::sin(Time * 6.f)); // essoufflé
		// le heaume : jamais tout à fait immobile
		Helm.Rot(HatTilt.X * 0.8f + 7.f * std::sin(F - 1.f) * Air, 14.f * std::sin(Time * 1.4f), 7.f * std::sin(Time * 2.2f) + HatTilt.X);
		Helm.Move(0.f, 0.f, MinOf(Hat.X, 30.f) * 0.8f);
	}

	/** Micacaël : phase 1, un râleur qui glisse sur son tas ; phase 2 (Colere), un caca volant hors de lui. */
	void FAnimator::Micacael(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD);
		FLayer& Seat = L(EPiece::Lunette); FLayer& Flies = L(EPiece::Mouches);
		const bool bFly = Boss == EBoss::Colere;
		FLayer& U = bFly ? B : L(EPiece::Milieu); // ce qui se penche : le torse à la taille, ou tout le caca
		const float T = Time;
		// les mouches ne le quittent jamais, même mort
		Flies.Rot(0.f, std::fmod(T * (bFly ? 210.f : 120.f), 360.f), 6.f * std::sin(T * 2.3f));
		Flies.Move(0.f, 0.f, 12.f * std::sin(T * 3.1f));
		auto Wings = [&](float Up, float Back, float TipUp)
		{
			L(EPiece::AileG).Rot(0.f, -Back, Up); L(EPiece::AileGBout).Rot(0.f, -Back * 0.6f, TipUp);
			L(EPiece::AileD).Rot(0.f, Back, -Up); L(EPiece::AileDBout).Rot(0.f, Back * 0.6f, -TipUp);
		};
		if (Dead >= 0.f)
		{
			// Il se fige, vacille, puis s'écroule en bouse ; l'auréole reste en l'air un instant et retombe autour.
			const float D = Dead;
			const float Totter = Bump(D, 0.f, 0.9f);
			const float Flat = Ramp(D, 0.8f, 1.05f);
			if (bFly) R.Move(0.f, 0.f, 55.f * (1.f - Ramp(D, 0.35f, 0.8f)));
			R.Rot(-6.f * Totter, 0.f, 11.f * std::sin(D * 12.f) * Totter);
			B.Squash(1.f + 0.16f * Totter);
			B.SZ *= Mix(1.f, 0.34f, Flat) * (1.f + 0.35f * Wobble(D - 1.f, 20.f, 4.5f));
			B.SX *= Mix(1.f, 1.35f, Flat); B.SY *= Mix(1.f, 1.35f, Flat);
			H.Rot(-18.f * Totter + 26.f * Flat, 0.f, 16.f * std::sin(D * 9.f) * Totter);
			AG.Rot(-120.f * Totter + 20.f * Flat, 0.f, 40.f * Totter + 25.f * Flat);
			AD.Rot(-120.f * Totter + 20.f * Flat, 0.f, -40.f * Totter - 25.f * Flat);
			Wings(40.f * Totter - 38.f * Flat, 0.f, 25.f * Totter - 20.f * Flat);
			Seat.Move(20.f * Flat, 0.f, 240.f * Bump(D, 0.75f, 1.45f));
			Seat.Rot(75.f * Ramp(D, 0.8f, 1.4f), 0.f, 0.f);
			Melt(In, 0.7f);
			return;
		}

		const float I = 1.f - Move;
		const float P = Phase * Tau;
		if (bFly)
		{
			// Vol lourd : il tombe un peu entre deux coups d'ailes, et tremble de rage en permanence.
			const float F = T * 9.f;
			R.Move(0.f, 0.f, 52.f + 14.f * std::sin(F - 1.2f));
			R.Rot(11.f * Move, 0.f, 0.f);
			B.Rot(1.5f * std::sin(T * 31.f), 0.f, 4.f * std::sin(T * 2.2f));
			B.Squash(1.f + 0.045f * std::sin(F - 1.2f) + 0.012f * std::sin(T * 43.f));
			Wings(30.f * std::sin(F), 6.f, 24.f * std::sin(F - 0.9f));
			AG.Move(6.f * std::sin(T * 2.7f), -4.f, 9.f * std::sin(T * 3.3f));
			AD.Move(6.f * std::sin(T * 2.7f + 1.4f), 4.f, 9.f * std::sin(T * 3.3f + 1.7f));
			AG.Rot(0.f, 0.f, 9.f * std::sin(T * 3.3f - 0.6f)); AD.Rot(0.f, 0.f, -9.f * std::sin(T * 3.3f + 1.1f));
			// éclate en apparaissant
			B.Squash(1.f + 0.4f * std::cos(BossAge * 13.f) * std::exp(-BossAge * 3.2f));
			B.Scale(1.f + 0.22f * std::exp(-BossAge * 5.f));
			if (Face == EFace::Content || Face == EFace::Peur) Face = EFace::Attaque; // plus jamais content
		}
		else
		{
			// Il avance comme une limace : le tas s'étale puis se ramasse, le torse suit en se dandinant.
			const float S = std::sin(P * 2.f);
			B.Squash(1.f + 0.085f * S * Move);
			U.Rot(7.f * Move + 3.f * S * Move, 9.f * std::sin(P) * Move, 6.f * std::sin(P) * Move);
			R.Move(7.f * S * Move, 0.f, 0.f);
			Breathe(0.02f, 1.9f, I);
			H.Rot(-5.f * Move, -7.f * std::sin(P) * Move + 14.f * Noise(0.7f, 1.f) * I, 7.f * std::sin(P - 0.7f) * Move);
			AG.Rot(24.f * std::cos(P) * Move - 5.f, 0.f, 3.f * std::sin(T * 1.9f));
			AD.Rot(-24.f * std::cos(P) * Move - 5.f, 0.f, -3.f * std::sin(T * 1.9f));
			if (I > 0.5f && Act == EAct::Aucun)
			{
				const float G = Gag(6.5f, 1.2f, 0.4f);
				if (G >= 0.f)
				{
					// il pousse... et ça lui fait du bien
					const float Push = Bump(G, 0.f, 0.6f);
					B.Squash(1.f - 0.10f * Push + 0.02f * std::sin(G * 70.f) * Push + 0.12f * Bump(G, 0.58f, 0.8f));
					H.Rot(10.f * Push, 0.f, 4.f * std::sin(G * 60.f) * Push);
					if (Face == EFace::Neutre) Face = G < 0.55f ? EFace::Attaque : EFace::Content;
				}
			}
		}
		Seat.Move(0.f, 0.f, 4.f * std::sin(T * 1.8f) + MinOf(Hat.X, 30.f) * 0.5f);
		Seat.Rot(0.f, 0.f, 4.f * std::sin(T * 1.3f) + HatTilt.X * 0.5f);

		// Bras : à l'épaule en phase 1 (il pivote), poing flottant en phase 2 (il se déplace).
		auto Reach = [&](FLayer& A, float Side, float Arm, float Hit, float Up)
		{
			if (bFly) { A.Move(-42.f * Arm + 118.f * Hit, Side * (18.f * Arm - 62.f * Hit), 45.f * Arm * Up + 12.f * Hit); A.Rot(-25.f * Arm, 0.f, 0.f); }
			else { A.Rot(48.f * Arm - 78.f * Hit, 0.f, Side * -12.f * Arm); A.Move(-14.f * Arm + 48.f * Hit, Side * -14.f * Hit, 10.f * Arm * Up); }
		};
		for (int J = 0; J < 2; ++J)
		{
			// Direct du gauche, puis du droit : tout le torse tourne avec le poing.
			const float Side = J == 0 ? -1.f : 1.f;
			const FStrike S = Strike(J == 0 ? EAct::MicaPoingG : EAct::MicaPoingD, 0.1f, 0.3f);
			Reach(J == 0 ? AG : AD, Side, S.Arm, S.Hit, 1.f);
			Reach(J == 0 ? AD : AG, -Side, 0.35f * S.Hit, 0.25f * S.Arm, 1.f);
			U.Rot(-7.f * S.Arm + 15.f * S.Hit, Side * (30.f * S.Arm - 34.f * S.Hit), 0.f);
			H.Rot(0.f, Side * (-22.f * S.Arm + 26.f * S.Hit), 0.f);
			R.Move(-12.f * S.Arm + 34.f * S.Hit, 0.f, 0.f);
			B.Squash(1.f + 0.05f * S.Arm - 0.09f * S.Hit - 0.08f * Wobble(S.After, 26.f, 8.f));
			(J == 0 ? AG : AD).Scale(1.f + 0.25f * S.Hit);
		}
		{
			// Les deux poings levés, puis il s'écrase de tout son poids.
			const FStrike S = Strike(EAct::MicaEcrase, 0.3f, 0.45f);
			R.Move(-10.f * S.Arm + 20.f * S.Hit, 0.f, 62.f * S.Arm - 46.f * S.Hit);
			for (int J = 0; J < 2; ++J)
			{
				const float Side = J == 0 ? -1.f : 1.f;
				FLayer& A = J == 0 ? AG : AD;
				if (bFly) A.Move(10.f * S.Arm + 85.f * S.Hit, Side * (-30.f * S.Arm - 50.f * S.Hit), 135.f * S.Arm - 45.f * S.Hit);
				else A.Rot(-170.f * S.Arm - 45.f * S.Hit, 0.f, 0.f);
				A.Scale(1.f + 0.2f * S.Arm + 0.4f * S.Hit);
			}
			U.Rot(-15.f * S.Arm + 24.f * S.Hit, 0.f, 0.f);
			B.Squash(1.f + 0.12f * S.Arm - 0.24f * S.Hit - 0.16f * Wobble(S.After, 21.f, 5.f));
		}
		{
			// « Merde ! » : il plonge la main dans le tas et lance par-dessus l'épaule, l'autre main fait contrepoids.
			const bool bNut = Act == EAct::MicaNutella;
			const FStrike S = Strike(bNut ? EAct::MicaNutella : EAct::MicaMerde, 0.16f, 0.4f);
			if (bFly) AD.Move(-50.f * S.Arm + 80.f * S.Hit, 10.f * S.Arm - 40.f * S.Hit, 95.f * S.Arm + 25.f * S.Hit);
			else AD.Rot(-205.f * S.Arm - 75.f * S.Hit, 0.f, -14.f * S.Arm);
			if (bFly) AG.Move(30.f * S.Arm, 0.f, 20.f * S.Arm); else AG.Rot(-55.f * S.Arm + 25.f * S.Hit, 0.f, 8.f * S.Arm);
			U.Rot(-13.f * S.Arm + 20.f * S.Hit, 24.f * S.Arm - 26.f * S.Hit, 0.f);
			B.Squash(1.f + 0.07f * S.Arm - 0.10f * S.Hit);
			H.Rot(-6.f * S.Arm, -16.f * S.Arm + 14.f * S.Hit, 0.f);
			if (bNut && ActAge < ActWindup + 0.6f)
			{
				// le chocolat le rend tout guilleret, il sautille
				R.Move(0.f, 0.f, 16.f * std::fabs(std::sin(ActAge * 11.f)));
				H.Rot(0.f, 0.f, 12.f * std::sin(ActAge * 11.f));
				if (!bFly && HurtAge >= 0.32f) Face = EFace::Content;
			}
		}
		{
			// Le cri : il aspire, gonfle, devient tout grand... et lâche tout en vibrant.
			const FStrike S = Strike(EAct::MicaCri, 0.65f, 0.4f);
			const float Shake = std::sin(T * 75.f);
			B.Scale(1.f + 0.17f * S.Arm);
			B.Squash(1.f + 0.11f * S.Arm - 0.15f * S.Hit + 0.035f * Shake * S.Hit);
			U.Rot(-18.f * S.Arm + 17.f * S.Hit, 0.f, 1.6f * Shake * (S.Arm * S.Arm + S.Hit));
			H.Rot(-20.f * S.Arm + 6.f * S.Hit, 0.f, 3.5f * Shake * S.Hit);
			H.Scale(1.f + 0.12f * S.Arm + 0.24f * S.Hit);
			if (bFly)
			{
				AG.Move(-20.f * S.Arm - 25.f * S.Hit, 24.f * S.Arm - 42.f * S.Hit, 25.f * S.Hit);
				AD.Move(-20.f * S.Arm - 25.f * S.Hit, -24.f * S.Arm + 42.f * S.Hit, 25.f * S.Hit);
				Wings(-14.f * S.Arm + 34.f * S.Hit, 0.f, 20.f * S.Hit);
			}
			else
			{
				AG.Rot(-35.f * S.Arm + 38.f * S.Hit, 0.f, -10.f * S.Arm + 34.f * S.Hit);
				AD.Rot(-35.f * S.Arm + 38.f * S.Hit, 0.f, 10.f * S.Arm - 34.f * S.Hit);
			}
			Seat.Move(0.f, 0.f, 46.f * Bump(S.After, 0.f, 0.6f));
		}
		if (Act == EAct::MicaMue && !bFly)
		{
			// La mue : il se tasse, tremble de plus en plus fort et enfle comme un ballon jusqu'à éclater.
			const float K = Sat(ActAge / ActWindup);
			const float Rage = std::sin(T * (40.f + 45.f * K));
			B.Squash(1.f - 0.14f * Bump(K, 0.f, 0.5f));
			B.Scale(1.f + 0.34f * K * K);
			U.Rot(8.f * Bump(K, 0.f, 0.6f) - 12.f * K * K, 0.f, 3.f * Rage * K);
			R.Move(0.f, 4.f * Rage * K, 16.f * K * K);
			H.Rot(-22.f * K, 0.f, 7.f * Rage * K);
			AG.Rot(-95.f * K, 0.f, 34.f * K + 6.f * Rage * K); AD.Rot(-95.f * K, 0.f, -34.f * K + 6.f * Rage * K);
			Seat.Rot(0.f, 0.f, 14.f * Rage * K);
			Face = EFace::Attaque;
		}
		if (Act == EAct::MicaTourbillon)
		{
			// Il s'enroule à l'envers, puis part en toupie, poings au bout des bras et ailes serrées.
			const FStrike S = Strike(EAct::MicaTourbillon, WhirlTime, 0.4f);
			R.Rot(0.f, -75.f * S.Arm, 0.f);
			if (S.After >= 0.f) R.Rot(0.f, std::fmod(3600.f * Sat(S.After / WhirlTime), 360.f), 0.f); // dix tours, il finit de face
			const float W = S.Hit;
			B.Squash(1.f - 0.12f * S.Arm + 0.16f * W);
			R.Rot(6.f * std::sin(T * 5.f) * W, 0.f, 6.f * std::cos(T * 5.f) * W);
			AG.Move(0.f, -48.f * W, 30.f * W); AD.Move(0.f, 48.f * W, 30.f * W);
			Wings(-30.f * S.Arm - 8.f * W, 34.f * W, -20.f * W);
			Flies.Scale(1.f + 0.25f * W);
		}
		if (!bFly) H.Rot(-0.65f * U.Pitch, 0.f, 0.f); // le menton compense : on voit son visage même quand il se penche
		HurtLayer(1.f, 0.35f);
	}

	// ---------------------------------------------------------------------------------------------
	// Le peintre et ses toiles
	// ---------------------------------------------------------------------------------------------

	/** Le cavalier : corps = cheval, cou = son encolure, milieu = le chevalier en selle. À pied, le modèle n'a plus que le chevalier. */
	void FAnimator::Cavalier(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Lance = L(EPiece::Arme);
		const float T = Time, P = Phase * Tau;
		if (Boss == EBoss::APied)
		{
			if (Dead >= 0.f)
			{
				// un dernier sanglot, à genoux, puis il tombe le nez dans ses larmes
				const float Knees = Ramp(Dead, 0.f, 0.3f), Fall = Ramp(Dead, 0.75f, 1.05f);
				R.Move(0.f, 0.f, -26.f * Knees * (1.f - Fall));
				R.Rot(84.f * Fall + 6.f * Wobble(Dead - 1.05f, 20.f, 6.f), 0.f, 0.f);
				R.Move(0.f, 0.f, 26.f * Fall);
				B.Squash(1.f + 0.05f * std::sin(Dead * 22.f) * Knees * (1.f - Fall));
				H.Rot(26.f * Knees - 30.f * Fall, 0.f, 0.f);
				AG.Rot(-120.f * Knees + 60.f * Fall, 0.f, 0.f);
				AD.Rot(-35.f * Knees, 0.f, -30.f * Fall); Lance.Rot(70.f * Knees, 0.f, 0.f);
				Melt(In, 0.8f);
				return;
			}
			// Il traîne les pieds, secoué de sanglots, une main sur les yeux ; sa lance racle derrière lui.
			Biped({17.f, 10.f, 13.f, 4.f, 8.f, 7.f}, Move);
			Breathe(0.015f, 1.6f, 1.f - Move);
			const float Sob = std::pow(Max0(std::sin(T * 6.5f)), 3.f) * Max0(0.35f + 0.65f * std::sin(T * 1.1f));
			const float Calm = Act == EAct::Aucun ? 1.f : 0.f;
			B.Squash(1.f + 0.075f * Sob);
			B.Rot(7.f, 0.f, 0.f);
			H.Rot(9.f - 15.f * Sob, 0.f, 6.f * std::sin(T * 1.3f));
			AG.Rot((-118.f + 13.f * std::sin(T * 9.f)) * Calm * (1.f - StunW), 0.f, 24.f * Calm * (1.f - StunW));
			AD.Rot(-14.f, 0.f, 0.f);
			Lance.Rot(38.f, 0.f, 0.f);
			// Le grand coup de lance, à l'aveuglette : il part de sa droite et finit loin à gauche.
			const FStrike S = Strike(EAct::CavConeD, 0.2f, 0.5f);
			B.Rot(-8.f * S.Arm + 12.f * S.Hit, 62.f * S.Arm - 70.f * S.Hit, 0.f);
			AD.Rot(-55.f * S.Arm - 62.f * S.Hit, 0.f, 0.f);
			AG.Rot(-40.f * S.Arm - 30.f * S.Hit, 0.f, 0.f);
			Lance.Rot(95.f * S.Arm + 98.f * S.Hit, 0.f, 0.f);
			H.Rot(0.f, -45.f * S.Arm + 45.f * S.Hit, 0.f);
			B.Squash(1.f - 0.10f * Wobble(S.After, 24.f, 7.f));
			if (StunW > 0.01f)
			{
				// assommé : il vacille, les bras ballants
				R.Rot(0.f, 0.f, 9.f * std::sin(StunAge * 5.f) * StunW);
				R.Move(9.f * std::cos(StunAge * 5.f) * StunW, 12.f * std::sin(StunAge * 5.f) * StunW, 0.f);
				Lance.Rot(-30.f * StunW, 0.f, 24.f * StunW);
			}
			if (Face == EFace::Content) Face = EFace::Neutre; // il ne se réjouit plus de rien
			HurtLayer(1.f, 0.8f);
			return;
		}

		FLayer& Neck = L(EPiece::Cou); FLayer& U = L(EPiece::Milieu); FLayer& Tail = L(EPiece::Queue1);
		FLayer& FG = L(EPiece::JambeAvG); FLayer& FD = L(EPiece::JambeAvD); FLayer& RG = L(EPiece::JambeArG); FLayer& RD = L(EPiece::JambeArD);
		if (Dead >= 0.f)
		{
			// (on l'achève en selle : tout le monde bascule sur le côté)
			const float Fall = Ramp(Dead, 0.2f, 0.7f);
			R.Rot(-14.f * Bump(Dead, 0.f, 0.4f), 0.f, 80.f * Fall); R.Move(0.f, 0.f, 45.f * Fall);
			Neck.Rot(-30.f * Bump(Dead, 0.f, 0.6f), 0.f, 0.f);
			U.Rot(0.f, 0.f, 20.f * Fall); AG.Rot(-130.f * Fall, 0.f, 0.f); AD.Rot(-100.f * Fall, 0.f, 0.f);
			FG.Rot(-40.f * Fall, 0.f, 0.f); RD.Rot(35.f * Fall, 0.f, 0.f);
			Melt(In, 0.8f);
			return;
		}
		const float I = 1.f - Move;
		const float Run = Move * Ramp(In.Speed, 500.f, 850.f); // 0 au trot, 1 au grand galop
		const float Trot = Move * (1.f - Run);
		const float Tired = Boss == EBoss::Fatigue ? Ramp(BossAge, 0.f, 0.35f) : 0.f;
		// trot : les diagonales vont ensemble ; galop : les avants, puis les arrières
		auto Leg = [&](FLayer& A, float Off, float GOff)
		{
			const float C = std::sin(P + Off), G = std::sin(P + GOff);
			A.Rot(-30.f * C * Trot - 52.f * G * Run, 0.f, 0.f);
			A.Move(0.f, 0.f, 13.f * Max0(std::cos(P + Off)) * Trot + 20.f * Max0(std::cos(P + GOff)) * Run);
		};
		Leg(FG, 0.f, 0.f); Leg(RD, 0.f, 2.6f); Leg(FD, 0.5f * Tau, 0.45f); Leg(RG, 0.5f * Tau, 3.05f);
		R.Move(0.f, 0.f, 7.f * std::fabs(std::sin(P)) * Trot + 24.f * Max0(std::sin(P + 0.9f)) * Run);
		B.Rot(9.f * std::sin(P + 0.2f) * Run + 2.f * std::sin(P * 2.f) * Trot, 0.f, 2.5f * std::sin(P) * Trot);
		B.Squash(1.f + 0.03f * std::sin(P * 2.f) * Move);
		Breathe(0.012f, 1.5f, I);
		Neck.Rot(5.f * std::sin(P * 2.f - 0.8f) * Trot + (15.f + 9.f * std::sin(P - 0.7f)) * Run + 4.f * Noise(0.6f, 2.f) * I, 6.f * Noise(0.5f, 4.f) * I, 0.f);
		Tail.Rot(-16.f * Move - 34.f * Run, 14.f * std::sin(T * 2.1f), 6.f * std::sin(P) * Move);
		// le chevalier rebondit sur sa selle avec un temps de retard
		U.Move(0.f, 0.f, 8.f * Max0(std::sin(P - 0.6f)) * Move);
		U.Rot(-4.f * std::sin(P * 2.f - 0.9f) * Trot, 0.f, -3.f * std::sin(P - 0.5f) * Trot);
		H.Rot(4.f * std::sin(P * 2.f - 1.6f) * Move, 9.f * Noise(0.6f, 1.f) * I, 0.f);
		AG.Rot(-38.f + 5.f * std::sin(P * 2.f) * Move, 0.f, 0.f);  // les rênes
		AD.Rot(-22.f, 0.f, 0.f);
		Lance.Rot(26.f - 4.f * std::sin(P * 2.f - 1.f) * Move, 0.f, 0.f);
		if (I > 0.5f && Act == EAct::Aucun && Tired < 0.1f)
		{
			const float G = Gag(5.5f, 0.9f, 0.3f);
			if (G >= 0.f) Neck.Rot(-16.f * Bump(G, 0.f, 0.5f), 0.f, 9.f * std::sin(G * 40.f) * Bump(G, 0.1f, 1.f)); // il s'ébroue
		}
		// La charge : il se cabre un peu, gratte le sol, baisse la lance... puis la garde couchée tout le galop.
		const FStrike C = Strike(EAct::CavCharge, 1.5f, 0.5f);
		const float Level = C.Arm > C.Hit ? C.Arm : C.Hit;
		const float Rear = Bump(Act == EAct::CavCharge ? ActAge / ActWindup : -1.f, 0.f, 0.55f);
		R.Rot(-21.f * Rear, 0.f, 0.f); R.Move(-20.f * Rear, 0.f, 16.f * Rear);
		FG.Rot(-62.f * Rear, 0.f, 0.f); FD.Rot(-48.f * Rear, 0.f, 0.f);
		if (C.Arm > 0.f && Rear <= 0.f) FD.Rot(28.f * std::sin(ActAge * 22.f), 0.f, 0.f);
		Neck.Rot(-24.f * Rear + 20.f * C.Arm * (1.f - Rear), 0.f, 0.f);
		U.Rot(17.f * Level, 0.f, 0.f);
		AD.Rot(-26.f * Level, 0.f, 0.f);
		Lance.Rot(76.f * Level, -5.f * Level, 0.f);
		H.Rot(-12.f * Level, 0.f, 0.f);
		// Coup de lance d'un seul côté : tout le buste tourne sur la selle, le cheval s'écarte.
		for (int J = 0; J < 2; ++J)
		{
			const float Side = J ? 1.f : -1.f;
			const FStrike S = Strike(J ? EAct::CavConeD : EAct::CavConeG, 0.18f, 0.5f);
			U.Rot(-9.f * S.Arm + 7.f * S.Hit, Side * (-24.f * S.Arm + 92.f * S.Hit), Side * 8.f * S.Hit);
			AD.Rot(-48.f * S.Arm - 45.f * S.Hit, 0.f, 0.f);
			Lance.Rot(55.f * S.Arm + 72.f * S.Hit, 0.f, 0.f);
			H.Rot(0.f, Side * (52.f * S.Arm - 28.f * S.Hit), 0.f);
			B.Rot(0.f, Side * -7.f * S.Hit, Side * (-5.f * S.Arm + 6.f * S.Hit));
			Neck.Rot(-8.f * S.Arm, Side * -18.f * S.Hit, 0.f);
			B.Squash(1.f - 0.05f * Wobble(S.After, 24.f, 7.f));
		}
		if (Tired > 0.f)
		{
			// Il souffle : la tête du cheval pend, ses flancs battent, le chevalier s'affale sur l'encolure.
			const float Pant = std::sin(BossAge * 9.f);
			B.Squash(1.f + 0.055f * Pant * Tired);
			Neck.Rot((40.f + 6.f * Pant) * Tired, 0.f, 0.f);
			U.Rot((19.f + 4.f * Pant) * Tired, 0.f, 0.f);
			H.Rot(14.f * Tired, 0.f, 5.f * std::sin(BossAge * 2.f) * Tired);
			FG.Rot(0.f, 0.f, 9.f * Tired); FD.Rot(0.f, 0.f, -9.f * Tired); RG.Rot(0.f, 0.f, 7.f * Tired); RD.Rot(0.f, 0.f, -7.f * Tired);
			Lance.Rot(22.f * Tired, 0.f, 0.f);
			if (HurtAge >= 0.32f) Face = EFace::Peur;
		}
		if (Act == EAct::CavChute)
		{
			// Les jambes s'écartent d'un coup, il tombe sur le ventre, tangue, puis s'aplatit en peinture sous le chevalier ahuri.
			const float K = Sat(ActAge / ActWindup);
			const float Splay = Ramp(K, 0.12f, 0.3f), Flat = Ramp(K, 0.55f, 1.f);
			R.Rot(0.f, 0.f, 6.f * std::sin(K * 26.f) * (1.f - Flat) * Splay);
			R.Move(0.f, 0.f, 18.f * Bump(K, 0.f, 0.2f) - 62.f * Splay + 7.f * Wobble(ActAge - 0.6f, 20.f, 5.f));
			FG.Rot(-28.f * Splay, 0.f, 78.f * Splay); FD.Rot(-28.f * Splay, 0.f, -78.f * Splay);
			RG.Rot(28.f * Splay, 0.f, 78.f * Splay); RD.Rot(28.f * Splay, 0.f, -78.f * Splay);
			Neck.Rot(-26.f * Bump(K, 0.f, 0.3f) + 58.f * Ramp(K, 0.3f, 0.5f), 0.f, 12.f * Ramp(K, 0.35f, 0.5f));
			Tail.Rot(40.f * Splay, 0.f, 0.f);
			B.SZ *= Mix(1.f, 0.3f, Flat); B.SX *= Mix(1.f, 1.25f, Flat); B.SY *= Mix(1.f, 1.25f, Flat);
			// lui ne s'aplatit pas avec sa monture
			U.SZ /= Mix(1.f, 0.3f, Flat); U.SX /= Mix(1.f, 1.25f, Flat); U.SY /= Mix(1.f, 1.25f, Flat);
			AG.Rot(-105.f * Splay, 0.f, 25.f * Splay); AD.Rot(-60.f * Splay, 0.f, -20.f * Splay);
			H.Rot(10.f * Splay, 13.f * std::sin(ActAge * 9.f) * Splay, 0.f);
			Face = EFace::Peur;
		}
		HurtLayer(1.f, 0.3f);
	}

	/** Le Cri : une robe qui ondule comme le ciel derrière lui, et deux mains qui ne quittent presque jamais ses joues. */
	void FAnimator::Cri(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& M = L(EPiece::Milieu);
		const float T = Time, P = Phase * Tau;
		if (Dead >= 0.f)
		{
			// il s'étire tout en hauteur, la bouche grande ouverte, puis se vide comme un ballon
			const float Up = Bump(Dead, 0.f, 0.8f), Down = Ramp(Dead, 0.7f, 1.15f);
			B.Squash(1.f + 0.55f * Up);
			R.Rot(-14.f * Up, 60.f * Down, 12.f * std::sin(Dead * 18.f) * Up);
			B.SZ *= Mix(1.f, 0.3f, Down); B.SX *= Mix(1.f, 1.3f, Down); B.SY *= Mix(1.f, 1.3f, Down);
			H.Rot(-20.f * Up + 40.f * Down, 0.f, 24.f * Down);
			H.Scale(1.f + 0.25f * Up);
			AG.Rot(-20.f * Up, 0.f, 50.f * Up); AD.Rot(-20.f * Up, 0.f, -50.f * Up);
			Melt(In, 0.8f);
			return;
		}
		const float I = 1.f - Move;
		// tout son corps est une vague : le bas, la taille et la tête ondulent avec du retard
		const float W = std::sin(T * 3.2f), W2 = std::sin(T * 3.2f - 1.f), W3 = std::sin(T * 3.2f - 2.f);
		B.Rot(0.f, 0.f, 6.f * W * I); M.Rot(0.f, 0.f, 9.f * W2 * I); H.Rot(0.f, 8.f * Noise(1.1f, 1.f) * I, -11.f * W3 * I);
		Breathe(0.025f, 3.1f, I);
		// Il court en panique, penché en avant, la tête ballottée.
		R.Move(0.f, 0.f, 13.f * std::fabs(std::sin(P)) * Move);
		B.Rot(17.f * Move, 9.f * std::cos(P) * Move, 10.f * std::sin(P) * Move);
		B.Squash(1.f + (0.13f * std::fabs(std::sin(P)) - 0.07f) * Move);
		M.Rot(0.f, -10.f * std::cos(P) * Move, -8.f * std::sin(P - 0.6f) * Move);
		H.Rot(-10.f * Move, 0.f, (13.f * std::sin(P - 1.2f) - HeadLag.X) * Move);
		// les mains quittent les joues un instant pour battre l'air
		const float Flail = Move * Sat(std::sin(T * 1.7f + SeedA * 6.f) * 3.f - 1.2f);
		AG.Rot(-50.f * Flail * (1.f + 0.4f * std::sin(P * 2.f)), 0.f, 46.f * Flail); AD.Rot(-50.f * Flail * (1.f - 0.4f * std::sin(P * 2.f)), 0.f, -46.f * Flail);
		L(EPiece::JambeG).Move(26.f * std::cos(P) * Move, 0.f, 20.f * Max0(-std::sin(P)) * Move);
		L(EPiece::JambeD).Move(-26.f * std::cos(P) * Move, 0.f, 20.f * Max0(std::sin(P)) * Move);
		// Le cri existentiel : il se ratatine en aspirant, puis s'étire vers l'avant, la tête énorme, en vibrant.
		const FStrike S = Strike(EAct::CriHurle, 0.5f, 0.35f);
		const float Shake = std::sin(T * 80.f);
		B.Squash(1.f - 0.20f * S.Arm + 0.24f * S.Hit);
		B.Rot(-19.f * S.Arm + 25.f * S.Hit, 0.f, 1.6f * Shake * (S.Arm * S.Arm + S.Hit));
		M.Rot(-10.f * S.Arm + 9.f * S.Hit, 0.f, 0.f);
		H.Rot(-12.f * S.Arm - 14.f * S.Hit, 0.f, 4.f * Shake * S.Hit);
		H.Scale(1.f - 0.09f * S.Arm + 0.42f * S.Hit);
		AG.Rot(0.f, 0.f, -5.f * S.Arm + 12.f * S.Hit); AD.Rot(0.f, 0.f, 5.f * S.Arm - 12.f * S.Hit);
		R.Move(-12.f * S.Arm + 14.f * S.Hit, 1.5f * Shake * S.Hit, 0.f);
		if (S.Hit > 0.3f) Face = EFace::Attaque;
		else if (Face == EFace::Content) Face = EFace::Neutre; // jamais content
		HurtLayer(1.f, 0.9f);
	}

	/** Le peintre et sa copie : mêmes gestes. Pinceau dans la main droite, palette dans la gauche. */
	void FAnimator::Peintre(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Brush = L(EPiece::Arme); FLayer& Beret = L(EPiece::Casserole);
		const bool bCopy = Kind == EKind::Copie;
		const float T = Time, P = Phase * Tau;
		if (Dead >= 0.f)
		{
			// Mort de théâtre : la main sur le front, il chancelle, tourne sur lui-même et s'effondre. Le béret retombe en dernier.
			const float D = Dead;
			const float Act1 = Bump(D, 0.f, 1.f), Fall = Ramp(D, 0.8f, 1.15f);
			R.Rot(-10.f * Act1, 300.f * Ramp(D, 0.25f, 0.95f), 10.f * std::sin(D * 9.f) * Act1);
			R.Rot(-84.f * Fall - 5.f * Wobble(D - 1.15f, 18.f, 6.f), 0.f, 0.f); R.Move(0.f, 0.f, 34.f * Fall);
			AG.Rot(-155.f * Act1 - 90.f * Fall, 0.f, -18.f * Act1 + 50.f * Fall); AD.Rot(-60.f * Act1 - 90.f * Fall, 0.f, -40.f * Act1 - 40.f * Fall);
			H.Rot(-26.f * Act1, 0.f, 0.f);
			Beret.Move(0.f, 0.f, 120.f * Bump(D, 0.6f, 1.45f)); Beret.Rot(0.f, 200.f * Ramp(D, 0.6f, 1.45f), 0.f);
			Melt(In, 0.7f);
			return;
		}
		const float I = 1.f - Move;
		if (bCopy) Biped({34.f, 22.f, 9.f, 8.f, 7.f, 8.f}, Move); else Biped({24.f, 17.f, 14.f, 9.f, 6.f, 8.f}, Move);
		Breathe(0.02f, 1.8f, I);
		Beret.Move(0.f, 0.f, MinOf(Hat.X, 34.f)); Beret.Rot(0.f, 0.f, HatTilt.X * 0.9f);
		AG.Rot(-30.f + 12.f * std::cos(P) * Move, 0.f, 3.f * std::sin(T * 1.7f)); // la palette, bien à plat
		AD.Rot(-34.f - 16.f * std::cos(P) * Move, 0.f, -3.f * std::sin(T * 1.7f));
		Brush.Rot(10.f, 0.f, 0.f);
		H.Rot(0.f, 11.f * Noise(0.6f, 1.f) * I, 3.f * std::sin(T * 1.1f));
		if (I > 0.5f && Act == EAct::Aucun)
		{
			const float G = Gag(5.f, 1.9f, 0.2f);
			if (G >= 0.f)
			{
				// il ferme un œil et mesure les héros avec son pinceau, bras tendu
				const float E = Ramp(G, 0.f, 0.18f) * (1.f - Ramp(G, 0.82f, 1.f));
				AD.Rot(-52.f * E, -14.f * E, 0.f); AD.Move(0.f, 0.f, 7.f * std::sin(G * 26.f) * E);
				Brush.Rot(-14.f * E, 0.f, 0.f);
				H.Rot(-6.f * E, 9.f * E, 13.f * E);
				B.Rot(-7.f * E, 0.f, 0.f);
			}
		}
		{
			// Grand coup de pinceau : de derrière l'épaule droite jusqu'à gauche.
			const FStrike S = Strike(EAct::PeintrePinceau, 0.14f, 0.35f);
			B.Rot(-9.f * S.Arm + 16.f * S.Hit, 50.f * S.Arm - 58.f * S.Hit, 0.f);
			AD.Rot(-72.f * S.Arm - 58.f * S.Hit, 24.f * S.Arm - 26.f * S.Hit, 0.f);
			Brush.Rot(-30.f * S.Arm + 74.f * S.Hit, 0.f, 0.f);
			H.Rot(0.f, -40.f * S.Arm + 42.f * S.Hit, 0.f);
			R.Move(-9.f * S.Arm + 26.f * S.Hit, 0.f, 0.f);
			B.Squash(1.f + 0.06f * S.Arm - 0.10f * S.Hit - 0.08f * Wobble(S.After, 25.f, 8.f));
		}
		{
			// Mâchoires : le pinceau tourne en l'air, de plus en plus vite, puis les deux mains claquent.
			const FStrike S = Strike(EAct::PeintreMachoire, 0.25f, 0.4f);
			const float A = ActAge * (9.f + 7.f * ActAge);
			AD.Rot(-88.f * S.Arm + 20.f * std::sin(A) * S.Arm - 66.f * S.Hit, 22.f * std::cos(A) * S.Arm - 34.f * S.Hit, 0.f);
			AG.Rot(-40.f * S.Arm - 40.f * S.Hit, 34.f * S.Hit, 24.f * S.Arm);
			Brush.Rot(40.f * S.Arm + 60.f * S.Hit, 0.f, 0.f);
			B.Rot(-8.f * S.Arm + 15.f * S.Hit, 0.f, 3.f * std::sin(A) * S.Arm);
			B.Squash(1.f + 0.05f * S.Arm - 0.12f * S.Hit);
		}
		{
			// Le jet qui tombe : bras au ciel, puis il l'abat.
			const FStrike S = Strike(EAct::PeintreJet, 0.2f, 0.4f);
			AD.Rot(-142.f * S.Arm - 34.f * S.Hit, 0.f, 10.f * S.Arm);
			Brush.Rot(-10.f * S.Arm + 65.f * S.Hit, 0.f, 0.f);
			B.Rot(-14.f * S.Arm + 20.f * S.Hit, 0.f, 0.f);
			H.Rot(-14.f * S.Arm + 8.f * S.Hit, 0.f, 0.f);
			R.Move(0.f, 0.f, 15.f * S.Arm);
			B.Squash(1.f + 0.10f * S.Arm - 0.14f * S.Hit);
		}
		if (Act == EAct::PeintreProtege && ActAge < ActWindup + 0.3f)
		{
			// Une pirouette, pinceau tendu : la bulle est peinte autour de lui.
			const float K = Ramp(ActAge, 0.f, ActWindup);
			R.Rot(0.f, 360.f * K, 0.f); R.Move(0.f, 0.f, 18.f * Bump(ActAge, 0.f, ActWindup));
			const float E = Bump(ActAge, 0.f, ActWindup + 0.3f);
			AD.Rot(-55.f * E, 0.f, -48.f * E); AG.Rot(-20.f * E, 0.f, 40.f * E); Brush.Rot(38.f * E, 0.f, 0.f);
			Face = EFace::Content;
		}
		{
			// Il réveille une toile : le pinceau plonge dans la palette, y tourne, puis fouette l'air de tout son corps.
			const FStrike S = Strike(EAct::PeintreAnime, 0.45f, 0.7f);
			const bool bOn = Act == EAct::PeintreAnime;
			const float K = bOn ? Sat(ActAge / ActWindup) : 0.f;
			const float Dip = Bump(K, 0.f, 0.55f), Back = bOn && ActAge < ActWindup ? Ramp(K, 0.5f, 0.85f) * S.Arm : 0.f;
			AD.Rot((-28.f + 9.f * std::sin(T * 24.f)) * Dip, (-46.f + 9.f * std::cos(T * 24.f)) * Dip, 0.f);
			AG.Rot(-24.f * Dip, 26.f * Dip, 0.f);
			Brush.Rot(58.f * Dip, 0.f, 0.f);
			H.Rot(17.f * Dip, 0.f, 0.f);
			B.Rot(-21.f * Back + 27.f * S.Hit, 42.f * Back - 34.f * S.Hit, 0.f);
			AD.Rot(-148.f * Back - 62.f * S.Hit, 0.f, 0.f);
			Brush.Rot(-28.f * Back + 74.f * S.Hit, 0.f, 0.f);
			AG.Rot(30.f * S.Hit, 0.f, 34.f * S.Hit);
			H.Rot(-10.f * Back - 16.f * S.Hit, -30.f * Back + 28.f * S.Hit, 0.f);
			R.Move(-8.f * Back + 14.f * S.Hit, 0.f, 24.f * Bump(K, 0.75f, 1.f));
			B.Squash(1.f + 0.13f * Back - 0.10f * S.Hit - 0.08f * Wobble(S.After, 20.f, 5.f));
			if (bOn && Dip > 0.f) Face = EFace::Content;
		}
		if (Act == EAct::PeintreColere && ActAge < TantrumTime + 0.3f)
		{
			// Il trépigne, moulinant des deux bras, et le béret saute à chaque coup de talon.
			const float E = Ramp(ActAge, 0.f, 0.15f) * (1.f - Ramp(ActAge, TantrumTime, TantrumTime + 0.3f));
			const float S1 = std::sin(ActAge * 17.f), Up = std::fabs(S1);
			R.Move(0.f, 0.f, 13.f * Up * E);
			L(EPiece::JambeG).Move(0.f, 0.f, 21.f * Max0(S1) * E); L(EPiece::JambeD).Move(0.f, 0.f, 21.f * Max0(-S1) * E);
			AG.Rot((-105.f + 40.f * S1) * E, 0.f, 22.f * E); AD.Rot((-105.f - 40.f * S1) * E, 0.f, -22.f * E);
			B.Squash(1.f + (0.09f * Up - 0.05f) * E); B.Rot(9.f * E, 0.f, 6.f * S1 * E);
			H.Rot(-13.f * E, 0.f, 11.f * std::sin(ActAge * 23.f) * E);
			Beret.Move(0.f, 0.f, 20.f * Up * E);
			if (HurtAge >= 0.32f) Face = EFace::Attaque;
		}
		if (Act == EAct::PeintreSaut)
		{
			// Il prend son élan, plonge en étoile de mer, et se reçoit très mal.
			const float Fly0 = Max0(ActWindup - LeapTime);
			const float Crouch = Bump(ActAge, 0.f, Fly0), Air = Bump(ActAge, Fly0 - 0.05f, ActWindup + 0.05f), After = ActAge - ActWindup;
			B.Squash(1.f - 0.26f * Crouch + 0.13f * Air);
			B.Rot(18.f * Crouch, 0.f, 0.f);
			AG.Rot(48.f * Crouch - 145.f * Air, 0.f, 42.f * Air); AD.Rot(48.f * Crouch - 145.f * Air, 0.f, -42.f * Air);
			L(EPiece::JambeG).Rot(0.f, 0.f, 38.f * Air); L(EPiece::JambeD).Rot(0.f, 0.f, -38.f * Air);
			R.Rot(22.f * Air, 0.f, 0.f);
			Beret.Move(0.f, 0.f, 46.f * Air);
			if (After > 0.f)
			{
				const float Flat = 1.f - Ramp(After, 0.45f, 0.9f);
				B.Squash(1.f - 0.45f * Flat + 0.2f * Wobble(After - 0.5f, 18.f, 5.f));
				H.Rot(12.f * std::sin(After * 13.f) * Flat, 0.f, 15.f * std::cos(After * 13.f) * Flat);
				Face = EFace::Touche;
			}
			else if (Air > 0.f) Face = EFace::Attaque;
		}
		{
			// Coup de pied : beaucoup d'élan pour très peu de choses.
			const FStrike S = Strike(EAct::PeintrePied, 0.12f, 0.4f);
			L(EPiece::JambeD).Rot(52.f * S.Arm - 82.f * S.Hit, 0.f, 0.f); L(EPiece::JambeD).Move(-22.f * S.Arm + 44.f * S.Hit, 0.f, 13.f * S.Arm + 34.f * S.Hit);
			B.Rot(12.f * S.Arm - 24.f * S.Hit, 14.f * S.Arm - 20.f * S.Hit, 0.f);
			AG.Rot(-30.f * S.Arm, 0.f, 46.f * S.Hit); AD.Rot(-10.f * S.Arm, 0.f, -46.f * S.Hit);
			R.Move(-8.f * S.Arm + 16.f * S.Hit, 0.f, 9.f * S.Hit);
			R.Rot(0.f, 0.f, 9.f * Wobble(S.After, 14.f, 4.f));
		}
		HurtLayer(1.f, bCopy ? 0.45f : 1.f);
	}

	/** Le maître de forge : lourd, tout dans le poids du marteau. Sa tête de marteau est en travers : pour abattre une table, il tourne le manche d'un quart de tour. */
	void FAnimator::Forgeron(const FInput& In)
	{
		FLayer& R = L(EPiece::Racine); FLayer& B = L(EPiece::Corps); FLayer& H = L(EPiece::Tete);
		FLayer& AG = L(EPiece::BrasG); FLayer& AD = L(EPiece::BrasD); FLayer& Ham = L(EPiece::Arme);
		FLayer& Goggles = L(EPiece::Lunette);
		// Down : le manche, compté depuis la position dressée, vers l'avant ; Flat : 1 quand une table regarde le sol
		auto Hold = [&](float Down, float Flat) { Ham.Rot(Down * (1.f - Flat), 90.f * Flat, -Down * Flat); };
		if (Dead >= 0.f)
		{
			// Le marteau lui échappe et tombe sur son pied : il sautille, puis bascule en arrière de tout son poids.
			const float T = Dead, K = Sat((T - 1.f) / 0.4f), Fall = K * K;
			const float Hop = T > 0.3f && T < 1.05f ? std::fabs(std::sin((T - 0.3f) / 0.75f * Tau)) : 0.f;
			const float Ouch = Bump(T, 0.22f, 1.1f);
			const float Bounce = T > 1.4f ? 6.f * std::fabs(std::sin((T - 1.4f) * 11.f)) * std::exp(-(T - 1.4f) * 4.5f) : 0.f;
			R.Rot(-86.f * Fall + Bounce, 0.f, 8.f * std::sin(T * 12.f) * Ouch);
			R.Move(0.f, 0.f, 26.f * Hop * (1.f - K) + 95.f * Fall);
			B.Squash(1.f - 0.14f * Wobble(T - 0.24f, 24.f, 7.f) - 0.16f * Wobble(T - 1.4f, 20.f, 5.f));
			B.Rot(26.f * Ouch * (1.f - K), 0.f, 0.f);
			L(EPiece::JambeD).Move(38.f * Ouch, 0.f, 62.f * Ouch); L(EPiece::JambeD).Rot(-35.f * Ouch, 0.f, 0.f);
			AG.Rot(-58.f * Ouch - 8.f * Fall, 0.f, -26.f * Ouch + 62.f * Fall);
			AD.Rot(-52.f * Ouch - 8.f * Fall, 0.f, 18.f * Ouch - 55.f * Fall);
			const float Slip = Ramp(T, 0.02f, 0.24f); // le marteau glisse le long de la jambe et reste couché là
			Ham.Rot(100.f * Slip + 50.f * Fall, 0.f, 0.f); Ham.Move(20.f * Slip, -30.f * Slip, -70.f * Slip * (1.f - Fall));
			H.Rot(-16.f * Ouch + 14.f * Wobble(T - 1.4f, 16.f, 4.f), 0.f, 12.f * std::sin(T * 20.f) * Ouch);
			Goggles.Rot(34.f * Ramp(T, 1.35f, 1.5f), 0.f, 0.f); Goggles.Move(6.f * Ramp(T, 1.35f, 1.5f), 0.f, -20.f * Ramp(T, 1.35f, 1.5f)); // elles lui retombent sur le nez
			Melt(In, 0.7f);
			return;
		}
		const bool bFire = Boss == EBoss::Colere;
		// au repos, le marteau s'écarte de l'épaule : d'en haut, il ne cache jamais le visage
		const bool bSwings = Act != EAct::Aucun && Act != EAct::ForgePied;
		const float Rest = bSwings ? 1.f - Ramp(ActAge, 0.f, 0.2f) + Ramp(ActAge, ActWindup + 0.6f, ActWindup + 1.f) : 1.f;
		Ham.Rot(-14.f * Rest, 0.f, (bFire ? 34.f : 22.f) * Rest);
		const float I = 1.f - Move, P = Phase * Tau;
		Biped(bFire ? FGait{ 52.f, 40.f, 17.f, 15.f, 10.f, 13.f } : FGait{ 40.f, 32.f, 9.f, 11.f, 9.f, 9.f }, Move);
		const float Step = std::exp(-Fract(Phase * 2.f) * 7.f) * Move;
		B.Squash(1.f - 0.08f * Step);
		H.Move(0.f, 0.f, -10.f * Step);
		Breathe(bFire ? 0.04f : 0.022f, bFire ? 4.6f : 1.6f, I);
		AG.Rot((bFire ? 34.f : 22.f) * std::cos(P) * Move, 0.f, 7.f * Move + 2.f * std::sin(Time * 1.5f));
		AD.Rot(-10.f * std::cos(P) * Move, 0.f, -2.f * std::sin(Time * 1.5f));
		Goggles.Rot(HatTilt.X * 0.25f, 0.f, HatTilt.X * 0.3f);
		H.Rot(0.f, 12.f * Noise(0.5f, 1.f) * I, bFire ? 5.f * Noise(5.f, 2.f) : 0.f);
		if (I > 0.5f && Act == EAct::Aucun && !bFire)
		{
			const float G = Gag(8.f, 2.f, 0.3f);
			if (G >= 0.f)
			{
				// il a chaud : il s'évente avec sa manique
				const float E = Ramp(G, 0.f, 0.18f) * (1.f - Ramp(G, 0.82f, 1.f));
				AG.Rot((-112.f + 17.f * std::sin(G * 46.f)) * E, 0.f, -20.f * E);
				H.Rot(-9.f * E, 9.f * E, 6.f * E);
				if (Face == EFace::Neutre) Face = EFace::Content;
			}
		}

		// Balayages : tout le corps se tord, le marteau tendu passe d'un côté à l'autre au ras des têtes
		if (Act == EAct::ForgeBalaieG || Act == EAct::ForgeBalaieD)
		{
			const float Side = Act == EAct::ForgeBalaieG ? 1.f : -1.f; // de quel côté il arme (1 : sa droite)
			const float T = ActAge, W = ActWindup;
			const float Arm = Ramp(T, 0.f, W * 0.6f), Out = 1.f - Ramp(T, W + 0.32f, W + 0.8f), E = Arm * Out;
			const float Sw = Ramp(T, W - 0.13f, W + 0.13f);
			const float Yaw = Side * Mix(82.f + 5.f * Ramp(T, W * 0.6f, W - 0.13f), -88.f, Sw) * E;
			const float Rush = Bump(T, W - 0.13f, W + 0.2f);
			R.Rot(0.f, Yaw * 0.45f, 0.f); B.Rot(13.f * E, Yaw * 0.55f, -Side * 9.f * Mix(1.f, -1.f, Sw) * E);
			R.Move(-16.f * E * (1.f - Sw) + 42.f * Sw * Out, 0.f, 0.f);
			H.Rot(-9.f * E, -Yaw * 0.62f * (1.f - Rush), 0.f); // il garde les yeux sur sa proie
			AD.Rot(-50.f * E, 0.f, -10.f * E);
			Hold(152.f * E, 0.f);
			AG.Rot((-30.f - 20.f * Rush) * E, 0.f, 58.f * E);
			B.Squash(1.f + 0.07f * Arm * (1.f - Sw) * Out - 0.08f * Rush);
			B.Rot(0.f, 1.6f * std::sin(Time * 34.f) * Arm * (1.f - Sw), 0.f);
			L(EPiece::JambeD).Move(-Side * 22.f * E, 0.f, 0.f); L(EPiece::JambeG).Move(Side * 22.f * E, 0.f, 0.f);
		}

		// Le grand coup, et sur l'enclume le même geste en plus court
		const bool bAnvil = Act == EAct::ForgeEnclume;
		if (bAnvil || Act == EAct::ForgeEcrase)
		{
			const FStrike S = Strike(Act, bAnvil ? 0.16f : 0.45f, bAnvil ? 0.35f : 0.55f);
			const float Q = std::sin(Time * 32.f) * S.Arm, All = S.Arm > S.Hit ? S.Arm : S.Hit;
			B.Rot(-19.f * S.Arm + (bAnvil ? 20.f : 33.f) * S.Hit, 0.f, 1.5f * Q);
			B.Squash(1.f + 0.13f * S.Arm - 0.17f * S.Hit - 0.12f * Wobble(S.After, 22.f, 6.f));
			R.Move(-18.f * S.Arm + (bAnvil ? 8.f : 34.f) * S.Hit, 0.f, S.Hit > 0.f && S.After < 0.f ? 28.f : 10.f * S.Arm);
			AD.Rot(-172.f * S.Arm - (bAnvil ? 84.f : 60.f) * S.Hit, 0.f, 9.f * S.Arm + 22.f * S.Hit);
			AG.Rot(-160.f * S.Arm - 52.f * S.Hit, 0.f, -14.f * S.Arm + (bAnvil ? 34.f : 24.f) * S.Hit);
			Hold(162.f * S.Arm + (bAnvil ? 148.f : 140.f) * S.Hit, Sat(All * 1.6f));
			H.Rot(-16.f * S.Arm - (bAnvil ? 12.f : 24.f) * S.Hit, 0.f, 0.f);
			L(EPiece::JambeD).Move(28.f * S.Hit, 0.f, 26.f * S.Arm);
			if (bAnvil) Goggles.Move(3.f * S.Arm, 0.f, -11.f * S.Arm); // les lunettes d'abord : on est un professionnel
			if (!bAnvil && S.After > 0.16f && S.After < 0.55f)
			{
				const float Tug = std::fabs(std::sin((S.After - 0.16f) / 0.39f * Tau));
				B.Rot(-8.f * Tug, 0.f, 4.f * Tug); B.Squash(1.f + 0.06f * Tug);
			}
		}

		// Le coup de pied : il se tasse, bondit, et son énorme semelle part à hauteur de visage
		if (Act == EAct::ForgePied)
		{
			const float T = ActAge, W = ActWindup, U = T / W;
			const float Crouch = Bump(U, 0.f, ForgeLeapFrom + 0.05f), Air = Sat((U - ForgeLeapFrom) / (ForgeLeapTo - ForgeLeapFrom));
			const float Kick = T < W - 0.08f ? 0.f : T < W ? (T - W + 0.08f) / 0.08f : 1.f - Ramp(T, W + 0.45f, W + 0.85f);
			const float Cock = Ramp(U, ForgeLeapFrom + 0.15f, 0.93f) * (1.f - Kick) * (T < W ? 1.f : 0.f);
			R.Move(0.f, 0.f, 250.f * 4.f * Air * (1.f - Air));
			B.Squash(1.f - 0.30f * Crouch + 0.14f * Bump(Air, 0.f, 1.f) - 0.12f * Wobble(T - W * ForgeLeapTo, 24.f, 8.f));
			R.Rot(22.f * Crouch + 16.f * Bump(Air, 0.f, 0.7f) - 8.f * Cock, 0.f, 0.f);
			B.Rot(-10.f * Cock - 29.f * Kick, 14.f * Kick, 0.f);
			H.Rot(18.f * Kick, 0.f, 9.f * Kick);
			L(EPiece::JambeD).Move(-62.f * Cock + 172.f * Kick, 14.f * Kick, 48.f * Cock + 150.f * Kick);
			L(EPiece::JambeD).Rot(48.f * Cock - 66.f * Kick, 0.f, 0.f);
			L(EPiece::JambeG).Rot(26.f * Bump(Air, 0.f, 1.f), 0.f, 0.f);
			AG.Rot(-70.f * Bump(Air, 0.f, 1.f) + 24.f * Kick, 0.f, 62.f * Kick + 40.f * Crouch);
			AD.Rot(-40.f * Bump(Air, 0.f, 1.f) + 34.f * Kick, 0.f, -42.f * Kick);
			if (T > W + 0.15f && T < W + 1.f) Face = EFace::Content;
		}

		// La lave lui tombe dessus : il écarte les bras et tremble de rire et de rage
		if (Act == EAct::ForgeColere)
		{
			const float T = ActAge, W = ActWindup;
			const float K = Ramp(T, 0.f, W * 0.35f) * (1.f - Ramp(T, W + 0.4f, W + 1.f)), Grow = Ramp(T, W * 0.4f, W);
			const float J = std::sin(Time * 62.f) * K;
			B.Rot(-17.f * K, 0.f, 2.6f * J); R.Move(0.f, 2.f * J, 0.f);
			H.Rot(-24.f * K, 0.f, 6.f * std::sin(Time * 21.f) * K);
			AG.Rot(-30.f * K, 0.f, 104.f * K); AD.Rot(-30.f * K, 0.f, -96.f * K);
			Ham.Rot(30.f * K, 0.f, 118.f * K); // brandi bien droit, à bout de bras
			B.Squash(1.f + 0.05f * std::sin(Time * 17.f) * K);
			if (T < W) R.Scale(1.f + 0.13f * Grow); // puis le modèle en feu, plus grand, prend sa place
		}
		HurtLayer(1.f, 0.3f);
	}
}
