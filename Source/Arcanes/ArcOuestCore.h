// La grande carte de l'Ouest, à ciel ouvert, faite de quartiers : les mesures et les outils pour la dessiner, sans aucune dépendance à Unreal
// (Outils/ApercuOuest la vérifie et la dessine). Ce qui est posé où : ArcVilleCore.h. Ce qu'il y a dans les bâtiments : ArcInterieursCore.h.
//
//                         fond de l'image (+X)
//                                          hauteurs      rivière
//     carrière   campement      désert      ravin         ranch
//                écuries      grand-place   église                    (+Y : à droite)
//                faubourg      rue basse    entrepôts
//
// Treize quartiers de 70 m, collés : on passe de l'un à l'autre sans s'en rendre compte. Leur réunion n'est pas un carré : le bord de la carte la suit
// (Out, Rim). Le ravin coupe le coin du haut, à droite : la rivière, le ranch et le fond des hauteurs ne s'atteignent que par le pont.
// Tout le plan (relief, murs, obstacles) est toujours là : personne ne tombe dans le vide, les chemins marchent partout, et c'est léger.
// Ce qui pèse, les décors, les caisses et les ennemis, n'existe que près du héros : UArcOuest et ArcGameModeOuest.cpp.
//
// La carte est dessinée à la main, la même à chaque partie. RÈGLES, car la sauvegarde s'en sert :
// - le nom (Id) d'un quartier et le numéro d'une caisse, d'un camp ou d'une porte ne changent jamais, et un numéro retiré ne ressert pas ;
// - pour en ajouter : un nouveau numéro, dans n'importe quel ordre.
// LE SOL N'EST PAS PLAT, et le terrain plat est à la hauteur Base, pas à 0 : partout dans le jeu, FMap::FloorAt (ou AArcArena::FloorHeight).
#pragma once

