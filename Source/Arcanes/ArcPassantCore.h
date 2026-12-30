// La vie de la grande carte, sans dépendance à Unreal (Outils/VerifPassants la vérifie avec exactement le même code) :
//   - la banque des habitants, où les quêtes peuvent piocher ;
//   - les passants : ils flânent, s'arrêtent, bavardent, saluent. Un coup les envoie rouler ; ils se relèvent toujours, puis s'éloignent en courant ;
//   - les vautours, posés ou en rond dans le ciel ; les bousiers et les lézards au sol.
// Ils suivent le plan de la carte (FMap::Free, LineFree, FloorAt), quel qu'il soit. Affichage : ArcPassants et ArcFaune.
#pragma once

#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ArcPassant
{
	using ArcMap::FMap;
	using ArcMap::FPt;

	// ------------------------------------------------------------------------------------------------
	// La banque. RÈGLE : un nom de code (Id) ne change jamais, les quêtes s'en servent.
	// ------------------------------------------------------------------------------------------------
	struct FKind
	{
		const char* Id;
		const char* Model;
		const char* Name;   // affiché, en UTF-8
		bool bUnique;       // un seul dans tout le jeu : jamais un passant
		float Size, Pace;   // taille ; vitesse en flânant (cm/s)
	};
	constexpr FKind Bank[] = {
		{ "dandy", "citoyen_dandy", "Le dandy", false, 1.f, 95.f },
		{ "poule", "citoyenne_poule", "La dame à la poule", false, 1.f, 85.f },
		{ "fermier", "citoyen_fermier", "Le fermier", false, 1.f, 100.f },
		{ "vachere", "citoyenne_vachere", "La vachère", false, 1.f, 125.f },
		{ "croquemort", "citoyen_croquemort", "Le croque-mort", false, 1.f, 75.f },
		{ "mamie", "citoyenne_mamie", "La grand-mère", false, 0.92f, 60.f },
		{ "cuisinier", "citoyen_cuisinier", "Le cuisinier", false, 1.f, 85.f },
		{ "gamin", "citoyen_gamin", "Le gamin", false, 0.74f, 175.f },
		{ "barman", "citoyen_barman", "Le barman", true, 1.f, 0.f },
		{ "sherif", "sherif", "Le shérif", true, 1.f, 0.f },
		{ "adjoint", "sherif_adjoint", "L'adjoint", true, 1.f, 0.f },
		{ "mineur", "citoyen_mineur", "Le chercheur d'or", true, 1.f, 0.f } };
	constexpr int NumKinds = int(sizeof(Bank) / sizeof(Bank[0]));
	constexpr int Strollers = 8;        // les premiers de la banque : les passants, un de chaque à la fois
	inline const FKind* Find(const char* Id)
	{
		for (const FKind& K : Bank) if (std::strcmp(K.Id, Id) == 0) return &K;
		return nullptr;
	}

	// ----- Réglages (cm, s) -----
	constexpr float Body = 40.f;        // la place qu'un passant prend
	constexpr float Far = 4600.f;       // plus loin du héros, il est replacé
	constexpr float NewNear = 2300.f, NewFar = 3900.f; // où il réapparaît, hors de l'image
	constexpr float RunPace = 380.f;
	constexpr float CampGap = 900.f;    // il ne passe pas chez les bandits
	constexpr float Gravity = 1500.f;
	constexpr float FlingFlat = 490.f, FlingUp = 540.f; // « revoler un petit peu » : un mètre de haut, trois ou quatre de long
	constexpr float SpinSpeed = 560.f;  // culbute, en degrés par seconde
	constexpr float Bounce = 0.36f, WallBounce = 0.45f, SlideBrake = 900.f;
	constexpr float DownTime = 0.9f, RiseTime = 0.5f, ScaredTime = 3.f;
	constexpr float HitAgain = 0.25f;   // en l'air, il peut être repris de volée après ce temps
	constexpr float WaveTime = 1.8f, ChatTime = 5.f;
	constexpr float GreetReach = 330.f, GreetAgain = 22.f;

	struct FRng
	{
		unsigned S = 1;
		explicit FRng(unsigned Seed = 1) : S(Seed * 2654435761u + 977u) { if (!S) S = 1; F(); F(); }
		float F() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S >> 8) / 16777216.f; }
		float R(float A, float B) { return A + (B - A) * F(); }
	};

	constexpr float Pi = 3.14159265f;
	inline float Deg(float A) { return A * 57.2957795f; }
	/** Ramène un angle entre -180 et 180. */
	inline float Wrap(float A) { return A - 360.f * std::floor((A + 180.f) / 360.f); }
	inline float Toward(float From, float To, float Step) { return From < To ? std::min(To, From + Step) : std::max(To, From - Step); }
	inline float TurnTo(float Yaw, float To, float Step) { return Wrap(Yaw + std::min(Step, std::max(-Step, Wrap(To - Yaw)))); }

	/** Combien de passants autour d'un point : le nombre voulu par son quartier. */
	inline int CrowdAt(const FMap& M, float X, float Y)
	{
		int Best = 0; float BestD = 1e18f;
		for (const ArcMap::FQuarter& Q : M.Quarters)
		{
			const float D = std::hypot(std::max({ Q.Box.X0 - X, 0.f, X - Q.Box.X1 }), std::max({ Q.Box.Y0 - Y, 0.f, Y - Q.Box.Y1 }));
			if (D < BestD) { BestD = D; Best = Q.Crowd; }
		}
		return std::min(Best, Strollers);
	}
	/** Un passant peut-il se promener là ? */
	inline bool Welcome(const FMap& M, float X, float Y)
	{
		if (!M.Free(X, Y, Body + 25.f) || CrowdAt(M, X, Y) == 0) return false;
		for (const ArcMap::FCamp& C : M.Camps) if (std::hypot(C.P.X - X, C.P.Y - Y) < CampGap) return false;
		return true;
	}

	enum class EMood { Stroll, Rest, Flee, Fly, Down, Rise };

	struct FWalker
	{
		FRng Rng;
		float Pace = 90.f;
		float X = 0, Y = 0, Z = 0;          // ses pieds ; Z compte en l'air
		float VX = 0, VY = 0, VZ = 0;
		float Yaw = 0;                      // où il regarde (degrés, 0 = +X)
		float Tumble = 0;                   // culbute vers l'arrière, en degrés ; 90 : couché sur le dos
		float Limp = 0;                     // 1 : bras et jambes ballants
		float Speed = 0;                    // sa marche, pour l'animation
		EMood Mood = EMood::Rest;
		float T = 0;                        // depuis qu'il est dans cet état
		float Length = 1;                   // durée de sa pause
		float Wave = 9, Chat = 0;           // salut en cours s'il est sous WaveTime ; temps de bavardage restant
		float FaceX = 0, FaceY = 0;         // vers qui il est tourné pendant une pause
		bool bFace = false;
		float Greeted = 99;                 // depuis le dernier salut au héros
		FPt Goal;

		bool OnFeet() const { return Mood == EMood::Stroll || Mood == EMood::Rest || Mood == EMood::Flee; }
		void Go(EMood To) { Mood = To; T = 0; }

		void Place(const FMap& M, float InX, float InY)
		{
			X = InX; Y = InY; Z = M.FloorAt(X, Y);
			VX = VY = VZ = Tumble = Limp = Speed = Chat = 0;
			Wave = 9; bFace = false;
			Yaw = Rng.R(-180, 180);
			Pause(Rng.R(0.1f, 1.5f));
		}
		void Pause(float Time) { Length = Time; bFace = false; Go(EMood::Rest); }

		/** Un but en ligne droite, plutôt devant lui. AwayX, AwayY : ce qu'il fuit. */
		bool Pick(const FMap& M, bool bAway, float AwayX, float AwayY)
		{
			const float Ahead = bAway ? std::atan2(Y - AwayY, X - AwayX) : Yaw / 57.2957795f;
			for (int k = 0; k < 9; ++k)
			{
				const float Wide = bAway ? 0.35f * k : 0.6f + 0.32f * k;
				const float A = Ahead + Rng.R(-Wide, Wide), D = Rng.R(300.f, k < 6 ? 1000.f : 450.f);
				const FPt To{ X + std::cos(A) * D, Y + std::sin(A) * D };
				if (!Welcome(M, To.X, To.Y) || !M.LineFree({ X, Y }, To, Body)) continue;
				Goal = To;
				return true;
			}
			return false;
		}

		/** Un coup le projette dans ce sens. Faux s'il vient déjà d'en prendre un. */
		bool Fling(float DirX, float DirY, float Power = 1.f)
		{
			if (Mood == EMood::Fly && T < HitAgain) return false;
			const float L = std::hypot(DirX, DirY);
			const float A = L > 0.01f ? std::atan2(DirY, DirX) : Rng.R(-Pi, Pi);
			const float K = Power * Rng.R(0.88f, 1.15f);
			VX = std::cos(A) * FlingFlat * K; VY = std::sin(A) * FlingFlat * K; VZ = FlingUp * K;
			Yaw = Wrap(Deg(A) + 180.f); // il part à la renverse, face à celui qui a tapé
			Limp = 1; Speed = 0; Chat = 0; Wave = 9; bFace = false;
			Go(EMood::Fly);
			return true;
		}

		/** Avance sans jamais entrer dans un mur. Vrai s'il en a touché un. */
		bool Slide(const FMap& M, float Dt)
		{
			const int N = std::max(1, int(std::ceil(std::hypot(VX, VY) * Dt / 20.f)));
			bool bHit = false;
			for (int k = 0; k < N; ++k)
			{
				const float NX = X + VX * Dt / N, NY = Y + VY * Dt / N;
				if (M.Free(NX, NY, Body)) { X = NX; Y = NY; continue; }
				bHit = true;
				if (M.Free(NX, Y, Body)) { X = NX; VY *= -WallBounce; }
				else if (M.Free(X, NY, Body)) { Y = NY; VX *= -WallBounce; }
				else { VX *= -WallBounce; VY *= -WallBounce; }
			}
			return bHit;
		}

		/** HeroX, HeroY : le héros. bDanger : on se bat. */
		void Step(const FMap& M, float Dt, float HeroX, float HeroY, bool bDanger)
		{
			T += Dt; Wave += Dt; Greeted += Dt;
			Chat = std::max(0.f, Chat - Dt);
			const float Near = std::hypot(HeroX - X, HeroY - Y);
			float Want = 0.f;
			switch (Mood)
			{
			case EMood::Fly:
			{
				Slide(M, Dt);
				Tumble += SpinSpeed * Dt;
				VZ -= Gravity * Dt; Z += VZ * Dt;
				const float Floor = M.FloorAt(X, Y);
				if (VZ > 0) { Z = std::max(Z, Floor); return; } // lancé vers le haut d'une pente
				if (Z > Floor) return;
				Z = Floor;
				if (VZ < -260.f) { VZ *= -Bounce; VX *= 0.6f; VY *= 0.6f; return; }
				VZ = 0;
				Go(EMood::Down);
				return;
			}
			case EMood::Down:
			{
				const float V = std::hypot(VX, VY), K = V > 1.f ? std::max(0.f, V - SlideBrake * Dt) / V : 0.f;
				VX *= K; VY *= K;
				Slide(M, Dt);
				Z = M.FloorAt(X, Y);
				// il finit de basculer sur le dos, par le plus court
				const float Back = 90.f + 360.f * std::round((Tumble - 90.f) / 360.f);
				Tumble += (Back - Tumble) * std::min(1.f, 14.f * Dt);
				Limp = std::max(0.25f, Limp - 1.2f * Dt);
				if (T > DownTime) { Tumble = 90.f; Go(EMood::Rise); }
				return;
			}
			case EMood::Rise:
			{
				const float K = std::min(1.f, T / RiseTime);
				Tumble = 90.f * (1.f - K * K * (3 - 2 * K));
				Limp = 0.25f * (1.f - K);
				if (T < RiseTime) return;
				Tumble = Limp = VX = VY = 0;
				Goal = { X, Y };
				Length = ScaredTime;
				Go(EMood::Flee);
				return;
			}
			case EMood::Flee:
				if (!bDanger && T > Length) { Pause(1.2f); break; }
				if (bDanger && Near > 1700.f) { Speed = Toward(Speed, 0.f, 1400.f * Dt); return; } // assez loin : il regarde en tremblant
				Want = RunPace;
				if (std::hypot(Goal.X - X, Goal.Y - Y) < 40.f && !Pick(M, true, HeroX, HeroY)) Want = 0.f;
				break;
			case EMood::Rest:
				if (bDanger && Near < 1900.f) { Goal = { X, Y }; Length = 1.f; Go(EMood::Flee); break; }
				if (bFace) Yaw = TurnTo(Yaw, Deg(std::atan2(FaceY - Y, FaceX - X)), 260.f * Dt);
				if (T > Length && Chat <= 0.f)
				{
					if (Pick(M, false, 0, 0)) { bFace = false; Go(EMood::Stroll); }
					else { Yaw = Wrap(Yaw + Rng.R(90, 270)); Length = T + 0.5f; } // coincé : il regarde ailleurs
				}
				break;
			case EMood::Stroll:
				if (bDanger && Near < 1900.f) { Goal = { X, Y }; Length = 1.f; Go(EMood::Flee); break; }
				if (Near < GreetReach && Greeted > GreetAgain)
				{
					Pause(WaveTime + 0.4f);
					Greeted = Wave = 0;
					bFace = true; FaceX = HeroX; FaceY = HeroY;
					break;
				}
				Want = Pace;
				if (std::hypot(Goal.X - X, Goal.Y - Y) < 30.f) { if (Rng.F() < 0.45f || !Pick(M, false, 0, 0)) Pause(Rng.R(1.5f, 5.f)); }
				break;
			}
			if (!OnFeet()) return;
			// marcher vers son but, en tournant d'abord ; le héros ne lui passe pas à travers
			if (Want > 0.f)
			{
				const float To = Deg(std::atan2(Goal.Y - Y, Goal.X - X));
				Yaw = TurnTo(Yaw, To, (Want > 200.f ? 620.f : 300.f) * Dt);
				if (std::fabs(Wrap(To - Yaw)) > 50.f) Want *= 0.15f;
			}
			Speed = Toward(Speed, Want, 900.f * Dt);
			const float L = std::hypot(Goal.X - X, Goal.Y - Y);
			VX = VY = 0;
			if (Speed > 0.f && L > 1.f) { const float V = std::min(Speed, L / std::max(Dt, 0.001f)); VX = (Goal.X - X) / L * V; VY = (Goal.Y - Y) / L * V; }
			if (Near < 80.f && Near > 0.1f) { VX += (X - HeroX) / Near * 260.f; VY += (Y - HeroY) / Near * 260.f; }
			if (Slide(M, Dt)) Goal = { X, Y }; // poussé contre un mur : il choisira un autre but
			VX = VY = 0;
			Z = M.FloorAt(X, Y);
		}

		/** Deux passants proches s'arrêtent pour bavarder. */
		static bool Meet(FWalker& A, FWalker& B)
		{
			const auto Open = [](const FWalker& W) { return (W.Mood == EMood::Stroll || W.Mood == EMood::Rest) && W.Chat <= 0.f && W.Wave > WaveTime; };
			const float D = std::hypot(A.X - B.X, A.Y - B.Y);
			if (!Open(A) || !Open(B) || D > 230.f || D < 70.f) return false;
			const float Time = A.Rng.R(0.7f, 1.3f) * ChatTime;
			for (FWalker* W : { &A, &B })
			{
				const FWalker& O = W == &A ? B : A;
				W->Pause(Time);
				W->Chat = Time;
				W->bFace = true; W->FaceX = O.X; W->FaceY = O.Y;
			}
			return true;
		}
	};

	/** Une place pour un passant qui revient : dans cet anneau autour du héros. Faux s'il n'y en a pas pour ce tirage. */
	inline bool Somewhere(const FMap& M, FRng& Rng, float HeroX, float HeroY, float D0, float D1, FPt& Out)
	{
		const float A = Rng.R(-Pi, Pi), D = Rng.R(D0, D1);
		Out = { HeroX + std::cos(A) * D, HeroY + std::sin(A) * D };
		return Welcome(M, Out.X, Out.Y);
	}

	// ------------------------------------------------------------------------------------------------
	// Les vautours
	// ------------------------------------------------------------------------------------------------
	/** Où ils se posent : la hauteur du dessus de chaque modèle, en son milieu. */
	struct FTop { const char* Model; float Z; };
	constexpr FTop Tops[] = { { "desert_cactus_1", 338 }, { "desert_cactus_2", 408 }, { "desert_rocher_3", 96 }, { "desert_crane_vache", 50 }, { "western_attache", 88 }, { "western_fanal", 277 },
		{ "western_palissade", 166 }, { "western_chariot", 163 }, { "western_tonneau", 85 }, { "western_bagages", 106 }, { "western_caisses", 133 } };
	inline float TopOf(const char* Model)
	{
		for (const FTop& P : Tops) if (std::strcmp(P.Model, Model) == 0) return P.Z;
		return 0.f;
	}
	constexpr float ScareReach = 560.f, SkyHigh = 440.f, SkyOver = 860.f, SkyRound = 700.f, SkySpeed = 520.f;

	struct FVulture
	{
		FRng Rng;
		float X = 0, Y = 0, Z = 0, VX = 0, VY = 0, VZ = 0;
		float Yaw = 180, Lean = 0;
		float Fold = 0;                // 1 : posé, ailes repliées
		float Flap = 0, Beat = 0;      // phase et force de ses battements d'ailes
		float T = 0, Stay = 8, Turn = 0;
		int Way = 1;
		bool bPerched = false, bLanding = false;
		FPt Perch;                     // Z : le dessus

		void Settle(const FPt& P) { Perch = P; X = P.X; Y = P.Y; Z = P.Z; VX = VY = VZ = Lean = Beat = T = 0; Fold = 1; bPerched = true; bLanding = false; Yaw = 180.f + Rng.R(-50, 50); }
		void Leave(float FromX, float FromY)
		{
			if (!bPerched && !bLanding) return;
			const float L = std::max(1.f, std::hypot(X - FromX, Y - FromY));
			VX = (X - FromX) / L * 260.f; VY = (Y - FromY) / L * 260.f; VZ = 420.f;
			bPerched = bLanding = false; T = 0; Stay = Rng.R(9, 16); Way = Rng.F() < 0.5f ? 1 : -1;
			Turn = std::atan2(VY, VX);
		}
		void Land(const FPt& P) { Perch = P; bLanding = true; T = 0; }

		/** Son perchoir reste-t-il assez loin du héros ? C'est à l'appelant de le poser ailleurs (Land) une fois bReady. */
		bool WantsPerch() const { return !bPerched && !bLanding && T > Stay; }

		void Step(const FMap& M, float Dt, float HeroX, float HeroY, int Rank)
		{
			T += Dt;
			Flap += Dt * (5.f + 9.f * Beat);
			if (bPerched)
			{
				Fold = Toward(Fold, 1.f, 3.f * Dt); Beat = Toward(Beat, 0.f, 4.f * Dt); Lean = 0;
				if (std::hypot(HeroX - X, HeroY - Y) < ScareReach) Leave(HeroX, HeroY);
				return;
			}
			if (bLanding && std::hypot(HeroX - Perch.X, HeroY - Perch.Y) < ScareReach) { bLanding = false; T = 0; Stay = 5; }
			FPt To;
			if (bLanding) To = Perch;
			else
			{
				// en rond, un peu plus loin que le héros : c'est là que la caméra regarde
				Turn += Way * SkySpeed / SkyRound * Dt;
				To = { HeroX + 650.f + std::cos(Turn) * SkyRound, HeroY + std::sin(Turn) * SkyRound * 1.25f, 0 };
				To.Z = M.FloorAt(X, Y) + SkyHigh + 60.f * Rank;
				if (!M.Free(X + VX * 0.8f, Y + VY * 0.8f, 60.f)) To.Z = M.FloorAt(X, Y) + SkyOver; // un toit devant : par-dessus
			}
			const float Dx = To.X - X, Dy = To.Y - Y, Dz = To.Z - Z, L = std::hypot(Dx, Dy);
			if (bLanding && L < 25.f && std::fabs(Dz) < 25.f) { X = To.X; Y = To.Y; Z = To.Z; VX = VY = VZ = 0; bLanding = false; bPerched = true; T = 0; return; }
			const float V = bLanding ? std::min(SkySpeed, 60.f + L * 1.3f) : L > 1500.f ? SkySpeed * 1.8f : SkySpeed;
			// il arrive par le haut, puis descend sur place
			const float GoZ = bLanding && L > 260.f ? std::max(Dz, Dz + 170.f) : Dz;
			const float K = 1.f - std::exp(-(bLanding ? 4.5f : 1.9f) * Dt);
			VX += ((L > 1.f ? Dx / L * V : 0.f) - VX) * K; VY += ((L > 1.f ? Dy / L * V : 0.f) - VY) * K;
			VZ += (std::min(330.f, std::max(-260.f, GoZ * 1.6f)) - VZ) * K;
			X += VX * Dt; Y += VY * Dt; Z += VZ * Dt;
			const float Was = Yaw;
			if (std::hypot(VX, VY) > 40.f) Yaw = TurnTo(Yaw, Deg(std::atan2(VY, VX)), 200.f * Dt);
			const float Tilt = Dt > 0 ? std::min(32.f, std::max(-32.f, Wrap(Yaw - Was) / Dt * 0.45f)) : 0.f;
			Lean += (Tilt - Lean) * std::min(1.f, 3.f * Dt);
			Beat = Toward(Beat, VZ > 60.f || (bLanding && L < 300.f) ? 1.f : std::sin(T * 0.9f + Rank * 2.f) > 0.75f ? 0.6f : 0.05f, 3.f * Dt);
			Fold = Toward(Fold, bLanding && L < 90.f ? 0.4f : 0.f, 2.6f * Dt);
		}
	};
	/** Tous les perchoirs à cette distance d'un point. */
	template <class FEach> void Perches(const FMap& M, float X, float Y, float D0, float D1, FEach Each)
	{
		for (const ArcMap::FQuarter& Q : M.Quarters)
		{
			if (std::hypot(std::max({ Q.Box.X0 - X, 0.f, X - Q.Box.X1 }), std::max({ Q.Box.Y0 - Y, 0.f, Y - Q.Box.Y1 })) > D1) continue;
			for (const ArcMap::FItem& I : Q.Items)
			{
				const float D = std::hypot(I.X - X, I.Y - Y);
				if (D < D0 || D > D1) continue;
				if (const float Top = TopOf(I.Name); Top > 0.f) Each(FPt{ I.X, I.Y, I.Z + Top * I.SZ });
			}
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Les petites bêtes au sol
	// ------------------------------------------------------------------------------------------------
	struct FCritter
	{
		FRng Rng;
		bool bLizard = false;
		float X = 0, Y = 0, Yaw = 0, Size = 0; // Size : 0 cachée, 1 entière
		float GoX = 0, GoY = 0, T = 0, Wait = 0, Run = 0, Speed = 0;
		bool bGone = true, bHide = false;

		void Place(float InX, float InY) { X = GoX = InX; Y = GoY = InY; Yaw = Rng.R(-180, 180); T = Run = Speed = Size = 0; Wait = Rng.R(0, 2); bGone = bHide = false; }

		void Step(const FMap& M, float Dt, float HeroX, float HeroY)
		{
			if (bGone) return;
			T += Dt;
			const float Dx = X - HeroX, Dy = Y - HeroY, Near = std::hypot(Dx, Dy);
			Size = Toward(Size, bHide ? 0.f : 1.f, 2.5f * Dt);
			if (Near > 2600.f || (bHide && Size <= 0.f)) { bGone = true; return; }
			if (Near < (bLizard ? 330.f : 190.f) && Run <= 0.f && !bHide)
			{
				Run = Rng.R(0.9f, 1.5f);
				const float A = std::atan2(Dy, Dx) + Rng.R(-0.6f, 0.6f);
				GoX = X + std::cos(A) * 700.f; GoY = Y + std::sin(A) * 700.f; Wait = 0;
			}
			if (Run > 0.f && (Run -= Dt) <= 0.f) bHide = true; // il s'enfonce dans le sable
			const float Go = Run > 0.f || bHide ? (bLizard ? 520.f : 300.f) : bLizard ? 260.f : 42.f;
			const float L = std::hypot(GoX - X, GoY - Y);
			if ((Wait -= Dt) > 0.f || L < 6.f)
			{
				Speed = 0;
				if (Wait > 0.f) return;
				const float A = Yaw / 57.2957795f + Rng.R(-1.6f, 1.6f), D = bLizard ? Rng.R(120, 380) : Rng.R(60, 260);
				const float NX = X + std::cos(A) * D, NY = Y + std::sin(A) * D;
				if (M.LineFree({ X, Y }, { NX, NY }, 24.f)) { GoX = NX; GoY = NY; } else Yaw = Wrap(Yaw + 110.f);
				Wait = bLizard ? Rng.R(0.6f, 3.5f) : Rng.R(0.f, 0.8f);
				return;
			}
			const float To = Deg(std::atan2(GoY - Y, GoX - X));
			Yaw = TurnTo(Yaw, To, (Run > 0.f ? 900.f : 240.f) * Dt);
			Speed = Toward(Speed, std::fabs(Wrap(To - Yaw)) > 70.f ? 0.f : Go, 1800.f * Dt);
			const float D = std::min(L, Speed * Dt), NX = X + (GoX - X) / L * D, NY = Y + (GoY - Y) / L * D;
			if (M.Free(NX, NY, 20.f)) { X = NX; Y = NY; }
			else if (Run > 0.f) { Run = 0; bHide = true; GoX = X; GoY = Y; Wait = 1; }
			else { GoX = X; GoY = Y; }
		}
	};
}
