#include "ArcPackCore.h"
#include "ArcTrainCore.h"

#include <algorithm>
#include <cmath>

namespace ArcPack
{
	using ArcMap::FPt;
	using ArcMap::FMap;

	namespace
	{
		constexpr float Turn = 6.2831853f;
		constexpr int FrontRoom = 6;       // places au contact d'un héros ; un ogre en prend deux
		constexpr float RingRadius = 430.f; // second rang
		constexpr float Elbow = 65.f;      // espace voulu entre deux corps
		constexpr float SeeFar = 950.f;    // un distrait voit devant lui jusque-là...
		constexpr float SeeNear = 420.f;   // ... et entend tout autour jusqu'ici
		constexpr float MaxIdle = 13.f;    // au plus tard, il finit par remarquer le bruit
		constexpr float Shout = 480.f;     // il prévient les distraits voisins

		float Gap(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y, A.Z - B.Z); } // Z : l'étage, au train seulement
		float Wrap(float A) { return std::remainder(A, Turn); }
		FPt Around(FPt C, float Angle, float D) { return { C.X + std::cos(Angle) * D, C.Y + std::sin(Angle) * D }; }
		bool Aware(const FBody& B) { return B.T.Mood == EMood::Chasse; }

		float Draw(unsigned& S)
		{
			S ^= S << 13; S ^= S >> 17; S ^= S << 5;
			return (S >> 8) / 16777216.f;
		}
		unsigned Mix(unsigned Seed)
		{
			unsigned S = Seed * 2654435761u + 0x9E3779B9u;
			if (!S) S = 1;
			for (int i = 0; i < 4; ++i) Draw(S);
			return S;
		}

		void Wake(FBody& B)
		{
			B.T.Mood = EMood::Chasse;
			B.bSpotted = true;
			B.Alert = -1.f;
		}

		void LookOut(const std::vector<FBody*>& Pack, const std::vector<FPrey>& Preys, const FMap& Map, float Dt)
		{
			for (FBody* B : Pack)
			{
				if (Aware(*B)) continue;
				B->Idle += Dt;
				bool bSees = B->bHurt || B->bCalled;
				if (B->T.Mood == EMood::Distrait)
				{
					bSees |= B->Idle > MaxIdle && Map.Kind != ArcMap::EKind::Ouest; // sur la grande carte, ils vivent là : personne ne les presse
					if (B->Alert >= 0.f) bSees |= (B->Alert -= Dt) < 0.f;
				}
				for (const FPrey& P : Preys)
				{
					if (bSees) break;
					const float D = Gap(P.Pos, B->Pos);
					if (D > (B->T.Mood == EMood::Cache ? SeeNear : SeeFar)) continue;
					const bool bAhead = std::fabs(Wrap(std::atan2(P.Pos.Y - B->Pos.Y, P.Pos.X - B->Pos.X) - B->Yaw)) < 1.1f;
					bSees = (D < SeeNear || bAhead) && Clear(Map, B->Pos, P.Pos);
				}
				if (!bSees) continue;
				Wake(*B);
				for (FBody* O : Pack)
				{
					if (O->T.Mood == EMood::Distrait && O->Alert < 0.f && Gap(O->Pos, B->Pos) < Shout) O->Alert = 0.25f + 0.5f * (1.f - O->T.Nerve);
				}
			}
		}

		void ChoosePrey(const std::vector<FBody*>& Pack, const std::vector<FPrey>& Preys)
		{
			std::vector<float> Load(Preys.size(), 0.f);
			auto Find = [&](int Id) { for (size_t i = 0; i < Preys.size(); ++i) if (Preys[i].Id == Id) return int(i); return -1; };
			for (const FBody* B : Pack) if (Aware(*B)) { const int i = Find(B->Prey); if (i >= 0) Load[size_t(i)] += 1.f; }
			for (FBody* B : Pack)
			{
				if (!Aware(*B)) { B->Prey = -1; continue; }
				const int Now = Find(B->Prey);
				int Best = Now;
				if (Now < 0 || !B->bBusy)
				{
					// le plus proche, mais pas tous sur le même, et sans changer d'avis pour rien
					float BestS = 1e18f;
					for (size_t i = 0; i < Preys.size(); ++i)
					{
						const float D = Gap(Preys[i].Pos, B->Pos);
						const float S = D + Preys[i].Shy - (D < Preys[i].Lure ? 1e5f : 0.f) + 45.f * (Load[i] - (int(i) == Now ? 1.f : 0.f)) - (int(i) == Now ? 250.f : 0.f);
						if (S < BestS) { BestS = S; Best = int(i); }
					}
				}
				if (Best != Now)
				{
					if (Now >= 0) Load[size_t(Now)] -= 1.f;
					if (Best >= 0) Load[size_t(Best)] += 1.f;
				}
				B->Prey = Best >= 0 ? Preys[size_t(Best)].Id : -1;
				if (Best >= 0) B->PreyPos = Preys[size_t(Best)].Pos;
			}
		}

