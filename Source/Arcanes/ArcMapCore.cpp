#include "ArcMapCore.h"
#include "ArcCasseCore.h"
#include "ArcIntroCore.h"
#include "ArcOuestCore.h"
#include "ArcEntremondeCore.h"
#include "ArcTrainCore.h"
#include "ArcVillageCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <initializer_list>
#include <queue>

namespace ArcMap
{
	namespace
	{
		constexpr float Pi = 3.14159265f;
		constexpr float NavR = 78.f; // la grille des chemins laisse passer l'ogre (75)
		constexpr float OuestNavR = 45.f; // sur la grande carte, ni ogre ni géant : on passe les portes des maisons
		constexpr float TrainNavR = 46.f; // au train, le plus large des bandits fait 42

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

		float Dist(FPt A, FPt B) { return std::hypot(A.X - B.X, A.Y - B.Y, A.Z - B.Z); } // Z : 0 partout sauf au train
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

				constexpr float WallT = 42.f; // demi-épaisseur d'un mur

		float Angle(FPt P) { return std::atan2(P.Y, P.X); }
		FPt Add(FPt A, FPt D, float L) { return { A.X + D.X * L, A.Y + D.Y * L }; }

		constexpr float GrandLen = 950.f;   // longueur du grand escalier, palier compris
		constexpr float GrandFlat = 370.f;  // son palier, devant la porte de l'étage suivant : un groupe de quatre y tient
		constexpr float WallTop = 1180.f;   // haut des grands murs du fond et des côtés au-dessus du sol, qui ferment la vue
		constexpr float TallRow = 400.f;
		constexpr float EdgeTall = 75.f;     // épaisseur du sol, vue de devant
		constexpr float StudioTall = 2.25f; // murs du fond chez le peintre, en hauteurs de mur : ils portent un balcon

		struct FBuilder
		{
			FMap& M;
			FRng R;
			struct FKeep { FPt P; float R; };
			struct FSide { FPt A, B, In; int Room; bool bShared; };
			std::vector<FSide> Sides; // les murs de chaque salle, salle après salle ; In : vers elle
			std::vector<FKeep> Keep;  // places à laisser dégagées (arrivées, escalier, coffre, butin, passages)
			std::vector<FPt> Basins;  // fontaines
			struct FOutlet { FPt P, In; bool bDrain = false; }; // bDrain : l'eau s'en va, par une grille
			std::vector<FOutlet> Outlets; // arrivées et sorties d'eau dans le mur ; In : vers la salle
			bool Canal[N][N] = {};    // cases creusées par Dig, ponts compris
			struct FBridge { FPt C; bool bAlongX; int Wide; };
			std::vector<FBridge> Spans; // petits ponts de planches ; bAlongX : on le passe en suivant X ; Wide : largeur du canal, en cases
			std::vector<FPt> Hung;    // ce qui est accroché aux murs
			std::vector<FPt> Mares;   // petites mares rondes
			float Pool = 0;           // rayon du bassin de la pieuvre
			bool bLost = false;       // l'eau n'a pas trouvé sa place : on retire au sort

			FBuilder(FMap& InM, unsigned Seed) : M(InM), R(Seed) {}

			ECell Get(int i, int j) const { return In(i, j) ? M.Cells[i][j] : ECell::Vide; }
			float Zed(FPt P) const { return M.RoomZ(M.RoomAt(P.X, P.Y)); }
			/** Z compte à partir du sol de la salle. */
			void Put(const char* Name, FPt P, float Z, float Yaw, float S, ETint T = ETint::Blanc) { M.Items.push_back({ Name, P.X, P.Y, Z + Zed(P), Yaw, S, S, S, T, M.RoomAt(P.X, P.Y) }); }

			FPt Center(int Room) const { const FRect& B = M.Box[Room]; return { (B.X0 + B.X1) / 2, (B.Y0 + B.Y1) / 2 }; }
			/** Point au hasard dans une salle. */
			FPt Any(int Room) { const FRect& B = M.Box[Room]; const float X = R.R(B.X0, B.X1); return { X, R.R(B.Y0, B.Y1) }; }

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
				// le milieu de la salle du boss reste libre : 18 m sur 14
				const FPt C = Center(BossRoom);
				return Pool <= 0 && std::abs(P.X - C.X) < 700 + Rad && std::abs(P.Y - C.Y) < 900 + Rad;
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

			enum { Fond, Gauche, Droite, Devant }; // côtés d'une salle, vus de la caméra

			/** Point du mur d'une salle, à T (0 à 1) de sa longueur ; In : vers la salle. */
			FPt OnWall(int Room, int Side, float T, FPt& In) const
			{
				const FRect& B = M.Box[Room];
				const float X = Side == Fond ? B.X1 : Side == Devant ? B.X0 : B.X0 + (B.X1 - B.X0) * T;
				const float Y = Side == Gauche ? B.Y0 : Side == Droite ? B.Y1 : B.Y0 + (B.Y1 - B.Y0) * T;
				In = { Side == Fond ? -1.f : Side == Devant ? 1.f : 0.f, Side == Gauche ? 1.f : Side == Droite ? -1.f : 0.f };
				const bool bOuter = Side == Fond || Side == Devant ? std::abs(X) > M.Hx - 1 : std::abs(Y) > M.Hy - 1;
				return Add({ X, Y }, In, bOuter ? 0.f : WallT);
			}

			/** Un rond peut-il se ranger contre ce mur sans laisser de recoin où l'ogre se coince ? */
			bool Snug(FPt P, float Rad, int Room, int Side) const
			{
				if (Kept(P, Rad) || !Dry(P, Rad + 10)) return false;
				const FRect& B = M.Box[Room];
				const float Room4[4] = { B.X1 - P.X, P.Y - B.Y0, B.Y1 - P.Y, P.X - B.X0 };
				for (int k = 0; k < 4; ++k) if (k != Side && Room4[k] - WallT < Rad + 200.f) return false;
				if ((M.Hx + M.Hy - M.Cut - std::abs(P.X) - std::abs(P.Y)) * 0.7071f < Rad + 200.f) return false;
				for (const FWall& W : M.Inner)
				{
					const bool bOwn = Side == Fond || Side == Devant ? std::abs(W.A.X - W.B.X) < 1 && std::abs(W.A.X - (Side == Fond ? B.X1 : B.X0)) < 1 : std::abs(W.A.Y - W.B.Y) < 1 && std::abs(W.A.Y - (Side == Droite ? B.Y1 : B.Y0)) < 1;
					if (!bOwn && SegDist(P, W.A, W.B) - W.T < Rad + 200.f) return false;
				}
				for (const FPost& O : M.Posts) if (Dist({ O.X, O.Y }, P) < O.R + Rad + 200.f) return false;
				return true;
			}

			/** Obstacle rangé contre un mur. */
			bool Lean(int Room, int Side, float T, float Rad, float H, FPt& Out, FPt& In)
			{
				const FPt P = Add(OnWall(Room, Side, T, In), In, Rad + 4);
				if (!Snug(P, Rad, Room, Side)) return false;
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

			/** Meuble long contre un mur : deux ronds de collision à Gap de part et d'autre du centre. */
			bool Twin(int Room, int Side, float T, float Gap, float Rad, float H, FPt& Out, FPt& In)
			{
				const FPt C = Add(OnWall(Room, Side, T, In), In, Rad + 4), Two[2] = { { C.X - In.Y * Gap, C.Y + In.X * Gap }, { C.X + In.Y * Gap, C.Y - In.X * Gap } };
				for (const FPt& P : Two) if (!Snug(P, Rad, Room, Side)) return false;
				for (const FPt& P : Two) M.Posts.push_back({ P.X, P.Y, Rad, H });
				Out = C;
				return true;
			}

			/** Mur droit à l'intérieur d'une salle, haut de High au-dessus de son sol. */
			void Span(int Room, FPt A, FPt B, float T, float High)
			{
				const float L = Dist(A, B), Z = M.RoomZ(Room);
				if (L < 20) return;
				const FPt D{ (B.X - A.X) / L, (B.Y - A.Y) / L };
				const float Yaw = Deg(std::atan2(D.X, -D.Y));
				const float Face = std::cos(Yaw * Pi / 180) > 0 ? Yaw + 180 : Yaw; // tournée vers la caméra
				M.Inner.push_back({ A, B, T, High, Z });
				const int K = std::max(1, int(std::lround(L / 200)));
				for (int k = 0; k < K; ++k)
				{
					const FPt P = Add(A, D, L * (k + 0.5f) / K);
					M.Items.push_back({ "mur", P.X, P.Y, Z - 30, Face, L / K / 200 * 1.03f, T / WallT * 1.05f, (High + 30) / 240 + R.R(-0.04f, 0.04f), ETint::Pierre, Room });
				}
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
				Put("fontaine", C, 8, 180, 1.f, ETint::Pierre);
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
			void Studio();
			void Smithy();
			void Canals();
			void Places();
			void Enclosure();
			void Obstacles();
			void Furniture();
			void FloorTiles();
			void Stones();
			void Dressing();
			void Spawning();
			void Alive(unsigned Seed);
			bool Valid() const;
			bool Linked() const;
		};

		void FBuilder::Plan()
		{
			M.Hx = 4100.f; M.Hy = 3500.f; M.Cut = 700.f;
			// Comme sur le dessin : la salle 1 à gauche, on tourne par le bas, le boss en haut à droite, l'escalier en haut à gauche.
			// Les cloisons tombent sur les bords des cases ; elles bougent un peu d'un étage à l'autre.
			const float Xa = -1500 + 100.f * R.I(0, 1), Xb = 1100, Ym = 100.f * R.I(-1, 1), Sy = -600 + 100.f * R.I(-1, 1);
			M.Box[0] = { Xa, Xb, -M.Hy, Ym }; M.Box[1] = { -M.Hx, Xa, -M.Hy, Ym }; M.Box[2] = { -M.Hx, Xa, Ym, M.Hy };
			M.Box[3] = { Xa, Xb, Ym, M.Hy }; M.Box[BossRoom] = { Xb, M.Hx, Sy, M.Hy }; M.Box[StairRoom] = { Xb, M.Hx, -M.Hy, Sy };
			for (int k = 0; k < Rooms; ++k) M.Box[k].Z = M.RoomZ(k);
			for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j)
			{
				const FPt P = Mid(i, j); // toute case qui touche le sol, plus le dessous des murs
				M.Cells[i][j] = M.OuterGap(std::max(0.f, std::abs(P.X) - 50), std::max(0.f, std::abs(P.Y) - 50)) > -20 ? ECell::Sol : ECell::Vide;
			}
			// Les murs de chaque salle, coins coupés sur le tour de la tour. Une cloison a deux faces : une pour chaque salle qu'elle sépare.
			for (int Room = 0; Room < Rooms; ++Room)
			{
				const FRect& B = M.Box[Room];
				const FPt Corner[4] = { { B.X0, B.Y0 }, { B.X1, B.Y0 }, { B.X1, B.Y1 }, { B.X0, B.Y1 } };
				std::vector<FPt> Ring;
				for (int k = 0; k < 4; ++k)
				{
					const FPt C = Corner[k];
					if (M.OuterGap(C.X, C.Y) > -1) { Ring.push_back(C); continue; }
					const FPt Along{ C.X - std::copysign(M.Cut, C.X), C.Y }, Across{ C.X, C.Y - std::copysign(M.Cut, C.Y) };
					// côtés 0 et 2 : on arrive en suivant X ; côtés 1 et 3 : en suivant Y
					Ring.push_back(k % 2 ? Along : Across); Ring.push_back(k % 2 ? Across : Along);
				}
				for (size_t k = 0; k < Ring.size(); ++k)
				{
					const FPt A = Ring[k], E = Ring[(k + 1) % Ring.size()];
					const float L = Dist(A, E);
					const FPt In{ -(E.Y - A.Y) / L, (E.X - A.X) / L };
					const bool bShared = M.OuterGap((A.X + E.X) / 2, (A.Y + E.Y) / 2) > 1;
					const float Off = bShared ? WallT : 0.f;
					Sides.push_back({ Add(A, In, Off), Add(E, In, Off), In, Room, bShared });
				}
			}

			M.Boss = Center(BossRoom);
			Doors();
			Studio();
			Smithy();

			// L'eau est rare : une seule fontaine ou mare par étage, contre un mur, jamais dans la salle d'entrée.
			// En plus, le grand bassin de la pieuvre, et la fontaine du maître de forge pour s'y mouiller contre le feu.
			const int WetRoom = R.I(1, Fights - 1);
			if (M.Kind == EKind::Egouts)
			{
				Pool = 620.f;
				M.Pool = M.Boss;
				Blob(M.Pool, Pool);
				Canals();
			}
			for (int k = 0; k <= BossRoom; ++k)
			{
				if (k == BossRoom ? M.Kind != EKind::Forge : k != WetRoom || M.Kind == EKind::Egouts) continue; // les égouts ont leurs canaux
				FPt In, C2;
				bool bOk = false;
				const bool bMare = k < Fights && M.Kind == EKind::Forge;
				const int Wall = k == 1 ? Gauche : Droite; // du côté de l'enceinte, loin de la caméra
				for (int t = 0; t < 200 && !bOk; ++t)
				{
					const int Side = bMare || k == BossRoom ? Wall : R.Chance(0.5f) ? Fond : Wall;
					const FPt W = OnWall(k, Side, R.R(0.15f, 0.85f), In);
					C2 = Add(W, In, bMare ? R.R(150, 230) : 370.f);
					bOk = !Kept(C2, 300.f) && (bMare ? M.OuterGap(C2.X, C2.Y) > 120 : M.WallGap(C2.X, C2.Y) > 330.f);
				}
				bLost |= !bOk;
				if (bMare)
				{
					// mare au pied du mur, sous une bouche d'égout
					Mares.push_back(C2); Blob(C2, R.R(130, 190));
					Outlets.push_back({ { C2.X, k < 2 ? -M.Hy : M.Hy }, { 0, k < 2 ? 1.f : -1.f } });
				}
				else
				{
					Fountain(C2);
					M.Pool = Basins.back();
				}
			}
		}

