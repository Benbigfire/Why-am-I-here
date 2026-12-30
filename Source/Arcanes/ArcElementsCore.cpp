#include "ArcElementsCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <queue>

namespace ArcElem
{
	namespace
	{
		/** Hasard fixe d'une case, 0 à 1 : tous les joueurs voient la même flaque. */
		float Hash(unsigned A, unsigned B = 0)
		{
			unsigned H = A * 374761393u + B * 668265263u + 2246822519u;
			H = (H ^ (H >> 13)) * 1274126177u;
			return float((H ^ (H >> 16)) & 0xFFFF) / 65535.f;
		}

		/** Décor qui brûle : demi-largeur et demi-profondeur du modèle, en cm. */
		struct FBurnable { const char* Name; float HX, HY; EMat Mat; };
		const FBurnable Burnables[] = {
			{ "tapis", 100, 174, EMat::Tissu }, { "fauteuil", 55, 55, EMat::Tissu }, { "nid", 105, 105, EMat::Bois },
			{ "table", 55, 103, EMat::Bois }, { "caisse", 42, 42, EMat::Bois }, { "tonneaux", 85, 90, EMat::Bois },
			{ "barque", 80, 125, EMat::Bois }, { "bibliotheque", 95, 45, EMat::Bois }, { "baliste", 108, 115, EMat::Bois },
			{ "ratelier", 80, 30, EMat::Bois }, { "horloge", 40, 45, EMat::Bois }, { "wagonnet", 52, 105, EMat::Bois },
		};
		constexpr int Side[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
	}

	int FField::At(float X, float Y)
	{
		const int R = int(std::floor((X - MidX + ArcMap::Half) / Cell)), C = int(std::floor((Y - MidY + ArcMap::Half) / Cell));
		return R < 0 || C < 0 || R >= G || C >= G ? -1 : R * G + C;
	}

	template <class F> void FField::Disc(float X, float Y, float R, F Fn)
	{
		const int A0 = std::max(0, int((X - MidX - R + ArcMap::Half) / Cell)), A1 = std::min(G - 1, int((X - MidX + R + ArcMap::Half) / Cell));
		const int B0 = std::max(0, int((Y - MidY - R + ArcMap::Half) / Cell)), B1 = std::min(G - 1, int((Y - MidY + R + ArcMap::Half) / Cell));
		const int Mid = At(X, Y);
		const float Z = Mid >= 0 ? Ground[Mid] : 0.f;
		for (int A = A0; A <= A1; ++A) for (int B = B0; B <= B1; ++B)
		{
			const int I = A * G + B;
			const float DX = CX(I) - X, DY = CY(I) - Y, D = std::sqrt(DX * DX + DY * DY);
			// un sort dans une salle ne touche pas le sol de la salle voisine, plus haute ou plus basse
			if ((D <= R || I == Mid) && Mat[I] != EMat::Mur && std::fabs(Ground[I] - Z) < 40.f) Fn(I, R > 0.f ? D / R : 0.f);
		}
	}

	void FField::Touch(int I)
	{
		const int R = I / G, C = I % G;
		R0 = std::min(R0, R); R1 = std::max(R1, R);
		C0 = std::min(C0, C); C1 = std::max(C1, C);
	}