		struct FSeat { FBody* B; float Angle, Ring; };

		/** Écarte les angles d'un même rang jusqu'à ce que chacun ait sa place autour du héros. */
		void Spread(std::vector<FSeat>& S, float Wide)
		{
			if (S.size() < 2) return;
			std::sort(S.begin(), S.end(), [](const FSeat& A, const FSeat& B) { return A.Angle != B.Angle ? A.Angle < B.Angle : A.B->T.Lane < B.B->T.Lane; });
			const size_t N = S.size();
			std::vector<float> Need(N);
			float Sum = 0.f;
			for (size_t i = 0; i < N; ++i)
			{
				const FSeat& A = S[i]; const FSeat& B = S[(i + 1) % N];
				Need[i] = Wide * (A.B->R + B.B->R + Elbow) / std::max(120.f, 0.5f * (A.Ring + B.Ring));
				Sum += Need[i];
			}
			const float Fit = std::min(1.f, 0.97f * Turn / Sum);
			for (int Pass = 0; Pass < 12; ++Pass)
			{
				for (size_t i = 0; i < N; ++i)
				{
					const size_t j = (i + 1) % N;
					const float Have = S[j].Angle - S[i].Angle + (j == 0 ? Turn : 0.f);
					const float Miss = Need[i] * Fit - Have;
					if (Miss <= 0.f) continue;
					S[i].Angle -= Miss * 0.5f;
					S[j].Angle += Miss * 0.5f;
				}
			}
		}