		void FBuilder::Canals()
		{
			// Les égouts : dans chaque salle, un canal coule d'un mur à l'autre, parfois avec un coude, et un bras y descend du mur du fond.
			// L'eau arrive par une seule bouche, au bout du bras (sinon à gauche), et repart par des grilles.
			// On a pied partout (mouillé et ralenti) ; de petits ponts de planches le passent au sec. Tout est calé sur les cases, comme les briques.
			auto Dig = [&](int I0, int I1, int J0, int J1) { for (int i = I0; i <= I1; ++i) for (int j = J0; j <= J1; ++j) if (Get(i, j) != ECell::Vide) { M.Cells[i][j] = ECell::Eau; Canal[i][j] = true; } };
			auto Index = [](float V) { return int(std::lround((V + Half) / Cell)); };
			auto Edge = [](int I) { return I * Cell - Half; };
			// pont de trois cases de large, à partir de la case (I, J) ; Wide : largeur du canal
			auto Bridge = [&](int I, int J, int Wide, bool bAlongX)
			{
				const int Di = bAlongX ? Wide : 3, Dj = bAlongX ? 3 : Wide;
				for (int i = I; i < I + Di; ++i) for (int j = J; j < J + Dj; ++j) if (Get(i, j) == ECell::Eau) M.Cells[i][j] = ECell::Pont;
				Spans.push_back({ { Edge(I) + Di * Cell / 2, Edge(J) + Dj * Cell / 2 }, bAlongX, Wide });
			};
			auto Mouth = [&](int Room, int Side, float At, bool bDrain)
			{
				FPt In;
				const FRect& B = M.Box[Room];
				const FPt P = OnWall(Room, Side, Side == Fond ? (At - B.Y0) / (B.Y1 - B.Y0) : (At - B.X0) / (B.X1 - B.X0), In);
				Outlets.push_back({ P, In, bDrain });
			};
			const int BranchIn[] = { R.I(0, 1), R.I(2, 3) }; // au moins deux salles avec un bras
			for (int Room = 0; Room < Fights; ++Room)
			{
				const FRect& B = M.Box[Room];
				const int J0 = Index(B.Y0), J1 = Index(B.Y1), Wide = 3;
				// entre l'arrivée et la porte, à distance des deux
				const float Lo = Room ? M.Enter[Room].X + 330 : B.X0 + 300, Hi = (Room ? M.Gates[Room].Front.X : M.Enter[0].X) - 330 - Wide * Cell;
				const int A0 = int(std::ceil((Lo + Half) / Cell)), A1 = int(std::floor((Hi + Half) / Cell));
				if (A1 < A0) { bLost = true; return; }
				const int Ia = R.I(A0, A1), Bend = R.I(J0 + 10, J1 - 13);
				int Ib = R.Chance(0.6f) ? R.I(A0, A1) : Ia;
				if (std::abs(Ib - Ia) < 2) Ib = Ia;
				Dig(Ia, Ia + Wide - 1, J0, Bend + Wide - 1);
				Dig(Ib, Ib + Wide - 1, Bend, J1 - 1);
				Dig(std::min(Ia, Ib), std::max(Ia, Ib) + Wide - 1, Bend, Bend + Wide - 1);
				// le bras, du mur du fond jusqu'au canal
				int Jc = -100;
				if (Room == BranchIn[0] || Room == BranchIn[1] || R.Chance(0.3f)) for (int t = 0; t < 40 && Jc < 0; ++t)
				{
					const int J = R.I(J0 + 4, J1 - 6);
					const float Y = Edge(J) + Cell;
					if (std::abs(Y - M.Gates[Room].P.Y) < 460 || (Room == 0 && std::abs(Y - M.Enter[0].Y) < 460) || std::abs(J - Bend) < 4) continue;
					Jc = J;
				}
				Mouth(Room, Gauche, Edge(Ia) + Wide * Cell / 2, Jc >= 0);
				Mouth(Room, Droite, Edge(Ib) + Wide * Cell / 2, true);
				if (Jc >= 0)
				{
					const int From = (Jc < Bend ? Ia : Ib) + Wide, To = Index(B.X1) - 1;
					Dig(From, To, Jc, Jc + 1);
					Mouth(Room, Fond, Edge(Jc) + Cell, false);
					if (To - From > 5) Bridge((From + To) / 2 - 1 + R.I(-1, 1), Jc, 2, false);
				}
				// Des ponts régulièrement espacés, jamais sur le coude ni à l'arrivée du bras
				int Last = J0;
				for (int J = J0 + R.I(3, 5); J < J1 - 5; ++J)
				{
					if (J - Last < 7 && Last > J0) continue;
					if ((J + 3 > Bend - 1 && J < Bend + Wide + 1) || (J + 3 > Jc - 1 && J < Jc + 3)) continue;
					Bridge(J < Bend ? Ia : Ib, J, Wide, true);
					Last = J;
				}
			}
			// Chez la pieuvre, le trop-plein du bassin part vers les deux murs de côté
			const FRect& B = M.Box[BossRoom];
			const int I = Index(M.Pool.X) - 1, Jl = Index(M.Pool.Y - Pool - 100), Jr = Index(M.Pool.Y + Pool + 100);
			Dig(I, I + 1, Index(B.Y0), Jl);
			Dig(I, I + 1, Jr - 1, Index(B.Y1) - 1);
			Mouth(BossRoom, Gauche, Edge(I) + Cell, true);
			Mouth(BossRoom, Droite, Edge(I) + Cell, true);
			Bridge(I, (Index(B.Y0) + Jl) / 2 - 1, 2, true);
			Bridge(I, (Index(B.Y1) + Jr) / 2 - 2, 2, true);
		}

		void FBuilder::Doors()
		{
			// Les cloisons : personne ne les franchit ; ce qu'on en voit est posé avec les murs de chaque salle (Enclosure)
			const float Xa = M.Box[0].X0, Xb = M.Box[0].X1, Ym = M.Box[0].Y1, Sy = M.Box[BossRoom].Y0;
			for (const FWall& W : { FWall{ { Xa, -M.Hy - 20 }, { Xa, M.Hy + 20 }, WallT, 60, 0, true }, FWall{ { Xb, -M.Hy - 20 }, { Xb, M.Hy + 20 }, WallT, 60, 0, true },
				FWall{ { -M.Hx - 20, Ym }, { Xb, Ym }, WallT, 60, 0, true }, FWall{ { Xb, Sy }, { M.Hx + 20, Sy }, WallT, 60, 0, true } }) M.Inner.push_back(W);
			for (int k = 0; k <= BossRoom; ++k)
			{
				// On sort par le fond, face à la caméra. Chez le peintre et le maître de forge, le fond est pris : par la gauche.
				const bool bBoss = k == BossRoom, bLeft = bBoss && (M.Kind == EKind::Galerie || M.Kind == EKind::Forge);
				FPt In;
				const FPt P = OnWall(k, bLeft ? Gauche : Fond, bLeft ? R.R(0.26f, 0.36f) : bBoss ? R.R(0.28f, 0.6f) : R.R(0.3f, 0.7f), In);
				const float Z = M.RoomZ(k), Yaw = Deg(Angle(In));
				M.Gates[k] = { P, Yaw, Z, Add(P, In, 170) };
				M.Items.push_back({ "arche", P.X - In.X * 6, P.Y - In.Y * 6, Z, Yaw, 0.56f, 0.9f, 0.86f, ETint::Pierre, k });
				Keep.push_back({ Add(P, In, 60), 170.f });
				Keep.push_back({ M.Gates[k].Front, 250.f });
				// On entre par le devant : on avance donc toujours vers le haut de l'image
				const int To = k + 1;
				float T = R.R(0.35f, 0.65f);
				if (To == BossRoom && M.Kind == EKind::Galerie) T = (Ym + 2050 - Sy) / (M.Hy - Sy); // chez le peintre, on arrive par la droite
				if (To == BossRoom && M.Kind == EKind::Forge) T = 0.5f;                             // chez le forgeron, face à l'enclume
				if (To == StairRoom) T = 0.5f;
				const FPt F = OnWall(To, Devant, T, In);
				M.Enter[To] = Add(F, In, 360);
				Keep.push_back({ Add(F, In, 100), 200.f });
				Keep.push_back({ M.Enter[To], 250.f });
			}
			M.Enter[0] = { Xb - 650, -M.Hy + 750 };
			Keep.push_back({ M.Enter[0], 250.f });
			// Le grand escalier monte vers l'enceinte, une rampe de chaque côté
			const float B = Center(StairRoom).Y, Z = M.RoomZ(StairRoom), GrandFoot = M.Hx - GrandLen;
			M.Ramps.push_back({ { GrandFoot, B }, { 1, 0 }, GrandLen - GrandFlat, 480, Z, Z + GrandRise, GrandFlat + 40 });
			for (int s = -1; s <= 1; s += 2)
			{
				Span(StairRoom, { GrandFoot, B + s * 500 }, { M.Hx - GrandFlat, B + s * 500 }, 20, GrandRise * 0.5f + 40);
				Span(StairRoom, { M.Hx - GrandFlat, B + s * 500 }, { M.Hx + 20, B + s * 500 }, 20, GrandRise + 50); // le long du palier
				// derrière les rampes, des recoins où personne ne va
				const float End = M.Hy + B - WallT; // du milieu de l'escalier à l'enceinte
				const int K = std::max(1, int(std::ceil((End - 520) / 100)));
				for (int k = 0; k < K; ++k) { const float Y = B + s * (520 + (End - 520) * (k + 0.5f) / K); M.Inner.push_back({ { GrandFoot, Y }, { M.Hx + 20, Y }, 52, 100, Z }); }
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
				// le palier : de grandes dalles sur toute la largeur
				const int Rows = int(std::lround(Rp.Flat / 130)), Tiles = int(std::lround(Rp.Side / 65));
				for (int k = 0; k < Rows; ++k) for (int w = 0; w < Tiles; ++w)
				{
					const FPt P = Add(Add(Rp.Foot, Rp.Dir, Rp.Len + (k + 0.5f) * Rp.Flat / Rows), W, ((w + 0.5f) / Tiles * 2 - 1) * (Rp.Side - 10));
					M.Items.push_back({ "dalle_1", P.X, P.Y, Rp.Z1, 90.f * R.I(0, 3), 2 * (Rp.Side - 10) / Tiles / 98, Rp.Flat / Rows / 98, 1.f, ETint::Pierre });
				}
			}
		}