	void FField::Build(const ArcMap::FMap& Map)
	{
		const size_t Num = size_t(G) * G;
		Mat.assign(Num, EMat::Mur);
		Ground.assign(Num, 0.f);
		for (int I = 0; I < G * G; ++I)
		{
			const float X = CX(I), Y = CY(I);
			const ArcMap::ECell C = Map.At(X, Y);
			Ground[I] = Map.Kind == ArcMap::EKind::Train ? Map.FloorAt(X, Y, 0.f) : Map.FloorAt(X, Y); // sous l'étage d'une galerie : c'est le plancher qui mouille et qui brûle
			if (C == ArcMap::ECell::Vide || Map.WallGap(X, Y) < 0.f) continue;
			// les marches restent sèches : l'eau n'y tient pas
			if (std::fabs(Ground[I] - Map.LevelAt(X, Y)) > 1.f) continue;
			Mat[I] = C == ArcMap::ECell::Eau ? EMat::Bassin : EMat::Pierre;
		}
		auto Lay = [&](const ArcMap::FItem& It)
		{
			for (const FBurnable& B : Burnables)
			{
				if (std::strcmp(It.Name, B.Name) != 0) continue;
				// les modèles regardent vers +Y : leur largeur est en travers de la direction Yaw
				const float A = It.Yaw * 3.14159265f / 180.f, Ca = std::cos(A), Sa = std::sin(A);
				const float HX = B.HX * It.SX, HY = B.HY * It.SY, R = std::sqrt(HX * HX + HY * HY);
				Disc(It.X, It.Y, R, [&](int I, float)
				{
					const float DX = CX(I) - It.X, DY = CY(I) - It.Y;
					if (std::fabs(DX * Ca + DY * Sa) <= HY + 12.f && std::fabs(DY * Ca - DX * Sa) <= HX + 12.f && Mat[I] == EMat::Pierre) Mat[I] = B.Mat;
				});
			}
		};
		for (const ArcMap::FItem& It : Map.Items) Lay(It);
		for (const ArcMap::FQuarter& Q : Map.Quarters) for (const ArcMap::FItem& It : Q.Items) Lay(It);
		Clear();
	}

	void FField::Clear()
	{
		const size_t Num = size_t(G) * G;
		for (std::vector<float>* V : { &Water, &Age, &Heat, &Burn, &Fuel, &Warm, &Ice, &Stir, &Flow }) V->assign(Num, 0.f);
		Own.assign(Num, 0);
		for (int I = 0; I < G * G; ++I) Fuel[I] = Reserve(I);
		Winds.clear();
		Puffs.clear();
		R0 = C0 = G; R1 = C1 = -1;
		K0 = L0 = G; K1 = L1 = -1;
		NumWet = NumHot = 0;
		Left = 0.f;
		++Version;
	}

	void FField::Puff(int I)
	{
		if (Puffs.size() < 64) Puffs.push_back({ CX(I) + (Hash(I, Version) - 0.5f) * Cell, CY(I) + (Hash(Version, I) - 0.5f) * Cell, Ground[I] });
	}

	void FField::Spill(float X, float Y, float R, unsigned char By)
	{
		Disc(X, Y, R, [&](int I, float D)
		{
			if (Mat[I] == EMat::Bassin) return;
			const float Pour = 1.7f * (1.2f - 0.5f * D) * (0.75f + 0.5f * Hash(I));
			// reversée au même endroit, l'eau repart pour 30 s sans monter indéfiniment
			Water[I] = std::max(Water[I], std::min(3.f, Water[I] * 0.5f + Pour));
			Age[I] = 0.f;
			Stir[I] = 1.f;
			if (Heat[I] <= 0.f) Own[I] = By;
			Touch(I);
		});
		++Version;
	}

	int FField::Ignite(float X, float Y, float R, unsigned char By, bool bOnlyFuel, float Extra)
	{
		int Lit = 0;
		Disc(X, Y, R, [&](int I, float D)
		{
			if (Mat[I] == EMat::Bassin) return;
			if (Ice[I] > 0.f)
			{
				Ice[I] = 0.f; // la glace redevient de l'eau
				Touch(I);
				return;
			}
			if (Water[I] > WetFrom)
			{
				// chacun prend sur l'autre : pas de flamme ici, mais moins d'eau
				Water[I] = std::max(0.f, Water[I] - 0.9f);
				if (Hash(I, Version) < 0.4f) Puff(I);
				Touch(I);
				return;
			}
			const bool bFuel = Reserve(I) > 0.f && Fuel[I] > 1.f;
			if (!bFuel && (bOnlyFuel || D > 0.7f + 0.3f * Hash(I))) return; // bord irrégulier
			Heat[I] = 1.f;
			Burn[I] = std::max(Burn[I], (bFuel ? 0.5f : StoneBurn * (0.8f + 0.4f * Hash(I, 7))) + Extra);
			Own[I] = By;
			Touch(I);
			++Lit;
		});
		if (Lit > 0 || !bOnlyFuel) ++Version;
		return Lit;
	}