		void Seat(const std::vector<FBody*>& Pack, const FPrey& P, const FMap& Map, float Time)
		{
			std::vector<FBody*> Melee;
			std::vector<FSeat> Front, Ring, Far;
			for (FBody* B : Pack)
			{
				if (B->Prey != P.Id) continue;
				const float A = std::atan2(B->Pos.Y - P.Pos.Y, B->Pos.X - P.Pos.X);
				if (B->bRanged) Far.push_back({ B, A, B->Keep * (0.88f + 0.12f * B->T.Lane) });
				else Melee.push_back(B);
			}
			// les plus proches et les plus agressifs au contact ; qui s'y trouve déjà garde sa place
			auto Rank = [&](const FBody* B) { return Gap(B->Pos, P.Pos) - (B->bFront ? 140.f : 0.f) - 180.f * B->T.Nerve + (B->Rest > 0.f ? 700.f : 0.f) - (B->bLeader || B->bBusy ? 1e5f : 0.f); };
			std::vector<std::pair<float, FBody*>> Order;
			for (FBody* B : Melee) Order.push_back({ Rank(B), B });
			std::stable_sort(Order.begin(), Order.end(), [](const auto& A, const auto& B) { return A.first < B.first; });
			int Room = FrontRoom;
			for (auto& O : Order)
			{
				FBody* B = O.second;
				const int Size = B->bLeader ? 0 : B->R > 60.f ? 2 : 1;
				B->bFront = Room >= Size && (B->Rest <= 0.f || B->bLeader);
				if (B->bFront) Room -= Size;
				const float A = std::atan2(B->Pos.Y - P.Pos.Y, B->Pos.X - P.Pos.X);
				if (B->bFront) Front.push_back({ B, A, B->Keep });
				else Ring.push_back({ B, A, RingRadius + B->R + 70.f * B->T.Lane });
			}
			Spread(Front, 1.3f);
			Spread(Ring, 1.f);
			Spread(Far, 1.4f);
			for (std::vector<FSeat>* L : { &Front, &Ring, &Far })
			{
				for (FSeat& S : *L)
				{
					// ceux qui attendent se balancent d'un côté à l'autre au lieu de rester plantés
					const float Sway = L == &Front ? 0.f : L == &Ring ? 0.3f : 0.16f;
					const float A0 = S.Angle + Sway * std::sin(Time * (0.45f + 0.25f * S.B->T.Nerve) + S.B->T.Phase);
					const bool bShoot = L != &Front;
					bool bFound = false;
					if (L == &Far && Map.Kind == ArcMap::EKind::Train && Clear(Map, S.B->Pos, P.Pos))
					{
						// un tireur qui voit déjà son héros se place où il peut aller tout droit, de plus en plus près s'il le faut.
						// Sans cela, faute de place au bout d'un wagon, il venait se coller au héros et n'en bougeait plus.
						for (float Tight : { 1.f, 0.7f, 0.45f, 0.3f }) for (int k = 0; k < 21 && !bFound; ++k)
						{
							FPt On = Around(P.Pos, A0 + (k + 1) / 2 * 0.3f * (k % 2 ? S.B->T.Side : -S.B->T.Side), S.Ring * Tight);
							On.Z = Map.FloorAt(On.X, On.Y, S.B->Pos.Z);
							if (!Map.Free(On.X, On.Y, S.B->R + 4.f, On.Z) || !Clear(Map, On, P.Pos) || !Map.LineFree(S.B->Pos, On, S.B->R)) continue;
							S.B->Goal = On;
							bFound = true;
						}
						// aucune place ainsi, mais à portée : il tire de là, en faisant quelques pas d'un côté puis de l'autre
						const float D = Gap(S.B->Pos, P.Pos);
						if (!bFound && D > 200.f && D < S.B->Keep * 1.3f)
						{
							S.B->Goal = S.B->Pos;
							bFound = true;
							const float Way = std::sin(Time * 1.1f + S.B->T.Phase) < 0.f ? -1.f : 1.f;
							for (float Turned : { 1.57f, 1.1f, 2.f, 0.6f, 2.5f })
							{
								FPt On = Around(S.B->Pos, S.Angle + Way * Turned, 110.f);
								On.Z = Map.FloorAt(On.X, On.Y, S.B->Pos.Z);
								if (Clear(Map, On, P.Pos) && Map.LineFree(S.B->Pos, On, S.B->R)) { S.B->Goal = On; break; }
							}
						}
					}
					for (int k = 0; k < 9 && !bFound; ++k)
					{
						const float Off = (k + 1) / 2 * 0.3f * (k % 2 ? S.B->T.Side : -S.B->T.Side);
						const float Tight = k < 5 ? 1.f : 0.7f;
						const FPt G = Around(P.Pos, A0 + Off, S.Ring * Tight);
						if (Map.Kind == ArcMap::EKind::Train)
						{
							// au même étage que lui, par un sol sans marche ; un tireur peut aussi rester sur le toit voisin, s'il le voit
							FPt On = G; On.Z = Map.FloorAt(G.X, G.Y, L == &Far ? S.B->Pos.Z : P.Pos.Z);
							if (!Map.Free(On.X, On.Y, S.B->R + 4.f, On.Z) || (L == &Front && !Map.LineFree(On, P.Pos, 20.f)) || (bShoot && !Clear(Map, On, P.Pos))) continue;
							S.B->Goal = On;
							bFound = true;
							continue;
						}
						if (!Map.Free(G.X, G.Y, S.B->R + 6.f) || (bShoot && !Clear(Map, G, P.Pos))) continue;
						S.B->Goal = G;
						bFound = true;
					}
					if (!bFound) S.B->Goal = P.Pos; // aucun recul possible : droit dessus, comme avant
				}
			}
		}
	}

	bool Clear(const FMap& M, FPt A, FPt B)
	{
		const float Dx = B.X - A.X, Dy = B.Y - A.Y, L2 = Dx * Dx + Dy * Dy;
		if (M.Kind == ArcMap::EKind::Train)
		{
			// d'une poitrine à l'autre : les toits et les étages arrêtent un tir
			const int K = std::max(1, int(std::sqrt(L2) / 60.f));
			for (int k = 1; k < K; ++k)
			{
				const float T = float(k) / K;
				if (M.Solid(A.X + Dx * T, A.Y + Dy * T, A.Z + (B.Z - A.Z) * T + 95.f)) return false;
				for (const ArcMap::FPost& P : M.Posts) // une cabine à toit arrête les balles
					if (P.H >= ArcMap::ShotH && A.Z > ArcTrain::RoofZ - 60.f && std::hypot(A.X + Dx * T - P.X, A.Y + Dy * T - P.Y) < P.R + 15.f) return false;
			}
			return true;
		}
		for (const ArcMap::FPost& P : M.Posts)
		{
			if (P.H < ArcMap::ShotH) continue;
			const float K = L2 > 1.f ? std::min(1.f, std::max(0.f, ((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / L2)) : 0.f;
			if (std::hypot(A.X + Dx * K - P.X, A.Y + Dy * K - P.Y) < P.R + 15.f) return false;
		}
		auto Cross = [](FPt O, FPt P, FPt Q) { return (P.X - O.X) * (Q.Y - O.Y) - (P.Y - O.Y) * (Q.X - O.X); };
		for (const ArcMap::FWall& W : M.Inner)
		{
			if (W.H < ArcMap::ShotH) continue;
			if (Cross(A, B, W.A) * Cross(A, B, W.B) < 0.f && Cross(W.A, W.B, A) * Cross(W.A, W.B, B) < 0.f) return false;
		}
		return true;
	}

	FTemper RollTemper(unsigned Seed)
	{
		unsigned S = Mix(Seed);
		FTemper T;
		T.Speed = 0.96f + 0.08f * Draw(S);
		T.Nerve = Draw(S);
		T.Cooldown = 1.3f - 0.5f * T.Nerve;
		T.Side = Draw(S) < 0.5f ? -1.f : 1.f;
		T.Lane = 2.f * Draw(S) - 1.f;
		T.Phase = Turn * Draw(S);
		return T;
	}

	void Plan(const std::vector<FBody*>& Pack, const std::vector<FPrey>& Preys, const FMap& Map, float Time, float Dt)
	{
		for (FBody* B : Pack)
		{
			if (!B->bHome) { B->bHome = true; B->Home = B->Goal = B->Pos; }
			B->Rest = std::max(0.f, B->Rest - Dt);
		}
		LookOut(Pack, Preys, Map, Dt);
		ChoosePrey(Pack, Preys);
		for (const FPrey& P : Preys) Seat(Pack, P, Map, Time);

		for (FBody* B : Pack)
		{
			B->Push = {};
			if (B->T.Mood == EMood::Distrait && std::fmod(B->Idle + B->T.Phase, 3.5f) < Dt)
			{
				// petite promenade sans but autour de son arrivée
				FPt G = Around(B->Home, B->T.Phase + B->T.Side * B->Idle, 170.f);
				G.Z = B->Home.Z;
				if (Map.Free(G.X, G.Y, B->R + 10.f, G.Z)) B->Goal = G;
			}
		}
		for (size_t i = 0; i < Pack.size(); ++i) for (size_t j = i + 1; j < Pack.size(); ++j)
		{
			FBody& A = *Pack[i]; FBody& B = *Pack[j];
			if (std::fabs(A.Pos.Z - B.Pos.Z) > 200.f) continue; // l'un au-dessus de l'autre
			const float Dx = A.Pos.X - B.Pos.X, Dy = A.Pos.Y - B.Pos.Y, Want = A.R + B.R + Elbow;
			if (std::fabs(Dx) >= Want || std::fabs(Dy) >= Want) continue;
			const float D = std::hypot(Dx, Dy);
			if (D >= Want) continue;
			const float K = std::min(1.f, 1.3f * (Want - D) / Elbow);
			const FPt U = D > 1.f ? FPt{ Dx / D, Dy / D } : FPt{ std::cos(A.T.Phase), std::sin(A.T.Phase) };
			// le plus léger s'écarte davantage : un gobelin fait place à un ogre
			const float Wa = B.R / (A.R + B.R) * 2.f, Wb = 2.f - Wa;
			A.Push.X += U.X * K * Wa; A.Push.Y += U.Y * K * Wa;
			B.Push.X -= U.X * K * Wb; B.Push.Y -= U.Y * K * Wb;
			// quelqu'un barre la route : on le contourne au lieu de pousser derrière
			auto Pass = [](FBody& X, FPt Back, float W)
			{
				const float Gx = X.Goal.X - X.Pos.X, Gy = X.Goal.Y - X.Pos.Y, L = std::hypot(Gx, Gy);
				if (L < 60.f || -(Gx * Back.X + Gy * Back.Y) / L < 0.5f) return;
				X.Push.X += -Back.Y * X.T.Side * W; X.Push.Y += Back.X * X.T.Side * W;
			};
			Pass(A, U, 0.8f * K);
			Pass(B, { -U.X, -U.Y }, 0.8f * K);
		}
	}

	FPt Move(FBody& B, const FMap& Map, ArcMap::FNav& Nav, float Dt)
	{
		if (B.T.Mood == EMood::Cache) return {};
		const float Left = Gap(B.Goal, B.Pos);
		const float Far = B.Prey >= 0 ? Gap(B.PreyPos, B.Pos) : 0.f;
		FPt Dir;
		// bloqué par la cohue dans un passage étroit : il se dégage par le chemin sûr, sans s'écarter de personne
		B.Force = std::max(0.f, B.Force - Dt);
		if (Left < 120.f || Gap(B.Pos, B.From) > 50.f) { B.From = B.Pos; B.Jam = 0.f; }
		else if ((B.Jam += Dt) > 1.2f) { B.Jam = 0.f; B.Force = 1.5f; B.Think = 0.f; B.T.Side = -B.T.Side; }
		const float Wide = B.Force > 0.f ? 0.f : 1.f;
		if (Left > 25.f)
		{
			B.Think -= Dt;
			if (B.Think <= 0.f || Gap(B.Aim, B.Pos) < 40.f)
			{
				// loin de tout, un nouveau regard sur le chemin quatre fois par seconde suffit
				B.Think = Far > 900.f ? 0.25f : 0.13f;
				if (B.Prey < 0 || Map.LineFree(B.Pos, B.Goal, B.R)) B.Aim = B.Goal;
				else
				{
					// tous vers le même héros : le calcul du chemin est partagé
					B.Aim = Nav.Steer(B.Pos, B.PreyPos, B.R);
					const float L = Gap(B.Aim, B.Pos);
					if (L > 150.f && Wide > 0.f)
					{
						// chacun sa file dans la largeur du passage
						const float Off = B.T.Lane * std::min(110.f, L * 0.35f);
						const FPt Q{ B.Aim.X - (B.Aim.Y - B.Pos.Y) / L * Off, B.Aim.Y + (B.Aim.X - B.Pos.X) / L * Off, B.Aim.Z };
						if (Map.LineFree(B.Pos, Q, B.R)) B.Aim = Q;
					}
				}
			}
			const float L = std::max(1.f, Gap(B.Aim, B.Pos));
			Dir = { (B.Aim.X - B.Pos.X) / L, (B.Aim.Y - B.Pos.Y) / L };
		}
		// flâne, tourne autour sans courir, ou fonce
		const float Pace = B.Prey < 0 ? 0.35f : (!B.bFront && Left < 260.f) ? 0.55f : 1.f;
		Dir.X = Dir.X * Pace + B.Push.X * 0.75f * Wide;
		Dir.Y = Dir.Y * Pace + B.Push.Y * 0.75f * Wide;
		const float L = std::hypot(Dir.X, Dir.Y);
		if (L < 0.15f) return {};
		const float Max = B.Prey < 0 ? 0.5f : 1.f;
		if (L > Max) { Dir.X *= Max / L; Dir.Y *= Max / L; }
		return Dir;
	}

	void Struck(FBody& B)
	{
		if (!B.bRanged && !B.bLeader && B.T.Nerve < 0.45f) B.Rest = 1.2f + 1.6f * (0.45f - B.T.Nerve);
	}

	FPt HideSpot(const FMap& Map, const std::vector<FPrey>& Preys, float R, unsigned Seed)
	{
		unsigned S = Mix(Seed);
		// la salle est fermée : il se cache là où l'on se bat, loin de l'arrivée
		const int Room = Preys.empty() ? -1 : Map.RoomAt(Preys[0].Pos.X, Preys[0].Pos.Y);
		FPt Best = Map.Safe(Room >= 0 ? Map.Prize[Room] : Map.Loot, R + 10.f);
		float BestS = -1e18f;
		for (int k = 0; k < 400; ++k)
		{
			const float X = (2.f * Draw(S) - 1.f) * Map.Hx;
			const FPt P{ X, (2.f * Draw(S) - 1.f) * Map.Hy };
			if ((Room >= 0 && Map.RoomAt(P.X, P.Y) != Room) || Map.At(P.X, P.Y) != ArcMap::ECell::Sol || !Map.Free(P.X, P.Y, R + 10.f)) continue;
			float Near = 1500.f;
			bool bSeen = false;
			for (const FPrey& H : Preys) { Near = std::min(Near, Gap(H.Pos, P)); bSeen |= Clear(Map, H.Pos, P); }
			const float Score = Near - 1.5f * std::max(0.f, Map.WallGap(P.X, P.Y) - R) - (bSeen ? 300.f : 0.f) - 0.5f * std::max(0.f, 500.f - Gap(P, Map.Stairs));
			if (Score > BestS) { BestS = Score; Best = P; }
		}
		return Best;
	}
}