		void FBuilder::Studio()
		{
			// La salle du peintre, d'après le dessin de Benjamin : le portrait au fond, le cavalier sur le pan coupé de gauche,
			// le balcon et le Cri sur celui de droite, les vagues d'ennemis sur le mur de devant.
			const FRect& B = M.Box[BossRoom];
			const float L = 480.f, S = 0.70711f, Z = M.RoomZ(BossRoom), EnterY = M.Enter[BossRoom].Y;
			auto At = [&](FPt P, FPt In, float Up) { return FCanvas{ P.X, P.Y, Deg(Angle(In)), Z + Up }; };
			const FPt Left = Add({ B.X1 - L / 2, B.Y0 + L / 2 }, { -S, S }, WallT), Right{ B.X1 - M.Cut / 2, B.Y1 - M.Cut / 2 };
			M.Canvas[0] = At(Left, { -S, S }, 0);
			M.Canvas[1] = At(Right, { -S, -S }, 0);
			M.Canvas[2] = At({ B.X0 + WallT, (B.Y0 + EnterY - 240) / 2 }, { 1, 0 }, 0);
			M.Canvas[3] = At({ B.X1, (B.Y0 + L + B.Y1 - M.Cut) / 2 }, { -1, 0 }, 0);
			M.Balcony = At(Right, { -S, -S }, 380);
			if (M.Kind != EKind::Galerie) return;
			// le pan coupé de gauche, et rien derrière
			Span(BossRoom, { B.X1 + 20, B.Y0 + L + 20 }, { B.X1 - L - 20, B.Y0 - 20 }, WallT, StudioTall * 240 - 30);
			for (float D = 80; D < L * S; D += 80) M.Inner.push_back({ { B.X1, B.Y0 + L - D / S }, { B.X1 - L + D / S, B.Y0 }, 45, 100, Z });
			for (const FCanvas& C : M.Canvas)
			{
				const FPt In = Polar(C.Yaw * Pi / 180, 1);
				for (float V = -200; V <= 200; V += 200) Keep.push_back({ { C.X + In.X * 150 - In.Y * V, C.Y + In.Y * 150 + In.X * V }, 200.f });
			}
		}

		void FBuilder::Smithy()
		{
			// La salle du maître de forge : le grand fourneau au fond, l'enclume devant lui, un bassin de lave dans chaque coin.
			// Le milieu reste vide, et la fontaine se range entre les deux bassins de droite : on s'y mouille contre le feu.
			if (M.Kind != EKind::Forge) return;
			const FPt C = Center(BossRoom);
			const float Z = M.RoomZ(BossRoom);
			M.Furnace = { M.Hx, C.Y, 180, Z };
			Put("fourneau", { M.Hx - 4, C.Y }, 0, 180, 1.4f);
			M.Inner.push_back({ { M.Hx - 115, C.Y - 320 }, { M.Hx - 115, C.Y + 320 }, 115, 300, Z });
			Keep.push_back({ { M.Hx - 260, C.Y }, 420.f });
			M.Anvil = { M.Hx - 800, C.Y };
			Put("medaillon", M.Anvil, 1, 180, 1.f);
			Put("enclume_maitre", M.Anvil, 3, 180, 1.05f);
			M.Posts.push_back({ M.Anvil.X, M.Anvil.Y, 105.f, 100.f });
			Keep.push_back({ M.Anvil, 430.f });
			for (int k = 0; k < 4; ++k)
			{
				const float S = k % 2 ? 1.f : -1.f, Yaw = -90 * S; // la gueule tournée vers le milieu, le tuyau côté mur
				const FPt P = M.Vats[k] = { k < 2 ? M.Box[BossRoom].X0 + 470 : M.Hx - 590, C.Y + S * 1080 };
				Put("bassin_lave", P, 0, Yaw, 1.f);
				Put("bec_lave", P, 0, Yaw, 1.f);
				M.Posts.push_back({ P.X, P.Y, VatR, 50.f });
				M.Posts.push_back({ P.X, P.Y + S * 215, 42.f, 280.f });
				Keep.push_back({ P, 290.f });
				// la conduite qui relie le bassin à l'enclume, au ras du sol
				const float From = VatR + 5, L = Dist(P, M.Anvil) - From - 425;
				const FPt D{ (M.Anvil.X - P.X) / Dist(P, M.Anvil), (M.Anvil.Y - P.Y) / Dist(P, M.Anvil) };
				const int K = std::max(1, int(std::lround(L / 200)));
				for (int i = 0; i < K; ++i)
				{
					const FPt Q = Add(P, D, From + L * (i + 0.5f) / K);
					M.Items.push_back({ "rigole", Q.X, Q.Y, Z + 1, Deg(Angle(D)), 1.f, L / K / 200, 1.f, ETint::Blanc });
				}
			}
		}

		void FBuilder::Places()
		{
			// Point au sec, dégagé de Rad, le plus près possible de Want, dans la même salle ; à plus de Clear de sa porte
			auto Spot = [&](FPt Want, float Rad, float Clear = 0)
			{
				const int Room = M.RoomAt(Want.X, Want.Y);
				FPt Best = Want; float BestD = 1e9f;
				for (float X = -Half; X < Half; X += 50) for (float Y = -Half; Y < Half; Y += 50)
				{
					const FPt P{ X, Y };
					const float D = Dist(P, Want);
					if (D < BestD && M.RoomAt(X, Y) == Room && (Clear <= 0 || Dist(P, M.Gates[Room].P) > Clear) && !Kept(P, Rad * 0.8f) && M.Free(X, Y, Rad) && Dry(P, Rad)) { Best = P; BestD = D; }
				}
				return Best;
			};
			M.Hero = M.Enter[0];
			M.Stairs = { M.Hx - GrandLen - 530, Center(StairRoom).Y };
			M.ExitX = GrandFlat / 2; M.ExitY = 480;
			M.Exit = { M.Hx - M.ExitX, M.Stairs.Y };
			Keep.push_back({ M.Stairs, 400.f });
			for (int k = 0; k <= BossRoom; ++k)
			{
				// le butin tombe sur le chemin de la porte, assez loin d'elle pour que son étiquette (à 4,2 m d'un héros) ne la cache pas
				const FGate& G = M.Gates[k];
				M.Prize[k] = Spot(Add(G.P, Polar(G.Yaw * Pi / 180, 1), 1150.f), 150.f, 1050.f);
				Keep.push_back({ M.Prize[k], 190.f });
			}
			M.Prize[StairRoom] = M.Stairs;
			M.Loot = M.Prize[BossRoom];
			const int Room = R.I(1, Fights - 1);
			FPt In;
			const FPt Wall = OnWall(Room, Room == 1 ? Gauche : Droite, R.R(0.25f, 0.75f), In);
			M.Chest = Spot(Add(Wall, In, 170), 130.f);
			Keep.push_back({ M.Chest, 130.f });
			const int Oils = M.Kind == EKind::Forge ? 2 : M.Kind == EKind::Sommet ? 0 : 1;
			for (int k = 0; k < Oils; ++k)
			{
				const int At = k * 2 + R.I(0, 1);
				const FPt P = Spot(Any(At), 170.f);
				M.Oil.push_back(P);
				Keep.push_back({ P, 245.f }); // la flaque fait 230
			}
		}