	void FField::Freeze(float X, float Y, float R)
	{
		Disc(X, Y, R, [&](int I, float)
		{
			if (Water[I] > WetFrom)
			{
				Ice[I] = IceStay * (0.85f + 0.3f * Hash(I));
				Touch(I);
			}
		});
		Cool(X, Y, R);
		++Version;
	}

	int FField::Cool(float X, float Y, float R)
	{
		int Out = 0;
		if (NumHot == 0) return 0;
		Disc(X, Y, R, [&](int I, float)
		{
			if (Heat[I] <= 0.f) return;
			Heat[I] -= 0.35f;
			Burn[I] = std::min(Burn[I], 0.4f);
			if (Hash(I, Version) < 0.3f) Puff(I);
			if (Heat[I] <= 0.f) { Heat[I] = Burn[I] = 0.f; ++Out; }
		});
		++Version;
		return Out;
	}

	void FField::Blow(const FWind& W)
	{
		if (Winds.size() >= 8) Winds.erase(Winds.begin());
		Winds.push_back(W);
		Disc(W.X, W.Y, W.Len, [&](int I, float) { if (Water[I] > 0.f || Heat[I] > 0.f) Touch(I); });
	}

	void FField::WindAt(float X, float Y, float& VX, float& VY) const
	{
		VX = VY = 0.f;
		for (const FWind& W : Winds)
		{
			const float DX = X - W.X, DY = Y - W.Y, D = std::sqrt(DX * DX + DY * DY);
			if (D > W.Len) continue;
			const float K = 1.f - 0.5f * D / W.Len, NX = D > 1.f ? DX / D : 0.f, NY = D > 1.f ? DY / D : 0.f;
			if (W.Around != 0) { VX += NX * K * W.Around; VY += NY * K * W.Around; }
			else if (D < 60.f || NX * W.DX + NY * W.DY >= W.CosHalf) { VX += W.DX * K; VY += W.DY * K; }
		}
		const float L = std::sqrt(VX * VX + VY * VY);
		if (L > 1.f) { VX /= L; VY /= L; }
	}

	bool FField::Advance(float Seconds)
	{
		if (Mat.empty()) return false;
		const bool bIdle = R1 < 0 && Winds.empty() && !bRegrow;
		if (bIdle) { Left = 0.f; return false; }
		Left = std::min(Left + Seconds, 3.f * Dt); // après un blocage, on ne rattrape pas tout
		bool bAny = false;
		while (Left >= Dt) { Left -= Dt; Step(); bAny = true; }
		return bAny;
	}

