#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <queue>

namespace ArcMap
{
	namespace
	{
		constexpr float Pi = 3.14159265f;
		constexpr float NavR = 78.f; // la grille des chemins laisse passer l'ogre (75)

		/** Tirage au sort identique sur toutes les machines. */
		struct FRng
		{
			unsigned S;
			explicit FRng(unsigned Seed) : S(Seed * 2654435761u + 0x9E3779B9u) { if (!S) S = 1; for (int i = 0; i < 4; ++i) Next(); }
			unsigned Next() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return S; }
			float F() { return (Next() >> 8) / 16777216.f; }
			float R(float A, float B) { return A + (B - A) * F(); }
			int I(int A, int B) { return A + int(Next() % unsigned(B - A + 1)); }
			bool Chance(float P) { return F() < P; }
		};

		float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y); }
		FPt Mid(int i, int j) { return { (i + 0.5f) * Cell - Half, (j + 0.5f) * Cell - Half }; }
		bool In(int i, int j) { return i >= 0 && j >= 0 && i < N && j < N; }

		FPt Polar(float A, float D) { return { std::cos(A) * D, std::sin(A) * D }; }
		float Deg(float A) { return A * 180.f / Pi; }

		float SegDist(FPt P, FPt A, FPt B)
		{
			const float Dx = B.X - A.X, Dy = B.Y - A.Y, L = Dx * Dx + Dy * Dy;
			const float T = L > 0 ? std::clamp(((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / L, 0.f, 1.f) : 0.f;
			return std::hypot(P.X - A.X - Dx * T, P.Y - A.Y - Dy * T);
		}

		constexpr float Door = 420.f; // passage entre deux salles
		constexpr float WallT = 42.f; // demi-épaisseur d'un mur

		float Angle(FPt P) { return std::atan2(P.Y, P.X); }
		FPt Add(FPt A, FPt D, float L) { return { A.X + D.X * L, A.Y + D.Y * L }; }

		constexpr float RampLen = 240.f;    // longueur des petites marches
		constexpr float GrandFoot = 2250.f; // pied du grand escalier
		constexpr float GrandRise = 240.f;

		struct FBuilder
		{
			FMap& M;
			FRng R;
			struct FKeep { FPt P; float R; };
			std::vector<FKeep> Keep;  // places à laisser dégagées (arrivées, escalier, coffre, butin, passages)
			std::vector<FPt> Basins;  // fontaines
			std::vector<FPt> Outlets; // arrivées d'eau dans le mur
			std::vector<FPt> Hung;    // ce qui est accroché aux murs
			std::vector<FPt> Mares;   // petites mares rondes
			float Pool = 0;           // rayon du bassin de la pieuvre

			FBuilder(FMap& InM, unsigned Seed) : M(InM), R(Seed) {}

			ECell Get(int i, int j) const { return In(i, j) ? M.Cells[i][j] : ECell::Vide; }
			float Zed(FPt P) const { return M.RoomZ(M.RoomAt(P.X, P.Y)); }
			/** Z compte à partir du sol de la salle. */
			void Put(const char* Name, FPt P, float Z, float Yaw, float S, ETint T = ETint::Blanc) { M.Items.push_back({ Name, P.X, P.Y, Z + Zed(P), Yaw, S, S, S, T }); }

			float Lo(int Room) const { return M.Edge[Room == StairRoom ? 0 : StairRoom - Room]; }
			float Hi(int Room) const { return M.Edge[Room == StairRoom ? 1 : Rooms - Room]; }
			float Mean(int Room) const { return (Lo(Room) + Hi(Room)) / 2; }
			/** Point au hasard dans une salle. */
			FPt Any(int Room)
			{
				const float A = R.R(Lo(Room), Hi(Room)), T = R.F();
				return Polar(A, std::sqrt(M.Core * M.Core + (M.Rad * M.Rad - M.Core * M.Core) * T));
			}

			float WaterDist(FPt P) const
			{
				float Best = 1e9f;
				const int Room = M.RoomAt(P.X, P.Y);
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) if (M.Cells[i][j] == ECell::Eau) { const FPt C = Mid(i, j); if (M.RoomAt(C.X, C.Y) == Room) Best = std::min(Best, Dist(P, C)); }
				return Best;
			}

			bool Kept(FPt P, float Rad) const
			{
				for (const FKeep& K : Keep) if (Dist(K.P, P) < K.R + Rad) return true;
				return false;
			}

			/** Au sec, rebords de fontaine compris. */
			bool Dry(FPt P, float Rad) const
			{
				for (const FPt& B : Basins) if (Dist(B, P) < 240.f + Rad) return false;
				if (M.At(P.X, P.Y) != ECell::Sol) return false;
				for (int a = 0; a < 16; ++a) { const FPt Q = Polar(a * Pi / 8, Rad); if (M.At(P.X + Q.X, P.Y + Q.Y) == ECell::Eau) return false; }
				return true;
			}

			/** Obstacle au milieu du passage : un ogre (rayon 75) passe toujours de chaque côté. */
			bool Post(FPt P, float Rad, float H)
			{
				if (Kept(P, Rad) || !Dry(P, Rad + 10) || M.WallGap(P.X, P.Y) < Rad + 200.f) return false;
				for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				M.Posts.push_back({ P.X, P.Y, Rad, H });
				return true;
			}

			/** Obstacle rangé contre un mur rond : l'enceinte, ou la margelle du puits. */
			bool Lean(float A, bool bInside, float Rad, float H, FPt& Out)
			{
				const FPt P = Polar(A, bInside ? M.Core + Rad + 4 : M.Rad - Rad - 4);
				if (Kept(P, Rad) || !Dry(P, Rad + 10)) return false;
				for (const FWall& W : M.Inner) if (SegDist(P, W.A, W.B) - W.T < Rad + 200.f) return false;
				for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				M.Posts.push_back({ P.X, P.Y, Rad, H });
				Out = P;
				return true;
			}

			/** Y a-t-il quelque chose d'accroché à moins de D de ce point du mur ? */
			bool Hides(FPt P, float D) const
			{
				for (const FPt& O : Hung) if (Dist(O, P) < D) return true;
				return false;
			}

			/** Meuble long : deux ronds de collision à Side de part et d'autre du centre, selon Axis (degrés). */
			bool Twin(FPt C, float Axis, float Side, float Rad, float H, bool bLean)
			{
				const FPt D = Polar(Axis * Pi / 180, Side), Two[2] = { { C.X + D.X, C.Y + D.Y }, { C.X - D.X, C.Y - D.Y } };
				for (const FPt& P : Two)
				{
					if (Kept(P, Rad) || !Dry(P, Rad + 10)) return false;
					if (!bLean && M.WallGap(P.X, P.Y) < Rad + 200.f) return false;
					for (const FWall& W : M.Inner) if (SegDist(P, W.A, W.B) - W.T < Rad + 200.f) return false;
					for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				}
				for (const FPt& P : Two) M.Posts.push_back({ P.X, P.Y, Rad, H });
				return true;
			}

			/** Mur droit posé à la hauteur Z, monté sur un soutènement de Under. High : hauteur au-dessus du sol du haut. */
			void Span(FPt A, FPt B, float T, float Z, float Under, float High)
			{
				const float L = Dist(A, B);
				if (L < 20) return;
				const FPt D{ (B.X - A.X) / L, (B.Y - A.Y) / L };
				const float Yaw = Deg(std::atan2(D.X, -D.Y));
				const float Face = std::cos(Yaw * Pi / 180) > 0 ? Yaw + 180 : Yaw; // tournée vers la caméra
				M.Inner.push_back({ A, B, T, Under + High, Z });
				const int K = std::max(1, int(std::lround(L / 200)));
				for (int k = 0; k < K; ++k)
				{
					const FPt P = Add(A, D, L * (k + 0.5f) / K);
					M.Items.push_back({ "mur", P.X, P.Y, Z - 30, Face, L / K / 200 * 1.03f, T / WallT * 1.05f, (Under + High + 30) / 240 + (Under > 0 ? 0.f : R.R(-0.04f, 0.04f)), ETint::Pierre });
				}
			}
			/** Hauteur d'un mur vu du sud : haut s'il file vers le fond, muret s'il barre la vue. */
			static float Tall(FPt D) { return (0.92f - 0.52f * std::clamp((std::abs(D.Y) - 0.3f) / 0.5f, 0.f, 1.f)) * 240 - 30; }
			/** Petite cloison dans une salle. */
			void Wall(FPt A, FPt B)
			{
				const float L = Dist(A, B);
				Span(A, B, WallT, Zed(Polar(Angle({ (A.X + B.X) / 2, (A.Y + B.Y) / 2 }), 1)), 0, Tall({ (B.X - A.X) / L, (B.Y - A.Y) / L }));
			}

			void Blob(FPt C, float Rad)
			{
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) if (Dist(Mid(i, j), C) < Rad + 70 && M.Cells[i][j] == ECell::Sol) M.Cells[i][j] = ECell::Eau;
			}
			void Fountain(FPt C)
			{
				C = { std::lround(C.X / Cell) * Cell, std::lround(C.Y / Cell) * Cell };
				const int I = int(std::lround((C.X + Half) / Cell)), J = int(std::lround((C.Y + Half) / Cell));
				for (int i = I - 2; i < I + 2; ++i) for (int j = J - 2; j < J + 2; ++j)
				{
					const bool bCorner = (i == I - 2 || i == I + 1) && (j == J - 2 || j == J + 1);
					if (!bCorner && Get(i, j) != ECell::Vide) M.Cells[i][j] = ECell::Eau;
				}
				Basins.push_back(C);
				Put("fontaine", C, 5, 180, 1.f, ETint::Pierre);
				M.Posts.push_back({ C.X, C.Y, 52.f, 150.f });
			}

			/** Rectangles couvrant les cases choisies. */
			template <class F> std::vector<FRect> Merge(F Want)
			{
				bool Done[N][N] = {};
				std::vector<FRect> Out;
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
				{
					if (Done[i][j] || !Want(i, j)) continue;
					int J1 = j; while (J1 + 1 < N && !Done[i][J1 + 1] && Want(i, J1 + 1)) ++J1;
					int I1 = i;
					for (bool bOk = true; bOk && I1 + 1 < N;)
					{
						for (int k = j; k <= J1; ++k) if (Done[I1 + 1][k] || !Want(I1 + 1, k)) { bOk = false; break; }
						if (bOk) ++I1;
					}
					for (int a = i; a <= I1; ++a) for (int b = j; b <= J1; ++b) Done[a][b] = true;
					Out.push_back({ i * Cell - Half, (I1 + 1) * Cell - Half, j * Cell - Half, (J1 + 1) * Cell - Half });
				}
				return Out;
			}

			void Plan();
			void Doors();
			void Partitions(int Room);
			void Places();
			void Enclosure();
			void Obstacles();
			void Furniture();
			void FloorTiles();
			void Stones();
			void Dressing();
			void Spawning();
			bool Valid() const;
			bool Linked() const;
		};

		void FBuilder::Plan()
		{
			M.Rad = 3200.f;
			M.Core = 1000.f;
			// Comme sur le dessin : la salle 1 à gauche, on tourne par le bas, le boss en haut à droite, l'escalier en haut à gauche
			const float Base[] = { -60, -24, 76, 132, 188, 244, 300 }, Play[] = { 0, 0, 2, 4, 5, 4, 0 };
			for (int k = 0; k <= Rooms; ++k) M.Edge[k] = (Base[k] + R.R(-Play[k], Play[k])) * Pi / 180;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j); // toute case qui touche l'anneau, plus le dessous des murs
				const float Near = std::hypot(std::max(0.f, std::abs(P.X) - 50), std::max(0.f, std::abs(P.Y) - 50)), Far = std::hypot(std::abs(P.X) + 50, std::abs(P.Y) + 50);
				M.Cells[i][j] = Near < M.Rad + 20 && Far > M.Core - 20 ? ECell::Sol : ECell::Vide;
			}
			M.Boss = Polar(Mean(BossRoom), 2100);
			Doors();

			// De l'eau partout, mais peu : la base du jeu, ce sont les combos. Un grand bassin seulement chez la pieuvre.
			if (M.Kind == EKind::Egouts)
			{
				Pool = 620.f;
				M.Pool = M.Boss;
				Blob(M.Pool, Pool);
			}
			else
			{
				for (int t = 0; t < 60; ++t)
				{
					M.Pool = Polar(Mean(BossRoom) + (R.Chance(0.5f) ? 1.f : -1.f) * R.R(0.4f, 0.6f), R.R(1600, 2650));
					if (!Kept(M.Pool, 340.f)) break;
				}
				Fountain(M.Pool);
			}
			for (int k = 0; k < Fights; ++k)
			{
				// loin des arrivées et des marches
				FPt C; float A = Mean(k);
				for (int t = 0; t < 60; ++t)
				{
					A = R.R(Lo(k) + 0.2f, Hi(k) - 0.2f); C = Polar(A, R.R(1550, 2750));
					if (!Kept(C, 340.f)) break;
				}
				if (M.Kind == EKind::Egouts || (M.Kind == EKind::Forge && k % 2))
				{
					// mare au pied du mur, sous une bouche d'égout
					C = Polar(A, M.Rad - R.R(150, 230));
					const float Size = R.R(170, 230);
					Mares.push_back(C); Blob(C, Size - 40);
					Outlets.push_back(Polar(A, M.Rad));
				}
				else Fountain(C);
			}
			for (int k = 0; k < Fights; ++k) Partitions(k);
		}

		void FBuilder::Doors()
		{
			for (int k = 0; k < Rooms - 1; ++k)
			{
				const float A = M.Edge[StairRoom - k], At = k == BossRoom ? 1650.f : R.R(1750, 2450);
				const FPt D = Polar(A, 1), Up{ D.Y, -D.X }; // on tourne dans le sens du dessin
				const FPt P = Polar(A, At);
				const float Z = M.RoomZ(k), High = Tall(D);
				Span(Polar(A, M.Core - 30), Polar(A, At - Door / 2), WallT, Z, StepH, High);
				Span(Polar(A, At + Door / 2), Polar(A, M.Rad + 20), WallT, Z, StepH, High);
				M.Gates[k] = { P, Deg(Angle(Up)), Z + StepH };
				// petites marches du côté bas, entre deux rampes de pierre
				const FPt Top = Add(P, Up, -WallT), Foot = Add(P, Up, -WallT - RampLen);
				M.Ramps.push_back({ Foot, Up, RampLen, Door / 2 + 20, Z, Z + StepH });
				for (int s = -1; s <= 1; s += 2) Span(Add(Top, D, s * (Door / 2 + 20)), Add(Foot, D, s * (Door / 2 + 20)), 20, Z, 0, StepH + 25);
				// deux bornes à crâne de chaque côté du passage
				for (int s = -1; s <= 1; s += 2)
				{
					const FPt Q = Add(P, D, s * (Door / 2 + 30));
					M.Items.push_back({ "pilier", Q.X, Q.Y, Z, Deg(Angle(Up)), 0.85f, 0.85f, (StepH + 122) / 339, ETint::Pierre });
					M.Items.push_back({ "crane", Q.X, Q.Y, Z + StepH + 120, 180 + s * R.R(5, 25), 0.75f, 0.75f, 0.75f, ETint::Blanc });
				}
				Keep.push_back({ P, 210.f });
				Keep.push_back({ Add(Foot, Up, 40), 170.f });
				Keep.push_back({ Add(Foot, Up, -190), 230.f });
				M.Enter[k + 1] = Add(P, Up, 430);
				Keep.push_back({ M.Enter[k + 1], 250.f });
			}
			// Du côté de la salle 1, la cage du grand escalier fait un haut mur
			const float A = M.Edge[Rooms];
			Span(Polar(A, M.Core - 30), Polar(A, M.Rad + 20), WallT, 0, M.RoomZ(StairRoom), 40);
			M.Enter[0] = Polar(A - 0.26f, 2150);
			Keep.push_back({ M.Enter[0], 250.f });
			// Le grand escalier monte vers l'enceinte, une rampe de chaque côté
			const float B = Mean(StairRoom), Z = M.RoomZ(StairRoom);
			const FPt D = Polar(B, 1), V{ -D.Y, D.X }, Foot = Polar(B, GrandFoot);
			M.Ramps.push_back({ Foot, D, M.Rad + 40 - GrandFoot, 480, Z, Z + GrandRise });
			for (int s = -1; s <= 1; s += 2) Span(Add(Foot, V, s * 500), Add(Polar(B, M.Rad + 20), V, s * 500), 20, Z, GrandRise * 0.5f, 40);
			// derrière les rampes, des recoins où personne ne va
			for (int s = -1; s <= 1; s += 2) for (int k = 0; k < 5; ++k)
			{
				const float T = (k + 0.5f) / 5, W0 = GrandFoot * std::tan((Hi(StairRoom) - Lo(StairRoom)) / 2) - WallT, W1 = (M.Rad + 20) * std::tan((Hi(StairRoom) - Lo(StairRoom)) / 2) - WallT;
				M.Inner.push_back({ Add(Foot, V, s * (520 + (W0 - 520) * T)), Add(Polar(B, M.Rad + 20), V, s * (520 + (W1 - 520) * T)), 52, 100, Z });
			}
			for (const FRamp& Rp : M.Ramps)
			{
				const int K = std::max(3, int(std::lround((Rp.Z1 - Rp.Z0) / 27)));
				const float Rise = (Rp.Z1 - Rp.Z0) / K, Deep = Rp.Len / K;
				const FPt W{ -Rp.Dir.Y, Rp.Dir.X };
				const int Wide = std::max(1, int(std::lround(Rp.Side / 90)));
				for (int k = 0; k < K; ++k) for (int w = 0; w < Wide; ++w)
				{
					const FPt P = Add(Add(Rp.Foot, Rp.Dir, (k + 0.5f) * Deep), W, ((w + 0.5f) / Wide * 2 - 1) * (Rp.Side - 10));
					M.Items.push_back({ "marche", P.X, P.Y, Rp.Z0 + (k + 0.7f) * Rise, Deg(Angle(Rp.Dir)) + 180 + R.R(-0.8f, 0.8f), 2 * (Rp.Side - 10) / Wide / 100, Deep / 80 * 1.04f, (k + 1) * Rise / 30 + 0.3f, ETint::Pierre });
				}
			}
		}

		void FBuilder::Partitions(int Room)
		{
			// Une ou deux petites cloisons par salle, tirées au sort : jamais deux salles pareilles
			const int Want = R.I(1, 2);
			for (int t = 0, Got = 0; t < 40 && Got < Want; ++t)
			{
				const float A = R.R(Lo(Room) + 0.22f, Hi(Room) - 0.22f);
				FPt P, Q;
				const int Style = R.I(0, 2);
				if (Style == 0) { P = Polar(A, M.Rad + 20); Q = Polar(A + R.R(-0.05f, 0.05f), M.Rad - R.R(420, 720)); }
				else if (Style == 1) { P = Polar(A, M.Core - 30); Q = Polar(A + R.R(-0.15f, 0.15f), M.Core + R.R(380, 620)); }
				else { const float D = R.R(1650, 2500), L = R.R(0.07f, 0.12f), K = R.R(-150, 150); P = Polar(A - L, D - K); Q = Polar(A + L, D + K); }
				bool bOk = true;
				for (float T = 0; T <= 1.f && bOk; T += 0.05f)
				{
					const FPt X{ P.X + (Q.X - P.X) * T, P.Y + (Q.Y - P.Y) * T };
					const float Rr = std::hypot(X.X, X.Y);
					bOk &= !Kept(X, WallT);
					for (const FWall& W : M.Inner) bOk &= SegDist(X, W.A, W.B) - W.T > 330;
					for (const FPost& O : M.Posts) bOk &= Dist({ O.X, O.Y }, X) > O.R + 330;
					for (const FPt& C : Mares) bOk &= Dist(C, X) > 480;
					for (const FPt& C : Basins) bOk &= Dist(C, X) > 480;
					if (Style == 2) bOk &= Rr > M.Core + 330 && Rr < M.Rad - 330;
				}
				if (bOk) { Wall(P, Q); ++Got; }
			}
		}

		void FBuilder::Places()
		{
			// Point au sec, dégagé de Rad, le plus près possible de Want, dans la même salle
			auto Spot = [&](FPt Want, float Rad)
			{
				const int Room = M.RoomAt(Want.X, Want.Y);
				FPt Best = Want; float BestD = 1e9f;
				for (float X = -Half; X < Half; X += 50) for (float Y = -Half; Y < Half; Y += 50)
				{
					const FPt P{ X, Y };
					const float D = Dist(P, Want);
					if (D < BestD && M.RoomAt(X, Y) == Room && !Kept(P, Rad * 0.8f) && M.Free(X, Y, Rad) && Dry(P, Rad)) { Best = P; BestD = D; }
				}
				return Best;
			};
			M.Hero = M.Enter[0];
			M.Stairs = Polar(Mean(StairRoom), 1720);
			M.Enter[StairRoom] = M.Stairs;
			Keep.push_back({ M.Stairs, 400.f });
			for (int k = 0; k <= BossRoom; ++k)
			{
				// le butin tombe près de la sortie : c'est par là qu'on va
				const FPt G = M.Gates[k].P;
				const float A = Angle(G) + (k == BossRoom ? 0.36f : 0.3f);
				M.Prize[k] = Spot(Polar(A, std::hypot(G.X, G.Y) + (k == BossRoom ? 200.f : 0.f)), 150.f);
				Keep.push_back({ M.Prize[k], 190.f });
			}
			M.Prize[StairRoom] = M.Stairs;
			M.Loot = M.Prize[BossRoom];
			if (Pool <= 0) { M.Boss = Spot(M.Boss, 230.f); Keep.push_back({ M.Boss, 230.f }); }
			const int Room = R.I(1, Fights - 1);
			M.Chest = Spot(Polar(R.R(Lo(Room) + 0.2f, Hi(Room) - 0.2f), R.Chance(0.5f) ? M.Rad - 170 : M.Core + 170), 130.f);
			Keep.push_back({ M.Chest, 130.f });
			const int Oils = M.Kind == EKind::Forge ? 4 : M.Kind == EKind::Sommet ? 0 : 2;
			for (int k = 0; k < Oils; ++k)
			{
				const int At = Oils == 4 ? k : k * 2 + R.I(0, 1);
				const FPt P = Spot(Any(At), 170.f);
				M.Oil.push_back(P);
				Keep.push_back({ P, 245.f }); // la flaque fait 230
			}
		}

		void FBuilder::Enclosure()
		{
			// Enceinte et margelle du puits : hautes là où l'on voit leur face, simples murets devant la caméra ; au sommet, une palissade.
			const bool bTop = M.Kind == EKind::Sommet;
			struct FSlot { FPt P; float Yaw; int Next; bool bInside; const char* What; };
			std::vector<FSlot> Slots;
			auto Height = [](float C) { const float T = std::clamp((C + 0.75f) / 1.0f, 0.f, 1.f); return 0.32f + 0.8f * T * T * (3 - 2 * T); };
			struct FPart { FPt P; float Yaw, W, H, Z; int Slot; };
			std::vector<FPart> Parts;
			for (int Ring = 0; Ring < 2; ++Ring)
			{
				const bool bIn = Ring == 1;
				const float Face = bIn ? M.Core : M.Rad, Mid = bIn ? M.Core - WallT : M.Rad + WallT;
				for (int Room = 0; Room < Rooms; ++Room)
				{
					const float Arc = Hi(Room) - Lo(Room);
					const int K = std::max(2, int(std::lround(Arc * Face / 200)));
					const float W = 2 * (bIn ? Face : Face + WallT) * std::tan(Arc / K / 2);
					for (int k = 0; k < K; ++k)
					{
						const float A = Lo(Room) + Arc * (k + 0.5f) / K, C = bIn ? -std::cos(A) : std::cos(A), Yaw = Deg(A) + (bIn ? 0 : 180);
						const bool bCage = Room == StairRoom && !bIn;
						const float Z = M.RoomZ(Room) + (bCage ? GrandRise : 0.f), H = bIn ? std::min(Height(C), 0.95f) : Height(C);
						M.Rim.push_back({ Polar(A, Mid), Yaw, bTop && !bIn ? (C < -0.3f ? 105.f : 175.f) : H * 240 - 30, W + 12, Z });
						int S = -1;
						const FPt F = Polar(A, Face);
						bool bBusy = C < (bIn ? 0.35f : 0.05f) || (bTop && !bIn) || Room == StairRoom;
						for (const FWall& I : M.Inner) bBusy |= SegDist(F, I.A, I.B) < 130;
						for (const FPt& O : Outlets) bBusy |= Dist(O, F) < 250;
						if (!bBusy) { S = int(Slots.size()); Slots.push_back({ Polar(A, bIn ? Face + 6 : Face - 6), Yaw, k, bIn, nullptr }); }
						Parts.push_back({ Polar(A, Mid), Yaw, W, H, Z, S });
						if (bTop && !bIn)
						{
							const FPt Q = Polar(A, M.Rad + 60);
							M.Items.push_back({ "palissade", Q.X, Q.Y, Z + (C < -0.3f ? -95.f : C < 0.2f ? -25.f : 20.f), Yaw + R.R(-2, 2), W / 200 * 1.04f, 1.f, R.R(0.94f, 1.08f), ETint::Blanc });
							if (k % 6 == 3 && C > 0.f) M.Items.push_back({ "banniere", F.X, F.Y, Z + 50, Yaw, 1.15f, 1.15f, 1.15f, ETint::Blanc });
						}
						if (bCage && k == K / 2) M.Items.push_back({ "porte", F.X, F.Y, Z, Yaw, 1.5f, 1.2f, 1.3f, ETint::Pierre });
					}
				}
			}
			// Un sac de décors propre à l'étage, tiré au sort sans répéter deux voisins
			struct FBag { const char* Name; int Count; };
			const FBag Bags[5][6] = {
				{ { "porte", 3 }, { "banniere", 5 }, { "chaines", 4 } },
				{ { "porte", 2 }, { "banniere", 3 }, { "tableau_1", 3 }, { "chaines", 4 }, { "mur_fenetre", 6 } },
				{ { "porte", 2 }, { "banniere", 4 }, { "trophee", 3 }, { "chaines", 4 }, { "mur_fenetre", 6 } },
				{ { "trophee", 4 }, { "porte", 1 }, { "tableau_1", 3 }, { "tableau_2", 4 }, { "tableau_3", 3 }, { "mur_fenetre", 6 } },
				{ { "banniere", 3 }, { "trophee", 2 } } };
			for (const FBag& B : Bags[int(M.Kind)]) for (int n = 0; n < B.Count; ++n) for (int t = 0; t < 60; ++t)
			{
				if (Slots.empty()) break;
				FSlot& S = Slots[R.Next() % Slots.size()];
				if (S.What || (S.bInside && B.Name[0] == 'm')) continue; // un grillage donne sur le dehors
				bool bTwin = false;
				for (const FSlot& O : Slots) if (O.What && Dist(O.P, S.P) < 260 && O.What[0] == B.Name[0] && O.What[1] == B.Name[1]) bTwin = true;
				if (bTwin && t < 50) continue;
				S.What = B.Name; break;
			}
			for (const FPart& P : Parts)
			{
				const char* What = P.Slot >= 0 ? Slots[P.Slot].What : nullptr;
				const bool bWindow = What && What[0] == 'm', bLow = bTop && std::hypot(P.P.X, P.P.Y) > M.Rad;
				M.Items.push_back({ bWindow ? What : "mur", P.P.X, P.P.Y, P.Z - 30, P.Yaw, P.W / 200 * 1.03f, 1.05f, bLow ? 0.28f : P.H + (bWindow ? 0.f : R.R(-0.04f, 0.04f)), ETint::Pierre });
				if (!What) continue;
				const FPt F = Slots[P.Slot].P;
				const float Yaw = P.Yaw;
				Hung.push_back(F);
				const FPt Out = Polar(Yaw * Pi / 180, 1);
				if (bWindow) M.Windows.push_back(Add(F, Out, 124));
				else if (What[0] == 'p') { Put(What, F, 0, Yaw, 1.05f, ETint::Pierre); Keep.push_back({ Add(F, Out, 54), 110 }); }
				else if (What[0] == 'b') Put(What, F, 62, Yaw, 1.15f);
				else if (What[0] == 'c') Put(What, F, 0, Yaw, 1.15f);
				else if (What[1] == 'r') Put(What, F, 0, Yaw, 1.3f);
				else Put(What, F, 150, Yaw + R.R(-1.f, 1.f), 1.5f);
			}
			for (const FPt& O : Outlets) { const float A = Angle(O); Put("bouche", Polar(A, M.Rad - 4), 0, Deg(A) + 180, std::cos(A) > 0.2f ? 1.7f : 1.1f, ETint::Pierre); }
			// Le haut mur de la cage d'escalier se voit de toute la salle 1
			const float A = M.Edge[Rooms];
			const FPt D = Polar(A, 1), Out{ D.Y, -D.X };
			const char* Big[] = { "banniere", M.Kind == EKind::Egouts || M.Kind == EKind::Forge ? "chaines" : "tableau_1", "banniere" };
			for (int k = 0; k < 3; ++k)
			{
				const FPt P = Add(Polar(A, 1450 + k * 620 + R.R(-60, 60)), Out, WallT + 6);
				const bool bPic = Big[k][0] == 't';
				Put(Big[k], P, bPic ? 170.f : Big[k][0] == 'c' ? 0.f : 90.f, Deg(Angle(Out)), bPic ? 1.6f : 1.3f);
				Hung.push_back(P);
			}
		}

		void FBuilder::Obstacles()
		{
			FPt P;
			for (int Room = 0; Room <= BossRoom; ++Room)
			{
				const bool bBoss = Room == BossRoom;
				// Relais de foudre, au plus près de l'eau
				for (int t = 0, Got = 0; t < 400 && Got < (bBoss ? 2 : 1); ++t)
				{
					P = Any(Room);
					if ((t < 300 && WaterDist(P) > 420.f) || !Post(P, 45.f, 170.f)) continue;
					M.Metal.push_back(P); ++Got;
					M.Items.push_back({ "pilier", P.X, P.Y, Zed(P), 0, 0.8f, 0.8f, 0.5f, ETint::Metal });
				}
				// Braseros contre les murs, espacés, puis un au milieu
				int Fires = 0;
				auto Near = [&](FPt Q, float D) { for (const FPt& F : M.Fires) if (M.RoomAt(F.X, F.Y) == Room && Dist(F, Q) < D) return true; return false; };
				for (int t = 0; t < 160 && Fires < (bBoss ? 4 : 3); ++t)
				{
					const float A = R.R(Lo(Room), Hi(Room)), Apart = t < 80 ? 1200.f : 700.f;
					const bool bIn = R.Chance(0.35f);
					const FPt W = Polar(A, bIn ? M.Core : M.Rad);
					if (Near(W, Apart) || (t < 120 && Hides(W, 130.f)) || !Lean(A, bIn, 45.f, 110.f, P)) continue;
					M.Fires.push_back(P); ++Fires;
				}
				for (int t = 0; t < 120 && Fires < (bBoss ? 5 : 4); ++t)
				{
					P = Any(Room);
					if (!Near(P, 800.f) && Post(P, 45.f, 110.f)) { M.Fires.push_back(P); ++Fires; }
				}
				// Ce qui fait l'étage
				if (M.Kind == EKind::Crypte && !bBoss) for (int t = 0, Got = 0; t < 120 && Got < 2; ++t)
				{
					// tombes : pieds vers le puits, deux ronds de collision bout à bout
					const FPt C = Any(Room); const float A = Angle(C);
					if (!Twin(C, Deg(A), 70.f, 58.f, 80.f, false)) continue;
					Put("tombe", C, 0, Deg(A) + (std::cos(A) > 0 ? 180.f : 0.f), 1.05f, ETint::Pierre); ++Got;
				}
				if (M.Kind == EKind::Forge && !bBoss) for (int t = 0; t < 100; ++t) if (Post(P = Any(Room), 50.f, 100.f)) { Put("enclume", P, 0, R.R(120, 240), 1.15f); break; }
				if (M.Kind == EKind::Sommet) for (int k = 0, Got = 0; k < 60 && Got < (bBoss ? 3 : 1); ++k) { const float A = R.R(Lo(Room), Hi(Room)); if (Lean(A, false, 95.f, 70.f, P)) { Put("tas_d_or", P, 0, R.R(150, 210), R.R(0.95f, 1.2f)); ++Got; } }
			}
			// deux braseros gardent le grand escalier
			for (int s = -1; s <= 1; s += 2)
			{
				const float A = Mean(StairRoom);
				P = Add(Polar(A, GrandFoot + 60), Polar(A + Pi / 2, 1), s * 600.f);
				M.Posts.push_back({ P.X, P.Y, 45.f, 110.f }); M.Fires.push_back(P);
				Put("statue", Add(Polar(A, GrandFoot + 420), Polar(A + Pi / 2, 1), s * 660.f), 0, 180, 1.35f, ETint::Pierre);
			}
			Furniture();
			for (int Room = 0; Room <= BossRoom; ++Room)
			{
				// Colonnes, une sur trois brisée
				for (int t = 0, Got = 0; t < 120 && Got < 2; ++t)
				{
					const bool bBroken = R.Chance(0.35f) || M.Kind == EKind::Sommet;
					if (!Post(P = Any(Room), bBroken ? 70.f : 58.f, bBroken ? 125.f : 170.f)) continue;
					Put(bBroken ? "pilier_casse" : "pilier", P, 0, bBroken ? R.R(0, 360) : 90.f * R.I(0, 3), 1.f, ETint::Pierre);
					if (!bBroken) M.Items.back().SZ = 0.5f; // pas plus haut : la caméra doit voir derrière
					++Got;
				}
				// Caisses et pots rangés contre le mur
				for (int t = 0, Got = 0; t < 60 && Got < 2; ++t)
				{
					if (!Lean(R.R(Lo(Room), Hi(Room)), R.Chance(0.3f), 48.f, 80.f, P)) continue;
					const bool bPot = R.Chance(0.4f);
					Put(bPot ? "pot" : "caisse", P, 0, R.R(0, 360), bPot ? 1.35f : 1.05f); ++Got;
					if (!bPot && R.Chance(0.5f)) Put("pot", { P.X + R.R(-12, 12), P.Y + R.R(-12, 12) }, 84.f, R.R(0, 360), 0.6f);
				}
			}
		}

		void FBuilder::Furniture()
		{
			// Les meubles de chaque étage. Mur : adossé là où l'on voit la face du mur. Bord : adossé partout.
			// Libre : au milieu, on tourne autour. Ce qui dépasse 1,7 m n'est jamais entre la caméra et la salle.
			enum EWhere { Mur, Bord, Libre };
			struct FPiece { const char* Name; int Count; EWhere Where; float Rad, Side, H, Depth, Scale; };
			const FPiece All[5][6] = {
				{ { "tuyau", 4, Mur, 50, 45, 150, 20, 1.15f }, { "barque", 2, Libre, 56, 72, 90, 0, 1.15f }, { "tonneaux", 6, Bord, 58, 32, 100, 10, 1.f } },
				{ { "cercueil", 5, Mur, 45, 30, 200, 15, 1.f }, { "statue", 4, Mur, 52, 0, 180, 0, 1.1f }, { "chandelier", 6, Libre, 38, 0, 110, 0, 1.05f } },
				{ { "four", 4, Mur, 62, 38, 200, 12, 1.2f }, { "wagonnet", 4, Libre, 58, 55, 100, 0, 1.1f }, { "ratelier", 4, Mur, 45, 48, 150, 15, 1.1f } },
				{ { "bibliotheque", 5, Mur, 42, 58, 210, 15, 1.05f }, { "horloge", 2, Mur, 45, 0, 200, 15, 1.05f }, { "table", 2, Libre, 62, 62, 90, 0, 1.15f }, { "fauteuil", 5, Bord, 52, 0, 110, 0, 1.1f }, { "statue", 2, Mur, 52, 0, 180, 0, 1.1f } },
				{ { "nid", 1, Libre, 108, 0, 60, 0, 1.1f }, { "baliste", 4, Libre, 66, 55, 90, 0, 1.15f }, { "cloche", 2, Libre, 78, 0, 100, 0, 1.1f }, { "ratelier", 3, Mur, 45, 48, 150, 15, 1.1f }, { "tonneaux", 3, Bord, 58, 32, 100, 10, 1.f } } };
			const int Shift = R.I(0, Rooms);
			for (const FPiece& F : All[int(M.Kind)]) for (int n = 0; n < F.Count; ++n) for (int t = 0; t < 200; ++t)
			{
				// une salle après l'autre, pour que chacune ait sa part ; au milieu, celle du boss reste dégagée
				const int Room = (Shift + n + t / 20) % (F.Where == Libre ? Fights : Fights + 1);
				if (F.Where == Libre)
				{
					// le visage du côté de la caméra : c'est là qu'est la plaisanterie
					const FPt C = Any(Room);
					const float Yaw = 180 + R.R(-50, 50);
					if (!(F.Side > 0 ? Twin(C, Yaw, F.Side, F.Rad, F.H, false) : Post(C, F.Rad, F.H))) continue;
					Put(F.Name, C, 0, Yaw, F.Scale);
					break;
				}
				const float A = R.R(Lo(Room), Hi(Room));
				const bool bIn = std::cos(A) < 0;
				if (F.Where == Mur && std::abs(std::cos(A)) < (bIn ? 0.45f : 0.12f)) continue;
				if (Hides(Polar(A, bIn ? M.Core : M.Rad), 75.f + F.Rad + F.Side)) continue; // jamais devant un tableau ou une porte
				const float D = bIn ? M.Core + F.Rad + 4 : M.Rad - F.Rad - 4;
				FPt P = Polar(A, D);
				if (!(F.Side > 0 ? Twin(P, Deg(A) + 90, F.Side, F.Rad, F.H, true) : Lean(A, bIn, F.Rad, F.H, P))) continue;
				Put(F.Name, Polar(A, D + (bIn ? -F.Depth : F.Depth)), 0, Deg(A) + (bIn ? 0 : 180), F.Scale);
				break;
			}
		}

		void FBuilder::FloorTiles()
		{
			// Pavés aux bords ronds, comme dans le menu principal : en cercles dans les égouts et au sommet, en rangées ailleurs.
			const char* Names[] = { "pave_1", "pave_2", "pave_3", "pave_4" };
			constexpr float Rank = 70.f; // profondeur d'un rang
			const bool bRound = M.Kind == EKind::Egouts || M.Kind == EKind::Sommet;
			const float Edge = M.Rad + 20, Low = M.Core - 20;
			for (int Room = 0; Room < Rooms; ++Room)
			{
				const float Z = M.RoomZ(Room);
				auto Lay = [&](FPt P, float Yaw, float W, float D, float Up = 0)
				{
					M.Items.push_back({ Names[R.I(0, 3)], P.X, P.Y, Z + Up + R.R(-3.f, 1.f), Yaw + (R.Chance(0.5f) ? 0.f : 180.f) + R.R(-1.5f, 1.5f), W / 100.f, D / Rank, 1.f, R.Chance(0.15f) ? ETint::Sombre : ETint::Pierre });
				};
				auto Wet = [&](FPt P)
				{
					const float D = std::hypot(P.X, P.Y);
					if (D < Low || D > Edge || M.RoomAt(P.X, P.Y) != Room) return true;
					for (const FPt& B : Basins) if (Dist(B, P) < 235.f) return true;
					if (Pool > 0 && Dist(P, M.Pool) < Pool + 60) return true;
					for (const FRamp& Rp : M.Ramps)
					{
						// sous les marches, personne ne voit rien
						const FPt Q{ P.X - Rp.Foot.X, P.Y - Rp.Foot.Y };
						const float T = Q.X * Rp.Dir.X + Q.Y * Rp.Dir.Y, S = std::abs(-Q.X * Rp.Dir.Y + Q.Y * Rp.Dir.X);
						if (Rp.Z0 == Z && T > 60 && T < Rp.Len && S < Rp.Side - 20) return true;
					}
					if (Pool > 0 && Dist(P, M.Pool) < Pool + 200) return false; // la bordure ronde couvre les cases
					for (const FPt& C : Mares) if (Dist(C, P) < 420.f) return Get(int(std::floor((P.X + Half) / Cell)), int(std::floor((P.Y + Half) / Cell))) != ECell::Sol;
					return false;
				};
				// Suit une ligne de Len cm et pose des dalles sur chaque tronçon sec
				auto Row = [&](float Len, auto At, auto Yaw)
				{
					for (float S = 0; S < Len;)
					{
						while (S < Len && Wet(At(S))) S += 10;
						float E = S; while (E < Len && !Wet(At(E))) E += 10;
						E = std::min(E, Len);
						while (E - S > 25)
						{
							float W = R.R(84, 112);
							if (E - S - W < 60) W = E - S <= 125 ? E - S : (E - S) / 2;
							Lay(At(S + W / 2), Yaw(S + W / 2), W, Rank);
							S += W;
						}
						S = E + 1;
					}
				};
				if (bRound) for (float D = Edge - Rank / 2; D > Low; D -= Rank)
				{
					const float A0 = Lo(Room), L = (Hi(Room) - A0) * D;
					Row(L, [&](float S) { return Polar(A0 + S / D, D); }, [&](float S) { return Deg(A0 + S / D); });
				}
				else
				{
					const float Turn = Mean(Room) + R.R(-0.1f, 0.1f);
					const FPt U = Polar(Turn, 1), V{ -U.Y, U.X };
					for (float T = -Edge; T < Edge; T += Rank)
						Row(2 * Edge, [&](float S) { return FPt{ U.X * T + V.X * (S - Edge), U.Y * T + V.Y * (S - Edge) }; }, [&](float) { return Deg(Turn); });
				}
				// Margelle du bassin de la pieuvre
				if (Pool > 0 && Room == BossRoom)
				{
					const int K = int(std::lround(2 * Pi * (Pool + 30) / 98));
					for (int k = 0; k < K; ++k) { const float A = k * 2 * Pi / K; const FPt D = Polar(A, Pool + 30); Lay({ M.Pool.X + D.X, M.Pool.Y + D.Y }, Deg(A), 98, Rank, 5); }
				}
			}
			Stones();
		}

		void FBuilder::Stones()
		{
			// Ce qui porte : les cases entières de chaque salle, puis une bande bien droite le long des cloisons
			constexpr float Band = 170.f;
			for (int Room = 0; Room < Rooms; ++Room)
			{
				auto Whole = [&](int i, int j)
				{
					const FPt C = Mid(i, j);
					if (M.RoomAt(C.X, C.Y) != Room) return false;
					for (int s = -1; s <= 1; s += 2) for (int t = -1; t <= 1; t += 2) if (M.RoomAt(C.X + s * 50, C.Y + t * 50) != Room) return false;
					return true;
				};
				for (FRect F : Merge([&](int i, int j) { return Get(i, j) == ECell::Sol && Whole(i, j); })) { F.Z = M.RoomZ(Room); M.Ground.push_back(F); }
				for (FRect F : Merge([&](int i, int j) { return Get(i, j) == ECell::Eau && Whole(i, j); })) { F.Z = M.RoomZ(Room); M.Water.push_back(F); }
				for (int s = 0; s < 2; ++s)
				{
					const float A = s ? Hi(Room) : Lo(Room);
					const FPt D = Polar(A, 1), V{ -D.Y, D.X };
					M.Slabs.push_back({ Add(Polar(A, (M.Core + M.Rad) / 2), V, (s ? -0.5f : 0.5f) * Band), Deg(A), M.Rad - M.Core + 120, Band, M.RoomZ(Room) });
				}
			}
		}

		void FBuilder::Dressing()
		{
			// Petit décor sans collision : posé au bord des murs, jamais dans les zones dégagées
			auto Spot = [&](int Room, float Near, float Rad, FPt& Out)
			{
				for (int t = 0; t < 160; ++t)
				{
					const FPt P = Any(Room);
					if (!M.Free(P.X, P.Y, Rad) || !Dry(P, Rad) || Kept(P, Rad)) continue;
					if (Near > 0 && M.WallGap(P.X, P.Y) > Near) continue;
					Out = P; return true;
				}
				return false;
			};
			FPt P;
			if (M.Kind == EKind::Galerie) for (int k = 0, Got = 0; k < 80 && Got < 6; ++k)
			{
				const FPt C = Any(Got % (Fights + 1));
				bool bOk = M.WallGap(C.X, C.Y) > 230;
				for (const FRamp& Rp : M.Ramps) bOk &= Dist(Rp.Foot, C) > 480;
				for (const FPt& O : M.Oil) bOk &= Dist(O, C) > 450;
				for (const FItem& I : M.Items) if (I.Name[0] == 't' && I.Name[2] == 'p') bOk &= Dist({ I.X, I.Y }, C) > 420;
				for (const FPt& B : Basins) bOk &= Dist(B, C) > 480;
				for (const FPost& O : M.Posts) bOk &= Dist({ O.X, O.Y }, C) > O.R + 190;
				if (bOk) { Put("tapis", C, 3, Deg(Angle(C)) + 90, 1.25f); ++Got; }
			}
			// Tas de crânes : la cinématique d'ouverture filme les trois premiers, dans la salle où l'on se réveille
			for (int k = 0; k < 8; ++k)
			{
				if (!Spot(k < 3 ? 0 : k - 3, 190.f, 85.f, P)) continue;
				M.Piles.push_back(P); Keep.push_back({ P, 90.f });
				Put("tas_de_cranes", P, 0, R.R(130, 230), 1.05f);
				M.Candles.push_back(P);
				Put("bougies", { P.X - 75, P.Y - 60 }, 0, R.R(0, 360), 1.3f);
				for (int n = 0; n < 5; ++n)
				{
					const FPt O = Polar(R.R(0, 2 * Pi), R.R(85, 150)), Q{ P.X + O.X, P.Y + O.Y };
					if (M.Free(Q.X, Q.Y, 20) && Dry(Q, 10)) Put(n == 0 ? "crane" : "os", Q, 0, R.R(0, 360), n == 0 ? 0.55f : 1.1f);
				}
			}
			for (int Room = 0; Room <= BossRoom; ++Room)
			{
				const int Shrooms[] = { 9, 2, 0, 0, 0 };
				for (int n = 0; n < Shrooms[int(M.Kind)]; ++n) if (Spot(Room, 110.f, 25.f, P)) Put("champignons", P, 0, R.R(0, 360), R.R(0.9f, 1.8f));
				if (M.Kind == EKind::Crypte || M.Kind == EKind::Galerie) for (int n = 0; n < 3; ++n) if (Spot(Room, 100.f, 25.f, P)) Put("bougies", P, 0, R.R(0, 360), 1.5f);
				for (int n = 0; n < 2; ++n) if (Spot(Room, 80.f, 40.f, P)) Put("pot", P, 0, R.R(0, 360), R.R(0.8f, 1.2f));
				for (int n = 0; n < 7; ++n) if (Spot(Room, 0.f, 25.f, P)) Put(n % 3 ? "os" : "crane", P, 0, R.R(0, 360), n % 3 ? 1.1f : 0.5f);
			}
		}

		void FBuilder::Spawning()
		{
			// Arrivées des monstres : éparpillées dans chaque salle, au large des murs, loin de l'entrée
			auto Spread = [&](std::vector<FPt>& From, std::vector<FPt>& To, size_t Count)
			{
				const size_t First = To.size();
				while (!From.empty() && To.size() < First + Count)
				{
					size_t Best = R.Next() % From.size(); float BestD = -1;
					if (To.size() > First) for (size_t k = 0; k < From.size(); ++k)
					{
						float D = 1e9f;
						for (size_t n = First; n < To.size(); ++n) D = std::min(D, Dist(To[n], From[k]));
						if (D > BestD) { BestD = D; Best = k; }
					}
					To.push_back(From[Best]); From.erase(From.begin() + Best);
				}
			};
			for (int Room = 0; Room <= BossRoom; ++Room)
			{
				std::vector<FPt> Land, Wet;
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
				{
					const FPt P = Mid(i, j);
					if (M.RoomAt(P.X, P.Y) != Room) continue;
					if (Get(i, j) == ECell::Sol && M.Free(P.X, P.Y, 130.f) && Dist(P, M.Enter[Room]) > 850.f) Land.push_back(P);
					if (Pool > 0 && Room == BossRoom && Get(i, j) == ECell::Eau && M.Free(P.X, P.Y, 100.f)) Wet.push_back(P);
				}
				Spread(Land, M.Spawns, 8);
				Spread(Wet, M.WaterSpawns, 6);
			}
		}

		bool FBuilder::Valid() const
		{
			int Land[Rooms] = {}, Relay[Rooms] = {}, Fire[Rooms] = {}, Pile = 0; bool bWet[Rooms] = {};
			for (const FPt& P : M.Spawns) ++Land[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Metal) ++Relay[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Fires) ++Fire[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Piles) Pile += M.RoomAt(P.X, P.Y) == 0;
			for (const FRect& W : M.Water) bWet[M.RoomAt((W.X0 + W.X1) / 2, (W.Y0 + W.Y1) / 2)] = true;
			for (int k = 0; k <= BossRoom; ++k) if (Land[k] < 5 || !Relay[k] || Fire[k] < 3 || !bWet[k]) return false; // chaque salle a de quoi faire des combos
			if (Pile < 3 || (Pool > 0 && M.WaterSpawns.size() < 4)) return false;
			for (int k = 0; k < Rooms; ++k)
			{
				const FPt E = M.Enter[k], L = M.Prize[k];
				if (M.RoomAt(E.X, E.Y) != k || M.RoomAt(L.X, L.Y) != k || !M.Free(E.X, E.Y, 190.f) || !Dry(E, 150.f) || !M.Free(L.X, L.Y, 120.f) || !Dry(L, 100.f)) return false;
			}
			if (!M.Free(M.Chest.X, M.Chest.Y, 120.f) || !Dry(M.Chest, 100.f) || !M.Free(M.Stairs.X, M.Stairs.Y, 300.f)) return false;
			if (Pool <= 0 && !M.Free(M.Boss.X, M.Boss.Y, 200.f)) return false;
			for (const FPt& P : M.Oil) if (!M.Free(P.X, P.Y, 100.f)) return false;
			return true;
		}

		bool FBuilder::Linked() const
		{
			// Tout ce qui tient quelque part doit pouvoir rejoindre tout le reste, du gobelin à l'ogre
			auto Whole = [&](int K, float Rad)
			{
				const float S = 2 * Half / K;
				std::vector<unsigned char> F(K * K);
				int Total = 0, Start = -1;
				for (int a = 0; a < K * K; ++a)
				{
					F[a] = M.Free((a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half, Rad);
					Total += F[a];
				}
				Start = int((M.Hero.X + Half) / S) * K + int((M.Hero.Y + Half) / S);
				if (!F[Start]) return false;
				std::vector<int> Q{ Start }; F[Start] = 0; int Seen = 0;
				while (!Q.empty())
				{
					const int a = Q.back(); Q.pop_back(); ++Seen;
					for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } }
				}
				return Seen == Total;
			};
			// d'abord la grille des chemins (un pas d'un mètre), puis le détail
			return Whole(N, NavR) && Whole(N * 4, 75.f) && Whole(N * 4, 45.f) && Whole(N * 4, 30.f);
		}
	}

	int FMap::RoomAt(float X, float Y) const
	{
		float A = std::atan2(Y, X);
		if (A < Edge[0]) A += 2 * Pi;
		if (A < Edge[1]) return StairRoom;
		for (int k = 2; k < Rooms; ++k) if (A < Edge[k]) return Rooms - k;
		return 0;
	}

	float FMap::FloorAt(float X, float Y) const
	{
		for (const FRamp& P : Ramps)
		{
			const float Dx = X - P.Foot.X, Dy = Y - P.Foot.Y, T = Dx * P.Dir.X + Dy * P.Dir.Y;
			if (T > 0 && T < P.Len + (P.Len < 300 ? WallT : 0) && std::abs(Dy * P.Dir.X - Dx * P.Dir.Y) < P.Side) return P.Z0 + (P.Z1 - P.Z0) * std::min(1.f, T / P.Len);
		}
		return RoomZ(RoomAt(X, Y));
	}

	ECell FMap::At(float X, float Y) const
	{
		if (X * X + Y * Y > Rad * Rad || X * X + Y * Y < Core * Core) return ECell::Vide;
		const int i = int(std::floor((X + Half) / Cell)), j = int(std::floor((Y + Half) / Cell));
		return In(i, j) ? Cells[i][j] : ECell::Vide;
	}

	float FMap::WallGap(float X, float Y) const
	{
		const float D = std::hypot(X, Y);
		float Best = std::min(Rad - D, D - Core);
		for (const FWall& W : Inner) Best = std::min(Best, SegDist({ X, Y }, W.A, W.B) - W.T);
		return Best;
	}

	bool FMap::Free(float X, float Y, float R) const
	{
		const float D = X * X + Y * Y;
		if (D > (Rad - R) * (Rad - R) || D < (Core + R) * (Core + R)) return false;
		for (const FPost& P : Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + R) return false;
		return WallGap(X, Y) >= R;
	}

	FPt FMap::Safe(FPt P, float R) const
	{
		if (Free(P.X, P.Y, R) && (Only < 0 || RoomAt(P.X, P.Y) == Only)) return P;
		FPt Best = Only >= 0 ? Enter[Only] : Hero; float BestD = 1e18f;
		for (float X = -Half + 25; X < Half; X += 50) for (float Y = -Half + 25; Y < Half; Y += 50)
		{
			const float D = (X - P.X) * (X - P.X) + (Y - P.Y) * (Y - P.Y);
			if (D < BestD && Free(X, Y, R) && (Only < 0 || RoomAt(X, Y) == Only)) { BestD = D; Best = { X, Y }; }
		}
		return Best;
	}

	bool FMap::LineFree(FPt A, FPt B, float R) const
	{
		const int K = std::max(1, int(std::ceil(Dist(A, B) / 30.f)));
		for (int k = 1; k <= K; ++k)
		{
			const float T = float(k) / K;
			if (!Free(A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, R)) return false;
		}
		return true;
	}

	void Generate(FMap& Out, unsigned Seed, int Floor)
	{
		// On retire au sort jusqu'à une map qui passe toutes les règles : jamais une map douteuse en jeu.
		for (unsigned Try = 0;; ++Try)
		{
			Out = FMap();
			Out.Kind = EKind((std::max(1, Floor) - 1) % Floors);
			FBuilder B(Out, Seed * 7919u + unsigned(Floor) * 104729u + Try * 31u);
			B.Plan();
			B.Places();
			B.Enclosure();
			B.Obstacles();
			if (!B.Linked()) continue; // avant le pavage, qui prend le plus de temps
			B.FloorTiles();
			B.Dressing();
			B.Spawning();
			if (B.Valid()) return;
		}
	}

	// --------------------------------------------------------------------------------------------
	// Chemins
	// --------------------------------------------------------------------------------------------

	void FNav::Build(const FMap& Map)
	{
		M = &Map;
		Open.assign(G * G, 0);
		for (int a = 0; a < G * G; ++a) { const FPt P = Center(a); Open[a] = Map.Free(P.X, P.Y, NavR); }
		for (FField& F : Cache) F = FField();
		Clock = 0;
	}

	int FNav::Nearest(FPt P) const
	{
		int Best = -1; float BestD = 1e18f;
		for (int a = 0; a < G * G; ++a)
		{
			if (!Open[a]) continue;
			const float D = Dist(Center(a), P);
			if (D < BestD) { BestD = D; Best = a; }
		}
		return Best;
	}

	const FNav::FField& FNav::Field(int Goal)
	{
		FField* Old = &Cache[0];
		for (FField& F : Cache)
		{
			if (F.Goal == Goal) { F.Used = ++Clock; return F; }
			if (F.Used < Old->Used) Old = &F;
		}
		Old->Goal = Goal; Old->Used = ++Clock; Old->Next.assign(G * G, -1);
		std::vector<float> D(G * G, 1e9f);
		using QE = std::pair<float, int>;
		std::priority_queue<QE, std::vector<QE>, std::greater<QE>> Q;
		D[Goal] = 0; Old->Next[Goal] = short(Goal); Q.push({ 0.f, Goal });
		while (!Q.empty())
		{
			const QE T = Q.top(); Q.pop();
			if (T.first > D[T.second]) continue;
			const int i = T.second / G, j = T.second % G;
			for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b)
			{
				const int x = i + a, y = j + b;
				if ((!a && !b) || x < 0 || y < 0 || x >= G || y >= G || !Open[x * G + y]) continue;
				if (a && b && (!Open[i * G + y] || !Open[x * G + j])) continue;
				const float Nd = T.first + (a && b ? 1.4142f : 1.f);
				if (Nd < D[x * G + y]) { D[x * G + y] = Nd; Old->Next[x * G + y] = short(T.second); Q.push({ Nd, x * G + y }); }
			}
		}
		return *Old;
	}

	FPt FNav::Steer(FPt From, FPt To, float Radius)
	{
		if (!M || M->LineFree(From, To, Radius)) return To;
		int Goal = Nearest(To);
		int Start = Nearest(From);
		if (Goal < 0 || Start < 0) return To;
		if (!M->LineFree(Center(Goal), To, 25.f))
		{
			// cible tapie derrière un brasero : on vise une case d'où on la voit vraiment
			float BestD = 1e18f;
			for (int a = 0; a < G * G; ++a)
			{
				const float D = Dist(Center(a), To);
				if (Open[a] && D < BestD && D < 500.f && M->LineFree(Center(a), To, 25.f)) { BestD = D; Goal = a; }
			}
		}
		if (Dist(From, Center(Goal)) < 60.f || (Dist(From, Center(Goal)) < 200.f && Dist(From, To) < Dist(Center(Goal), To))) return To; // arrivé au bout du chemin : le reste se fait en glissant
		if (!M->LineFree(From, Center(Start), Radius))
		{
			// coincé contre une caisse ou un mur : on rejoint d'abord la case la plus proche que l'on voit
			float BestD = 1e18f;
			for (int a = 0; a < G * G; ++a)
			{
				const float D = Dist(Center(a), From);
				if (Open[a] && D < BestD && D < 500.f && M->LineFree(From, Center(a), Radius - 6.f)) { BestD = D; Start = a; }
			}
		}
		const FField& F = Field(Goal);
		// coupe au plus court : le point du chemin le plus lointain que l'on voit déjà
		FPt Aim = Center(Start);
		int At = Start;
		for (int k = 0; k < 14 && At != Goal; ++k)
		{
			At = F.Next[At];
			if (At < 0) break;
			// déjà dans la première case : on passe à la suivante même si l'épaule frotte un pilier
			const bool bStep = k == 0 && Dist(From, Center(Start)) < 75.f;
			if (!bStep && !M->LineFree(From, Center(At), Radius)) break;
			Aim = Center(At);
		}
		return Aim;
	}
}