		void FBuilder::Enclosure()
		{
			// Les murs de chaque salle : hauts là où l'on voit leur face, rien du côté de la caméra ; au sommet, une palissade.
			const bool bTop = M.Kind == EKind::Sommet;
			struct FSlot { FPt P; float Yaw; const char* What; };
			std::vector<FSlot> Slots;
			auto Height = [](float C) { const float T = std::clamp((C + 0.75f) / 1.0f, 0.f, 1.f); return 0.32f + 0.8f * T * T * (3 - 2 * T); };
			struct FPart { FPt P; float Yaw, W, H, Z; int Slot, Room; };
			std::vector<FPart> Parts;
			for (const FSide& E : Sides)
			{
				const FPt D{ (E.B.X - E.A.X) / Dist(E.A, E.B), (E.B.Y - E.A.Y) / Dist(E.A, E.B) };
				const FPt A = Add(E.A, D, -35.f); // aux angles, les pierres débordent un peu pour se rejoindre
				const float L = Dist(E.A, E.B) + 70.f, C = -E.In.X, Yaw = Deg(Angle(E.In));
				const int K = std::max(1, int(std::lround(L / 200)));
				const bool bCage = E.Room == StairRoom && C > 0.9f, bShow = M.Kind == EKind::Galerie && E.Room == BossRoom && C > 0.5f;
				const float Z = M.RoomZ(E.Room) + (bCage ? GrandRise : 0.f), H = bShow ? StudioTall : Height(C), W = L / K; // bShow : le mur du peintre
				for (int k = 0; k < K; ++k)
				{
					const FPt F = Add(A, D, L * (k + 0.5f) / K), Q = Add(F, E.In, -WallT);
					M.Rim.push_back({ Q, Yaw, bTop ? (C < -0.3f ? 105.f : 175.f) : H * 240 - 30, W + 12, Z, E.Room, E.bShared });
					// Du côté de la caméra, pas de mur : le sol s'arrête net, sur un bord de pierre qui ne dépasse pas (la barrière invisible reste).
					if (C < -0.5f)
					{
						const bool bEnd = k == 0 || k == K - 1;
						const FPt V = Add(Q, E.In, -20.f - (bEnd ? 1.5f : 0.f)); // assez large pour cacher le bord des cases
						M.Items.push_back({ "mur", V.X, V.Y, Z - EdgeTall - 4, Yaw + 180, W / 200 * 1.03f + (bEnd ? 0.12f : 0.f), 2.f, EdgeTall / 240, ETint::Pierre, E.Room });
						continue;
					}
					int S = -1;
					bool bBusy = C < -0.05f || bTop || bShow || E.Room == StairRoom || k == 0 || k == K - 1;
					for (const FWall& I : M.Inner) bBusy |= !I.bShared && SegDist(F, I.A, I.B) < 130;
					if (E.Room <= BossRoom) bBusy |= Dist(F, M.Gates[E.Room].P) < 260;
					for (const FOutlet& O : Outlets) bBusy |= Dist(O.P, F) < 250;
					if (!bBusy) { S = int(Slots.size()); Slots.push_back({ Add(F, E.In, 6), Yaw, nullptr }); }
					Parts.push_back({ Q, Yaw, W, H, Z, S, E.Room });
					if (bTop)
					{
						const FPt V = Add(F, E.In, -60);
						M.Items.push_back({ "palissade", V.X, V.Y, Z + (C < -0.3f ? -95.f : C < 0.2f ? -25.f : 20.f), Yaw + R.R(-2, 2), W / 200 * 1.04f, 1.f, R.R(0.94f, 1.08f), ETint::Blanc, E.Room });
						if (k % 6 == 3 && C > 0.f && (E.Room > BossRoom || Dist(F, M.Gates[E.Room].P) > 260)) M.Items.push_back({ "banniere", F.X, F.Y, Z + 50, Yaw, 1.15f, 1.15f, 1.15f, ETint::Blanc, E.Room });
					}
				}
				if (bCage)
				{
					// la porte de l'étage suivant, à deux battants sous une arche ; ArcStairs l'éclaire quand on peut sortir
					M.Items.push_back({ "arche", M.Hx + 10, M.Exit.Y, Z, Yaw, 1.05f, 1.f, 0.95f, ETint::Pierre, E.Room });
					for (int s = -1; s <= 1; s += 2) M.Items.push_back({ "porte", M.Hx - 6, M.Exit.Y + s * 66.f, Z, Yaw, 0.8f, 1.f, 0.95f, ETint::Pierre, E.Room });
				}
				if (C > -0.1f && (!bTop || bCage)) for (int k = 0, Big = std::max(1, int(std::lround(L / 400))); k < Big; ++k)
				{
					// Derrière, le mur monte plus haut que l'image : où que soit la caméra, on ne voit jamais le vide au-dessus d'un mur.
					// Sur les côtés, ces murs descendent en gradins vers le devant.
					const FPt F = Add(A, D, L * (k + 0.5f) / Big);
					if (bCage && std::abs(F.Y - M.Exit.Y) > 400) // sous le mur du palier, de chaque côté des marches
						M.Items.push_back({ "mur", F.X - E.In.X * WallT, F.Y - E.In.Y * WallT, Z - GrandRise - 30, Yaw, L / Big / 200 * 1.03f, 1.05f, 1.2f, ETint::Pierre, E.Room });
					if (bTop) continue; // à ciel ouvert
					const float From = Z - 55 + H * 240;
					for (int Row = 0; From + Row * TallRow < M.RoomZ(E.Room) + WallTop && Row < 2 + int((F.X - M.Box[E.Room].X0) / 250); ++Row)
						M.Items.push_back({ "mur", F.X - E.In.X * (WallT + 8 + 6 * Row), F.Y - E.In.Y * (WallT + 8 + 6 * Row), From + Row * TallRow, Yaw, L / Big / 200 * 1.03f, 1.1f, TallRow / 240 * 1.03f, ETint::Sombre, E.Room });
				}
			}
			// Autour, une mer de nuages en pâte. Au sommet elle fait tout le tour ; plus bas, elle garnit le dessous, le devant et ses deux coins.
			// Un nuage immense et plat dessous : entre deux autres, on voit encore de la brume, jamais du noir.
			M.Items.push_back({ "nuage", 0, 0, -1500, 0, 200, 200, 5, ETint::Brume, Always });
			// et sous les salles voisines, qu'on ne dessine pas : devant le bord d'une salle du milieu, c'est là que le regard tombe
			auto Low = [&](float X, float Y) { const float S = R.R(6.5f, 8.f); M.Items.push_back({ "nuage", X + R.R(-150, 150), Y + R.R(-150, 150), -1010 + R.R(-60, 60), R.R(0, 360), S, S, S * 0.6f, ETint::Brume, Always }); };
			for (float X = -M.Hx; X <= M.Hx; X += 850) for (float Y = -M.Hy; Y <= M.Hy; Y += 830) Low(X, Y);
			for (float Out = 500, Size = 7.f; Out < (bTop ? 13000.f : 2600.f); Out += Size * 120, Size *= 1.32f)
			{
				const float Ax = M.Hx + Out, Ay = M.Hy + Out, Gap = Size * 125;
				auto Puff = [&](float X, float Y)
				{
					const float Cx = X + R.R(-0.2f, 0.2f) * Gap, Cy = Y + R.R(-0.2f, 0.2f) * Gap, Cz = -600 - Size * 25 + R.R(-60, 60);
					M.Items.push_back({ "nuage", Cx, Cy, Cz, R.R(0, 360), Size, Size, Size * 0.6f, ETint::Brume, Always });
					// de près, des bourrelets sur le dessus : un nuage, pas un galet
					if (Size < 8) for (int i = 0; i < 3; ++i)
					{
						const float T = (R.R(0, 120) + i * 120) * Pi / 180, S = Size * R.R(0.4f, 0.6f);
						M.Items.push_back({ "nuage", Cx + std::cos(T) * Size * 48, Cy + std::sin(T) * Size * 48, Cz + Size * 12, R.R(0, 360), S, S, S * 0.75f, ETint::Brume, Always });
					}
				};
				for (float Y = -Ay; Y < Ay + Gap / 2; Y += Gap) { if (Out < 2600) Puff(-Ax, Y); if (bTop) Puff(Ax, Y); }
				for (float X = -Ax + Gap; X < (bTop ? Ax : 0.f); X += Gap) for (int s = -1; s <= 1; s += 2) Puff(X, s * Ay);
			}
			// Un sac de décors propre à l'étage, tiré au sort sans répéter deux voisins
			struct FBag { const char* Name; int Count; };
			const FBag Bags[5][17] = { // tableau_7 à 15 : les parodies (Art/importer_photos.py) ; les photos de la maison, 4 à 6, ne sont plus accrochées
				{ { "tableau_7", 1 }, { "tableau_8", 1 }, { "tableau_9", 1 }, { "tableau_10", 1 }, { "tableau_11", 1 }, { "tableau_12", 1 }, { "tableau_13", 1 }, { "tableau_14", 1 }, { "tableau_15", 1 }, { "banniere", 5 }, { "chaines", 4 } },
				{ { "tableau_7", 1 }, { "tableau_8", 1 }, { "tableau_9", 1 }, { "tableau_10", 1 }, { "tableau_11", 1 }, { "tableau_12", 1 }, { "tableau_13", 1 }, { "tableau_14", 1 }, { "tableau_15", 1 }, { "banniere", 3 }, { "tableau_1", 2 }, { "chaines", 4 }, { "mur_fenetre", 6 } },
				{ { "tableau_7", 1 }, { "tableau_8", 1 }, { "tableau_9", 1 }, { "tableau_10", 1 }, { "tableau_11", 1 }, { "tableau_12", 1 }, { "tableau_13", 1 }, { "tableau_14", 1 }, { "tableau_15", 1 }, { "banniere", 4 }, { "trophee", 3 }, { "chaines", 4 }, { "mur_fenetre", 6 } },
				{ { "tableau_7", 1 }, { "tableau_8", 1 }, { "tableau_9", 1 }, { "tableau_10", 1 }, { "tableau_11", 1 }, { "tableau_12", 1 }, { "tableau_13", 1 }, { "tableau_14", 1 }, { "tableau_15", 1 }, { "trophee", 4 }, { "tableau_1", 2 }, { "tableau_2", 3 }, { "tableau_3", 2 }, { "mur_fenetre", 6 } },
				{ { "banniere", 3 }, { "trophee", 2 } } };
			for (const FBag& B : Bags[int(M.Kind)]) for (int n = 0; n < B.Count; ++n) for (int t = 0; t < 60; ++t)
			{
				if (Slots.empty()) break;
				FSlot& S = Slots[R.Next() % Slots.size()];
				if (S.What) continue;
				// une photo va d'abord sur un mur qui fait face à la caméra : de côté, on ne la verrait pas
				if (t < 50 && B.Name[0] == 't' && B.Name[1] == 'a' && (B.Name[8] >= '4' || B.Name[9]) && std::cos(S.Yaw * Pi / 180) > -0.6f) continue;
				bool bTwin = false;
				for (const FSlot& O : Slots) if (O.What && Dist(O.P, S.P) < 260 && O.What[0] == B.Name[0] && O.What[1] == B.Name[1]) bTwin = true;
				if (bTwin && t < 50) continue;
				S.What = B.Name; break;
			}
			for (const FPart& P : Parts)
			{
				const char* What = P.Slot >= 0 ? Slots[P.Slot].What : nullptr;
				const bool bWindow = What && What[0] == 'm', bLow = bTop;
				M.Items.push_back({ bWindow ? What : "mur", P.P.X, P.P.Y, P.Z - 30, P.Yaw, P.W / 200 * 1.03f, 1.05f, bLow ? 0.28f : P.H + (bWindow ? 0.f : R.R(-0.04f, 0.04f)), ETint::Pierre, P.Room });
				if (!What) continue;
				const FPt F = Slots[P.Slot].P;
				const float Yaw = P.Yaw;
				Hung.push_back(F);
				const FPt Out = Polar(Yaw * Pi / 180, 1);
				if (bWindow) M.Windows.push_back(Add(F, Out, 124));
				else if (What[0] == 'b') Put(What, F, 62, Yaw, 1.15f);
				else if (What[0] == 'c') Put(What, F, 0, Yaw, 1.15f);
				else if (What[1] == 'r') Put(What, F, 0, Yaw, 1.3f);
				else Put(What, F, 150, Yaw + R.R(-1.f, 1.f), 1.5f);
			}
			for (const FOutlet& O : Outlets) Put(O.bDrain ? "grille_eau" : "bouche", Add(O.P, O.In, 4), 0, Deg(Angle(O.In)), 1.7f, ETint::Pierre);
		}

		void FBuilder::Obstacles()
		{
			// Tout est rangé contre les murs : au milieu, il n'y a que les combattants.
			FPt P, In;
			for (int Room = 0; Room <= BossRoom; ++Room)
			{
				const bool bBoss = Room == BossRoom;
				// Relais de foudre, au bord de l'eau s'il y en a dans la salle
				bool bWet = false;
				for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) if (M.Cells[i][j] == ECell::Eau) { const FPt C = Mid(i, j); bWet |= M.RoomAt(C.X, C.Y) == Room; }
				for (int t = 0, Got = 0; t < 1500 && Got < (bBoss && Pool > 0 ? 2 : 1); ++t)
				{
					P = Any(Room);
					if ((bWet && t < 1200 && WaterDist(P) > 420.f) || (Pool <= 0 && t < 1200 && M.WallGap(P.X, P.Y) > 480.f) || !Post(P, 45.f, 170.f)) continue;
					M.Metal.push_back(P); ++Got;
					M.Items.push_back({ "relais", P.X, P.Y, Zed(P), 0, 1.f, 1.f, 1.f, ETint::Blanc });
				}
				// Braseros, espacés
				int Fires = 0;
				auto Near = [&](FPt Q, float D) { for (const FPt& F : M.Fires) if (M.RoomAt(F.X, F.Y) == Room && Dist(F, Q) < D) return true; return false; };
				for (int t = 0; t < 400 && Fires < 4; ++t)
				{
					const int Side = R.I(Fond, Devant);
					const float T = R.F();
					const FPt W = OnWall(Room, Side, T, In);
					if (Near(W, t < 200 ? 1300.f : 700.f) || (t < 300 && Hides(W, 130.f)) || !Lean(Room, Side, T, 45.f, 110.f, P, In)) continue;
					M.Fires.push_back(P); ++Fires;
				}
				// Ce qui fait l'étage, une pièce par salle
				for (int t = 0; t < 100 && !bBoss; ++t)
				{
					const int Side = R.I(Fond, Droite);
					if (M.Kind == EKind::Crypte) { if (Twin(Room, Side, R.F(), 70.f, 58.f, 80.f, P, In)) { Put("tombe", P, 0, Deg(Angle(In)) + 90, 1.05f, ETint::Pierre); break; } }
					else if (M.Kind == EKind::Forge) { if (Lean(Room, Side, R.F(), 50.f, 100.f, P, In)) { Put("enclume", P, 0, R.R(120, 240), 1.15f); break; } }
					else break;
				}
				if (M.Kind == EKind::Sommet) for (int k = 0, Got = 0; k < 60 && Got < (bBoss ? 3 : 1); ++k) if (Lean(Room, R.I(Fond, Droite), R.F(), 95.f, 70.f, P, In)) { Put("tas_d_or", P, 0, R.R(150, 210), R.R(0.95f, 1.2f)); ++Got; }
			}
			// deux braseros gardent le grand escalier
			for (int s = -1; s <= 1; s += 2)
			{
				P = { M.Hx - GrandLen + 60, Center(StairRoom).Y + s * 600.f };
				M.Posts.push_back({ P.X, P.Y, 45.f, 110.f }); M.Fires.push_back(P);
				Put("statue", { P.X + 360, P.Y + s * 60.f }, 0, 180, 1.35f, ETint::Pierre);
			}
			Furniture();
		}