	void FField::Step()
	{
		++Version;
		const int A0 = std::max(1, R0 - 1), A1 = std::min(G - 2, R1 + 1), B0 = std::max(1, C0 - 1), B1 = std::min(G - 2, C1 + 1);
		const bool bWind = !Winds.empty();
		const float Crowd = NumWet > WetCalm ? float(NumWet) / WetCalm : 1.f;

		// ----- L'eau s'étale vers les cases voisines plus basses, et le vent la pousse -----
		if (NumWet > 0 || R1 >= 0)
		{
			for (int R = A0; R <= A1; ++R) for (int C = B0; C <= B1; ++C)
			{
				const int I = R * G + C;
				if (Water[I] <= 0.f || Ice[I] > 0.f || Age[I] > WaterStay) continue;
				auto Send = [&](int J, float Q)
				{
					if (Mat[J] == EMat::Mur || std::fabs(Ground[J] - Ground[I]) > 1.f || Ice[J] > 0.f || Q <= 0.f) return;
					Flow[I] -= Q;
					if (Mat[J] == EMat::Bassin) return; // elle rejoint le bassin
					const float Had = Water[J];
					Age[J] = Had > 0.05f ? (Age[J] * Had + Age[I] * Q) / (Had + Q) : Age[I];
					if (Heat[J] <= 0.f && Had < 0.05f) Own[J] = Own[I];
					Flow[J] += Q;
				};
				if (Water[I] > Film)
				{
					for (const auto& S : Side)
					{
						const int J = (R + S[0]) * G + C + S[1];
						const float D = Water[I] - Water[J];
						if (D > 0.15f) Send(J, 0.18f * std::min(D, Water[I] - Film) * (0.5f + Hash(J, I)));
					}
				}
				float VX = 0.f, VY = 0.f;
				if (bWind) WindAt(CX(I), CY(I), VX, VY);
				if (VX != 0.f || VY != 0.f)
				{
					Stir[I] = 1.f;
					Send((R + (VX > 0.f ? 1 : -1)) * G + C, 0.38f * std::fabs(VX) * Water[I]);
					Send(R * G + C + (VY > 0.f ? 1 : -1), 0.38f * std::fabs(VY) * Water[I]);
				}
			}
		}

		// ----- Chaque case -----
		int NR0 = G, NR1 = -1, NC0 = G, NC1 = -1, Wets = 0, Hots = 0;
		for (int R = A0; R <= A1; ++R) for (int C = B0; C <= B1; ++C)
		{
			const int I = R * G + C;
			Water[I] = std::max(0.f, Water[I] + Flow[I]);
			Flow[I] = 0.f;
			Stir[I] = std::max(0.f, Stir[I] - Dt / 1.5f);
			if (Mat[I] == EMat::Mur || Mat[I] == EMat::Bassin) { Water[I] = 0.f; continue; }

			if (Ice[I] > 0.f) Ice[I] = std::max(0.f, Ice[I] - Dt); // l'eau prise ne vieillit pas
			else if (Water[I] > 0.f)
			{
				Age[I] += Age[I] < WaterStay ? Dt * (Age[I] > 4.f ? Crowd * Crowd * Crowd * Crowd : 1.f) : Dt;
				if (Age[I] >= WaterStay + WaterSink || Water[I] < 0.02f) Water[I] = 0.f;
			}

			if (Heat[I] > 0.f)
			{
				// l'eau sur la case, et un peu celle d'à côté, mange la flamme et part en vapeur
				float Wash = Water[I] > 0.f ? std::min(1.f, Water[I]) : 0.f;
				if (Water[I] > 0.f) Water[I] = std::max(0.f, Water[I] - 0.8f * Dt);
				for (const auto& S : Side)
				{
					const int J = I + S[0] * G + S[1];
					if (Water[J] <= WetFrom || Ice[J] > 0.f) continue;
					Wash += 0.12f;
					Water[J] = std::max(0.f, Water[J] - 0.12f * Dt);
				}
				const bool bFuel = Reserve(I) > 0.f && Fuel[I] > 0.f;
				if (Wash > 0.f)
				{
					Heat[I] -= 1.1f * Wash * Dt;
					Stir[I] = 1.f;
					if (Hash(I, Version) < 0.10f) Puff(I);
				}
				float VX = 0.f, VY = 0.f;
				if (bWind) WindAt(CX(I), CY(I), VX, VY);
				const float Blown = std::sqrt(VX * VX + VY * VY);
				if (bFuel) Fuel[I] -= Dt * (1.f + Blown);
				else if (Burn[I] > 0.f) Burn[I] -= Dt;
				const bool bFed = bFuel || Burn[I] > 0.f;
				if (!bFed) Heat[I] -= 1.3f * Dt;
				else if (Wash <= 0.f) Heat[I] = std::min(1.f, Heat[I] + 0.6f * Dt);
				if (!bFuel) Heat[I] -= 3.f * Blown * Dt; // rien à attiser sur la pierre : le vent souffle la flamme
				// ce qui brûle à côté s'échauffe, bien plus vite sous le vent
				for (const auto& S : Side)
				{
					const int J = I + S[0] * G + S[1];
					if (Reserve(J) <= 0.f || Heat[J] > 0.f || Fuel[J] < 1.f || Water[J] > WetFrom || Ice[J] > 0.f) continue;
					Warm[J] += Dt * (0.45f + 4.f * std::max(0.f, VX * S[0] + VY * S[1]));
					if (Warm[J] < 1.f) continue;
					Warm[J] = 0.f;
					Heat[J] = 0.4f;
					Own[J] = Own[I];
				}
				if (Heat[I] <= 0.05f) Heat[I] = Burn[I] = 0.f;
			}

			if (Water[I] > WetFrom) ++Wets;
			if (Heat[I] > 0.f) ++Hots;
			if (Water[I] > 0.f || Heat[I] > 0.f || Ice[I] > 0.f)
			{
				NR0 = std::min(NR0, R); NR1 = std::max(NR1, R);
				NC0 = std::min(NC0, C); NC1 = std::max(NC1, C);
			}
		}
		// le bois et le tissu redeviennent combustibles, sinon un décor ne servirait qu'une fois
		bRegrow = false;
		if (Version % 10 == 0 || NR1 < 0)
		{
			K0 = G; K1 = -1; L0 = G; L1 = -1;
			for (int I = 0; I < G * G; ++I)
			{
				const float Full = Reserve(I);
				if (Full <= 0.f || Heat[I] > 0.f || Fuel[I] >= Full) continue;
				Fuel[I] = std::min(Full, Fuel[I] + (Version % 10 == 0 ? 0.2f : 0.f));
				Warm[I] = 0.f;
				bRegrow = true;
				K0 = std::min(K0, I / G); K1 = std::max(K1, I / G);
				L0 = std::min(L0, I % G); L1 = std::max(L1, I % G);
			}
		}
		else bRegrow = true;

		for (FWind& W : Winds) W.Life -= Dt;
		Winds.erase(std::remove_if(Winds.begin(), Winds.end(), [](const FWind& W) { return W.Life <= 0.f; }), Winds.end());
		R0 = std::min(NR0, K0); R1 = std::max(NR1, K1); C0 = std::min(NC0, L0); C1 = std::max(NC1, L1);
		NumWet = Wets;
		NumHot = Hots;
	}

