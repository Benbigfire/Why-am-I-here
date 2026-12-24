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

		constexpr float Door = 340.f; // passage entre deux salles
		constexpr float WallT = 42.f; // demi-épaisseur d'un mur

		struct FBuilder
		{
			FMap& M;
			FRng R;
			struct FKeep { FPt P; float R; };
			std::vector<FKeep> Keep;  // places à laisser dégagées (réveil, escalier, coffre, butin, passages)
			std::vector<FPt> Basins;  // fontaines
			std::vector<FPt> Outlets; // arrivées d'eau dans le mur
			std::vector<FPt> Hung;    // ce qui est accroché au mur d'enceinte
			std::vector<FRect> Canal;
			float A0;                 // orientation de l'étage
			float Core = 0;           // noyau plein au centre
			float Pool = 0;           // rayon du bassin de la pieuvre

			FBuilder(FMap& InM, unsigned Seed) : M(InM), R(Seed), A0(R.R(0, 2 * Pi)) {}

			ECell Get(int i, int j) const { return In(i, j) ? M.Cells[i][j] : ECell::Vide; }
			void Put(const char* Name, FPt P, float Z, float Yaw, float S, ETint T = ETint::Blanc) { M.Items.push_back({ Name, P.X, P.Y, Z, Yaw, S, S, S, T }); }

			float WaterDist(FPt P) const
			{
				float Best = 1e9f;
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) if (M.Cells[i][j] == ECell::Eau) Best = std::min(Best, Dist(P, Mid(i, j)));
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
				for (int a = 0; a < 16; ++a) { const FPt Q = Polar(a * Pi / 8, Rad); const ECell C = M.At(P.X + Q.X, P.Y + Q.Y); if (C == ECell::Eau || C == ECell::Pont) return false; }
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

			/** Obstacle rangé contre l'enceinte. */
			bool Lean(float A, float Rad, float H, FPt& Out)
			{
				const FPt P = Polar(A, M.Rad - Rad - 4);
				if (Kept(P, Rad) || !Dry(P, Rad + 10)) return false;
				for (const FWall& W : M.Inner) if (SegDist(P, W.A, W.B) - W.T < Rad + 200.f) return false;
				for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				M.Posts.push_back({ P.X, P.Y, Rad, H });
				Out = P;
				return true;
			}

			/** Y a-t-il quelque chose d'accroché au mur à moins de D de cet angle ? */
			bool Hides(float A, float D) const
			{
				for (const FPt& O : Hung) if (Dist(O, Polar(A, M.Rad)) < D) return true;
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

			/** Cloison de A à B, avec des passages aux fractions données. */
			void Wall(FPt A, FPt B, std::initializer_list<float> Doors = {})
			{
				const float L = Dist(A, B);
				const FPt D{ (B.X - A.X) / L, (B.Y - A.Y) / L };
				// vue du sud : haute si elle file vers le fond, muret si elle barre la vue
				const float Bar = std::abs(D.Y);
				const float H = 0.92f - 0.52f * std::clamp((Bar - 0.3f) / 0.5f, 0.f, 1.f);
				const float Yaw = Deg(std::atan2(D.X, -D.Y)); // une normale ; l'autre à 180
				const float Face = std::cos(Yaw * Pi / 180) > 0 ? Yaw + 180 : Yaw; // tournée vers la caméra
				auto Span = [&](float S0, float S1)
				{
					if (S1 - S0 < 20) return;
					const FPt P{ A.X + D.X * S0, A.Y + D.Y * S0 }, Q{ A.X + D.X * S1, A.Y + D.Y * S1 };
					M.Inner.push_back({ P, Q, WallT, H * 240 - 30 });
					const int K = std::max(1, int(std::lround((S1 - S0) / 200)));
					for (int k = 0; k < K; ++k)
					{
						const float T = S0 + (S1 - S0) * (k + 0.5f) / K;
						M.Items.push_back({ "mur", A.X + D.X * T, A.Y + D.Y * T, -30, Face, (S1 - S0) / K / 200 * 1.03f, 1.05f, H + R.R(-0.04f, 0.04f), ETint::Pierre });
					}
				};
				float From = 0;
				for (float T : Doors)
				{
					Span(From, L * T - Door / 2);
					const FPt P{ A.X + D.X * L * T, A.Y + D.Y * L * T };
					if (Bar < 0.55f) Put("arche", P, 0, Face, 1.f, ETint::Pierre);
					else for (int s = -1; s <= 1; s += 2)
					{
						// en travers de la vue, une voûte cacherait les héros : deux bornes à la place
						const FPt Q{ P.X + D.X * s * (Door / 2 + 30), P.Y + D.Y * s * (Door / 2 + 30) };
						M.Items.push_back({ "pilier", Q.X, Q.Y, 0, Face, 0.85f, 0.85f, 0.36f, ETint::Pierre });
						Put("crane", Q, 118, Face + s * R.R(5, 25), 0.75f);
					}
					Keep.push_back({ P, 230.f });
					From = L * T + Door / 2;
				}
				Span(From, L);
			}

			void Pond(FPt C, int Size)
			{
				const int I = int(std::lround((C.X + Half) / Cell)), J = int(std::lround((C.Y + Half) / Cell)), H = Size / 2;
				for (int i = I - H; i < I + H; ++i) for (int j = J - H; j < J + H; ++j)
				{
					const bool bCorner = (i == I - H || i == I + H - 1) && (j == J - H || j == J + H - 1);
					if (!bCorner && Get(i, j) != ECell::Vide) M.Cells[i][j] = ECell::Eau;
				}
			}
			void Fountain(FPt C)
			{
				C = { std::lround(C.X / Cell) * Cell, std::lround(C.Y / Cell) * Cell };
				Pond(C, 4);
				Basins.push_back(C);
				Put("fontaine", C, 5, 180, 1.f, ETint::Pierre);
				M.Posts.push_back({ C.X, C.Y, 52.f, 150.f });
			}

			/** Rigole d'un mètre de large qui part d'une bouche dans le mur. Dir : 0 nord, 1 est, 2 ouest. */
			void Gutter(int Dir, int Side, float To, int Wide)
			{
				for (int s = 0; s < N / 2 + 1; ++s) for (int w = 0; w < Wide; ++w)
				{
					const int Pos = Dir == 2 ? N / 2 - 1 - s : N / 2 + s;
					const int i = Dir == 0 ? Pos : Side + w, j = Dir == 0 ? Side + w : Pos;
					if (Get(i, j) != ECell::Vide && (s + 0.5f) * Cell > To) M.Cells[i][j] = ECell::Eau;
				}
				const float Off = (Side + Wide / 2.f) * Cell - Half;
				const float A = Dir == 0 ? std::asin(Off / M.Rad) : Dir == 1 ? Pi / 2 - std::asin(Off / M.Rad) : -Pi / 2 + std::asin(Off / M.Rad);
				Outlets.push_back(Polar(A, M.Rad));
				const float S0 = Side * Cell - Half, S1 = S0 + Wide * Cell;
				Canal.push_back(Dir == 0 ? FRect{ To, Half, S0, S1 } : Dir == 1 ? FRect{ S0, S1, To, Half } : FRect{ S0, S1, -Half, -To });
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
			void Places();
			void Enclosure();
			void Obstacles();
			void Furniture();
			void FloorTiles();
			void Dressing();
			void Spawning();
			bool Valid() const;
		};

		void FBuilder::Plan()
		{
			const float Rads[] = { 2000.f, 1900.f, 1900.f, 1850.f, 1950.f };
			M.Rad = Rads[int(M.Kind)];
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j); // toute case qui touche le disque, plus le dessous du mur
				M.Cells[i][j] = std::hypot(std::max(0.f, std::abs(P.X) - 50), std::max(0.f, std::abs(P.Y) - 50)) < M.Rad + 20 ? ECell::Sol : ECell::Vide;
			}
			M.Pool = { 0, 0 };

			if (M.Kind == EKind::Egouts)
			{
				// Le fond de la tour : le bassin de la pieuvre, et des alcôves tout autour
				Pool = R.Chance(0.5f) ? 620.f : 690.f; // un nombre entier de rangs de pavés
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) { const FPt C = Mid(i, j); if (std::hypot(C.X, C.Y) < Pool + 70) M.Cells[i][j] = ECell::Eau; }
				const int D = R.I(0, 2), S = N / 2 - 1 + R.I(-2, 2);
				Gutter(D, S, 500, 2);
				for (int s = 9; s < 11; ++s) for (int w = 0; w < 2; ++w) { const int Pos = D == 2 ? N / 2 - 1 - s : N / 2 + s; (D == 0 ? M.Cells[Pos][S + w] : M.Cells[S + w][Pos]) = ECell::Pont; }
				const int K = R.I(4, 6);
				for (int k = 0; k < K; ++k)
				{
					const float A = A0 + (k + R.R(-0.18f, 0.18f)) * 2 * Pi / K, L = R.R(420, 620);
					bool bWet = false;
					for (float T = 0; T < L + 50; T += 50) bWet |= !Dry(Polar(A, M.Rad - T), 200.f) && T > 60;
					if (!bWet) Wall(Polar(A, M.Rad + 20), Polar(A, M.Rad - L));
				}
			}
			else if (M.Kind == EKind::Crypte)
			{
				// Une chapelle ronde au milieu, les tombes dans la couronne
				constexpr int Sides = 10;
				const float C = R.R(880, 940);
				const int First = R.I(0, 2), Gap = R.I(3, 4); // passages de la chapelle
				for (int k = 0; k < Sides; ++k)
				{
					const FPt A = Polar(A0 + k * 2 * Pi / Sides, C), B = Polar(A0 + (k + 1) * 2 * Pi / Sides, C);
					if (k == First || k == First + Gap || k == First + 2 * Gap - 1 + R.I(0, 1)) Wall(A, B, { 0.5f }); else Wall(A, B);
				}
				const int Spokes = 3;
				for (int k = 0; k < Spokes; ++k)
				{
					const float A = A0 + int(k * Sides / Spokes) * 2 * Pi / Sides;
					Wall(Polar(A, M.Rad + 20), Polar(A, C - 10), { R.R(0.42f, 0.58f) });
				}
				Fountain({ 0, 0 });
			}
			else if (M.Kind == EKind::Forge)
			{
				// Trois halles : deux longs murs percés, l'aqueduc longe celle du milieu
				const bool bAlongY = R.Chance(0.5f);
				const float Tilt = (bAlongY ? Pi / 2 : 0.f) + R.R(-0.12f, 0.12f);
				const FPt U = Polar(Tilt, 1), V{ -U.Y, U.X };
				for (int s = -1; s <= 1; s += 2)
				{
					const float O = s * R.R(560, 720), L = std::sqrt((M.Rad + 20) * (M.Rad + 20) - O * O);
					Wall({ V.X * O - U.X * L, V.Y * O - U.Y * L }, { V.X * O + U.X * L, V.Y * O + U.Y * L }, { R.R(0.2f, 0.32f), R.R(0.68f, 0.8f) });
				}
				const int Side = N / 2 + R.I(-3, 2);
				const int Dir = bAlongY ? R.I(1, 2) : 0;
				Gutter(Dir, Side, R.R(700, 1000), 2);
				const float O = -R.R(700, 1000);
				Fountain(Dir == 0 ? FPt{ O, 0 } : FPt{ 0, Dir == 1 ? O : -O });
			}
			else if (M.Kind == EKind::Galerie)
			{
				// Trois salons autour du pilier central de la tour
				Core = R.R(400, 460);
				M.Posts.push_back({ 0, 0, Core, 138.f });
				const int K = 8;
				for (int k = 0; k < K; ++k)
				{
					const float A = A0 + (k + 0.5f) * 2 * Pi / K; const FPt P = Polar(A, Core * 0.925f - WallT);
					M.Items.push_back({ "mur", P.X, P.Y, -30, Deg(A), Core * 0.765f / 200 * 1.05f, 1.05f, 0.7f, ETint::Pierre });
				}
				const int Three = 3;
				for (int k = 0; k < Three; ++k)
				{
					const float A = A0 + (k + R.R(-0.12f, 0.12f)) * 2 * Pi / Three;
					Wall(Polar(A, M.Rad + 20), Polar(A, Core - 60), { R.R(0.4f, 0.58f) });
				}
				Fountain(Polar(A0 + Pi / Three + R.R(-0.15f, 0.15f), R.R(1080, 1180)));
				Fountain(Polar(A0 + Pi + R.R(-0.15f, 0.15f), R.R(1080, 1180)));
			}
			else
			{
				// Le sommet : un grand cercle à ciel ouvert, rien ne gêne le dragon
				const float D = R.R(1050, 1250);
				Fountain(Polar(A0, D));
				Fountain(Polar(A0 + Pi + R.R(-0.5f, 0.5f), D));
			}
		}

		void FBuilder::Places()
		{
			// Point au sec, dégagé de Rad, le plus près possible de Want
			auto Spot = [&](FPt Want, float Rad)
			{
				FPt Best = Want; float BestD = 1e9f;
				for (float X = -Half; X < Half; X += 50) for (float Y = -Half; Y < Half; Y += 50)
				{
					const FPt P{ X, Y };
					const float D = Dist(P, Want);
					if (D < BestD && !Kept(P, Rad * 0.8f) && M.Free(X, Y, Rad) && Dry(P, Rad)) { Best = P; BestD = D; }
				}
				return Best;
			};
			// On arrive toujours par le sud, sous la caméra ; la suite est à l'opposé
			const float A = Pi + R.R(-0.7f, 0.7f), Side = R.Chance(0.5f) ? 1.f : -1.f, D = M.Rad - 480;
			M.Hero = Spot(Polar(A, D), 250.f);
			Keep.push_back({ M.Hero, 250.f });
			M.Stairs = Spot(Polar(A + Pi + R.R(-0.6f, 0.6f), D), 330.f);
			Keep.push_back({ M.Stairs, 330.f });
			M.Chest = Spot(Polar(A + Side * R.R(1.5f, 2.2f), M.Rad - 170), 130.f);
			Keep.push_back({ M.Chest, 130.f });
			M.Loot = Spot(Polar(A - Side * 0.35f, D - 150), 150.f);
			Keep.push_back({ M.Loot, 150.f });
			const int Oils = M.Kind == EKind::Forge ? 3 : M.Kind == EKind::Sommet ? 0 : M.Kind == EKind::Egouts ? 2 : 1;
			for (int k = 0; k < Oils; ++k)
			{
				const FPt P = Spot(Polar(A - Side * (1.1f + k * 1.5f), M.Rad * R.R(0.55f, 0.75f)), 170.f);
				M.Oil.push_back(P);
				Keep.push_back({ P, 245.f }); // la flaque fait 230
			}
		}

		void FBuilder::Enclosure()
		{
			// Mur d'enceinte : haut au fond, simple muret devant la caméra ; au sommet, une palissade de pieux.
			const bool bTop = M.Kind == EKind::Sommet;
			const int K = int(std::lround(2 * Pi * M.Rad / 200));
			const float W = 2 * M.Rad * std::tan(Pi / K);
			auto Height = [](float C) { const float T = std::clamp((C + 0.75f) / 1.0f, 0.f, 1.f); return 0.32f + 0.8f * T * T * (3 - 2 * T); };
			struct FSlot { int k; const char* What; };
			std::vector<FSlot> Slots;
			auto Ang = [&](int k) { return A0 + k * 2 * Pi / K; };
			for (int k = 0; k < K; ++k)
			{
				const float A = Ang(k), C = std::cos(A);
				M.Rim.push_back({ Polar(A, M.Rad + WallT), Deg(A) + 180, bTop ? (C < -0.3f ? 105.f : 175.f) : Height(C) * 240 - 30 });
				if (bTop || C < 0.05f) continue; // de dos : on ne verrait pas ce qu'il y a dessus
				const FPt P = Polar(A, M.Rad);
				bool bBusy = false;
				for (const FWall& I : M.Inner) bBusy |= SegDist(P, I.A, I.B) < 130;
				for (const FPt& O : Outlets) bBusy |= Dist(O, P) < 210;
				if (!bBusy) Slots.push_back({ k, nullptr });
			}
			// Un sac de décors propre à l'étage, tiré au sort sans répéter deux voisins
			struct FBag { const char* Name; int Count; };
			const FBag Bags[4][6] = {
				{ { "porte", 2 }, { "banniere", 3 }, { "chaines", 1 } },
				{ { "porte", 2 }, { "banniere", 2 }, { "tableau_1", 2 }, { "chaines", 2 }, { "mur_fenetre", 4 } },
				{ { "porte", 2 }, { "banniere", 2 }, { "trophee", 1 }, { "chaines", 2 }, { "mur_fenetre", 5 } },
				{ { "trophee", 3 }, { "porte", 1 }, { "tableau_1", 2 }, { "tableau_2", 2 }, { "tableau_3", 2 }, { "mur_fenetre", 5 } } };
			if (!bTop) for (const FBag& B : Bags[int(M.Kind)]) for (int n = 0; n < B.Count; ++n)
			{
				for (int t = 0; t < 60; ++t)
				{
					if (Slots.empty()) break;
					FSlot& S = Slots[R.Next() % Slots.size()];
					if (S.What) continue;
					bool bTwin = false;
					for (const FSlot& O : Slots) if (O.What && (std::abs(O.k - S.k) == 1 || std::abs(O.k - S.k) == K - 1) && O.What[0] == B.Name[0] && O.What[1] == B.Name[1]) bTwin = true;
					if (bTwin && t < 50) continue;
					S.What = B.Name; break;
				}
			}
			for (int k = 0; k < K; ++k)
			{
				const float A = Ang(k), C = std::cos(A), Yaw = Deg(A) + 180;
				const FPt P = Polar(A, M.Rad + WallT), F = Polar(A, M.Rad - 6);
				if (bTop)
				{
					M.Items.push_back({ "mur", P.X, P.Y, -34, Yaw, W / 200 * 1.03f, 1.05f, 0.28f, ETint::Pierre });
					const FPt Q = Polar(A, M.Rad + 60);
					M.Items.push_back({ "palissade", Q.X, Q.Y, C < -0.3f ? -95.f : C < 0.2f ? -25.f : 20.f, Yaw + R.R(-2, 2), W / 200 * 1.04f, 1.f, R.R(0.94f, 1.08f), ETint::Blanc });
					if (k % 6 == 0 && C > 0.f) Put("banniere", Polar(A, M.Rad + 30), 50, Yaw, 1.15f);
					continue;
				}
				const char* What = nullptr;
				for (const FSlot& S : Slots) if (S.k == k) What = S.What;
				const bool bWindow = What && What[0] == 'm';
				M.Items.push_back({ bWindow ? What : "mur", P.X, P.Y, -30, Yaw, W / 200 * 1.03f, 1.05f, Height(C) + (bWindow ? 0.f : R.R(-0.05f, 0.05f)), ETint::Pierre });
				if (What) Hung.push_back(Polar(A, M.Rad));
				if (bWindow) M.Windows.push_back(Polar(A, M.Rad - 130));
				else if (What && What[0] == 'p') { Put(What, F, 0, Yaw, 1.05f, ETint::Pierre); Keep.push_back({ Polar(A, M.Rad - 60), 110 }); }
				else if (What && What[0] == 'b') Put(What, F, 62, Yaw, 1.15f);
				else if (What && What[0] == 'c') Put(What, F, 0, Yaw, 1.15f);
				else if (What && What[0] == 't' && What[1] == 'r') Put(What, F, 0, Yaw, 1.3f);
				else if (What && What[0] == 't') Put(What, F, 150, Yaw + R.R(-1.f, 1.f), 1.5f);
			}
			for (const FPt& O : Outlets) { const float A = std::atan2(O.Y, O.X); Put("bouche", Polar(A, M.Rad - 4), 0, Deg(A) + 180, 1.7f, ETint::Pierre); }
			// Des tableaux et des bannières aussi sur les cloisons et sur le pilier central
			if (Core > 0) for (int k = 0; k < 8; ++k)
			{
				const float A = A0 + (k + 0.5f) * 2 * Pi / 8;
				bool bBusy = std::cos(A) > -0.3f;
				const FPt P = Polar(A, Core * 0.925f + 6);
				for (const FWall& I : M.Inner) bBusy |= SegDist(P, I.A, I.B) < 130;
				if (!bBusy) { const int T = R.I(0, 3); Put(T == 0 ? "tableau_1" : T == 1 ? "tableau_2" : T == 2 ? "tableau_3" : "banniere", P, T == 3 ? 0.f : 68.f, Deg(A), T == 3 ? 0.8f : 1.1f); }
			}
		}

		void FBuilder::Obstacles()
		{
			// Relais de foudre, au plus près de l'eau
			for (int t = 0, Got = 0; t < 400 && Got < 3; ++t)
			{
				const FPt P = Polar(R.R(0, 2 * Pi), M.Rad * std::sqrt(R.R(0.1f, 0.8f)));
				if ((t < 300 && WaterDist(P) > 420.f) || !Post(P, 45.f, 170.f)) continue;
				M.Metal.push_back(P); ++Got;
				M.Items.push_back({ "pilier", P.X, P.Y, 0, 0, 0.8f, 0.8f, 0.5f, ETint::Metal });
			}
			// Braseros contre l'enceinte, puis quelques-uns au milieu
			const int Leans = M.Kind == EKind::Sommet ? 7 : 8;
			const float Shift = R.R(0, 2 * Pi);
			for (int k = 0; k < Leans; ++k) for (int t = 0; t < 12; ++t)
			{
				FPt P;
				const float A = Shift + (k + R.R(-0.3f, 0.3f)) * 2 * Pi / Leans;
				if ((t < 9 && Hides(A, 130.f)) || !Lean(A, 45.f, 110.f, P)) continue;
				M.Fires.push_back(P); break;
			}
			auto Any = [&] { return Polar(R.R(0, 2 * Pi), M.Rad * std::sqrt(R.R(0.02f, 0.85f))); };
			for (int t = 0, Got = 0; t < 200 && Got < 3; ++t)
			{
				const FPt P = Any();
				bool bNear = false;
				for (const FPt& F : M.Fires) bNear |= Dist(F, P) < 700.f;
				if (!bNear && Post(P, 45.f, 110.f)) { M.Fires.push_back(P); ++Got; }
			}
			// Ce qui fait l'étage
			FPt P;
			if (M.Kind == EKind::Crypte) for (int t = 0, Got = 0; t < 200 && Got < 6; ++t)
			{
				// tombes : pieds vers le centre, deux ronds de collision bout à bout
				const float A = R.R(0, 2 * Pi), D = R.R(1250, 1600);
				const FPt C = Polar(A, D), E = Polar(A, D + 95), F = Polar(A, D - 45);
				if (Kept(C, 120) || M.WallGap(F.X, F.Y) < 270 || M.WallGap(E.X, E.Y) < 255) continue;
				bool bNear = false;
				for (const FPost& O : M.Posts) bNear |= Dist({ O.X, O.Y }, E) < O.R + 255 || Dist({ O.X, O.Y }, F) < O.R + 255;
				if (bNear) continue;
				M.Posts.push_back({ E.X, E.Y, 58, 80 }); M.Posts.push_back({ F.X, F.Y, 58, 80 });
				const FPt I = Polar(A, D + 25);
				Put("tombe", I, 0, Deg(A) + (std::cos(A) > 0 ? 180.f : 0.f), 1.05f, ETint::Pierre); ++Got;
			}
			if (M.Kind == EKind::Forge) for (int t = 0, Got = 0; t < 200 && Got < 4; ++t) if (Post(P = Any(), 50.f, 100.f)) { Put("enclume", P, 0, R.R(120, 240), 1.15f); ++Got; }
			if (M.Kind == EKind::Sommet) for (int k = 0, Got = 0; k < 60 && Got < 3; ++k) if (Lean(R.R(-1.4f, 1.4f), 95.f, 70.f, P)) { Put("tas_d_or", P, 0, R.R(150, 210), R.R(0.95f, 1.2f)); ++Got; }
			Furniture();
			// Colonnes, une sur trois brisée
			const int Columns = M.Kind == EKind::Crypte ? 3 : 4;
			for (int t = 0, Got = 0; t < 250 && Got < Columns; ++t)
			{
				const bool bBroken = Got % 3 == 2 || M.Kind == EKind::Sommet;
				if (!Post(P = Any(), bBroken ? 70.f : 58.f, bBroken ? 125.f : 170.f)) continue;
				Put(bBroken ? "pilier_casse" : "pilier", P, 0, bBroken ? R.R(0, 360) : 90.f * R.I(0, 3), 1.f, ETint::Pierre);
				if (!bBroken) M.Items.back().SZ = 0.5f; // pas plus haut : la caméra doit voir derrière
				++Got;
			}
			// Caisses et pots rangés contre le mur
			for (int t = 0, Got = 0; t < 80 && Got < 4; ++t)
			{
				if (!Lean(R.R(0, 2 * Pi), 48.f, 80.f, P)) continue;
				const bool bPot = R.Chance(0.4f);
				Put(bPot ? "pot" : "caisse", P, 0, R.R(0, 360), bPot ? 1.35f : 1.05f); ++Got;
				if (!bPot && R.Chance(0.5f)) Put("pot", { P.X + R.R(-12, 12), P.Y + R.R(-12, 12) }, 84.f, R.R(0, 360), 0.6f);
			}
		}

		void FBuilder::Furniture()
		{
			// Les meubles de chaque étage. Mur : adossé au fond, là où la caméra ne passe pas derrière. Bord : adossé partout.
			// Libre : au milieu, on tourne autour. Ce qui dépasse 1,7 m est toujours au fond.
			enum EWhere { Mur, Bord, Libre };
			struct FPiece { const char* Name; int Count; EWhere Where; float Rad, Side, H, Depth, Scale; };
			const FPiece All[5][6] = {
				{ { "tuyau", 2, Mur, 50, 45, 150, 20, 1.15f }, { "barque", 1, Libre, 56, 72, 90, 0, 1.15f }, { "tonneaux", 3, Bord, 58, 32, 100, 10, 1.f } },
				{ { "cercueil", 2, Mur, 45, 30, 200, 15, 1.f }, { "statue", 2, Mur, 52, 0, 180, 0, 1.1f }, { "chandelier", 3, Libre, 38, 0, 110, 0, 1.05f }, { "cercueil", 1, Mur, 45, 30, 200, 15, 1.f } },
				{ { "four", 2, Mur, 62, 38, 200, 12, 1.2f }, { "wagonnet", 2, Libre, 58, 55, 100, 0, 1.1f }, { "ratelier", 2, Mur, 45, 48, 150, 15, 1.1f } },
				{ { "bibliotheque", 3, Mur, 42, 58, 210, 15, 1.05f }, { "horloge", 1, Mur, 45, 0, 200, 15, 1.05f }, { "table", 1, Libre, 62, 62, 90, 0, 1.15f }, { "fauteuil", 3, Bord, 52, 0, 110, 0, 1.1f }, { "statue", 1, Mur, 52, 0, 180, 0, 1.1f } },
				{ { "nid", 1, Libre, 108, 0, 60, 0, 1.1f }, { "baliste", 2, Libre, 66, 55, 90, 0, 1.15f }, { "cloche", 1, Libre, 78, 0, 100, 0, 1.1f }, { "ratelier", 1, Mur, 45, 48, 150, 15, 1.1f }, { "tonneaux", 1, Bord, 58, 32, 100, 10, 1.f } } };
			for (const FPiece& F : All[int(M.Kind)]) for (int n = 0; n < F.Count; ++n) for (int t = 0; t < 160; ++t)
			{
				if (F.Where == Libre)
				{
					// le visage du côté de la caméra : c'est là qu'est la plaisanterie
					const FPt C = Polar(R.R(0, 2 * Pi), M.Rad * std::sqrt(R.R(0.03f, 0.75f)));
					const float Yaw = 180 + R.R(-50, 50);
					if (!(F.Side > 0 ? Twin(C, Yaw, F.Side, F.Rad, F.H, false) : Post(C, F.Rad, F.H))) continue;
					Put(F.Name, C, 0, Yaw, F.Scale);
					break;
				}
				const float A = F.Where == Mur ? R.R(-1.2f, 1.2f) : R.R(-1.75f, 1.75f), D = M.Rad - F.Rad - 4;
				if (Hides(A, 75.f + F.Rad + F.Side)) continue; // jamais devant un tableau ou une porte
				FPt P = Polar(A, D);
				if (!(F.Side > 0 ? Twin(P, Deg(A) + 90, F.Side, F.Rad, F.H, true) : Lean(A, F.Rad, F.H, P))) continue;
				Put(F.Name, Polar(A, D + F.Depth), 0, Deg(A) + 180, F.Scale);
				break;
			}
		}

		void FBuilder::FloorTiles()
		{
			// Pavés aux bords ronds, comme dans le menu principal, un peu de travers : en cercles dans les égouts et au sommet, en rangées ailleurs
			const char* Names[] = { "pave_1", "pave_2", "pave_3", "pave_4" };
			constexpr float Rank = 70.f; // profondeur d'un rang
			const bool bRound = M.Kind == EKind::Egouts || M.Kind == EKind::Sommet;
			const float Turn = M.Kind == EKind::Forge && !M.Inner.empty() ? std::atan2(M.Inner[0].B.Y - M.Inner[0].A.Y, M.Inner[0].B.X - M.Inner[0].A.X) : A0;
			const FPt U = Polar(Turn, 1), V{ -U.Y, U.X };
			const float Edge = M.Rad + 20;
			auto Lay = [&](FPt P, float Yaw, float W, float D)
			{
				M.Items.push_back({ Names[R.I(0, 3)], P.X, P.Y, R.R(-3.f, 1.f), Yaw + (R.Chance(0.5f) ? 0.f : 180.f) + R.R(-1.5f, 1.5f), W / 100.f, D / Rank, 1.f, R.Chance(0.15f) ? ETint::Sombre : ETint::Pierre });
			};
			auto Wet = [&](FPt P)
			{
				const float D = std::hypot(P.X, P.Y);
				if (D < Core - 40 || D < Pool) return true;
				for (const FPt& B : Basins) if (Dist(B, P) < 235.f) return true;
				if (Pool > 0 && D < Pool + 110) // au bord du bassin, les cases ne suivent pas le cercle
				{
					for (const FRect& G : Canal) if (P.X > G.X0 && P.X < G.X1 && P.Y > G.Y0 && P.Y < G.Y1) return true;
					return false;
				}
				return Get(int(std::floor((P.X + Half) / Cell)), int(std::floor((P.Y + Half) / Cell))) != ECell::Sol;
			};
			// Suit une ligne de Len cm et pose des dalles sur chaque tronçon sec
			auto Row = [&](float Len, auto At, auto Yaw, float Depth)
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
						Lay(At(S + W / 2), Yaw(S + W / 2), W, Depth);
						S += W;
					}
					S = E + 1;
				}
			};
			if (bRound)
			{
				float Radius = Edge;
				for (; Radius > 60; Radius -= Rank)
				{
					const float D = Radius - Rank / 2, L = 2 * Pi * D, Start = R.R(0, 2 * Pi);
					if (D < 60) { Lay({ 0, 0 }, 0, 150, 150); break; }
					Row(L, [&](float S) { return Polar(Start + S / D, D); }, [&](float S) { return Deg(Start + S / D); }, Rank);
				}
			}
			else for (float T = -Edge + 35; T < Edge; T += Rank)
			{
				const float L = std::sqrt(std::max(0.f, Edge * Edge - std::max(0.f, std::abs(T) - 30) * std::max(0.f, std::abs(T) - 30)));
				if (L < 60) continue;
				Row(2 * L, [&](float S) { return FPt{ U.X * T + V.X * (S - L), U.Y * T + V.Y * (S - L) }; }, [&](float) { return Deg(Turn); }, Rank);
			}
			// Ponts de planches, en travers du passage
			M.Bridges = Merge([&](int i, int j) { return Get(i, j) == ECell::Pont; });
			for (const FRect& B : M.Bridges)
			{
				const float Mx = (B.X0 + B.X1) / 2, My = (B.Y0 + B.Y1) / 2;
				const bool bAlongY = M.At(Mx, B.Y0 - 50) == ECell::Sol || M.At(Mx, B.Y1 + 50) == ECell::Sol;
				const float From = bAlongY ? B.Y0 : B.X0, To = bAlongY ? B.Y1 : B.X1, Wide = bAlongY ? B.X1 - B.X0 : B.Y1 - B.Y0;
				for (float T = From - 25; T < To + 40; T += 46)
				{
					const float S = Wide / 220.f * R.R(0.98f, 1.12f);
					M.Items.push_back({ "planche", bAlongY ? Mx + R.R(-8, 8) : T, bAlongY ? T : My + R.R(-8, 8), 6.f + R.R(-1.5f, 1.5f), (bAlongY ? 90.f : 0.f) + R.R(-3.5f, 3.5f), S, 1.f, 1.f, ETint::Blanc });
				}
			}
			M.Ground = Merge([&](int i, int j) { return Get(i, j) == ECell::Sol; });
			M.Water = Merge([&](int i, int j) { return Get(i, j) == ECell::Eau || Get(i, j) == ECell::Pont; });
		}

		void FBuilder::Dressing()
		{
			// Petit décor sans collision : posé au bord des murs, jamais dans les zones dégagées
			auto Spot = [&](float Near, float Rad, FPt& Out)
			{
				for (int t = 0; t < 120; ++t)
				{
					const FPt P = Polar(R.R(0, 2 * Pi), M.Rad * std::sqrt(R.F()));
					if (!M.Free(P.X, P.Y, Rad) || !Dry(P, Rad) || Kept(P, Rad)) continue;
					if (Near > 0 && M.WallGap(P.X, P.Y) > Near) continue;
					Out = P; return true;
				}
				return false;
			};
			FPt P;
			if (M.Kind == EKind::Galerie) for (int k = 0, Got = 0; k < 40 && Got < 4; ++k)
			{
				const float A = R.R(0, 2 * Pi); const FPt C = Polar(A, R.R(850, 1350));
				bool bOk = M.WallGap(C.X, C.Y) > 230;
				for (const FPt& O : M.Oil) bOk &= Dist(O, C) > 450;
				for (const FItem& I : M.Items) if (I.Name[0] == 't' && I.Name[2] == 'p') bOk &= Dist({ I.X, I.Y }, C) > 420;
				for (const FPt& B : Basins) bOk &= Dist(B, C) > 480;
				for (const FPost& O : M.Posts) bOk &= Dist({ O.X, O.Y }, C) > O.R + 190;
				if (bOk) { Put("tapis", C, 3, Deg(A) + 90, 1.25f); ++Got; }
			}
			// Tas de crânes : la cinématique d'ouverture filme les trois premiers
			for (int k = 0; k < 6; ++k)
			{
				if (!Spot(190.f, 85.f, P)) continue;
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
			const int Shrooms[] = { 22, 5, 0, 0, 0 };
			for (int n = 0; n < Shrooms[int(M.Kind)]; ++n) if (Spot(110.f, 25.f, P)) Put("champignons", P, 0, R.R(0, 360), R.R(0.9f, 1.8f));
			if (M.Kind == EKind::Crypte || M.Kind == EKind::Galerie) for (int n = 0; n < 8; ++n) if (Spot(100.f, 25.f, P)) { Put("bougies", P, 0, R.R(0, 360), 1.5f); if (n < 2) M.Candles.push_back(P); }
			for (int n = 0; n < 5; ++n) if (Spot(80.f, 40.f, P)) Put("pot", P, 0, R.R(0, 360), R.R(0.8f, 1.2f));
			for (int n = 0; n < 16; ++n) if (Spot(0.f, 25.f, P)) Put(n % 3 ? "os" : "crane", P, 0, R.R(0, 360), n % 3 ? 1.1f : 0.5f);
		}

		void FBuilder::Spawning()
		{
			// Arrivées des monstres : éparpillées, au large des murs, loin du réveil
			std::vector<FPt> Land, Wet;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j);
				if (Get(i, j) == ECell::Sol && M.Free(P.X, P.Y, 130.f) && Dist(P, M.Hero) > 900.f) Land.push_back(P);
				if (M.Kind == EKind::Egouts && Get(i, j) == ECell::Eau && M.Free(P.X, P.Y, 100.f) && Dist(P, M.Hero) > 700.f) Wet.push_back(P);
			}
			auto Spread = [&](std::vector<FPt>& From, std::vector<FPt>& To, size_t Count)
			{
				while (!From.empty() && To.size() < Count)
				{
					size_t Best = R.Next() % From.size(); float BestD = -1;
					if (!To.empty()) for (size_t k = 0; k < From.size(); ++k)
					{
						float D = 1e9f;
						for (const FPt& T : To) D = std::min(D, Dist(T, From[k]));
						if (D > BestD) { BestD = D; Best = k; }
					}
					To.push_back(From[Best]); From.erase(From.begin() + Best);
				}
			};
			Spread(Land, M.Spawns, 12);
			Spread(Wet, M.WaterSpawns, 6);
		}

		bool FBuilder::Valid() const
		{
			if (M.Spawns.size() < 8 || M.Piles.size() < 3 || M.Metal.size() < 2 || M.Fires.size() < 6) return false;
			if (M.Kind == EKind::Egouts && (M.WaterSpawns.size() < 4 || M.Inner.size() < 3)) return false;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j);
				if (M.Free(P.X, P.Y, 40.f) && WaterDist(P) > 2400.f) return false; // l'eau doit rester à portée
			}
			const FPt Must[] = { M.Hero, M.Chest, M.Stairs, M.Loot };
			for (const FPt& P : Must) if (!M.Free(P.X, P.Y, 120.f) || !Dry(P, 100.f)) return false;
			for (const FPt& P : M.Oil) if (!M.Free(P.X, P.Y, 100.f)) return false;
			if (!M.Free(M.Hero.X, M.Hero.Y, 200.f) || !M.Free(M.Stairs.X, M.Stairs.Y, 300.f) || Dist(M.Stairs, M.Hero) < 1200.f || Dist(M.Chest, M.Hero) < 1000.f) return false;

			// Tout ce qui tient quelque part doit pouvoir rejoindre tout le reste, du gobelin à l'ogre
			auto Whole = [&](int K, float Rad)
			{
				const float S = 2 * Half / K;
				std::vector<unsigned char> F(K * K);
				int Total = 0, Start = -1;
				for (int a = 0; a < K * K; ++a)
				{
					F[a] = M.Free((a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half, Rad);
					if (F[a]) { ++Total; Start = a; }
				}
				if (Start < 0) return false;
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

	ECell FMap::At(float X, float Y) const
	{
		if (X * X + Y * Y > Rad * Rad) return ECell::Vide;
		const int i = int(std::floor((X + Half) / Cell)), j = int(std::floor((Y + Half) / Cell));
		return In(i, j) ? Cells[i][j] : ECell::Vide;
	}

	float FMap::WallGap(float X, float Y) const
	{
		float Best = Rad - std::hypot(X, Y);
		for (const FWall& W : Inner) Best = std::min(Best, SegDist({ X, Y }, W.A, W.B) - W.T);
		return Best;
	}

	bool FMap::Free(float X, float Y, float R) const
	{
		if (Rad - std::hypot(X, Y) < R) return false;
		for (const FPost& P : Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + R) return false;
		return WallGap(X, Y) >= R;
	}

	FPt FMap::Safe(FPt P, float R) const
	{
		if (Free(P.X, P.Y, R)) return P;
		FPt Best = Hero; float BestD = 1e18f;
		for (float X = -Half + 25; X < Half; X += 50) for (float Y = -Half + 25; Y < Half; Y += 50)
		{
			const float D = (X - P.X) * (X - P.X) + (Y - P.Y) * (Y - P.Y);
			if (D < BestD && Free(X, Y, R)) { BestD = D; Best = { X, Y }; }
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