#include "ArcDistillerieCore.h"
#include "ArcSageQueteCore.h"
#include "ArcMapCore.h"
#include "ArcPateCore.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace ArcOuest
{
	using ArcMap::FPt;
	using ArcMap::FRect;
	using ArcMap::FMap;
	using ArcMap::FHouse;
	using ArcMap::ETint;

	enum EQuarter { Place, Desert, Camp, Stables, Church, Suburb, LowStreet, Stores, Ravine, Quarry, River, Ranch, Heights, Quarters };
	/** Leurs noms dans la sauvegarde. */
	constexpr const char* Ids[Quarters] = { "grand_place", "desert", "campement", "ecuries", "eglise", "faubourg", "rue_basse", "entrepots", "ravin", "carriere", "riviere", "ranch", "hautes_terres" };

	// ----- Mesures -----
	constexpr float Side = 7000.f;        // côté d'un quartier
	constexpr float Far = 2.5f * Side;    // du milieu de la grand-place au bord le plus lointain : les grilles de la carte vont de -Far à Far
	constexpr float Extent = Far + 150.f; // demi-côté de tout ce qui est rangé par cases
	constexpr float Thick = 42.f;         // demi-épaisseur des murs invisibles
	constexpr float Base = 160.f;         // hauteur du terrain plat : les trous restent au-dessus de 0
	constexpr float Margin = 4000.f;      // le terrain dépasse de 40 m : on ne voit jamais son bout
	constexpr float Edge = Far + Margin;
	constexpr float Chunk = 2900.f;       // côté d'un morceau de terrain affiché

	// ----- Ce qui existe autour du héros -----
	constexpr float LoadAt = 5200.f;      // à cette distance, les caisses, les gens et les ennemis apparaissent
	constexpr float AskAt = 6300.f;       // le décor d'un quartier se demande dès cette distance : même en chargeant à toute allure, il est posé avant MustAt
	constexpr float LeaveAt = 7000.f;     // et il repart à celle-ci
	constexpr float DropAt = 6000.f;      // et disparaissent à celle-ci : entre les deux, rien ne clignote
	constexpr FPt Bench{ -250.f, -850.f }; // l'établi de la grand-place
	constexpr FPt Trail{ 110.f, 10080.f }; // au bout de la rue de l'église : la route du village (AArcGameMode::TakeTrail)
	constexpr float TrailReach = 300.f;    // d'où l'on peut la prendre
	constexpr float MustAt = 4500.f;      // plus près, il pourrait être à l'image : on le finit tout de suite (Outils/ApercuOuest le vérifie)
	constexpr float NavStep = 800.f;      // la grille des chemins, 84 m, se recentre quand le héros s'est éloigné d'autant
	constexpr float Awake = 2600.f;       // un ennemi réveillé compte pour le combat jusque-là
	constexpr float InsideAt = 2600.f;    // l'intérieur d'un bâtiment existe à cette distance de sa porte

	constexpr float Grid = 400.f;         // côté d'une case de FMap::Near
	constexpr float Reach = 420.f;        // tout ce qui est à moins de cela d'un point est rangé dans sa case
	constexpr int Buckets = int(2 * Extent / Grid) + 1;
	inline int Bucket(float X, float Y)
	{
		const int I = std::min(Buckets - 1, std::max(0, int((X + Extent) / Grid))), J = std::min(Buckets - 1, std::max(0, int((Y + Extent) / Grid)));
		return I * Buckets + J;
	}

	inline float Gap(const FRect& R, float X, float Y) { return std::hypot(std::max({ R.X0 - X, 0.f, X - R.X1 }), std::max({ R.Y0 - Y, 0.f, Y - R.Y1 })); }
	inline float Gap(const ArcMap::FQuarter& Q, float X, float Y) { return Gap(Q.Box, X, Y); }
	/** De combien ce point est hors de la carte ; 0 dedans. */
	inline float Out(const FMap& M, float X, float Y) { float Best = 1e9f; for (const ArcMap::FQuarter& Q : M.Quarters) Best = std::min(Best, Gap(Q.Box, X, Y)); return Best; }
	inline bool Within(const FMap& M, float X, float Y) { for (const ArcMap::FQuarter& Q : M.Quarters) if (X >= Q.Box.X0 && X <= Q.Box.X1 && Y >= Q.Box.Y0 && Y <= Q.Box.Y1) return true; return false; }
	/** Le quartier où l'on est. */
	inline int QuarterAt(const FMap& M, float X, float Y)
	{
		int Best = 0;
		for (int k = 1; k < int(M.Quarters.size()); ++k) if (Gap(M.Quarters[k].Box, X, Y) < Gap(M.Quarters[Best].Box, X, Y)) Best = k;
		return Best;
	}
	inline float SegDist(FPt P, FPt A, FPt B)
	{
		const float Dx = B.X - A.X, Dy = B.Y - A.Y, T = std::min(1.f, std::max(0.f, ((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / std::max(1.f, Dx * Dx + Dy * Dy)));
		return std::hypot(A.X + Dx * T - P.X, A.Y + Dy * T - P.Y);
	}

	// ----- Les bâtiments : repère d'un intérieur. U : à droite quand on entre ; D : de la façade (0) vers le mur du fond (Deep) -----
	inline FPt Into(float Yaw) { const float A = Yaw * 0.0174533f; return { -std::cos(A), -std::sin(A) }; }
	inline FPt At(const FHouse& H, float U, float D) { const FPt I = Into(H.Yaw); return { H.Door.X + I.X * D - I.Y * U, H.Door.Y + I.Y * D + I.X * U }; }
	inline void Local(const FHouse& H, float X, float Y, float& U, float& D) { const FPt I = Into(H.Yaw); X -= H.Door.X; Y -= H.Door.Y; D = X * I.X + Y * I.Y; U = Y * I.X - X * I.Y; }
	/** Distance au bâtiment vu de haut, 0 dedans. */
	inline float Gap(const FHouse& H, float X, float Y) { float U, D; Local(H, X, Y, U, D); return std::hypot(std::max(0.f, std::fabs(U) - H.Wide / 2), std::max({ 0.f, -D, D - H.Deep })); }
	/** Est-on dedans, ou sur le seuil ? Keep : marge pour ne pas clignoter quand on y était déjà. */
	inline bool Inside(const FMap& M, const FHouse& H, float X, float Y, bool bWas)
	{
		if (H.Passage >= 0 && !M.Passages[H.Passage].bOpen) return false;
		float U, D; Local(H, X, Y, U, D);
		const float K = bWas ? 60.f : 0.f;
		if (D > 0.f) return D < H.Deep && std::fabs(U) < H.Wide / 2;
		return D > -150.f - K && std::fabs(U - H.DoorU) < 130.f + K;
	}
	/** Ce bâtiment, haut de Tall, est-il entre l'œil et ce point ? Hauteurs dans le monde. */
	inline bool Covers(const FHouse& H, const ArcMap::FSpot& P, const ArcMap::FSpot& Eye, float Tall, float More)
	{
		float U0, D0, U1, D1; Local(H, P.X, P.Y, U0, D0); Local(H, Eye.X, Eye.Y, U1, D1);
		float T0 = 0.f, T1 = 1.f;
		auto Cut = [&](float A, float B, float Lo, float Hi)
		{
			const float V = B - A;
			if (std::fabs(V) < 1e-3f) { if (A < Lo || A > Hi) T1 = -1.f; return; }
			const float X = (Lo - A) / V, Y = (Hi - A) / V;
			T0 = std::max(T0, std::min(X, Y)); T1 = std::min(T1, std::max(X, Y));
		};
		Cut(U0, U1, -H.Wide / 2 - More, H.Wide / 2 + More); Cut(D0, D1, -110.f - More, H.Deep + More); Cut(P.Z, Eye.Z, H.Z, H.Z + Tall);
		return T0 < T1;
	}

	enum EBuilding { Hotel, Saloon, Barber, Bank, Home, Barn, Shop, Coffins, Chapel, Sheriff, Candy, Cave, Skull, Cellar, Buildings };
	/** Wide, Deep, High : le modèle, avant agrandissement. DoorU : où est sa porte. */
	struct FBuilding { const char* Front; float Wide, Deep, High, DoorU; };
	constexpr FBuilding Of[Buildings] = {
		{ "western_hotel", 980, 540, 850, 0 }, { "western_saloon", 1180, 520, 800, 0 }, { "western_barbier", 600, 440, 480, -140 }, { "western_banque", 880, 480, 640, 0 }, { "western_maison", 680, 500, 560, 80 },
		{ "western_ecurie", 940, 600, 700, 0 }, { "western_magasin", 880, 480, 560, 0 }, { "western_pompes", 800, 460, 660, 0 }, { "western_eglise", 700, 600, 700, 0 }, { "western_sherif", 840, 460, 560, 0 },
		{ "western_distillerie", ArcDistillerie::Half * 2, 574, 925, 0 }, // la distillerie est déjà à la bonne taille
		{ "mine_entree", 900, 560, 620, 0 }, // une grotte est un bâtiment comme un autre : sa façade est un tas de roche
		{ "sage_visage", ArcSageQuete::HeadWide, ArcSageQuete::HeadDeep, ArcSageQuete::HeadHigh, 0 }, // la tête de pierre du sage : à la bonne taille, murs ronds, porte sans numéro
		{ "", 0, 0, 0, 0 } }; // une cave : on n'y va que par une trappe (FPlanner::Under), et elle prend la taille du bâtiment d'en haut
	/** D'autres façades, pour que deux maisons ne se ressemblent pas : même encombrement et même porte que le modèle de leur genre. À passer à Row ou House. */
	constexpr const char *Adobe = "western_maison_terre", *Logs = "western_maison_rondins", *Tower = "western_magasin_tour";
	inline float HighOf(const char* Front, float Usual) { return !std::strcmp(Front, Adobe) ? 445.f : !std::strcmp(Front, Logs) ? 490.f : !std::strcmp(Front, Tower) ? 850.f : Usual; }
	/** Leurs murs, vus de dedans : les papiers et les planches du village. */
	constexpr const char* WallOf[Buildings] = { "western_mur_saloon", "western_mur_saloon", "western_mur_magasin", "western_mur_banque", "western_mur_magasin", "western_mur_sherif", "western_mur_magasin", "western_mur_pompes", "western_mur_pompes", "western_mur_sherif", "western_mur_sherif", "mine_mur", "", "mine_mur" };
	constexpr const char* WindowOf[Buildings] = { "western_mur_saloon_fenetre", "western_mur_saloon_fenetre", "western_mur_magasin_fenetre", "western_mur_banque_fenetre", "western_mur_magasin_fenetre", "western_mur_sherif_fenetre", "western_mur_magasin_fenetre", "western_mur_pompes_fenetre", "western_mur_pompes_fenetre", "western_mur_sherif_fenetre", "western_mur_sherif_fenetre", "mine_mur_or", "", "mine_mur" };
	constexpr float BigWide = 1.12f, BigDeep = 1.5f; // agrandis, et surtout plus profonds : on entre vraiment dedans
	/** Un bâtiment agrandi gagne moins en hauteur qu'en largeur. */
	constexpr float TallOf(float Grow) { return 1.f + (Grow - 1.f) * 0.5f; }
	constexpr float WallT = 22.f, WallHigh = 330.f, DoorFree = 240.f; // DoorFree : largeur où passer

	constexpr float TrapHalf = 58.f, TrapUp = 4.f; // demi-côté d'une trappe ; son volet, au ras du plancher
	constexpr float TrapReach = 150.f, LadderReach = 190.f; // d'où l'on ouvre la trappe : tout près, elle ne s'annonce pas de loin ; d'où l'on remonte
	constexpr float JailD = 250.f, JailReach = 200.f; // profondeur d'une cellule ; d'où l'on ouvre sa grille

	struct FPlanner;
	struct FInside;
	using FFill = void (*)(FInside&);

	struct FPlanner
	{
		FMap& M;
		explicit FPlanner(FMap& Map) : M(Map) {}
		int Q = 0;            // quartier en cours
		unsigned S = 20301;   // toujours le même tirage : la carte est fixe
		float Ox = 0, Oy = 0; // ajouté à toutes les positions

		float F() { S ^= S << 13; S ^= S >> 17; S ^= S << 5; return (S >> 8) / 16777216.f; }
		float R(float A, float B) { return A + (B - A) * F(); }
		int I(int A, int B) { return A + int(F() * float(B - A + 1)); }
		/** Un bâtiment de Row devenu House : sauter les tirages de Row, pour que rien ne bouge dans les autres quartiers. */
		void Skip(int N) { while (N-- > 0) F(); }
		float NudgeX = 0, NudgeY = 0, Low = 1;
		/** Juste avant Row ou House : ce bâtiment-là un peu plus loin du chemin qu'il cacherait, et sa façade un peu plus basse (toits.py). Rien d'autre ne bouge. */
		FPlanner& Nudge(float X, float Y, float Lower = 1.f) { NudgeX = X; NudgeY = Y; Low = Lower; return *this; }

		// ----- Poser des choses. Z : au-dessus du sol, qui est ajouté à la fin (Bake) -----
		void Put(const char* Name, float X, float Y, float Yaw, float Scale = 1.f, float Z = 0.f) { M.Quarters[Q].Items.push_back({ Name, X + Ox, Y + Oy, Z, Yaw, Scale, Scale, Scale, ETint::Blanc, 0 }); }
		void Post(float X, float Y, float Rad, float High) { M.Posts.push_back({ X + Ox, Y + Oy, Rad, High }); }
		void Solid(const char* Name, float X, float Y, float Yaw, float Rad, float High, float Scale = 1.f) { Put(Name, X, Y, Yaw, Scale); Post(X, Y, Rad, High); }
		void Wall(FPt A, FPt B, float High) { M.Inner.push_back({ { A.X + Ox, A.Y + Oy }, { B.X + Ox, B.Y + Oy }, Thick, High, 0.f }); }
		void Crate(int Id, float X, float Y, int Kind, float Yaw = 180.f) { M.Stashes.push_back({ Id, Q, { X + Ox, Y + Oy }, Yaw, Kind }); }
		void Foes(int Id, float X, float Y, int Revolvers, int Rifles, int Bombers, int Bones) { M.Camps.push_back({ Id, Q, { X + Ox, Y + Oy }, Revolvers, Rifles, Bombers, Bones }); M.Spawns.push_back({ X + Ox, Y + Oy }); }
		void Folk(const char* Id, const char* Model, float X, float Y, float Yaw, ArcMap::EHabit Habit = ArcMap::EHabit::Rien) { M.Folks.push_back({ Id, Model, Q, { X + Ox, Y + Oy }, Yaw, Habit }); Post(X, Y, 42, 175); }
		/** Quelqu'un que le jeu pose lui-même à certains moments (FErrant). */
		void Errant(const char* Id, float X, float Y) { M.Errants.push_back({ Id, { X + Ox, Y + Oy } }); Post(X, Y, 42, 175); }
		/** Un endroit nommé, pour les quêtes : dégagé sur deux mètres, on y pose un objet, quelqu'un ou des ennemis. Id : jamais changé. */
		void Lieu(const char* Id, const char* Name, float X, float Y) { M.Lieux.push_back({ Id, Name, Q, { X + Ox, Y + Oy } }); }
		/** Sur la carte (ArcCarteCore.h) : l'icône de ce lieu ou de ce bâtiment (image T_Carte_<icône>). Sans cela, un bâtiment a celle de son genre, et un lieu n'en a pas. */
		void Icone(const char* Id, const char* Icon) { M.Notes.push_back({ Id, Icon, false }); }
		/** Ce lieu ou ce bâtiment est secret : rien sur la carte tant que le héros ne l'a pas trouvé, puis son icône. */
		void Secret(const char* Id) { M.Notes.push_back({ Id, nullptr, true }); }
		void Lamp(float X, float Y, float Yaw) { Solid("western_fanal", X, Y, Yaw, 25, 110); M.Quarters[Q].Lamps.push_back({ X + Ox, Y + Oy, 230.f }); }
		/** Une palissade d'un point à l'autre, avec son mur invisible. */
		void Fence(FPt A, FPt B, bool bWall = true)
		{
			const float Long = std::hypot(B.X - A.X, B.Y - A.Y);
			const int K = std::max(1, int(Long / 300.f + 0.5f));
			for (int k = 0; k < K; ++k) { const float T = (k + 0.5f) / K; M.Quarters[Q].Items.push_back({ "western_palissade", A.X + (B.X - A.X) * T + Ox, A.Y + (B.Y - A.Y) * T + Oy, -8.f, std::atan2(B.Y - A.Y, B.X - A.X) * 57.29578f + 90.f, Long / K / 300.f, 1, 1, ETint::Blanc, 0 }); }
			if (bWall) Wall(A, B, 200.f);
		}

		void Quarter(EQuarter Which, int Row, int Col, FPt In, int Crowd)
		{
			ArcMap::FQuarter& N = M.Quarters[Which];
			N.Id = Ids[Which]; N.In = In; N.Crowd = Crowd;
			N.Box = { (Row - 0.5f) * Side, (Row + 0.5f) * Side, (Col - 0.5f) * Side, (Col + 0.5f) * Side, Base };
			M.Ground.push_back(N.Box);
		}
		/** Un cours d'eau peu profond, où l'on marche : l'eau a partout la même hauteur, la terre s'aplanit autour. Line : positions de la carte. */
		void Stream(std::vector<FPt> Line, float Half)
		{
			for (int k = 0; k < 2; ++k) // on arrondit les coudes
			{
				std::vector<FPt> Soft{ Line.front() };
				for (size_t i = 0; i + 1 < Line.size(); ++i) { const FPt A = Line[i], B = Line[i + 1]; Soft.push_back({ A.X * 0.75f + B.X * 0.25f, A.Y * 0.75f + B.Y * 0.25f }); Soft.push_back({ A.X * 0.25f + B.X * 0.75f, A.Y * 0.25f + B.Y * 0.75f }); }
				Soft.push_back(Line.back()); Line = Soft;
			}
			M.Rivers.push_back({ Line, Half, Base - 16.f });
		}
		float RiverGap(float X, float Y) const { float Best = 1e9f; for (const ArcMap::FRiver& R : M.Rivers) for (size_t k = 1; k < R.Line.size(); ++k) Best = std::min(Best, SegDist({ X, Y }, R.Line[k - 1], R.Line[k]) - R.Half); return Best; }
		/** Un reste de pâte dehors : numéro à partir de 1, neuf dans son quartier. */
		void Heap(int Id, float X, float Y, int A, int B = -1, int C = -1) { M.Clays.push_back({ Id, Q, { X + Ox, Y + Oy }, C >= 0, 1 + (B >= 0) + (C >= 0), { A, std::max(0, B), std::max(0, C) } }); }
		/** Tout ce qui suit est à ce quartier, en coordonnées mesurées depuis son milieu. */
		void Begin(EQuarter Which) { Q = Which; const FRect& B = M.Quarters[Q].Box; Ox = (B.X0 + B.X1) / 2; Oy = (B.Y0 + B.Y1) / 2; }

		// ----- Le relief -----
		struct FBump { float X, Y, R, H; };
		struct FStreet { std::vector<FPt> P; float Half; };
		struct FRift { FPt A, B; float Half, Deep; };
		std::vector<FBump> Bumps;
		std::vector<FStreet> Streets;
		std::vector<FRift> Rifts;
		std::vector<FHouse> Pads; // terrains aplanis : un rectangle dans le repère d'un bâtiment
		/** Une bosse (High > 0) ou un creux. Pente au plus fort : une fois et demie High / Rad. */
		void Bump(float X, float Y, float Rad, float High) { Bumps.push_back({ X + Ox, Y + Oy, Rad, High }); }
		/** Un trou rond, avec la terre rejetée autour. */
		void Hole(float X, float Y, float Rad, float Deep) { Bump(X, Y, Rad * 1.9f, Deep * 0.4f); Bump(X, Y, Rad, -Deep * 1.4f); }
		/** Un ravin aux bords à pic, le long de Line : personne n'y entre. Un seul pont possible, au milieu du morceau Where : le passage BridgeId, fermé
		    tant qu'il n'est pas construit. */
		void Rift(const std::vector<FPt>& Line, float Half, float Deep, int BridgeId, int Where)
		{
			const int K = int(Line.size());
			auto Way = [&](int k) { const FPt A = Line[k], B = Line[k + 1]; const float L = std::hypot(B.X - A.X, B.Y - A.Y); return FPt{ (B.X - A.X) / L, (B.Y - A.Y) / L }; };
			for (int k = 0; k + 1 < K; ++k) Rifts.push_back({ { Line[k].X + Ox, Line[k].Y + Oy }, { Line[k + 1].X + Ox, Line[k + 1].Y + Oy }, Half, Deep });
			for (int k = 0; k + 1 < K; ++k) M.Gulfs.push_back({ Rifts[Rifts.size() - K + 1 + k].A, Rifts[Rifts.size() - K + 1 + k].B, Half + 52.f, 0.f, 0.f });
			// un mur invisible le long de chaque rive, interrompu là où sera le pont ; ses deux côtés aussi sont fermés, au-dessus du vide
			const float Out = Half + Thick + 10.f, Lane = 190.f;
			const FPt D = Way(Where), Mid{ (Line[Where].X + Line[Where + 1].X) / 2, (Line[Where].Y + Line[Where + 1].Y) / 2 };
			const short Index = short(M.Passages.size());
			for (int s = -1; s <= 1; s += 2)
			{
				auto Bank = [&](int k)
				{
					const FPt A = Way(std::max(0, k - 1)), B = Way(std::min(K - 2, k)), N{ -(A.Y + B.Y), A.X + B.X };
					const float L = std::hypot(N.X, N.Y), Cos = (N.X * -B.Y + N.Y * B.X) / L;
					return FPt{ Line[k].X + s * N.X / L * Out / Cos, Line[k].Y + s * N.Y / L * Out / Cos };
				};
				for (int k = 0; k + 1 < K; ++k)
				{
					if (k != Where) { Wall(Bank(k), Bank(k + 1), 40.f); continue; }
					const FPt O{ Mid.X - s * D.Y * Out, Mid.Y + s * D.X * Out }, E0{ O.X - D.X * Lane, O.Y - D.Y * Lane }, E1{ O.X + D.X * Lane, O.Y + D.Y * Lane };
					Wall(Bank(k), E0, 40.f); Wall(E1, Bank(k + 1), 40.f);
					Wall(E0, E1, 40.f); M.Inner.back().Passage = Index;
				}
				Wall({ Mid.X + s * D.X * Lane - D.Y * Out, Mid.Y + s * D.Y * Lane + D.X * Out }, { Mid.X + s * D.X * Lane + D.Y * Out, Mid.Y + s * D.Y * Lane - D.X * Out }, 40.f);
			}
			const float Long = Half + 110.f;
			M.Passages.push_back({ BridgeId, Q, ArcMap::EPassage::Pont, { Mid.X + D.Y * Long + Ox, Mid.Y - D.X * Long + Oy }, { Mid.X - D.Y * Long + Ox, Mid.Y + D.X * Long + Oy }, Lane, 0.f });
		}
		void Flat(float X, float Y, float Yaw, float Wide, float Deep) { FHouse P{}; P.Yaw = Yaw; P.Wide = Wide; P.Deep = Deep; const FPt I = Into(Yaw); P.Door = { X + Ox - I.X * Deep / 2, Y + Oy - I.Y * Deep / 2 }; P.Z = Raw(X + Ox, Y + Oy); Pads.push_back(P); }
		void Street(std::vector<FPt> P, float Half) { Streets.push_back({ P, Half }); }
		/** Le point de rue le plus proche. Out : demi-largeur de cette rue. Lanes : les sentiers comptent aussi. */
		FPt OnStreet(FPt P, float& Out, bool bLanes = false) const
		{
			FPt Best = P; float Least = 1e9f; Out = 0.f;
			for (const FStreet& T : Streets) if (bLanes || T.Half > 100.f) for (size_t k = 1; k < T.P.size(); ++k)
			{
				const FPt A = T.P[k - 1], B = T.P[k];
				const float Dx = B.X - A.X, Dy = B.Y - A.Y, U = std::min(1.f, std::max(0.f, ((P.X - A.X) * Dx + (P.Y - A.Y) * Dy) / std::max(1.f, Dx * Dx + Dy * Dy)));
				const FPt On{ A.X + Dx * U, A.Y + Dy * U };
				const float L = std::hypot(On.X - P.X, On.Y - P.Y) - T.Half;
				if (L < Least) { Least = L; Best = On; Out = T.Half; }
			}
			return Best;
		}
		/** Un bâtiment au bord de la rue la plus proche de (X, Y), tourné vers elle. Back : du bord de la rue à sa façade. Une façade ne tourne jamais le
		    dos à la caméra : de l'autre côté d'une rue qui va de gauche à droite, pas de maison, plutôt un enclos ou un jardin. */
		int Row(const char* Id, EBuilding Kind, float X, float Y, int DoorId = 0, FFill Fill = nullptr, float Grow = 1.f, float Back = 250.f, const char* Front = nullptr)
		{
			float Half;
			const FPt P{ X + Ox, Y + Oy }, C = OnStreet(P, Half);
			const float L = std::max(1.f, std::hypot(P.X - C.X, P.Y - C.Y));
			const FPt N{ (P.X - C.X) / L, (P.Y - C.Y) / L };
			float Yaw = std::atan2(-N.Y, -N.X) * 57.29578f; if (Yaw < 0) Yaw += 360.f;
			Yaw = std::min(262.f, std::max(98.f, Yaw + R(-5, 5)));
			const float Off = Half + Back + R(-25, 25);
			return House(Id, Kind, C.X + N.X * Off - Ox, C.Y + N.Y * Off - Oy, Yaw, DoorId, Fill, Grow, Front);
		}
		float StreetGap(float X, float Y) const { float Best = 1e9f; for (const FStreet& T : Streets) for (size_t k = 1; k < T.P.size(); ++k) Best = std::min(Best, SegDist({ X, Y }, T.P[k - 1], T.P[k]) - T.Half); return Best; }
		float Raw(float X, float Y) const
		{
			float H = Base + 22.f * std::sin(X * 0.0021f + 1.3f) * std::cos(Y * 0.0017f) + 14.f * std::sin(X * 0.0047f + Y * 0.0039f) + 7.f * std::sin(X * 0.011f - Y * 0.009f);
			for (const FBump& B : Bumps) { const float T = std::hypot(X - B.X, Y - B.Y) / B.R; if (T < 1.f) H += B.H * (1 - T * T) * (1 - T * T); }
			const float Off = Out(M, X, Y);
			if (Off > 0.f) H += Off < 1800.f ? 130.f * (Off / 1800.f) : 130.f - 700.f * std::min(1.f, (Off - 1800.f) / 2000.f); // une dune tout autour, puis le terrain plonge sous le désert
			return H;
		}
		/** À la toute fin : le terrain, et la hauteur de tout ce qui est posé dessus. */
		void Bake()
		{
			M.ReliefStep = 100.f; M.ReliefFrom = -Edge; M.ReliefN = int(2 * Edge / M.ReliefStep) + 1;
			M.Relief.resize(size_t(M.ReliefN) * M.ReliefN); M.Trodden.resize(M.Relief.size());
			for (int i = 0; i < M.ReliefN; ++i) for (int j = 0; j < M.ReliefN; ++j)
			{
				const float X = M.ReliefFrom + i * M.ReliefStep, Y = M.ReliefFrom + j * M.ReliefStep;
				float H = Raw(X, Y), Sum = 0, All = 0, Most = 0;
				for (const FHouse& P : Pads)
				{
					const float D = Gap(P, X, Y);
					if (D > 420.f) continue;
					const float T = std::min(1.f, std::max(0.f, (420.f - D) / 280.f)), W = T * T * (3 - 2 * T);
					Sum += P.Z * W * W; All += W * W; Most = std::max(Most, W);
				}
				if (All > 0) H += (Sum / All - H) * Most;
				if (const float Bank = RiverGap(X, Y); Bank < 600.f)
				{
					const float T = std::min(1.f, std::max(0.f, (600.f - Bank) / 450.f)), In = std::min(1.f, std::max(0.f, (60.f - Bank) / 220.f));
					H += (Base - H) * T * T * (3 - 2 * T);
					H -= 58.f * In * In * (3 - 2 * In);
				}
				float Drop = 0;
				for (const FRift& P : Rifts) { const float In = P.Half - SegDist({ X, Y }, P.A, P.B); if (In > 0) { Drop = std::max(Drop, P.Deep * std::min(1.f, In / 160.f)); } } // pas à pic : le bord reste droit malgré la grille d'un mètre
				H -= Drop;
				const size_t K = size_t(i) * M.ReliefN + j;
				M.Relief[K] = H;
				M.Trodden[K] = (unsigned char)(255.f * std::min(1.f, std::max(0.f, (60.f - StreetGap(X, Y)) / 160.f)));
			}
			for (ArcMap::FQuarter& K : M.Quarters) { for (ArcMap::FItem& T : K.Items) T.Z += M.ReliefAt(T.X, T.Y); for (FPt& L : K.Lamps) L.Z += M.ReliefAt(L.X, L.Y); }
			for (FHouse& H : M.Houses) for (ArcMap::FItem& T : H.Items) T.Z += H.Z;
			for (ArcMap::FWall& W : M.Inner) W.Z = W.House >= 0 ? M.Houses[W.House].Z : std::min(M.ReliefAt(W.A.X, W.A.Y), M.ReliefAt(W.B.X, W.B.Y));
		}

		/** Un bâtiment où l'on entre. X, Y : le milieu de sa façade ; Yaw : où elle regarde, 180 vers la caméra (rester entre 90 et 270 : une porte de
		    dos ne se voit pas). DoorId : 0, la porte est ouverte ; sinon elle est barrée, et c'est son numéro dans la sauvegarde, pris parmi ceux des
		    caisses du quartier. Fill : ce qu'il y a dedans ; rien : l'intérieur habituel de ce genre de bâtiment.
		    Grow : plus grand que d'habitude (1,35 : près de deux fois plus de place) ; à donner aux salles où l'on se bat. Voir ArcInterieursCore.h. */
		int House(const char* Id, EBuilding Kind, float X, float Y, float Yaw, int DoorId = 0, FFill Fill = nullptr, float Grow = 1.f, const char* Front = nullptr);
		/** Les murs et le plancher de In. bDoor : la façade est percée d'une porte. */
		void Walls(FInside& In, EBuilding Kind, bool bDoor);
		/** Une cave sous le bâtiment Top, à appeler une fois toute la ville posée. TrapU, TrapD : la trappe, dans le repère du bâtiment ; à cacher dans un coin
		    qu'on ne voit pas de la porte. TrapId : un numéro de caisse neuf dans son quartier. X, Y : un coin de la carte où il n'y a rien, à 50 m au moins
		    de tout quartier. Fill : comme pour un bâtiment ; laisser libre l'échelle, au même endroit que la trappe. */
		void Under(const char* Id, const char* Name, const char* Top, int TrapId, float TrapU, float TrapD, float X, float Y, FFill Fill);

		/** Le bord de la carte est-il à moins de Near ? */
		bool Close(float X, float Y, float Near) const { for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) if (!Within(M, X + i * Near, Y + j * Near)) return true; return false; }
		/** Assez de place ici pour un obstacle de ce rayon ? Le reste : distance gardée avec tout ce qui est déjà posé. */
		bool Clear(float X, float Y, float Rad, float Rest) const
		{
			X += Ox; Y += Oy;
			if (Gap(M.Quarters[Q].Box, X, Y) > 0 || Close(X, Y, Rad + 60.f) || RiverGap(X, Y) < Rad + 40.f) return false;
			for (const ArcMap::FPost& P : M.Posts) if (std::hypot(P.X - X, P.Y - Y) < P.R + Rad + Rest) return false;
			for (const ArcMap::FWall& W : M.Inner) if (SegDist({ X, Y }, W.A, W.B) < W.T + Rad + Rest) return false;
			for (const FHouse& H : M.Houses) { if (Gap(H, X, Y) < Rad + Rest) return false; float U, D; Local(H, X, Y, U, D); if (D < 0 && D > -210 - Rad && std::fabs(U) < H.Wide / 2 + Rad) return false; const FPt P = At(H, H.DoorU, -260); if (std::hypot(P.X - X, P.Y - Y) < Rad + 300) return false; }
			for (const FRift& P : Rifts) if (SegDist({ X, Y }, P.A, P.B) < P.Half + Rad + 60) return false;
			for (const ArcMap::FStash& P : M.Stashes) if (std::hypot(P.P.X - X, P.P.Y - Y) < Rad + 220) return false;
			for (const ArcMap::FCamp& P : M.Camps) if (std::hypot(P.P.X - X, P.P.Y - Y) < Rad + 330) return false;
			for (const ArcMap::FFolk& P : M.Folks) if (std::hypot(P.P.X - X, P.P.Y - Y) < Rad + 230) return false;
			for (const ArcMap::FErrant& P : M.Errants) if (std::hypot(P.P.X - X, P.P.Y - Y) < Rad + 230) return false;
			for (const ArcMap::FLieu& P : M.Lieux) if (std::hypot(P.P.X - X, P.P.Y - Y) < Rad + 260) return false;
			for (const ArcMap::FQuarter& K : M.Quarters) if (std::hypot(K.In.X - X, K.In.Y - Y) < Rad + 260) return false;
			return true;
		}

		void Sort()
		{
			M.Near.assign(Buckets * Buckets, {});
			for (int i = 0; i < Buckets; ++i) for (int j = 0; j < Buckets; ++j)
			{
				ArcMap::FNear& N = M.Near[i * Buckets + j];
				const FRect C{ i * Grid - Extent, (i + 1) * Grid - Extent, j * Grid - Extent, (j + 1) * Grid - Extent };
				const FPt O{ (C.X0 + C.X1) / 2, (C.Y0 + C.Y1) / 2 };
				for (size_t k = 0; k < M.Posts.size(); ++k) if (Gap(C, M.Posts[k].X, M.Posts[k].Y) < M.Posts[k].R + Reach) N.Posts.push_back(short(k));
				for (size_t k = 0; k < M.Inner.size(); ++k)
				{
					const ArcMap::FWall& W = M.Inner[k];
					const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, T = std::min(1.f, std::max(0.f, ((O.X - W.A.X) * Dx + (O.Y - W.A.Y) * Dy) / std::max(1.f, Dx * Dx + Dy * Dy)));
					if (std::hypot(W.A.X + Dx * T - O.X, W.A.Y + Dy * T - O.Y) < W.T + Reach + Grid * 0.7072f) N.Walls.push_back(short(k));
				}
			}
		}
	};

	enum EWall { WallDoor, WallBack, WallLeft, WallRight };

	/** Pour meubler un intérieur, sans se soucier d'où il est posé. U : à droite quand on entre, de -W à W ; D : du seuil (0) au mur du fond (Deep).
	    Turn : 0, l'objet regarde la porte ; 180, le fond ; -90, la droite ; 90, la gauche. */
	struct FInside
	{
		FPlanner& P;
		int Index;
		float W, Deep; // demi-largeur, profondeur
		FPt Nook{ 0, 0 };  // la belle place de cette pièce, laissée libre : ce qu'on vient y chercher (Find, Arm et Hide dans ArcInterieursCore.h)
		FHouse& H() { return P.M.Houses[Index]; }
		FPt To(float U, float D) { const FPt A = At(H(), U, D); return { A.X - P.Ox, A.Y - P.Oy }; }
		void Put(const char* Name, float U, float D, float Turn = 0, float Scale = 1, float Z = 0) { const FPt A = At(H(), U, D); H().Items.push_back({ Name, A.X, A.Y, Z, H().Yaw + Turn, Scale, Scale, Scale, ETint::Blanc, 0 }); }
		void Post(float U, float D, float Rad, float High) { const FPt A = To(U, D); P.Post(A.X, A.Y, Rad, High); }
		/** Un meuble rond, ou presque. */
		void Solid(const char* Name, float U, float D, float Turn, float Rad, float High, float Scale = 1) { Put(Name, U, D, Turn, Scale); Post(U, D, Rad, High); }
		/** Un obstacle en longueur, d'un point à l'autre. */
		void Bar(float U0, float D0, float U1, float D1, float Half, float High) { P.M.Inner.push_back({ At(H(), U0, D0), At(H(), U1, D1), Half, High, 0.f, false, -1, short(Index) }); }
		/** Ce mur est-il du côté de la caméra ? Il est alors tout bas, et rien de haut ne doit s'y appuyer. */
		bool Low(EWall On)
		{
			const FPt I = Into(H().Yaw);
			return (On == WallDoor ? -I.X : On == WallBack ? I.X : On == WallLeft ? I.Y : -I.Y) < -0.35f;
		}
		/** Contre un mur, tourné vers la pièce. T : le long de ce mur, U pour la porte et le fond, D pour les côtés. Out : profondeur du meuble, Long : sa largeur.
		    Rend faux si le mur est du côté de la caméra et que le meuble est haut : rien n'est alors posé. */
		bool Against(EWall On, float T, const char* Name, float Long, float Out, float High, float Z = 0, float Scale = 1)
		{
			if (High + Z > 130.f && Low(On)) return false;
			const float U = On == WallLeft ? -W + 26 : On == WallRight ? W - 26 : T, D = On == WallDoor ? 26 : On == WallBack ? Deep - 26 : T;
			Put(Name, U, D, On == WallDoor ? 180.f : On == WallBack ? 0.f : On == WallLeft ? -90.f : 90.f, Scale, Z);
			if (Out > 0.f && Z < 100.f)
			{
				const float L = std::max(0.f, Long / 2 - Out / 2), H2 = Out / 2;
				if (On == WallBack || On == WallDoor) { const float K = On == WallBack ? D - H2 : D + H2; Bar(T - L, K, T + L + 1, K, H2, High); }
				else { const float K = On == WallLeft ? U + H2 : U - H2; Bar(K, T - L, K, T + L + 1, H2, High); }
			}
			return true;
		}
		/** Quelqu'un à qui parler (ArcParole). */
		void Folk(const char* Id, const char* Model, float U, float D, float Turn = 0, ArcMap::EHabit Habit = ArcMap::EHabit::Rien) { const FPt A = To(U, D); P.Folk(Id, Model, A.X, A.Y, H().Yaw + Turn, Habit); }
		/** Une place où les passants viennent (FPlace). FromU, FromD : l'endroit libre, à côté, d'où ils s'y glissent. Rise : la hauteur du siège. */
		void Place(ArcMap::EPlace Kind, float U, float D, float Turn, float FromU, float FromD, float Rise = 0) { P.M.Places.push_back({ Kind, P.Q, Index, At(H(), U, D), At(H(), FromU, FromD), H().Yaw + Turn, Rise }); }
		/** Une cellule contre le mur du fond, large de 6,4 m et profonde de 2,6 m, sa grille au milieu. Id : un numéro de caisse neuf. Camp : les ennemis à
		    battre avant de pouvoir l'ouvrir. Y mettre du monde avec Captive, juste après. */
		void Jail(int Id, int Camp, float U)
		{
			Put("western_cellule", U, Deep - 28);
			Bar(U - 318 + JailD / 2, Deep - 28 - JailD / 2, U + 318 - JailD / 2, Deep - 28 - JailD / 2, JailD / 2, 280);
			// un mur a les bouts ronds : sans les barreaux eux-mêmes, on entrait dans les coins
			for (int s = -1; s <= 1; s += 2) Bar(U + s * 310, Deep - 28 - JailD, U + s * 310, Deep - WallT, 9, 280);
			Bar(U - 310, Deep - 28 - JailD, U + 310, Deep - 28 - JailD, 9, 280);
			P.M.Jails.push_back({ Id, Camp, P.Q, Index, At(H(), U, Deep - 28 - JailD), H().Yaw, H().Z, {} });
		}
		/** Un éboulis qui ferme un passage de large en large, entre deux obstacles : à la pioche ou à l'explosif (ArcCasse::Eboulis). Id : un numéro de caisse neuf. */
		void Rubble(int Id, float U, float D, float Half)
		{
			const FPt A = At(H(), U - Half, D), B = At(H(), U + Half, D);
			P.M.Passages.push_back({ Id, P.Q, ArcMap::EPassage::Porte, A, B, 45.f, H().Z });
			P.M.Inner.push_back({ A, B, 45.f, 160.f, 0.f, false, short(P.M.Passages.size() - 1), short(Index) });
			P.M.Stashes.push_back({ Id, P.Q, At(H(), U, D), H().Yaw, 8, 1.f });
		}
		/** Quelqu'un dans la dernière cellule posée. U : sa place ; OutU, OutD : où il s'arrête une fois libre. */
		void Captive(const char* Model, float U, float OutU, float OutD) { P.M.Jails.back().Captives.push_back({ Model, At(H(), U, Deep - 28 - JailD / 2), At(H(), OutU, OutD) }); }
		/** Une caisse à briser, un groupe d'ennemis : numéros du quartier, gardés par la sauvegarde. */
		void Crate(int Id, float U, float D, int Kind) { const FPt A = To(U, D); P.Crate(Id, A.X, A.Y, Kind, H().Yaw); }
		/** Un reste de pâte : ces couleurs (ArcPate::EColor), 3 au plus. Id : à partir de 20 dans les bâtiments, neuf dans son quartier, jamais changé. */
		void Clay(int Id, float U, float D, int A, int B = -1, int C = -1) { P.M.Clays.push_back({ Id, P.Q, At(H(), U, D), false, 1 + (B >= 0) + (C >= 0), { A, std::max(0, B), std::max(0, C) } }); }
		/** Une arme à ramasser. */
		void Relic(int Id, float U, float D, const char* Shape) { P.M.Relics.push_back({ Id, P.Q, At(H(), U, D), H().Yaw, Shape }); }
		void Foes(int Id, float U, float D, int Revolvers, int Rifles, int Bombers, int Bones) { const FPt A = To(U, D); P.Foes(Id, A.X, A.Y, Revolvers, Rifles, Bombers, Bones); }
	};
}

#include "ArcInterieursCore.h"

namespace ArcOuest
{
	inline int FPlanner::House(const char* Id, EBuilding Kind, float X, float Y, float Yaw, int DoorId, FFill Fill, float Grow, const char* Front)
	{
		X += NudgeX; Y += NudgeY;
		const FBuilding& B = Of[Kind];
		const int Index = int(M.Houses.size());
		FHouse N{};
		N.Id = Id; N.Quarter = Q; N.Door = { X + Ox, Y + Oy }; N.Yaw = Yaw;
		const bool bReady = Kind == Candy || Kind == Skull; // déjà à la bonne taille
		const float Big = bReady ? 1.f : BigWide * Grow, Long = Kind == Skull ? 1.f : Kind == Candy ? ArcDistillerie::Deep / B.Deep : BigDeep * Grow, Gate = 130.f * Grow;
		N.Wide = B.Wide * Big; N.Deep = B.Deep * Long; N.High = B.High * (bReady ? 1.f : BigWide * TallOf(Grow)); N.DoorU = B.DoorU * Big;
		N.Front = Front ? Front : B.Front; N.SX = Big; N.SZ = N.High / B.High; N.SY = Long; N.High = N.SZ * HighOf(N.Front, B.High);
		{ const FPt C = At(N, 0, N.Deep / 2); N.Z = Raw(C.X, C.Y) + 6.f; }
		{
			FHouse Pad = N; Pad.Door = At(N, 0, -230); Pad.Deep += 230; Pads.push_back(Pad); // le trottoir aussi est plat
		}
		if (DoorId > 0)
		{
			N.Passage = int(M.Passages.size());
			const FPt A = At(N, N.DoorU - Gate, 0), C = At(N, N.DoorU + Gate, 0), O = At(N, N.DoorU, Kind == Candy ? ArcDistillerie::DoorU : -12.f);
			M.Passages.push_back({ DoorId, Q, ArcMap::EPassage::Porte, A, C, WallT, N.Z });
			M.Inner.push_back({ A, C, WallT, 260.f, 0.f, false, short(N.Passage), short(Index) });
			if (Kind != Skull) M.Stashes.push_back({ DoorId, Q, O, Yaw, Kind == Candy ? 7 : 4, Grow }); // ArcCasse::Savonnerie, ArcCasse::Porte
		}
		N.SZ *= Low; N.High *= Low; Nudge(0, 0);
		M.Houses.push_back(N);
		FInside In{ *this, Index, N.Wide / 2, N.Deep };
		Walls(In, Kind, true);
		// ----- Un sentier, de la porte à la rue -----
		{
			float Half;
			const FPt From = At(N, N.DoorU, -190), To = OnStreet(From, Half);
			if (std::hypot(From.X - To.X, From.Y - To.Y) > Half) Streets.push_back({ { From, To }, 70.f });
		}
		// ----- Devant : le trottoir de planches, une lampe -----
		const float W = N.Wide / 2;
		const int K = std::max(2, int(N.Wide / 300.f + 0.5f));
		if (Kind != Cave && Kind != Skull) for (int k = 0; k < K; ++k) { const FPt A = At(N, -W + N.Wide / K * (k + 0.5f), -100); M.Quarters[Q].Items.push_back({ "western_trottoir", A.X, A.Y, 0, Yaw, N.Wide / K / 300.f, 1, 1, ETint::Blanc, 0 }); }

		(Fill ? Fill : ArcInterieurs::Usual(Kind))(In);
		return Index;
	}

	inline void FPlanner::Walls(FInside& In, EBuilding Kind, bool bDoor)
	{
		const int Index = In.Index;
		const FHouse N = M.Houses[Index];
		const float Yaw = N.Yaw, Free = Kind == Skull ? ArcSageQuete::MouthFree : bDoor ? DoorFree * (Kind == Candy ? 1.f : N.SX / BigWide) : 0.f;
		// ----- Les murs : pleins sur les côtés et au fond, au ras du sol du côté de la caméra -----
		const float W = N.Wide / 2, D = N.Deep, T = WallT;
		In.Bar(-W, T, -W, D - T, T, 260); In.Bar(W, T, W, D - T, T, 260); In.Bar(-W, D - T, W, D - T, T, 260);
		if (bDoor) { In.Bar(-W, T, N.DoorU - Free / 2 - T, T, T, 260); In.Bar(N.DoorU + Free / 2 + T, T, W, T, T, 260); }
		else In.Bar(-W, T, W, T, T, 260);
		if (Kind == Skull) { In.Put("sage_antre", 0, 0); return; } // d'un seul morceau, sol compris
		auto Piece = [&](const char* Name, float U, float V, float Turn, float Part, float High) { const FPt A = At(N, U, V); M.Houses[Index].Items.push_back({ Name, A.X, A.Y, 0, Yaw + Turn, Part / 300.f, 1, High, ETint::Blanc, 0 }); };
		auto Run = [&](EWall On, float A, float C)
		{
			const int K = std::max(1, int((C - A) / 300.f + 0.5f));
			const bool bLow = In.Low(On);
			for (int k = 0; k < K; ++k)
			{
				const float P = A + (C - A) * (k + 0.5f) / K, Part = (C - A) / K;
				const char* Name = !bLow && k % 3 == 1 ? WindowOf[Kind] : WallOf[Kind];
				if (On == WallBack || On == WallDoor) Piece(Name, P, On == WallBack ? D : 0, On == WallBack ? 0.f : 180.f, Part, bLow ? 0.13f : 1.f);
				else Piece(Name, On == WallLeft ? -W : W, P, On == WallLeft ? -90.f : 90.f, Part, bLow ? 0.13f : 1.f);
			}
		};
		Run(WallBack, -W, W); Run(WallLeft, 0, D); Run(WallRight, 0, D);
		if (!bDoor) Run(WallDoor, -W, W);
		else
		{
		if (N.DoorU - Free / 2 + W > 60) Run(WallDoor, -W, N.DoorU - Free / 2);
		if (W - N.DoorU - Free / 2 > 60) Run(WallDoor, N.DoorU + Free / 2, W);
		}
		{
			const int A = std::max(1, int(2 * W / 390 + 0.5f)), C = std::max(1, int(D / 380 + 0.5f));
			for (int i = 0; i < A; ++i) for (int j = 0; j < C; ++j)
			{
				const FPt O = At(N, -W + 2 * W * (i + 0.5f) / A, D * (j + 0.5f) / C);
				M.Houses[Index].Items.push_back({ Kind == Cave || Kind == Cellar ? "mine_sol" : "western_parquet", O.X, O.Y, 3.f, Yaw, 2 * W / A / 398.f, D / C / 380.f, 1, ETint::Blanc, 0 });
			}
		}
	}

	inline void FPlanner::Under(const char* Id, const char* Name, const char* Top, int TrapId, float TrapU, float TrapD, float X, float Y, FFill Fill)
	{
		int Above = -1;
		for (size_t k = 0; k < M.Houses.size(); ++k) if (!std::strcmp(M.Houses[k].Id, Top)) Above = int(k);
		if (Above < 0) return;
		FHouse N = M.Houses[Above];
		const int Index = int(M.Houses.size());
		N.Id = Id; N.Front = ""; N.Passage = -1; N.Items.clear(); N.Z = Base; N.High = WallHigh; N.DoorU = 0.f;
		{ const FPt C = At(N, 0, N.Deep / 2); N.Door = { X - C.X + N.Door.X, Y - C.Y + N.Door.Y }; }
		Pads.push_back(N);
		M.Houses.push_back(N);
		Q = N.Quarter; Ox = Oy = 0;
		FInside In{ *this, Index, N.Wide / 2, N.Deep };
		Walls(In, Cellar, false);
		Fill(In);
		In.Solid("cave_echelle", TrapU, TrapD, 0, 38, 300);
		// où se tenir : le même pas de côté en haut et en bas, vers la caméra de préférence
		const FHouse& H = M.Houses[Above];
		const FPt Trap = At(H, TrapU, TrapD), Foot = At(N, TrapU, TrapD);
		ArcMap::FCellar C{ TrapId, Q, Above, Index, Trap, Foot, Trap, Foot, Name };
		const auto Fits = [&](FPt P, float R)
		{
			for (const ArcMap::FPost& O : M.Posts) if (std::hypot(O.X - P.X, O.Y - P.Y) < O.R + R) return false;
			for (const ArcMap::FWall& O : M.Inner) if (SegDist(P, O.A, O.B) < O.T + R) return false;
			return true;
		};
		for (const float A : { 180.f, 150.f, 210.f, 120.f, 240.f, 90.f, 270.f, 60.f, 300.f, 0.f })
		{
			const float Dx = 105.f * std::cos(A * 0.0174533f), Dy = 105.f * std::sin(A * 0.0174533f);
			if (!Fits({ Trap.X + Dx, Trap.Y + Dy }, 46.f) || !Fits({ Foot.X + Dx, Foot.Y + Dy }, 46.f)) continue;
			C.Up = { Trap.X + Dx, Trap.Y + Dy }; C.Down = { Foot.X + Dx, Foot.Y + Dy };
			break;
		}
		M.Cellars.push_back(C);
	}
}

#include "ArcVilleCore.h"

namespace ArcOuest
{
	/** Devant chaque tombe, une place pour quelqu'un qui apporte des fleurs. */
	inline void Graves(FMap& M)
	{
		for (int q = 0; q < int(M.Quarters.size()); ++q) for (const ArcMap::FItem& I : M.Quarters[q].Items)
		{
			if (std::strcmp(I.Name, "tombe") != 0) continue;
			for (const float Turn : { 0.f, 25.f, -25.f, 50.f, -50.f, 75.f, -75.f })
			{
				const float A = (I.Yaw + Turn) * 0.0174533f;
				const FPt P{ I.X + std::cos(A) * 150.f, I.Y + std::sin(A) * 150.f };
				if (!M.Free(P.X, P.Y, 50.f)) continue;
				M.Places.push_back({ ArcMap::EPlace::Tombe, q, -1, P, P, I.Yaw + Turn + 180.f, 0.f });
				break;
			}
		}
	}
	inline void Plan(FMap& M) { FPlanner P{ M }; ArcVille::Plan(P); Graves(M); }
}