		void FBuilder::Furniture()
		{
			// Les meubles de chaque étage, un ou deux par salle, adossés au fond ou sur les côtés.
			struct FPiece { const char* Name; int Count; float Rad, Side, H, Depth, Scale; };
			const FPiece All[5][6] = {
				{ { "tuyau", 3, 50, 45, 150, 20, 1.15f }, { "barque", 1, 56, 72, 90, 0, 1.15f }, { "tonneaux", 2, 58, 32, 100, 10, 1.f } },
				{ { "cercueil", 3, 45, 30, 200, 15, 1.f }, { "statue", 2, 52, 0, 180, 0, 1.1f }, { "chandelier", 2, 38, 0, 110, 0, 1.05f } },
				{ { "four", 2, 62, 38, 200, 12, 1.2f }, { "wagonnet", 2, 58, 55, 100, 0, 1.1f }, { "ratelier", 2, 45, 48, 150, 15, 1.1f } },
				{ { "bibliotheque", 2, 42, 58, 210, 15, 1.05f }, { "horloge", 1, 45, 0, 200, 15, 1.05f }, { "table", 1, 62, 62, 90, 0, 1.15f }, { "fauteuil", 2, 52, 0, 110, 0, 1.1f }, { "statue", 1, 52, 0, 180, 0, 1.1f } },
				{ { "nid", 1, 108, 0, 60, 0, 1.1f }, { "baliste", 2, 66, 55, 90, 0, 1.15f }, { "cloche", 1, 78, 0, 100, 0, 1.1f }, { "ratelier", 1, 45, 48, 150, 15, 1.1f }, { "tonneaux", 1, 58, 32, 100, 10, 1.f } } };
			int Turn = R.I(0, Rooms);
			for (const FPiece& F : All[int(M.Kind)]) for (int n = 0; n < F.Count; ++n, ++Turn) for (int t = 0; t < 200; ++t)
			{
				// une salle après l'autre, pour que chacune ait sa part
				const int Room = (Turn + t / 40) % (Fights + 1), Side = R.I(Fond, Droite);
				const float T = R.F();
				FPt P, In;
				if (Hides(OnWall(Room, Side, T, In), 75.f + F.Rad + F.Side)) continue; // jamais devant un tableau ou une porte
				if (!(F.Side > 0 ? Twin(Room, Side, T, F.Side, F.Rad, F.H, P, In) : Lean(Room, Side, T, F.Rad, F.H, P, In))) continue;
				Put(F.Name, Add(P, In, -F.Depth), 0, Deg(Angle(In)), F.Scale);
				break;
			}
		}