	std::vector<FNode> FField::Current(float X, float Y, float R, unsigned Seed) const
	{
		std::vector<FNode> Out;
		if (Mat.empty()) return Out;
		auto Conducts = [&](int I) { return Basin(I) || Wet(I); };
		// il entre par la case mouillée la plus proche du point frappé
		int First = -1;
		float Near = R * R;
		const int Span = int(R / Cell) + 1, Mid = At(X, Y);
		if (Mid < 0) return Out;
		for (int A = std::max(0, Mid / G - Span); A <= std::min(G - 1, Mid / G + Span); ++A) for (int B = std::max(0, Mid % G - Span); B <= std::min(G - 1, Mid % G + Span); ++B)
		{
			const int I = A * G + B;
			const float D = (CX(I) - X) * (CX(I) - X) + (CY(I) - Y) * (CY(I) - Y);
			if (D <= Near && Conducts(I) && std::fabs(Ground[I] - Ground[Mid]) < 40.f) { Near = D; First = I; }
		}
		if (First < 0) return Out;

		// plus court chemin sur un terrain inégal : c'est ce qui donne des branches d'éclair plutôt qu'un rond
		struct FOpen { float T; int Cell, From; bool operator<(const FOpen& O) const { return T > O.T; } };
		std::priority_queue<FOpen> Open;
		std::vector<bool> Seen(size_t(G) * G, false);
		Open.push({ 0.f, First, -1 });
		while (!Open.empty())
		{
			const FOpen O = Open.top();
			Open.pop();
			if (Seen[O.Cell]) continue;
			Seen[O.Cell] = true;
			const int Me = int(Out.size());
			Out.push_back({ O.Cell, O.From, O.T });
			const int Row = O.Cell / G, Col = O.Cell % G;
			for (int A = -1; A <= 1; ++A) for (int B = -1; B <= 1; ++B)
			{
				if ((!A && !B) || Row + A < 0 || Row + A >= G || Col + B < 0 || Col + B >= G) continue;
				const int J = (Row + A) * G + Col + B;
				if (Seen[J] || !Conducts(J) || std::fabs(Ground[J] - Ground[O.Cell]) > 1.f) continue;
				const float T = O.T + (A && B ? 1.41f : 1.f) * Cell * (0.5f + Hash(J, Seed)) / CurrentSpeed;
				if (T * CurrentSpeed <= CurrentReach) Open.push({ T, J, Me });
			}
		}
		return Out;
	}

