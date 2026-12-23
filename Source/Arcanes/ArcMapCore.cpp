#include "ArcMapCore.h"

#include <algorithm>
#include <cmath>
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

		struct FBuilder
		{
			FMap& M;
			FRng R;
			struct FKeep { FPt P; float R; };
			std::vector<FKeep> Keep; // places à laisser dégagées (réveil, escalier, coffre, butin)

			FBuilder(FMap& InM, unsigned Seed) : M(InM), R(Seed) {}

			ECell Get(int i, int j) const { return In(i, j) ? M.Cells[i][j] : ECell::Vide; }
			bool Walk(int i, int j) const { return Get(i, j) != ECell::Vide; }

			void Carve(int I0, int I1, int J0, int J1)
			{
				for (int i = std::max(1, I0); i <= std::min(N - 2, I1); ++i)
					for (int j = std::max(1, J0); j <= std::min(N - 2, J1); ++j) M.Cells[i][j] = ECell::Sol;
			}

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

			/** Obstacle au milieu du passage : un ogre (rayon 75) passe toujours de chaque côté. */
			bool Post(FPt P, float Rad, float H)
			{
				if (Kept(P, Rad) || M.At(P.X, P.Y) != ECell::Sol) return false;
				for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				for (int a = 0; a < 16; ++a)
				{
					const float C = std::cos(a * Pi / 8), S = std::sin(a * Pi / 8);
					if (!M.Walkable(P.X + C * (Rad + 200.f), P.Y + S * (Rad + 200.f))) return false;
					if (M.At(P.X + C * (Rad + 10.f), P.Y + S * (Rad + 10.f)) != ECell::Sol) return false; // pas à cheval sur l'eau
				}
				M.Posts.push_back({ P.X, P.Y, Rad, H });
				return true;
			}

			/** Coins de salle (deux murs) : on y range ce qui prend de la place sans gêner personne. */
			std::vector<FPt> Corners()
			{
				std::vector<FPt> Out;
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
				{
					if (M.Cells[i][j] != ECell::Sol) continue;
					for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2)
					{
						if (Walk(i + a, j) || Walk(i, j + b)) continue;
						if (Get(i - a, j) != ECell::Sol || Get(i, j - b) != ECell::Sol) continue;
						const FPt P = Mid(i, j);
						Out.push_back({ P.X + a * 42.f, P.Y + b * 42.f });
					}
				}
				for (size_t k = Out.size(); k > 1; --k) std::swap(Out[k - 1], Out[R.Next() % k]);
				return Out;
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
			void Obstacles();
			void Floors();
			void Walls();
			void Dressing();
			void Spawning();
			bool Valid() const;
		};

		void FBuilder::Plan()
		{
			for (auto& Row : M.Cells) for (ECell& C : Row) C = ECell::Vide;
			const float Mi = N / 2.f;

			// Quai autour du bassin : toutes les salles donnent dessus, on fait toujours le tour.
			const float Ring = R.R(5.4f, 5.9f);
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
				if (std::hypot(i + 0.5f - Mi, j + 0.5f - Mi) < Ring) M.Cells[i][j] = ECell::Sol;

			// Cinq salles en couronne
			const float A0 = R.R(0.f, 2 * Pi);
			const ERoom Roles[] = { ERoom::Reserve, ERoom::Jardin, ERoom::Relais, ERoom::Sanctuaire };
			ERoom Mix[4]; std::copy(Roles, Roles + 4, Mix);
			for (int k = 4; k > 1; --k) std::swap(Mix[k - 1], Mix[R.Next() % k]);
			for (int k = 0; k < 5; ++k)
			{
				const float A = A0 + k * 2 * Pi / 5 + R.R(-0.16f, 0.16f);
				const float D = R.R(7.2f, 8.4f);
				const int W = R.I(5, 7), H = R.I(5, 7);
				const int I0 = std::clamp(int(std::lround(Mi + std::cos(A) * D - W / 2.f)), 1, N - 1 - W);
				const int J0 = std::clamp(int(std::lround(Mi + std::sin(A) * D - H / 2.f)), 1, N - 1 - H);
				Carve(I0, I0 + W - 1, J0, J0 + H - 1);
				M.Rooms.push_back({ { (I0 + W / 2.f) * Cell - Half, (J0 + H / 2.f) * Cell - Half }, W * Cell / 2, H * Cell / 2, k ? Mix[k - 1] : ERoom::Reveil });
			}
			// Un ou deux raccourcis entre salles voisines, en plus du quai
			for (int n = 0, First = R.I(0, 4); n < R.I(1, 2); ++n)
			{
				const FPt A = M.Rooms[(First + n * 2) % 5].C, B = M.Rooms[(First + n * 2 + 1) % 5].C;
				const int Ai = int((A.X + Half) / Cell), Aj = int((A.Y + Half) / Cell), Bi = int((B.X + Half) / Cell), Bj = int((B.Y + Half) / Cell);
				const bool bOuter = std::abs(Bi - N / 2) > std::abs(Ai - N / 2);
				const int Ci = bOuter ? Bi : Ai, Cj = bOuter ? Aj : Bj;
				Carve(std::min(Ai, Ci) - 1, std::max(Ai, Ci), std::min(Aj, Cj) - 1, std::max(Aj, Cj));
				Carve(std::min(Bi, Ci) - 1, std::max(Bi, Ci), std::min(Bj, Cj) - 1, std::max(Bj, Cj));
			}
			// Ni recoin d'une case ni mur trop mince : ce sont eux qui coincent et qui cachent
			for (bool bAgain = true; bAgain;)
			{
				bAgain = false;
				for (int i = 1; i < N - 1; ++i) for (int j = 1; j < N - 1; ++j)
				{
					if (Walk(i, j)) continue;
					if ((Walk(i - 1, j) && Walk(i + 1, j)) || (Walk(i, j - 1) && Walk(i, j + 1))) { M.Cells[i][j] = ECell::Sol; bAgain = true; }
				}
				for (int i = 1; i < N - 1; ++i) for (int j = 1; j < N - 1; ++j)
				{
					// deux salles qui ne se touchent que par un coin : on ouvre
					if (Walk(i, j) && Walk(i + 1, j + 1) && !Walk(i + 1, j) && !Walk(i, j + 1)) { M.Cells[i + 1][j] = ECell::Sol; bAgain = true; }
					if (Walk(i + 1, j) && Walk(i, j + 1) && !Walk(i, j) && !Walk(i + 1, j + 1)) { M.Cells[i][j] = ECell::Sol; bAgain = true; }
				}
			}

			// Un bloc de mur isolé au milieu d'une salle ne sert à rien : on le comble
			bool Seen[N][N] = {};
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				if (Walk(i, j) || Seen[i][j]) continue;
				std::vector<int> Q{ i * N + j }; Seen[i][j] = true;
				for (size_t k = 0; k < Q.size(); ++k)
				{
					const int Dd[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
					for (const auto& D : Dd)
					{
						const int x = Q[k] / N + D[0], y = Q[k] % N + D[1];
						if (In(x, y) && !Walk(x, y) && !Seen[x][y]) { Seen[x][y] = true; Q.push_back(x * N + y); }
					}
				}
				if (Q.size() <= 6) for (int k : Q) M.Cells[k / N][k % N] = ECell::Sol;
			}

			// Bassin central, bord irrégulier
			const float Lx = R.R(3.0f, 3.7f), Ly = R.R(3.0f, 3.7f), Ph = R.R(0, 6.28f);
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const float X = i + 0.5f - Mi, Y = j + 0.5f - Mi, A = std::atan2(Y, X);
				if (std::hypot(X / Lx, Y / Ly) < 1.f + 0.09f * std::sin(3 * A + Ph)) M.Cells[i][j] = ECell::Eau;
			}
			// Canaux : du bassin jusqu'au mur, avec un pont de planches là où passe le quai
			int Dirs[4] = { 0, 1, 2, 3 };
			for (int k = 4; k > 1; --k) std::swap(Dirs[k - 1], Dirs[R.Next() % k]);
			for (int k = 0, Count = R.I(2, 3); k < Count; ++k)
			{
				const int D = Dirs[k];
				int Side = N / 2 - 1 + R.I(-1, 1);
				const int Bend = R.I(6, 9), Shift = R.I(-1, 1);
				for (int s = 2; s < N / 2; ++s)
				{
					const int Pos = (D & 1) ? N / 2 - 1 - s : N / 2 + s;
					if (s == Bend) Side += Shift;
					for (int w = 0; w < 2; ++w)
					{
						const int i = D < 2 ? Pos : Side + w, j = D < 2 ? Side + w : Pos;
						if (!Walk(i, j)) continue;
						M.Cells[i][j] = (s == 4) ? ECell::Pont : ECell::Eau;
					}
				}
			}
			// Une mare dans chaque salle restée à sec : de l'eau à portée de sort partout
			for (FRoom& Rm : M.Rooms)
			{
				if (Rm.Role == ERoom::Reveil || Rm.Role == ERoom::Sanctuaire) continue;
				int Wet = 0;
				const int I0 = int((Rm.C.X - Rm.HX + Half) / Cell + 0.5f), J0 = int((Rm.C.Y - Rm.HY + Half) / Cell + 0.5f);
				const int W = int(2 * Rm.HX / Cell + 0.5f), H = int(2 * Rm.HY / Cell + 0.5f);
				for (int i = I0; i < I0 + W; ++i) for (int j = J0; j < J0 + H; ++j) Wet += Get(i, j) == ECell::Eau;
				if (Wet > 3) continue;
				const int A = R.I(I0 + 1, I0 + W - 3), B = R.I(J0 + 1, J0 + H - 3);
				for (int i = A; i < A + 2; ++i) for (int j = B; j < B + 2; ++j) if (Get(i, j) == ECell::Sol) M.Cells[i][j] = ECell::Eau;
			}
			// Un pont relie toujours deux rives ; sinon c'est de l'eau
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
				if (Get(i, j) == ECell::Pont && Get(i - 1, j) != ECell::Sol && Get(i + 1, j) != ECell::Sol && Get(i, j - 1) != ECell::Sol && Get(i, j + 1) != ECell::Sol) M.Cells[i][j] = ECell::Eau;
			M.Pool = { 0, 0 };
		}

		void FBuilder::Places()
		{
			// Point au sec, dégagé de Rad, le plus près possible de Want
			auto Dry = [&](FPt Want, float Rad)
			{
				FPt Best = Want; float BestD = 1e9f;
				for (float X = -Half; X < Half; X += 50) for (float Y = -Half; Y < Half; Y += 50)
				{
					const FPt P{ X, Y };
					const float D = Dist(P, Want);
					if (D >= BestD || Kept(P, Rad * 0.8f)) continue;
					bool bOk = M.At(X, Y) == ECell::Sol;
					for (int a = 0; a < 16 && bOk; ++a) bOk = M.At(X + std::cos(a * Pi / 8) * Rad, Y + std::sin(a * Pi / 8) * Rad) == ECell::Sol;
					if (bOk) { Best = P; BestD = D; }
				}
				return Best;
			};
			M.Hero = Dry(M.Rooms[0].C, 260.f);
			Keep.push_back({ M.Hero, 260.f });
			FPt Sanct = M.Rooms[0].C;
			for (const FRoom& Rm : M.Rooms) if (Rm.Role == ERoom::Sanctuaire) Sanct = Rm.C;
			M.Stairs = Dry(Sanct, 330.f);
			Keep.push_back({ M.Stairs, 330.f });
			// Le coffre est dans la salle la plus loin du réveil, ailleurs que dans le sanctuaire
			FPt Far = M.Rooms[2].C; float FarD = -1;
			for (const FRoom& Rm : M.Rooms) if (Rm.Role != ERoom::Sanctuaire && Dist(Rm.C, M.Hero) > FarD) { FarD = Dist(Rm.C, M.Hero); Far = Rm.C; }
			const float L = std::max(1.f, std::hypot(Far.X, Far.Y));
			M.Chest = Dry({ Far.X + Far.X / L * 350.f, Far.Y + Far.Y / L * 350.f }, 130.f);
			Keep.push_back({ M.Chest, 130.f });
			M.Loot = Dry({ M.Hero.X * 0.65f, M.Hero.Y * 0.65f }, 150.f);
			Keep.push_back({ M.Loot, 150.f });
			for (const FRoom& Rm : M.Rooms)
			{
				if (Rm.Role != ERoom::Reserve) continue;
				M.Oil.push_back(Dry(Rm.C, 150.f));
				M.Oil.push_back(Dry({ Rm.C.X * 0.6f, Rm.C.Y * 0.6f }, 150.f));
				if (Dist(M.Oil[0], M.Oil[1]) < 400.f) M.Oil.pop_back();
			}
		}

		void FBuilder::Obstacles()
		{
			// Relais de foudre : un au bord du bassin, deux dans leur salle, au plus près de l'eau
			auto Relay = [&](FPt P)
			{
				if (!Post(P, 45.f, 245.f)) return false;
				M.Metal.push_back(P);
				M.Items.push_back({ "pilier", P.X, P.Y, 0, 0, 0.8f, 0.8f, 0.72f, ETint::Metal });
				return true;
			};
			for (const FRoom& Rm : M.Rooms)
			{
				if (Rm.Role != ERoom::Relais) continue;
				for (int t = 0, Got = 0; t < 60 && Got < 2; ++t) Got += Relay({ Rm.C.X + R.R(-1, 1) * Rm.HX, Rm.C.Y + R.R(-1, 1) * Rm.HY });
			}
			for (int t = 0, Got = 0; t < 60 && Got < 2; ++t)
			{
				const float A = R.R(0, 2 * Pi), D = R.R(800, 1000);
				Got += Relay({ std::cos(A) * D, std::sin(A) * D });
			}
			// Colonnes du quai et des salles, une sur trois brisée
			for (int t = 0, Got = 0; t < 160 && Got < 9; ++t)
			{
				FPt P;
				if (t % 2) { const float A = R.R(0, 2 * Pi), D = R.R(800, 1050); P = { std::cos(A) * D, std::sin(A) * D }; }
				else { const FRoom& Rm = M.Rooms[R.I(0, 4)]; P = { Rm.C.X + R.R(-1, 1) * Rm.HX, Rm.C.Y + R.R(-1, 1) * Rm.HY }; }
				const bool bBroken = Got % 3 == 2;
				if (!Post(P, bBroken ? 70.f : 58.f, bBroken ? 125.f : 245.f)) continue;
				Put(bBroken ? "pilier_casse" : "pilier", P, 0, bBroken ? R.R(0, 360) : 90.f * R.I(0, 3), 1.f, ETint::Pierre);
				if (!bBroken) M.Items.back().SZ = 0.72f; // pas plus haut : la caméra doit voir derrière
				++Got;
			}
			// Dans les coins : un brasero par salle, puis des caisses et des pots
			const std::vector<FPt> Co = Corners();
			std::vector<FPt> Used;
			for (const FRoom& Rm : M.Rooms)
			{
				int Got = 0;
				for (const FPt& P : Co)
				{
					if (Got >= 2) break;
					if (std::abs(P.X - Rm.C.X) > Rm.HX || std::abs(P.Y - Rm.C.Y) > Rm.HY || Kept(P, 40.f)) continue;
					bool bNear = false;
					for (const FPt& F : M.Fires) bNear |= Dist(F, P) < 700.f;
					if (bNear) continue;
					M.Posts.push_back({ P.X, P.Y, 45.f, 110.f });
					M.Fires.push_back(P); Used.push_back(P); ++Got;
				}
				if (!Got)
				{
					for (int t = 0; t < 80; ++t)
					{
						const FPt P{ Rm.C.X + R.R(-1, 1) * Rm.HX, Rm.C.Y + R.R(-1, 1) * Rm.HY };
						if (Post(P, 45.f, 110.f)) { M.Fires.push_back(P); break; }
					}
				}
			}
			for (int t = 0, Got = 0; t < 160 && Got < 4; ++t)
			{
				const float A = R.R(0, 2 * Pi), D = R.R(800, 1050);
				const FPt P{ std::cos(A) * D, std::sin(A) * D };
				bool bNear = false;
				for (const FPt& F : M.Fires) bNear |= Dist(F, P) < 650.f;
				if (!bNear && Post(P, 45.f, 110.f)) { M.Fires.push_back(P); ++Got; }
			}
			for (const FPt& P : Co)
			{
				bool bUsed = Kept(P, 40.f);
				for (const FPt& U : Used) bUsed |= Dist(U, P) < 20.f;
				if (bUsed) continue;
				const bool bPot = R.Chance(0.4f);
				M.Posts.push_back({ P.X, P.Y, 48.f, 80.f });
				Put(bPot ? "pot" : "caisse", P, 0, R.R(0, 360), bPot ? 1.35f : 1.05f);
				if (!bPot && R.Chance(0.5f)) Put("pot", { P.X + R.R(-12, 12), P.Y + R.R(-12, 12) }, 84.f, R.R(0, 360), 0.6f);
			}
		}

		void FBuilder::Floors()
		{
			// Dalles d'un mètre en rangées décalées, un peu de travers, comme sur les images d'ambiance
			const char* Names[] = { "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_2", "dalle_3" };
			for (int i = 0; i < N; ++i) for (int h = 0; h < 2; ++h)
			{
				const float X = i * Cell - Half + (h + 0.5f) * Cell / 2;
				for (int j = 0; j < N;)
				{
					if (Get(i, j) != ECell::Sol) { ++j; continue; }
					int J1 = j; while (Get(i, J1 + 1) == ECell::Sol) ++J1;
					float Y = j * Cell - Half; const float End = (J1 + 1) * Cell - Half;
					while (Y < End - 1)
					{
						float W = R.R(82, 148);
						if (End - Y - W < 70) W = End - Y <= 160 ? End - Y : (End - Y) / 2;
						bool bMoss = false;
						for (const FRoom& Rm : M.Rooms)
							if (Rm.Role == ERoom::Jardin && std::abs(X - Rm.C.X) < Rm.HX + 80 && std::abs(Y + W / 2 - Rm.C.Y) < Rm.HY + 80) bMoss = R.Chance(0.75f);
						// une face au hasard (0 ou 180 degrés) : largeur le long de Y, profondeur le long de X
						M.Items.push_back({ Names[R.I(0, 8)], X, Y + W / 2, R.R(-3.f, 0.f), (R.Chance(0.5f) ? 0.f : 180.f) + R.R(-1.2f, 1.2f), W / 100.f, 1.0f, 0.6f, bMoss ? ETint::Mousse : R.Chance(0.3f) ? ETint::Sombre : ETint::Pierre });
						Y += W;
					}
					j = J1 + 1;
				}
			}
			// Dalles effondrées au bord de l'eau : la rive n'est plus une ligne droite
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				if (Get(i, j) != ECell::Eau) continue;
				const FPt C = Mid(i, j);
				const int Dd[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
				for (const auto& D : Dd)
				{
					if (Get(i + D[0], j + D[1]) != ECell::Sol) continue;
					for (int s = -1; s <= 1; s += 2)
					{
						if (!R.Chance(0.42f)) continue;
						const float Out = R.R(48, 78), Along = s * 50.f + R.R(-22, 22), S = R.R(0.5f, 0.95f);
						M.Items.push_back({ Names[R.I(0, 8)], C.X + D[0] * Out + D[1] * Along, C.Y + D[1] * Out + D[0] * Along, R.R(-6.f, -3.f), R.R(0, 360), S, S * R.R(0.7f, 1.f), 0.6f, ETint::Pierre });
					}
				}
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
			M.Walls = Merge([&](int i, int j)
			{
				if (Walk(i, j)) return false;
				for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) if (Walk(i + a, j + b)) return true;
				return false;
			});
		}

		void FBuilder::Walls()
		{
			// Hauts au fond (là où ils ne cachent rien), moyens sur les côtés, simple muret devant la caméra
			int Bay = R.I(0, 2);
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				if (!Walk(i, j)) continue;
				const FPt C = Mid(i, j);
				if (!Walk(i + 1, j))
				{
					M.Items.push_back({ "mur", C.X + 142, C.Y, -30, 180, 1.03f, 1.05f, 1.12f + R.R(-0.06f, 0.06f), ETint::Pierre });
					if (++Bay % 4 == 0) M.Items.push_back({ "banniere", C.X + 88, C.Y, 62, 180, 1.15f, 1.f, 1.05f, ETint::Blanc });
				}
				if (!Walk(i - 1, j)) M.Items.push_back({ "mur", C.X - 140, C.Y, -34, 0, 1.03f, 0.95f, 0.32f + R.R(-0.03f, 0.03f), ETint::Pierre });
				if (!Walk(i, j + 1)) M.Items.push_back({ "mur", C.X, C.Y + 142, -30, 270, 1.03f, 1.05f, 0.85f + R.R(-0.05f, 0.05f), ETint::Pierre });
				if (!Walk(i, j - 1)) M.Items.push_back({ "mur", C.X, C.Y - 142, -30, 90, 1.03f, 1.05f, 0.85f + R.R(-0.05f, 0.05f), ETint::Pierre });
			}
		}

		void FBuilder::Dressing()
		{
			// Petit décor sans collision : posé au bord, jamais dans les zones dégagées
			auto Spot = [&](const FRoom* Rm, float Near, float Rad, FPt& Out)
			{
				for (int t = 0; t < 80; ++t)
				{
					const FPt P = Rm ? FPt{ Rm->C.X + R.R(-1, 1) * Rm->HX, Rm->C.Y + R.R(-1, 1) * Rm->HY } : FPt{ R.R(-Half, Half), R.R(-Half, Half) };
					bool bDry = true, bEdge = false;
					for (int a = 0; a < 8 && bDry; ++a)
					{
						const float Cx = std::cos(a * Pi / 4), Sy = std::sin(a * Pi / 4);
						bDry = M.At(P.X + Cx * Rad, P.Y + Sy * Rad) == ECell::Sol;
						bEdge |= M.At(P.X + Cx * Near, P.Y + Sy * Near) != ECell::Sol;
					}
					if (!bDry || (Near > 0 && !bEdge) || !M.Free(P.X, P.Y, Rad) || Kept(P, Rad)) continue;
					Out = P; return true;
				}
				return false;
			};
			FPt P;
			// Tas de crânes : trois près du réveil (la cinématique d'ouverture les filme), puis ailleurs
			for (int k = 0; k < 7; ++k)
			{
				const FRoom* Rm = k < 2 ? &M.Rooms[0] : k == 2 ? nullptr : &M.Rooms[k - 2];
				if (!Spot(Rm, 190.f, 85.f, P)) continue;
				M.Piles.push_back(P); Keep.push_back({ P, 90.f });
				Put("tas_de_cranes", P, 0, R.R(130, 230), 1.05f);
				M.Candles.push_back(P);
				Put("bougies", { P.X - 75, P.Y - 60 }, 0, R.R(0, 360), 1.3f);
				for (int n = 0; n < 5; ++n)
				{
					const float A = R.R(0, 2 * Pi), D = R.R(85, 150);
					const FPt Q{ P.X + std::cos(A) * D, P.Y + std::sin(A) * D };
					if (M.At(Q.X, Q.Y) == ECell::Sol) Put(n == 0 ? "crane" : "os", Q, 0, R.R(0, 360), n == 0 ? 0.55f : 1.1f);
				}
			}
			for (const FRoom& Rm : M.Rooms)
			{
				const bool bGarden = Rm.Role == ERoom::Jardin;
				for (int n = 0; n < (bGarden ? 12 : 2); ++n) if (Spot(&Rm, bGarden ? 0.f : 90.f, 25.f, P)) Put("champignons", P, 0, R.R(0, 360), bGarden ? R.R(1.0f, 2.1f) : R.R(0.9f, 1.4f));
				if (Rm.Role == ERoom::Sanctuaire) for (int n = 0; n < 5; ++n) if (Spot(&Rm, 110.f, 25.f, P)) { Put("bougies", P, 0, R.R(0, 360), 1.5f); if (n < 2) M.Candles.push_back(P); }
				if (Rm.Role == ERoom::Reserve) for (int n = 0; n < 6; ++n) if (Spot(&Rm, 80.f, 40.f, P)) Put("pot", P, 0, R.R(0, 360), R.R(0.8f, 1.2f));
			}
			for (int n = 0; n < 10; ++n) if (Spot(nullptr, 80.f, 25.f, P)) Put("champignons", P, 0, R.R(0, 360), R.R(0.8f, 1.5f));
			for (int n = 0; n < 16; ++n) if (Spot(nullptr, 0.f, 25.f, P)) Put(n % 3 ? "os" : "crane", P, 0, R.R(0, 360), n % 3 ? 1.1f : 0.5f);
		}

		void FBuilder::Spawning()
		{
			// Arrivées des monstres : éparpillées, au large des murs, loin du réveil
			std::vector<FPt> Dry, Wet;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j);
				if (Get(i, j) == ECell::Sol && M.Free(P.X, P.Y, 130.f) && Dist(P, M.Hero) > 900.f) Dry.push_back(P);
				if (Get(i, j) == ECell::Eau && M.Free(P.X, P.Y, 100.f) && Dist(P, M.Hero) > 700.f) Wet.push_back(P);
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
			Spread(Dry, M.Spawns, 12);
			Spread(Wet, M.WaterSpawns, 6);
		}

		bool FBuilder::Valid() const
		{
			if (M.Spawns.size() < 8 || M.WaterSpawns.size() < 4 || M.Piles.size() < 3 || M.Metal.size() < 3 || M.Fires.size() < 6 || M.Fires.size() > 14 || M.Oil.empty() || M.Bridges.empty()) return false;
			int Count = 0;
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				if (!Walk(i, j)) continue;
				++Count;
				if (WaterDist(Mid(i, j)) > 1300.f) return false; // l'eau doit rester à portée de sort
			}
			if (Count < 230 || Count > 340) return false;
			const FPt Must[] = { M.Hero, M.Chest, M.Stairs, M.Loot };
			for (const FPt& P : Must) if (M.At(P.X, P.Y) != ECell::Sol || !M.Free(P.X, P.Y, 120.f)) return false;
			if (!M.Free(M.Stairs.X, M.Stairs.Y, 300.f) || Dist(M.Stairs, M.Hero) < 800.f || Dist(M.Chest, M.Hero) < 1200.f) return false;

			// Tout ce qui tient quelque part doit pouvoir rejoindre tout le reste, du gobelin à l'ogre
			for (float Rad : { 30.f, 45.f, 75.f })
			{
				constexpr int K = N * 8; constexpr float S = Cell / 8;
				std::vector<unsigned char> F(K * K);
				int Total = 0, Start = -1;
				for (int a = 0; a < K * K; ++a)
				{
					F[a] = M.Free((a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half, Rad);
					if (F[a]) { ++Total; Start = a; }
				}
				std::vector<int> Q{ Start }; F[Start] = 0; int Seen = 0;
				while (!Q.empty())
				{
					const int a = Q.back(); Q.pop_back(); ++Seen;
					for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } }
				}
				if (Seen != Total) return false;
			}
			// La grille des chemins (un pas d'un mètre) doit relier toute la map d'un seul tenant
			constexpr int K = N * 2; constexpr float S = Cell / 2;
			unsigned char F[K * K]; int Total = 0, Start = 0;
			for (int a = 0; a < K * K; ++a)
			{
				F[a] = M.Free((a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half, NavR);
				if (F[a]) { ++Total; Start = a; }
			}
			std::vector<int> Q{ Start }; F[Start] = 0; int Seen = 0;
			while (!Q.empty())
			{
				const int a = Q.back(); Q.pop_back(); ++Seen;
				for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } }
			}
			return Seen == Total;
		}
	}

	ECell FMap::At(float X, float Y) const
	{
		const int i = int(std::floor((X + Half) / Cell)), j = int(std::floor((Y + Half) / Cell));
		return In(i, j) ? Cells[i][j] : ECell::Vide;
	}

	bool FMap::Free(float X, float Y, float R) const
	{
		if (!Walkable(X, Y)) return false;
		for (const FPost& P : Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + R) return false;
		const int I0 = int(std::floor((X - R + Half) / Cell)), I1 = int(std::floor((X + R + Half) / Cell));
		const int J0 = int(std::floor((Y - R + Half) / Cell)), J1 = int(std::floor((Y + R + Half) / Cell));
		for (int i = I0; i <= I1; ++i) for (int j = J0; j <= J1; ++j)
		{
			if (In(i, j) && Cells[i][j] != ECell::Vide) continue;
			const float X0 = i * Cell - Half, Y0 = j * Cell - Half;
			const float Dx = X - std::clamp(X, X0, X0 + Cell), Dy = Y - std::clamp(Y, Y0, Y0 + Cell);
			if (Dx * Dx + Dy * Dy < R * R) return false;
		}
		return true;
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
			FBuilder B(Out, Seed * 7919u + unsigned(Floor) * 104729u + Try * 31u);
			B.Plan();
			B.Places();
			B.Obstacles();
			B.Floors();
			B.Walls();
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
		const int Goal = Nearest(To);
		int Start = Nearest(From);
		if (Goal < 0 || Start < 0) return To;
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