		void FBuilder::FloorTiles()
		{
			// Pavés aux bords ronds, comme dans le menu principal : en cercles au sommet, en rangées ailleurs.
			// Dans les égouts, de grosses briques serrées, calées sur les canaux : on ne voit l'eau que dans les canaux.
			const char* Names[] = { "pave_1", "pave_2", "pave_3", "pave_4" };
			const char* Bricks[] = { "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_1", "dalle_3" };
			const bool bBrick = M.Kind == EKind::Egouts;
			for (int Room = 0; Room < Rooms; ++Room)
			{
				const float Z = M.RoomZ(Room);
				const bool bRound = M.Kind == EKind::Sommet || (bBrick && Room == BossRoom); // autour du bassin de la pieuvre
				const float Rank = bBrick && !bRound ? Cell : 70.f; // profondeur d'un rang
				auto Cut = [&](float X, float Y) { const int i = int(std::floor((X + Half) / Cell)), j = int(std::floor((Y + Half) / Cell)); return In(i, j) && Canal[i][j]; };
				auto Lay = [&](FPt P, float Yaw, float W, float D, float Up = 0)
				{
					if (bBrick)
					{
						constexpr float Gap = 3.f;
						// au bord d'un canal, une brique sur trois porte de la mousse, du côté de l'eau
						const bool bUp = Cut(P.X + Cell, P.Y), bDown = Cut(P.X - Cell, P.Y);
						if (!bRound && bUp != bDown && R.Chance(0.35f))
						{
							M.Items.push_back({ "dalle_2", P.X, P.Y, Z + Up, bUp ? 0.f : 180.f, (W - Gap) / 97.f, (D - Gap) / 97.f, 1.f, ETint::Pierre });
							return;
						}
						M.Items.push_back({ Bricks[R.I(0, 7)], P.X, P.Y, Z + Up + R.R(-3.f, 1.f), Yaw + (R.Chance(0.5f) ? 0.f : 180.f) + R.R(-0.7f, 0.7f), (W - Gap) / 97.f, (D - Gap) / 97.f, 1.f, R.Chance(0.2f) ? ETint::Sombre : ETint::Pierre });
						return;
					}
					M.Items.push_back({ Names[R.I(0, 3)], P.X, P.Y, Z + Up + R.R(-3.f, 1.f), Yaw + (R.Chance(0.5f) ? 0.f : 180.f) + R.R(-1.5f, 1.5f), W / 100.f, D / 70.f, 1.f, R.Chance(0.15f) ? ETint::Sombre : ETint::Pierre });
				};
				auto Wet = [&](FPt P)
				{
					if (M.OuterGap(P.X, P.Y) < -20 || M.RoomAt(P.X, P.Y) != Room) return true;
					for (const FPt& B : Basins) if (Dist(B, P) < 235.f) return true;
					if (Pool > 0 && Dist(P, M.Pool) < Pool + 60) return true;
					if (M.Kind == EKind::Forge && Room == BossRoom) // sous la roue de l'enclume et les bassins, pas de pavés
					{
						if (Dist(P, M.Anvil) < 395) return true;
						for (const FPt& V : M.Vats) if (Dist(P, V) < 170) return true;
					}
					for (const FRamp& Rp : M.Ramps)
					{
						// sous les marches, personne ne voit rien
						const FPt Q{ P.X - Rp.Foot.X, P.Y - Rp.Foot.Y };
						const float T = Q.X * Rp.Dir.X + Q.Y * Rp.Dir.Y, S = std::abs(-Q.X * Rp.Dir.Y + Q.Y * Rp.Dir.X);
						if (Rp.Z0 == Z && T > 60 && T < Rp.Len && S < Rp.Side - 20) return true;
					}
					// les rangs ronds s'arrêtent à la bordure droite des canaux
					if (bBrick) return Cut(P.X, P.Y) || (bRound && (Cut(P.X - 65, P.Y) || Cut(P.X + 65, P.Y)));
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
							float W = bBrick && !bRound ? R.R(112, 158) : R.R(84, 112);
							if (E - S - W < 60) W = E - S <= 125 ? E - S : (E - S) / 2;
							Lay(At(S + W / 2), Yaw(S + W / 2), W, Rank);
							S += W;
						}
						S = E + 1;
					}
				};
				const FPt C = Center(Room);
				const float Reach = std::hypot(M.Box[Room].X1 - C.X, M.Box[Room].Y1 - C.Y);
				if (bRound) for (float D = Rank / 2; D < Reach; D += Rank)
				{
					const float A0 = R.R(0, 2 * Pi);
					Row(2 * Pi * D, [&](float S) { return Add(C, Polar(A0 + S / D, 1), D); }, [&](float S) { return Deg(A0 + S / D); });
				}
				else if (bBrick)
				{
					const FRect& B = M.Box[Room];
					for (float X = B.X0 + Rank / 2; X < B.X1; X += Rank) Row(B.Y1 - B.Y0, [&](float S) { return FPt{ X, B.Y0 + S }; }, [](float) { return 0.f; });
				}
				else
				{
					const float Turn = R.R(-0.1f, 0.1f);
					const FPt U = Polar(Turn, 1), V{ -U.Y, U.X };
					for (float T = -Reach; T < Reach; T += Rank)
						Row(2 * Reach, [&](float S) { return Add(Add(C, U, T), V, S - Reach); }, [&](float) { return Deg(Turn); });
				}
				// Margelle du bassin de la pieuvre
				if (Pool > 0 && Room == BossRoom)
				{
					const int K = int(std::lround(2 * Pi * (Pool + 30) / 98));
					for (int k = 0; k < K; ++k) { const float A = k * 2 * Pi / K; const FPt D = Polar(A, Pool + 30); Lay({ M.Pool.X + D.X, M.Pool.Y + D.Y }, Deg(A), 98, Rank, 5); }
					// et celle de ses deux canaux
					for (int i = 1; i < N - 1; ++i) for (int j = 0; j < N; ++j) for (int s = -1; s <= 1; s += 2)
					{
						const FPt Q{ Mid(i, j).X + s * 75.f, Mid(i, j).Y };
						if (Canal[i][j] && !Canal[i + s][j] && M.RoomAt(Q.X, Q.Y) == BossRoom && Dist(Q, M.Pool) > Pool + 70) Lay(Q, 0, 100, 52, 3);
					}
				}
			}
			// Les planches des petits ponts : elles reposent sur les briques de chaque rive
			for (const FBridge& S : Spans)
			{
				const float Long = S.Wide * Cell + 60;
				const int K = int(std::lround(Long / 44));
				for (int k = 0; k < K; ++k)
				{
					const FPt P = Add(S.C, S.bAlongX ? FPt{ 1, 0 } : FPt{ 0, 1 }, Long * ((k + 0.5f) / K - 0.5f));
					M.Items.push_back({ "planche", P.X + R.R(-5, 5) * !S.bAlongX, P.Y + R.R(-5, 5) * S.bAlongX, Zed(P) + R.R(4.f, 7.f), (S.bAlongX ? 0.f : 90.f) + R.R(-1.6f, 1.6f), R.R(1.22f, 1.34f), Long / K / 51, 1.f, ETint::Blanc });
				}
			}
			Stones();
		}

		void FBuilder::Stones()
		{
			// Ce qui porte : les cases de chaque salle, réunies en grands rectangles
			for (int Room = 0; Room < Rooms; ++Room)
			{
				auto Here = [&](int i, int j) { const FPt C = Mid(i, j); return M.RoomAt(C.X, C.Y) == Room; };
				for (FRect F : Merge([&](int i, int j) { return Get(i, j) == ECell::Sol && Here(i, j); })) { F.Z = M.RoomZ(Room); M.Ground.push_back(F); }
				for (FRect F : Merge([&](int i, int j) { return Get(i, j) == ECell::Eau && Here(i, j); })) { F.Z = M.RoomZ(Room); M.Water.push_back(F); }
				for (FRect F : Merge([&](int i, int j) { return Get(i, j) == ECell::Pont && Here(i, j); })) { F.Z = M.RoomZ(Room); M.Bridges.push_back(F); }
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
			if (M.Kind == EKind::Galerie) Put("tapis", { M.Hx - GrandLen - 260, M.Stairs.Y }, 3, 90, 1.25f);
			// Tas de crânes : la cinématique d'ouverture filme les trois premiers, dans la salle où l'on se réveille
			for (int k = 0; k < 3; ++k)
			{
				if (!Spot(0, 190.f, 85.f, P)) continue;
				M.Piles.push_back(P); Keep.push_back({ P, 90.f });
				// les visages vers le milieu de la salle, d'où l'intro les filme, sans trop tourner le dos à la caméra du jeu (180)
				const FPt Mid0 = Center(0);
				const float Turn = std::remainder(Deg(std::atan2(Mid0.Y - P.Y, Mid0.X - P.X)) - 180, 360.f);
				Put("tas_de_cranes", P, 0, 180 + std::clamp(Turn, -100.f, 100.f) + R.R(-12, 12), 1.05f);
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
				const int Shrooms[] = { 5, 1, 0, 0, 0 };
				for (int n = 0; n < Shrooms[int(M.Kind)]; ++n) if (Spot(Room, 90.f, 25.f, P)) Put("champignons", P, 0, R.R(0, 360), R.R(0.9f, 1.8f));
				if (M.Kind == EKind::Crypte || M.Kind == EKind::Galerie) for (int n = 0; n < 2; ++n) if (Spot(Room, 90.f, 25.f, P)) Put("bougies", P, 0, R.R(0, 360), 1.5f);
				if (Spot(Room, 80.f, 40.f, P)) Put("pot", P, 0, R.R(0, 360), R.R(0.8f, 1.2f));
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
					if (Pool > 0 && Room == BossRoom && Get(i, j) == ECell::Eau && !Canal[i][j] && M.Free(P.X, P.Y, 100.f)) Wet.push_back(P);
				}
				Spread(Land, M.Spawns, 8);
				Spread(Wet, M.WaterSpawns, 6);
			}
		}

		/** Ce qui rend l'étage vivant : objets à briser, cages, étrons. Tirage à part : le reste de la map ne change pas. */
		void FBuilder::Alive(unsigned Seed)
		{
			using namespace ArcCasse;
			FRng Q(Seed + 77u);
			auto Clear = [&](FPt P, float Rad)
			{
				if (Kept(P, Rad) || !Dry(P, Rad + 12) || !M.Free(P.X, P.Y, Rad + 2) || Hides(P, Rad + 45)) return false;
				for (const FItem& I : M.Items)
				{
					// le pavage et les grands murs ne gênent pas
					const char* Flat[] = { "pave", "dalle", "planche", "marche", "mur", "tapis", "herbe", "mousse", "nuage", "ecume" };
					bool bFlat = false;
					for (const char* F : Flat) bFlat |= std::strncmp(I.Name, F, std::strlen(F)) == 0;
					if (!bFlat && I.Z < Zed(P) + 60 && Dist({ I.X, I.Y }, P) < Rad + 38) return false;
				}
				for (const FBreak& B : M.Breaks) if (Dist({ B.X, B.Y }, P) < Of(B.Kind).R + Rad + 6) return false;
				return true;
			};
			const ArcCasse::EKind Two[5][2] = { { Caisse, Tonneau }, { Urne, Vase }, { Caisse, Tonneau }, { Vase, Vase }, { Caisse, Vase } };
			for (int Room = 0; Room < Fights; ++Room)
			{
				// deux ou trois petits groupes le long des murs, chacun d'un côté différent si possible
				const size_t First = M.Breaks.size();
				int Last = -1;
				for (int t = 0; t < 400 && M.Breaks.size() < First + 5; ++t)
				{
					const int Side = Q.I(Fond, Droite), Left = int(First + 5 - M.Breaks.size()), Want = std::min(Left, t < 250 ? (Left == 4 ? 2 : Q.I(2, 3)) : 1);
					if (Side == Last && t < 200) continue;
					FPt In;
					const FPt W = OnWall(Room, Side, Q.F(), In), Along{ -In.Y, In.X };
					std::vector<FBreak> New;
					for (int k = 0; k < Want; ++k)
					{
						const int Kind = Two[int(M.Kind)][Q.Chance(0.4f)];
						const float Rad = Of(Kind).R;
						const FPt P = Add(Add(W, Along, (k - (Want - 1) * 0.5f) * 124.f), In, Rad + 12 + Q.R(0, 14));
						if (M.RoomAt(P.X, P.Y) != Room || !Clear(P, Rad)) break;
						// jamais là où un monstre apparaît
						bool bSpawn = false;
						for (const FPt& S : M.Spawns) bSpawn |= Dist(S, P) < Rad + 120;
						if (bSpawn) break;
						New.push_back({ P.X, P.Y, Zed(P), 180 + Q.R(-28, 28), Kind }); // tournés vers la caméra
					}
					if (int(New.size()) < Want) continue;
					M.Breaks.insert(M.Breaks.end(), New.begin(), New.end());
					Last = Side;
				}
			}
			// Cages : contre le mur du fond, au-dessus des têtes. Derrière elles, il n'y a que le mur.
			const int Cages[5] = { 1, 3, 1, 0, 0 };
			for (int Room = 0; Room < Fights; ++Room) for (int n = 0, t = 0; n < Cages[int(M.Kind)] && t < 200; ++t)
			{
				FPt In;
				const FPt W = OnWall(Room, Fond, Q.R(0.08f, 0.92f), In), P = Add(W, In, 92);
				if (M.OuterGap(P.X, P.Y) < 80 || Hides(W, 200)) continue;
				bool bNear = false;
				for (const FGate& G : M.Gates) bNear |= Dist(G.P, P) < 330; // la porte reste bien visible
				for (const FHang& H : M.Hangs) bNear |= Dist({ H.X, H.Y }, P) < 420;
				for (const FItem& I : M.Items) bNear |= I.SZ > 0 && std::strncmp(I.Name, "mur", 3) != 0 && std::strncmp(I.Name, "pave", 4) != 0 && std::strncmp(I.Name, "dalle", 5) != 0 && Dist({ I.X, I.Y }, P) < 130;
				for (const FPost& O : M.Posts) bNear |= Dist({ O.X, O.Y }, P) < O.R + 110; // ni au-dessus d'un brasero, ni devant un meuble haut
				if (bNear) continue;
				const float S = Q.R(1.35f, 1.55f), Low = 190.f + 70.f * Q.F();
				M.Hangs.push_back({ P.X, P.Y, Zed(P) + Low + (CageTall + CageH) * S, 180 + Q.R(-35, 35), S, 1 + (n + Room) % 2 });
				++n;
			}
			// Étage 2 : des étrons un peu partout, surtout au pied des murs, et des mouches sur certains
			if (M.Kind != EKind::Crypte) return;
			for (int Room = 0; Room <= BossRoom; ++Room) for (int n = 0, t = 0; n < 7 && t < 500; ++t)
			{
				const FRect& B = M.Box[Room];
				const float X = Q.R(B.X0, B.X1);
				const FPt P{ X, Q.R(B.Y0, B.Y1) };
				if (M.WallGap(P.X, P.Y) > (n < 5 ? 260.f : 520.f) || !Clear(P, 24.f)) continue;
				const char* Names[] = { "etron_1", "etron_2", "etron_3" };
				Put(Names[n % 3], P, 0, Q.R(0, 360), Q.R(1.f, 1.45f));
				if (n % 3 == 0) M.Flies.push_back(P);
				++n;
			}
		}

		bool FBuilder::Valid() const
		{
			int Land[Rooms] = {}, Relay[Rooms] = {}, Fire[Rooms] = {}, Pile = 0;
			for (const FPt& P : M.Spawns) ++Land[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Metal) ++Relay[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Fires) ++Fire[M.RoomAt(P.X, P.Y)];
			for (const FPt& P : M.Piles) Pile += M.RoomAt(P.X, P.Y) == 0;
			for (int k = 0; k <= BossRoom; ++k) if (Land[k] < 5 || !Relay[k] || Fire[k] < 3) return false; // chaque salle a de quoi faire des combos
			if (Pile < 3 || (Pool > 0 && M.WaterSpawns.size() < 4)) return false;
			for (int k = 0; k < Rooms; ++k)
			{
				const FPt E = M.Enter[k], L = M.Prize[k];
				if (k <= BossRoom && (!M.Free(M.Gates[k].Front.X, M.Gates[k].Front.Y, 160.f) || !Dry(M.Gates[k].Front, 160.f))) return false;
				if (M.RoomAt(E.X, E.Y) != k || M.RoomAt(L.X, L.Y) != k || !M.Free(E.X, E.Y, 190.f) || !Dry(E, 150.f) || !M.Free(L.X, L.Y, 120.f) || !Dry(L, 100.f)) return false;
			}
			if (!M.Free(M.Chest.X, M.Chest.Y, 120.f) || !Dry(M.Chest, 100.f) || !M.Free(M.Stairs.X, M.Stairs.Y, 300.f)) return false;
			if (Pool <= 0 && !M.Free(M.Boss.X, M.Boss.Y, 200.f)) return false;
			for (const FPt& P : M.Oil) if (!M.Free(P.X, P.Y, 100.f)) return false;
			return true;
		}

		bool FBuilder::Linked() const
		{
			// Dans une salle, tout ce qui tient quelque part doit pouvoir rejoindre tout le reste, du gobelin à l'ogre
			auto Whole = [&](int K, float Rad)
			{
				const float S = 2 * Half / K;
				std::vector<unsigned char> F(K * K);
				int Total = 0, Seen = 0;
				for (int a = 0; a < K * K; ++a)
				{
					F[a] = M.Free((a / K + 0.5f) * S - Half, (a % K + 0.5f) * S - Half, Rad);
					Total += F[a];
				}
				for (const FPt& From : M.Enter)
				{
					const int Start = int((From.X + Half) / S) * K + int((From.Y + Half) / S);
					if (!F[Start]) return false;
					std::vector<int> Q{ Start }; F[Start] = 0;
					while (!Q.empty())
					{
						const int a = Q.back(); Q.pop_back(); ++Seen;
						for (int d : { -K, K, -1, 1 }) { const int b = a + d; if (b >= 0 && b < K * K && F[b]) { F[b] = 0; Q.push_back(b); } }
					}
				}
				return Seen == Total;
			};
			// d'abord la grille des chemins (un pas d'un mètre), puis le détail
			return Whole(N, NavR) && Whole(N * 4, 75.f) && Whole(N * 4, 45.f) && Whole(N * 4, 30.f);
		}
	}

	int FMap::RoomAt(float X, float Y) const
	{
		if (Kind == EKind::Train || Kind == EKind::Ouest || Kind == EKind::Entremonde) return 0;
		if (Kind == EKind::Village) return ArcVillage::RoomAt(*this, X, Y);
		if (X < Box[0].X0) return Y < Box[0].Y1 ? 1 : 2;
		if (X < Box[0].X1) return Y < Box[0].Y1 ? 0 : 3;
		return Y < Box[BossRoom].Y0 ? StairRoom : BossRoom;
	}

	std::vector<FPt> FMap::Outline(int Room) const
	{
		std::vector<FPt> Out;
		const FRect& B = Box[Room];
		for (float X : { B.X0, B.X1 }) for (float Y : { B.Y0, B.Y1 })
		{
			if (OuterGap(X, Y) > -1) { Out.push_back({ X, Y }); continue; }
			// coin coupé de la tour
			Out.push_back({ X - std::copysign(Cut, X), Y });
			Out.push_back({ X, Y - std::copysign(Cut, Y) });
		}
		return Out;
	}

	std::vector<FSpot> FMap::Shown(int Room, float High) const
	{
		std::vector<FSpot> Out;
		const float Z = Kind == EKind::Village ? 0.f : RoomZ(Room);
		for (const FPt& P : Outline(Room))
		{
			Out.push_back({ P.X, P.Y, Z });
			if (P.X > Box[Room].X1 - 1) Out.push_back({ P.X, P.Y, Z + High });
		}
		if (Kind == EKind::Galerie && Room == BossRoom) Out.push_back({ Balcony.X, Balcony.Y, Balcony.Z + 220 });
		if (Room == StairRoom && Kind != EKind::Village && Kind != EKind::Entremonde) for (int s = -1; s <= 1; s += 2) Out.push_back({ Exit.X + ExitX, Exit.Y + s * ExitY, Z + GrandRise + 300 });
		return Out;
	}

	bool FMap::Aboard(float X, float Y) const
	{
		return (std::abs(X) <= Hx && std::abs(Y) <= Hy) || (bQuay && X >= Hx && X <= Hx + ArcTrain::QuayDeep && std::abs(Y - QuayY) <= ArcTrain::QuayHalf);
	}

	bool FMap::Solid(float X, float Y, float Z) const
	{
		if (Z < FloorAt(X, Y, -1e9f)) return true;
		for (const FRect& D : Decks) if (X > D.X0 && X < D.X1 && Y > D.Y0 && Y < D.Y1 && Z < D.Z && Z > D.Z - ArcTrain::DeckThick) return true;
		return false;
	}

	float FMap::FloorAt(float X, float Y, float Z) const
	{
		if (Kind == EKind::Train)
		{
			if (X > Hx) return 0.f; // le quai
			float Best = LevelAt(X, Y);
			for (const FRamp& P : Ramps)
			{
				const float T = (Y - P.Foot.Y) * P.Dir.Y;
				if (T > 0 && T < P.Len + P.Flat && std::abs(X - P.Foot.X) < P.Side) Best = std::max(Best, P.Z0 + (P.Z1 - P.Z0) * std::min(1.f, T / P.Len));
			}
			for (const FRect& D : Decks) if (D.Z <= Z + 60.f && X > D.X0 && X < D.X1 + 1 && Y > D.Y0 && Y < D.Y1) Best = std::max(Best, D.Z);
			return Best;
		}
		if (Kind == EKind::Ouest)
		{
			for (const FPassage& P : Passages) if (P.bOpen && P.Kind == EPassage::Pont && SegDist({ X, Y }, P.A, P.B) < P.Half)
			{
				// le tablier va d'une rive à l'autre, qui n'ont pas la même hauteur (AArcOuvrage)
				const float Dx = P.B.X - P.A.X, Dy = P.B.Y - P.A.Y, T = std::min(1.f, std::max(0.f, ((X - P.A.X) * Dx + (Y - P.A.Y) * Dy) / (Dx * Dx + Dy * Dy))), A = ReliefAt(P.A.X, P.A.Y);
				return A + (ReliefAt(P.B.X, P.B.Y) - A) * T;
			}
			return ReliefAt(X, Y);
		}
		for (const FRamp& P : Ramps)
		{
			const float Dx = X - P.Foot.X, Dy = Y - P.Foot.Y, T = Dx * P.Dir.X + Dy * P.Dir.Y;
			if (T > 0 && T < P.Len + (P.Flat > 0 ? P.Flat : WallT + 1) && std::abs(Dy * P.Dir.X - Dx * P.Dir.Y) < P.Side) return P.Z0 + (P.Z1 - P.Z0) * std::min(1.f, T / P.Len);
		}
		return LevelAt(X, Y);
	}

	float FMap::ReliefAt(float X, float Y) const
	{
		if (ReliefN < 2) return 0.f;
		const float U = std::min(ReliefN - 1.001f, std::max(0.f, (X - ReliefFrom) / ReliefStep)), V = std::min(ReliefN - 1.001f, std::max(0.f, (Y - ReliefFrom) / ReliefStep));
		const int i = int(U), j = int(V);
		const float A = U - i, B = V - j, *H = &Relief[size_t(i) * ReliefN + j];
		// deux triangles par case, coupée de (0, 0) à (1, 1)
		return A > B ? H[0] + (H[ReliefN] - H[0]) * A + (H[ReliefN + 1] - H[ReliefN]) * B : H[0] + (H[1] - H[0]) * B + (H[ReliefN + 1] - H[1]) * A;
	}

	float FMap::LevelAt(float X, float Y) const
	{
		if (Kind == EKind::Train) for (const FRect& R : Ground) if (Y < R.Y1) return R.Z; // d'arrière en avant : plancher, toit, plancher, toit
		if (Kind == EKind::Village || Kind == EKind::Entremonde) return 0.f;
		if (Kind == EKind::Ouest) return FloorAt(X, Y, 0.f); // l'eau et le feu suivent les bosses
		return Kind == EKind::Train ? Ground.back().Z : RoomZ(RoomAt(X, Y));
	}

	int FMap::CellarAt(float X, float Y) const
	{
		for (size_t k = 0; k < Cellars.size(); ++k) if (ArcOuest::Gap(Houses[size_t(Cellars[k].House)], X, Y) <= 0.f) return int(k);
		return -1;
	}

	FPt FMap::Surface(float X, float Y) const
	{
		const int K = CellarAt(X, Y);
		if (K < 0) return { X, Y };
		const FPt A = Houses[size_t(Cellars[size_t(K)].Top)].Door, B = Houses[size_t(Cellars[size_t(K)].House)].Door;
		return { X - B.X + A.X, Y - B.Y + A.Y };
	}

	ECell FMap::At(float X, float Y) const
	{
		if (Kind == EKind::Train) return Aboard(X, Y) ? ECell::Sol : ECell::Vide;
		if (OuterGap(X, Y) < 0) return ECell::Vide;
		if (Kind == EKind::Ouest)
		{
			for (const FRect& R : Ground) if (X >= R.X0 && X <= R.X1 && Y >= R.Y0 && Y <= R.Y1) return ECell::Sol;
			return CellarAt(X, Y) >= 0 ? ECell::Sol : ECell::Vide;
		}
		const int i = int(std::floor((X + Half) / Cell)), j = int(std::floor((Y + Half) / Cell));
		return In(i, j) ? Cells[i][j] : ECell::Vide;
	}

	float FMap::OuterGap(float X, float Y) const
	{
		X = std::abs(X); Y = std::abs(Y);
		if (Kind == EKind::Train) return std::min(Hx - X, Hy - Y);
		return std::min({ Hx - X, Hy - Y, (Hx + Hy - Cut - X - Y) * 0.70711f });
	}

	float FMap::WallGap(float X, float Y) const
	{
		float Best = OuterGap(X, Y);
		if (Kind == EKind::Ouest)
		{
			if (!ArcOuest::Within(*this, X, Y) && CellarAt(X, Y) < 0) return std::min(-1.f, -ArcOuest::Out(*this, X, Y));
			// au-delà de ArcOuest::Reach, peu importe le nombre exact : on est loin de tout mur
			for (short K : Near[ArcOuest::Bucket(X, Y)].Walls) if (Inner[K].Passage < 0 || !Passages[Inner[K].Passage].bOpen) Best = std::min(Best, SegDist({ X, Y }, Inner[K].A, Inner[K].B) - Inner[K].T);
			return Best;
		}
		for (const FWall& W : Inner) Best = std::min(Best, SegDist({ X, Y }, W.A, W.B) - W.T);
		return Best;
	}

	bool FMap::Free(float X, float Y, float R, float Z) const
	{
		if (Kind == EKind::Train)
		{
			if (!Aboard(X, Y)) return false;
			const float F = FloorAt(X, Y, Z);
			for (const FPost& P : Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + R && std::abs(FloorAt(P.X, P.Y, 0) - F) < 150.f) return false;
			// une rampe se prend par le bout, jamais par le flanc
			for (const FRamp& P : Ramps)
			{
				const float T = (Y - P.Foot.Y) * P.Dir.Y;
				if (T > 12.f && T < P.Len && F < P.Z1 + 1 && std::abs(std::abs(X - P.Foot.X) - P.Side) < R) return false;
			}
			// tout autour du corps, du sol à peu près à la même hauteur : ni le vide, ni la paroi d'un wagon plus haut
			for (int a = 0; a < 8; ++a)
			{
				const float Dx = R * std::cos(a * 0.785398f), Dy = R * std::sin(a * 0.785398f);
				if (!Aboard(X + Dx, Y + Dy) || std::abs(FloorAt(X + Dx, Y + Dy, F) - F) > 0.92f * R + 6.f) return false;
			}
			return true;
		}
		if (OuterGap(X, Y) < R) return false;
		if ((Kind == EKind::Village || Kind == EKind::Ouest) && At(X, Y) == ECell::Vide) return false; // entre les bâtiments, il n'y a rien où marcher
		if (Kind == EKind::Ouest)
		{
			for (const FWall& G : Gulfs) if (SegDist({ X, Y }, G.A, G.B) < G.T && FloorAt(X, Y, 0.f) == ReliefAt(X, Y)) return false; // au-dessus du vide, sans pont
			for (short K : Near[ArcOuest::Bucket(X, Y)].Posts) if (std::hypot(Posts[K].X - X, Posts[K].Y - Y) < Posts[K].R + R) return false;
			return WallGap(X, Y) >= R;
		}
		for (const FPost& P : Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + R) return false;
		return WallGap(X, Y) >= R;
	}

	bool FMap::Holds(int Room, float X, float Y, float R) const
	{
		return Walkable(X, Y) && RoomAt(X, Y) == Room && RoomAt(X - R, Y) == Room && RoomAt(X + R, Y) == Room && RoomAt(X, Y - R) == Room && RoomAt(X, Y + R) == Room;
	}

	FPt FMap::Safe(FPt P, float R) const
	{
		if (Kind == EKind::Train)
		{
			P.Z = FloorAt(P.X, P.Y, P.Z);
			if (Free(P.X, P.Y, R, P.Z)) return P;
			FPt Best = Hero; float BestD = 1e18f;
			const float Y0 = std::min(Hy, std::max(-Hy, P.Y));
			for (float X = -Hx + 20; X < Hx + (bQuay ? ArcTrain::QuayDeep : 0.f); X += 40) for (float Y = std::max(-Hy, Y0 - 1000) + 20; Y < std::min(Hy, Y0 + 1000); Y += 40) for (float Z : { 0.f, 1e4f })
			{
				const float F = FloorAt(X, Y, Z), D = (X - P.X) * (X - P.X) + (Y - P.Y) * (Y - P.Y) + 2.f * (F - P.Z) * (F - P.Z);
				if (D < BestD && Free(X, Y, R, F)) { BestD = D; Best = { X, Y, F }; }
			}
			return Best;
		}
		if (Free(P.X, P.Y, R) && (Only < 0 || RoomAt(P.X, P.Y) == Only)) return P;
		FPt Best = Only >= 0 ? Enter[Only] : Hero; float BestD = 1e18f;
		if (Kind == EKind::Ouest)
		{
			// de plus en plus loin : presque toujours, c'est tout près
			P.X = std::min(Hx, std::max(-Hx, P.X)); P.Y = std::min(Hy, std::max(-Hy, P.Y));
			for (float Far : { 600.f, 2400.f, 4 * Hx })
			{
				for (float X = std::max(-Hx, P.X - Far); X <= std::min(Hx, P.X + Far); X += 50) for (float Y = std::max(-Hy, P.Y - Far); Y <= std::min(Hy, P.Y + Far); Y += 50)
				{
					const float D = (X - P.X) * (X - P.X) + (Y - P.Y) * (Y - P.Y);
					if (D < BestD && Free(X, Y, R)) { BestD = D; Best = { X, Y }; }
				}
				if (BestD <= Far * Far) break;
			}
			return Best;
		}
		for (float X = -Half + 25; X < Half; X += 50) for (float Y = -Half + 25; Y < Half; Y += 50)
		{
			const float D = (X - P.X) * (X - P.X) + (Y - P.Y) * (Y - P.Y);
			if (D < BestD && Free(X, Y, R) && (Only < 0 || RoomAt(X, Y) == Only)) { BestD = D; Best = { X, Y }; }
		}
		return Best;
	}

	bool FMap::LineFree(FPt A, FPt B, float R) const
	{
		const int K = std::max(1, int(std::ceil(std::hypot(B.X - A.X, B.Y - A.Y) / 30.f)));
		if (Kind == EKind::Train)
		{
			float Z = FloorAt(A.X, A.Y, A.Z);
			const int L = 2 * K; // tous les 15 cm : sinon on saute le flanc d'une rampe
			for (int k = 1; k <= L; ++k)
			{
				const float T = float(k) / L, X = A.X + (B.X - A.X) * T, Y = A.Y + (B.Y - A.Y) * T, F = FloorAt(X, Y, Z);
				if (std::abs(F - Z) > 22.f || !Free(X, Y, R, F)) return false;
				Z = F;
			}
			return std::abs(FloorAt(B.X, B.Y, B.Z) - Z) < 60.f;
		}
		for (int k = 1; k <= K; ++k)
		{
			const float T = float(k) / K;
			if (!Free(A.X + (B.X - A.X) * T, A.Y + (B.Y - A.Y) * T, R)) return false;
		}
		return true;
	}

	/** L'attaque du train : rien au hasard, le plan est toujours le même. */
	static void PlanTrain(FMap& M)
	{
		using namespace ArcTrain;
		M.Kind = EKind::Train;
		M.Hx = HalfWide; M.Hy = HalfLong;
		for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) M.Cells[i][j] = ECell::Vide; // At n'en a pas besoin ici : le train dépasse la grille
		const FRect All{ -HalfWide, HalfWide, -HalfLong, HalfLong, 0 };
		for (FRect& B : M.Box) B = All;
		for (int k = 0; k < Cars; ++k)
		{
			// entre deux wagons, le plus bas va jusqu'au pied du plus haut
			const float Y0 = k ? M.Ground.back().Y1 : -HalfLong;
			const float Y1 = k + 1 == Cars ? HalfLong : Train[k + 1].Top > Train[k].Top ? Train[k + 1].Rear : Train[k].Front();
			M.Ground.push_back({ -HalfWide, HalfWide, Y0, Y1, Train[k].Top });
			if (!Train[k].bDeck) continue;
			// l'étage d'une galerie ; il rejoint le haut wagon voisin par-dessus le vide
			const bool bBack = k > 0 && Train[k - 1].High(), bAhead = k + 1 < Cars && Train[k + 1].bDeck;
			M.Decks.push_back({ DeckX, HalfWide, bBack && !Train[k - 1].bDeck ? Train[k - 1].Front() : Train[k].Rear, bAhead ? Train[k + 1].Rear + 1 : Train[k].Front(), RoofZ });
		}
		for (const FRise& R : Rises) M.Ramps.push_back({ { R.X, R.Foot() }, { 0, R.Dir }, R.Long, RampHalf, R.Z0, R.Z1, 2.f });
		// le vide autour : une barrière qui n'arrête que les personnages
		M.Rim.push_back({ { -HalfWide - WallT, 0 }, 0, 60, 2 * HalfLong + 4 * WallT, 0, 0, false }); // du côté du fond, elle s'ouvre en gare : ArcArena la pose par morceaux
		for (int s = -1; s <= 1; s += 2)
		{
			M.Rim.push_back({ { 0, s * (HalfLong + WallT) }, 90, 60, 2 * HalfWide, 0, 0, false }); // sans déborder sur le quai
		}
		M.Posts.push_back({ VaultX, VaultY, VaultR, 100 }); // le coffre-fort : on tire par-dessus
		M.Posts.push_back({ -400, Rear(1) + 90, 60, 100 }); // une caisse de dynamite à la queue du train
		M.Posts.push_back({ LeverX, LeverY, 40, 90 });      // le levier du poste de conduite

		const FPt In{ 0, Rear(1) + 420 }, Loot{ -60, VaultY + 260 };
		for (FPt& P : M.Enter) P = In;
		for (FPt& P : M.Prize) P = Loot;
		for (FGate& G : M.Gates) { G.P = { HalfWide, Loot.Y }; G.Yaw = 180; G.Z = 0; G.Front = Loot; }
		M.Hero = In;
		M.Loot = M.Chest = M.Stairs = M.Exit = M.Boss = M.Pool = Loot;
		// deux arrivées par wagon, et une à l'étage de chaque galerie : le mode de jeu choisit parmi celles qui sont près du groupe
		for (const FCar& C : Train)
		{
			for (float K : { 0.32f, 0.72f }) M.Spawns.push_back({ -80, C.Rear + C.Long * K, C.Top });
			if (C.bDeck) M.Spawns.push_back({ 230, C.Rear + C.Long * 0.5f, RoofZ });
		}
		for (FPt& P : M.Spawns) P = M.Safe(P, 80.f);
	}

	/** L'entremonde : un plateau à huit côtés, sans rien dessus. Tout ce qui se voit est posé par ArcEntremonde.cpp. */
	static void PlanEntremonde(FMap& M)
	{
		constexpr float R = ArcEntremonde::IslandR;
		M.Kind = EKind::Entremonde;
		M.Hx = M.Hy = R;
		M.Cut = R * 0.585786f; // huit côtés égaux
		for (int i = 0; i < N; ++i) for (int j = 0; j < N; ++j) M.Cells[i][j] = M.OuterGap((i + 0.5f) * Cell - Half, (j + 0.5f) * Cell - Half) > 0 ? ECell::Sol : ECell::Vide;
		for (FRect& B : M.Box) B = { -R, R, -R, R };
		M.Ground.push_back({ -R - 80, R + 80, -R - 80, R + 80 });
		for (int k = 0; k < 8; ++k)
		{
			const float A = k * 0.785398f;
			M.Rim.push_back({ { std::cos(A) * (R + 42), std::sin(A) * (R + 42) }, k * 45.f, 60.f, R * 0.828427f + 120, 0, 0, false });
		}
		for (FGate& G : M.Gates) G = { { 0, 0 }, 180, 0, { 0, 0 } };
	}

	void Generate(FMap& Out, unsigned Seed, int Floor)
	{
		if (KindOf(Floor) == EKind::Entremonde)
		{
			Out = FMap();
			PlanEntremonde(Out);
			return;
		}
		if (KindOf(Floor) == EKind::Train)
		{
			Out = FMap();
			PlanTrain(Out);
			return;
		}
		if (KindOf(Floor) == EKind::Village)
		{
			ArcVillage::Plan(Out, Seed);
			return;
		}
		if (KindOf(Floor) == EKind::Ouest)
		{
			Out = FMap();
			ArcOuest::Plan(Out);
			return;
		}
		// On retire au sort jusqu'à une map qui passe toutes les règles : jamais une map douteuse en jeu.
		for (unsigned Try = 0;; ++Try)
		{
			Out = FMap();
			Out.Kind = KindOf(Floor);
			FBuilder B(Out, Seed * 7919u + unsigned(Floor) * 104729u + Try * 31u);
			B.Plan();
			if (B.bLost) continue;
			B.Places();
			B.Enclosure();
			B.Obstacles();
			if (!B.Linked()) continue; // avant le pavage, qui prend le plus de temps
			B.FloorTiles();
			B.Dressing();
			B.Spawning();
			if (!B.Valid()) continue;
			B.Alive(Seed * 7919u + unsigned(Floor) * 104729u);
			// au premier étage, l'intro doit pouvoir filmer les trois premiers tas de face, sans rien devant
			bool bFilm = true;
			if (Floor > 1) return;
			for (int k = 0; k < 3 && bFilm; ++k) bFilm = ArcIntroCore::Around(Out, Out.Piles[k], ArcIntroCore::Turns[k]).bClear;
			if (bFilm) return;
		}
	}

	// --------------------------------------------------------------------------------------------
	// Chemins
	// --------------------------------------------------------------------------------------------

	FPt FNav::Place(int I) const
	{
		const int K = I % (Nx * Ny);
		FPt P{ X0 + (K / Ny + 0.5f) * Step, Y0 + (K % Ny + 0.5f) * Step };
		if (M && M->Kind == EKind::Train) P.Z = M->FloorAt(P.X, P.Y, I < Nx * Ny ? 0.f : 1e4f);
		return P;
	}

	void FNav::Build(const FMap& Map)
	{
		M = &Map;
		const bool bTrain = Map.Kind == EKind::Train;
		Nx = Ny = N; Nl = 1; Step = Cell; X0 = Map.MidX - Half; Y0 = Map.MidY - Half;
		if (bTrain)
		{
			Step = 80.f; Nl = 2;
			X0 = -Map.Hx; Y0 = -Map.Hy;
			Nx = int(2 * Map.Hx / Step); Ny = int(2 * Map.Hy / Step);
		}
		Open.assign(Num(), 0);
		Spots.resize(Num());
		for (int a = 0; a < Num(); ++a) Spots[a] = Place(a);
		Links.assign(bTrain ? Num() : 0, 0);
		for (int a = 0; a < Num(); ++a)
		{
			const FPt P = Center(a);
			Open[a] = Map.Free(P.X, P.Y, bTrain ? TrainNavR : Map.Kind == EKind::Ouest ? OuestNavR : NavR, P.Z) && (a < Nx * Ny || P.Z > Map.FloorAt(P.X, P.Y, 0.f) + 1.f); // l'étage du dessus n'a de cases que là où il existe
		}
		if (Map.Kind == EKind::Ouest)
		{
			// derrière un meuble ou entre deux caisses, quelques cases d'où l'on ne sort pas : personne ne doit les viser
			std::vector<char> Seen(size_t(Num()), 0);
			for (int a = 0; a < Num(); ++a)
			{
				if (!Open[a] || Seen[a]) continue;
				std::vector<int> Group{ a };
				Seen[a] = 1;
				bool bEdge = false;
				for (size_t k = 0; k < Group.size(); ++k)
				{
					const int i = Group[k] / Ny, j = Group[k] % Ny;
					bEdge |= i == 0 || j == 0 || i == Nx - 1 || j == Ny - 1;
					for (const FPt D : { FPt{ -1, 0 }, FPt{ 1, 0 }, FPt{ 0, -1 }, FPt{ 0, 1 } })
					{
						const int x = i + int(D.X), y = j + int(D.Y), b = x * Ny + y;
						if (x >= 0 && y >= 0 && x < Nx && y < Ny && Open[b] && !Seen[b]) { Seen[b] = 1; Group.push_back(b); }
					}
				}
				if (!bEdge && Group.size() < 12) for (int b : Group) Open[b] = 0;
			}
		}
		if (bTrain) for (int l = 0; l < 2; ++l) for (int i = 0; i < Nx; ++i) for (int j = 0; j < Ny; ++j)
		{
			const int F = l * Nx * Ny + i * Ny + j;
			if (Open[F]) for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) for (int t = 0; t < 2; ++t)
			{
				const int x = i + a, y = j + b, T = t * Nx * Ny + x * Ny + y;
				if ((a || b) && x >= 0 && y >= 0 && x < Nx && y < Ny && Open[T] && Map.LineFree(Center(F), Center(T), TrainNavR)) Links[F] |= 1u << (((a + 1) * 3 + b + 1) * 2 + t);
			}
		}
		for (FField& F : Cache) F = FField();
		Clock = 0;
	}

	bool FNav::Joined(int From, int To, int A, int B) const
	{
		// From est la case d'où l'on vient dans le calcul, donc celle où l'on ira : les liens valent dans les deux sens
		return Links.empty() || (Links[From] >> (((A + 1) * 3 + B + 1) * 2 + (To >= Nx * Ny ? 1 : 0)) & 1u);
	}

	int FNav::Nearest(FPt P) const
	{
		int Best = -1; float BestD = 1e18f;
		for (int a = 0; a < Num(); ++a)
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
		Old->Goal = Goal; Old->Used = ++Clock; Old->Next.assign(Num(), -1);
		std::vector<float> D(Num(), 1e9f);
		using QE = std::pair<float, int>;
		std::priority_queue<QE, std::vector<QE>, std::greater<QE>> Q;
		D[Goal] = 0; Old->Next[Goal] = short(Goal); Q.push({ 0.f, Goal });
		while (!Q.empty())
		{
			const QE T = Q.top(); Q.pop();
			if (T.first > D[T.second]) continue;
			const int Flat = T.second % (Nx * Ny), i = Flat / Ny, j = Flat % Ny;
			for (int l = 0; l < Nl; ++l) for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b)
			{
				const int x = i + a, y = j + b, To = l * Nx * Ny + x * Ny + y;
				if ((!a && !b) || x < 0 || y < 0 || x >= Nx || y >= Ny || !Open[To] || !Joined(T.second, To, a, b)) continue;
				if (Links.empty() && a && b && (!Open[i * Ny + y] || !Open[x * Ny + j])) continue;
				const float Nd = T.first + (a && b ? 1.4142f : 1.f);
				if (Nd < D[To]) { D[To] = Nd; Old->Next[To] = short(T.second); Q.push({ Nd, To }); }
			}
		}
		return *Old;
	}

	FPt FNav::Steer(FPt From, FPt To, float Radius)
	{
		if (!M || M->LineFree(From, To, Radius)) return To;
		if (M->Kind == EKind::Ouest && std::max(std::abs(From.X - X0 - Half), std::abs(From.Y - Y0 - Half)) > Half - Cell) return To; // hors de la grille, loin du héros : tout droit
		int Goal = Nearest(To);
		int Start = Nearest(From);
		if (Goal < 0 || Start < 0) return To;
		if (!M->LineFree(Center(Goal), To, 25.f))
		{
			// cible tapie derrière un brasero : on vise une case d'où on la voit vraiment
			float BestD = 1e18f;
			for (int a = 0; a < Num(); ++a)
			{
				const float D = Dist(Center(a), To);
				if (Open[a] && D < BestD && D < 500.f && M->LineFree(Center(a), To, 25.f)) { BestD = D; Goal = a; }
			}
		}
		if (M->Kind == EKind::Train)
		{
			if (Dist(From, Center(Goal)) < 15.f) return To;
		}
		else if (Dist(From, Center(Goal)) < 60.f || (Dist(From, Center(Goal)) < 200.f && Dist(From, To) < Dist(Center(Goal), To))) return To; // arrivé au bout du chemin : le reste se fait en glissant
		if (!M->LineFree(From, Center(Start), Radius))
		{
			// coincé contre une caisse ou un mur : on rejoint d'abord la case la plus proche que l'on voit
			float BestD = 1e18f;
			for (int a = 0; a < Num(); ++a)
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