	bool FField::AnyBurning(float X, float Y, float R, int* Found) const
	{
		if (NumHot == 0) return false;
		bool bAny = false;
		const_cast<FField*>(this)->Disc(X, Y, R, [&](int I, float) { if (!bAny && Burning(I)) { bAny = true; if (Found) *Found = I; } });
		return bAny;
	}

	bool FField::AnyWet(float X, float Y, float R) const
	{
		if (NumWet == 0) return false;
		bool bAny = false;
		const_cast<FField*>(this)->Disc(X, Y, R, [&](int I, float) { bAny = bAny || Wet(I); });
		return bAny;
	}

	void FField::Flames(std::vector<FFlame>& Out) const
	{
		Out.clear();
		if (NumHot == 0) return;
		for (int R = std::max(0, R0 & ~1); R <= R1; R += 2) for (int C = std::max(0, C0 & ~1); C <= C1; C += 2)
		{
			float X = 0.f, Y = 0.f, Z = 0.f, Sum = 0.f, Tall = 1.f;
			for (int K = 0; K < 4; ++K)
			{
				const int I = std::min(G - 1, R + (K >> 1)) * G + std::min(G - 1, C + (K & 1));
				if (Heat[I] <= 0.f) continue;
				X += CX(I) * Heat[I]; Y += CY(I) * Heat[I]; Sum += Heat[I];
				Z = Ground[I];
				if (Reserve(I) > 0.f && Fuel[I] > 0.f) Tall = 1.5f;
			}
			if (Sum <= 0.05f) continue;
			const int Seed = R * G + C;
			Out.push_back({ X / Sum + (Hash(Seed) - 0.5f) * 30.f, Y / Sum + (Hash(Seed, 1) - 0.5f) * 30.f, Z, std::min(1.f, 0.35f + 0.25f * Sum) * Tall * std::min(1.f, Sum * 1.5f), Seed });
		}
	}

	std::vector<FPuff> FField::TakePuffs()
	{
		std::vector<FPuff> Out;
		Out.swap(Puffs);
		return Out;
	}

	float FField::Level(int I) const
	{
		if (Water[I] <= 0.f) return -9.f;
		const float Full = std::min(2.6f, 0.4f + 0.9f * Water[I]);
		if (Age[I] <= WaterStay) return Water[I] > WetFrom ? Full : -9.f + (Full + 9.f) * Water[I] / WetFrom;
		return Full - (Full + 9.f) * std::min(1.f, (Age[I] - WaterStay) / WaterSink);
	}

	void FField::Paint(std::vector<std::uint8_t>& Rgba) const
	{
		Rgba.assign(size_t(G) * G * 4, 0);
		for (int R = std::max(0, R0 - 1); R <= std::min(G - 1, R1 + 1); ++R) for (int C = std::max(0, C0 - 1); C <= std::min(G - 1, C1 + 1); ++C)
		{
			const int I = R * G + C;
			std::uint8_t* P = &Rgba[size_t(I) * 4];
			P[0] = std::uint8_t(std::max(0.f, std::min(255.f, (Level(I) + 9.f) / 12.f * 255.f)));
			const float Full = Reserve(I), Black = Full > 0.f ? std::min(1.f, 1.5f * (1.f - std::max(0.f, Fuel[I]) / Full)) : 0.f;
			P[1] = std::uint8_t((0.3f * Black + 0.7f * std::min(1.f, Heat[I])) * 255.f);
			P[2] = std::uint8_t(std::min(1.f, Ice[I] / 1.2f) * 255.f); // elle fond sur la fin
			P[3] = std::uint8_t(Stir[I] * 255.f);
		}
	}

	bool FField::Bounds(ArcMap::FRect& Out) const
	{
		if (R1 < 0) return false;
		Out.X0 = (R0 - 1) * Cell - ArcMap::Half + MidX; Out.X1 = (R1 + 2) * Cell - ArcMap::Half + MidX;
		Out.Y0 = (C0 - 1) * Cell - ArcMap::Half + MidY; Out.Y1 = (C1 + 2) * Cell - ArcMap::Half + MidY;
		Out.Z = 0.f;
		return true;
	}
}
