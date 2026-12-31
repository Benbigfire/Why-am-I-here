// Vérifie et prépare la carte du jeu (Source/Arcanes/ArcCarteCore.cpp) sans Unreal. Mode d'emploi : LISEZMOI.md
#include "ArcCarteCore.h"
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcTrainCore.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <string>

using namespace ArcCarte;

static int Failures = 0;
static void Check(bool bOk, const std::string& What) { std::printf("%s  %s\n", bOk ? "ok   " : "ECHEC", What.c_str()); Failures += !bOk; }

static const char* const Quarter[] = { "La grand-place", "Le désert", "Le campement", "Les écuries", "L'église", "Le faubourg", "La rue basse", "Les entrepôts", "Le ravin", "La carrière", "La rivière", "Le ranch", "Les hauteurs" }; // comme UArcOuest::QuarterName
static_assert(sizeof(Quarter) / sizeof(*Quarter) == ArcOuest::Quarters, "un quartier sans nom");

/** Comme AArcArena : les rectangles de la tour. */
static std::vector<FBox> Boxes(const ArcMap::FMap& M)
{
	std::vector<FBox> Out;
	for (int i = 0; i < ArcMap::N; ++i) for (int j = 0; j < ArcMap::N; ++j)
	{
		const float X = i * ArcMap::Cell - ArcMap::Half, Y = j * ArcMap::Cell - ArcMap::Half;
		if (M.At(X + 50, Y + 50) != ArcMap::ECell::Vide) Out.push_back({ X, X + ArcMap::Cell, Y, Y + ArcMap::Cell, 0 });
	}
	for (const ArcMap::FRect& R : M.Water) Out.push_back({ R.X0, R.X1, R.Y0, R.Y1, 1 });
	for (const ArcMap::FRect& R : M.Bridges) Out.push_back({ R.X0, R.X1, R.Y0, R.Y1, 4 });
	for (const ArcMap::FWall& W : M.Inner)
	{
		const int K = std::max(1, int((std::fabs(W.B.X - W.A.X) + std::fabs(W.B.Y - W.A.Y)) / 70.f) + 1);
		for (int k = 0; k <= K; ++k) { const float T = float(k) / K, X = W.A.X + (W.B.X - W.A.X) * T, Y = W.A.Y + (W.B.Y - W.A.Y) * T; Out.push_back({ X - W.T, X + W.T, Y - W.T, Y + W.T, 5 }); }
	}
	return Out;
}

static std::string Quote(const std::string& S) { std::string O = "\""; for (char C : S) { if (C == '"' || C == '\\') O += '\\'; O += C; } return O + "\""; }

static void Write(const std::string& Name, const FPage& P, const std::vector<unsigned char>& Bgra, int N, float Wide)
{
	std::ofstream I(Name + ".ppm", std::ios::binary);
	I << "P6\n" << N << " " << N << "\n255\n";
	for (size_t k = 0; k < Bgra.size(); k += 4) { const char C[3] = { char(Bgra[k + 2]), char(Bgra[k + 1]), char(Bgra[k]) }; I.write(C, 3); }
	std::ofstream J(Name + ".json");
	J << "{\"wide\":" << Wide << ",\"draws\":[";
	bool bFirst = true;
	for (const FDraw& D : Draw(P))
	{
		J << (bFirst ? "" : ",\n") << "{\"k\":" << int(D.What) << ",\"x\":" << D.X << ",\"y\":" << D.Y << ",\"w\":" << D.W << ",\"h\":" << D.H << ",\"c\":[" << int(D.C.R) << "," << int(D.C.G) << "," << int(D.C.B) << "," << int(D.C.A) << "],\"s\":" << Quote(D.S) << ",\"a\":" << D.Align << ",\"o\":" << D.bInk << ",\"i\":" << D.Index << "}";
		bFirst = false;
	}
	J << "]}";
}

struct FCase { std::string Name; std::vector<ArcMap::FPt> Walk; bool bAll = false; float W = 1250, H = 940, Wide = 1920; bool bBare = false; };

static FPage West(const ArcMap::FMap& M, const FView& V, const FSeen& Seen, const std::vector<std::string>& Found, const FCase& C)
{
	FPage P;
	P.W = C.W; P.H = C.H; P.X = (C.Wide - C.W) / 2; P.Y = (1080 - C.H) / 2;
	P.bBare = C.bBare; P.View = V; P.Seen = &Seen;
	for (const FMark& K : Marks(M))
	{
		if (K.bSecret && !Contains(Found, K.Id)) continue;
		P.Marks.push_back(K);
		P.Known.push_back(K.bSecret || Seen.Has(K.P.X, K.P.Y));
		P.bMore |= !P.Known.back();
	}
	for (size_t q = 0; q < M.Quarters.size(); ++q) { const ArcMap::FRect& B = M.Quarters[q].Box; P.Areas.push_back({ Quarter[q], { (B.X0 + B.X1) / 2, (B.Y0 + B.Y1) / 2 }, B }); }
	const ArcMap::FPt Me = C.Walk.back();
	P.Heroes.push_back({ Me.X, Me.Y, 0.5f, 0.86f, { 0x4F, 0xA8, 0xFF }, true, false });
	P.Title = "L'Ouest";
	P.Here = Quarter[ArcOuest::QuarterAt(M, Me.X, Me.Y)];
	P.CloseKey = "M";
	P.Quest = "La pioche du mineur"; P.Task = "Trouver une pioche pour le mineur"; P.bAim = true;
	for (const ArcMap::FLieu& L : M.Lieux) if (!std::strcmp(L.Id, "eolienne")) P.Aim = L.P;
	for (const ArcMap::FLieu& L : M.Lieux) if (!std::strcmp(L.Id, "eolienne") || !std::strcmp(L.Id, "porte_saloon")) P.Crosses.push_back(L.P); // des quêtes du téléphone
	return P;
}

int main(int Num, char** Args)
{
	const std::string To = Num > 1 ? Args[1] : "/tmp";
	ArcMap::FMap M;
	ArcMap::Generate(M, 1, ArcMap::OuestFloor);

	// ----- Les lieux viennent bien du plan -----
	const std::vector<FMark> All = Marks(M);
	std::set<std::string> Icons;
	for (const FMark& K : All) { Icons.insert(K.Icon); std::ifstream F("Art/icones/carte/T_Carte_" + K.Icon + ".png"); if (!F) Check(false, "pas d'image pour l'icône " + K.Icon); }
	size_t Homes = 0;
	for (const ArcMap::FHouse& H : M.Houses) Homes += !std::strncmp(H.Front, "western_maison", 14);
	std::printf("%zu lieux, %zu icônes différentes, %zu bâtiments dont %zu maisons sans icône\n", All.size(), Icons.size(), M.Houses.size(), Homes);
	Check(All.size() >= M.Houses.size() - Homes, "chaque bâtiment qui n'est pas une maison a son icône");
	for (const std::string& I : Icons) { int K = 0; for (const FMark& O : All) K += O.Icon == I && O.bMain; Check(K >= 1, "un nom est écrit pour : " + I); }

	// ----- L'image, et le temps qu'elle prend -----
	const FView V = ViewOf(M, {});
	std::vector<unsigned char> Paint, Shown;
	auto T0 = std::chrono::steady_clock::now();
	PaintWest(M, V, {}, Picture, Paint);
	auto T1 = std::chrono::steady_clock::now();
	FSeen Seen;
	Veil(Paint, V, Seen, Picture, Shown);
	auto T2 = std::chrono::steady_clock::now();
	std::printf("peindre : %.0f ms ; crayon : %.0f ms\n", std::chrono::duration<double, std::milli>(T1 - T0).count(), std::chrono::duration<double, std::milli>(T2 - T1).count());

	// ----- Un lieu secret ne laisse aucune trace -----
	{
		ArcMap::FMap S = M;
		S.Houses.push_back(M.Houses[8]);
		ArcMap::FHouse& H = S.Houses.back();
		H.Id = "antre_essai"; H.Door = { -2600, 200 }; H.Quarter = 0;
		S.Lieux.push_back({ "socle_essai", "Un socle", 0, { 2600, 1200 } });
		S.Notes.push_back({ "antre_essai", nullptr, true }); S.Notes.push_back({ "socle_essai", nullptr, true }); S.Notes.push_back({ "socle_essai", "lieu", false });
		std::vector<unsigned char> With, After;
		PaintWest(S, V, {}, Picture, With);
		PaintWest(S, V, { "antre_essai" }, Picture, After);
		Check(With == Paint, "un bâtiment secret : l'image est exactement la même que sans lui");
		Check(After != Paint, "trouvé, il est dessiné");
		int Secret = 0;
		for (const FMark& K : Marks(S)) Secret += K.bSecret;
		for (const FMark& K : All) Secret -= K.bSecret; // ceux que le plan a déjà
		Check(Secret == 2 && Marks(S).size() == All.size() + 2, "le bâtiment et le lieu secrets sont signalés comme tels");
		Check(FindNear(S, {}, 2600, 3000).empty() && FindNear(S, {}, 2600, 1500) == std::vector<std::string>{ "socle_essai" }, "on ne le trouve que de tout près");
		Check(FindNear(S, { "socle_essai" }, 2600, 1500).empty(), "une seule fois");
		Check(FindNear(S, { "Socle_ESSAI" }, 2600, 1500).empty() && !Hides(S, { "SOCLE_essai" }, 2600, 1300), "un nom relu avec d'autres majuscules est le même");
		Check(Hides(S, {}, 2600, 1300) && !Hides(S, { "socle_essai" }, 2600, 1300) && !Hides(S, {}, 0, 0), "ce qui est chez lui est caché aussi");
	}

	// ----- L'antre du sage : rien avant qu'on le trouve, puis son icône -----
	{
		ArcMap::FMap S = M;
		S.Houses.erase(std::remove_if(S.Houses.begin(), S.Houses.end(), [](const ArcMap::FHouse& H) { return !std::strcmp(H.Id, "sage_tete"); }), S.Houses.end());
		std::vector<unsigned char> Without, With;
		PaintWest(S, V, {}, Picture, Without);
		PaintWest(M, V, { "sage_tete" }, Picture, With);
		Check(S.Houses.size() + 1 == M.Houses.size() && Without == Paint && With != Paint, "l'antre du sage n'est dessiné qu'une fois trouvé");
		FSeen Everything;
		Everything.Clear(500); Everything.Look(0, 0, 40000);
		const FCase C{ "sage", { { 700, -250 } }, true };
		auto Shows = [&](const std::vector<std::string>& Found) { int K = 0; for (const FDraw& D : Draw(West(M, V, Everything, Found, C))) K += (D.What == FDraw::Icon && D.S == "sage") + (D.What == FDraw::Text && D.S == "Chez le sage"); return K; };
		Check(Shows({}) == 0 && Shows({ "sage_tete" }) == 2, "son icône et son nom aussi");
		std::vector<unsigned char> Lit;
		Veil(With, V, Everything, Picture, Lit);
		Write(To + "/carte_sage", West(M, V, Everything, { "sage_tete" }, C), Lit, Picture, C.Wide);
		for (const FMark& K : All) if (K.bSecret) std::printf("secret : %s (%s)\n", K.Id.c_str(), K.Icon.c_str());
	}

	// ----- Ce qui a été vu se sauvegarde -----
	Seen.Look(300, -400, SeeAt);
	FSeen Again;
	Again.Load(Seen.Keep());
	Check(Again.On == Seen.On && !Seen.Look(300, -400, SeeAt), "relu, ce qui a été vu est le même");
	Again.Load({ -5, 1 << 20 });
	Check(Again.Keep().empty(), "une sauvegarde abîmée ne casse rien");

	// ----- Les pages -----
	const FCase Cases[] = { { "debut", { { -700, 250 }, { 300, -500 }, { 1300, 700 } } }, { "exploree", { { -700, 250 }, { 0, -3000 }, { 0, -6500 }, { 2500, -6500 }, { 6500, -6000 }, { 6000, -2000 }, { 3000, 200 }, { 0, 3000 }, { 0, 6500 }, { 1500, 8000 }, { -300, 9500 } } },
		{ "tout", { { 700, -250 } }, true }, { "deck", { { 700, -250 } }, true, 1250, 940, 1728 }, { "carnet", { { 700, -250 }, { -700, 250 }, { 0, -3000 }, { 0, -6500 } }, false, 1250, 934, 1728, true } };
	for (const FCase& C : Cases)
	{
		Seen.Clear(500);
		for (size_t k = 0; k < C.Walk.size(); ++k) for (int s = 0; s <= 20; ++s)
		{
			const ArcMap::FPt A = C.Walk[k ? k - 1 : 0], B = C.Walk[k];
			Seen.Look(A.X + (B.X - A.X) * s / 20, A.Y + (B.Y - A.Y) * s / 20, SeeAt);
		}
		if (C.bAll) Seen.Look(0, 0, 40000);
		Veil(Paint, V, Seen, Picture, Shown);
		const FPage P = West(M, V, Seen, {}, C);
		Write(To + "/carte_" + C.Name, P, Shown, Picture, C.Wide);
		// chaque nom attendu est écrit, et rien ne sort de la page
		std::set<std::string> Want, Have;
		for (size_t k = 0; k < P.Marks.size(); ++k) if (P.Known[k] && P.Marks[k].bMain) Want.insert(P.Marks[k].Name);
		bool bIn = true;
		for (const FDraw& D : Draw(P))
		{
			if (D.What == FDraw::Text) Have.insert(D.S);
			if (D.What == FDraw::Icon || D.What == FDraw::Face) bIn &= D.X - D.W / 2 > P.X && D.X + D.W / 2 < P.X + P.W && D.Y - D.W / 2 > P.Y - 8 && D.Y + D.W / 2 < P.Y + P.H;
		}
		std::string Lost;
		for (const std::string& W : Want) if (!Have.count(W)) Lost += " " + W + ",";
		Check(Lost.empty(), C.Name + " : chaque lieu a son nom, sur la carte ou à droite" + Lost);
		Check(bIn, C.Name + " : rien ne sort de la page");
		// le même nom ne s'écrit pas deux fois (sauf dans « Tu es ici »)
		std::string Twice;
		std::set<std::string> Once;
		for (const FDraw& D : Draw(P)) if (D.What == FDraw::Text && D.S != P.Here && !Once.insert(D.S).second) Twice += " " + D.S + ",";
		Check(Twice.empty(), C.Name + " : aucun nom en double" + Twice);
	}

	// ----- La tour -----
	for (int Floor = 1; Floor <= 5; Floor += 2)
	{
		ArcMap::FMap T;
		ArcMap::Generate(T, 7, Floor);
		const std::vector<FBox> B = Boxes(T);
		const FView W = ViewOf(T, B);
		PaintRooms(B, W, Picture, Paint);
		Seen.Clear(150);
		for (int r = 0; r < 3; ++r) { const ArcMap::FRect& R = T.Box[r]; for (float X = R.X0; X < R.X1; X += 300) for (float Y = R.Y0; Y < R.Y1; Y += 300) Seen.Look(X, Y, 400); }
		Veil(Paint, W, Seen, Picture, Shown);
		FPage P;
		P.X = 335; P.Y = 70; if (Floor == 5) { P.X = 20; P.W = 920; } P.View = W; P.Title = "Les canaux"; P.Here = "Étage " + std::to_string(Floor) + ", salle 3"; P.CloseKey = "M";
		P.Marks = { { "tresor", "Trésor", "", T.Chest, true, false }, { "porte", "Porte", "", T.Gates[2].P, true, false } }; P.Known = { true, true };
		P.bWay = true; P.Way = T.Gates[2].P;
		const ArcMap::FRect& R = T.Box[2];
		P.Heroes = { { (R.X0 + R.X1) / 2, (R.Y0 + R.Y1) / 2, 1, 0, { 0x4F, 0xA8, 0xFF }, true, false }, { (R.X0 + R.X1) / 2 - 300, (R.Y0 + R.Y1) / 2 + 300, 1, 0, { 0xFF, 0x8C, 0x3C }, false, false } };
		P.Foes = { { (R.X0 + R.X1) / 2 + 300, (R.Y0 + R.Y1) / 2 - 400 } };
		Write(To + "/carte_tour" + std::to_string(Floor), P, Shown, Picture, Floor == 5 ? 960.f : 1920.f); // l'étage 5 : une moitié d'écran coupé
	}
	// ----- Le village, puis le train : tout se voit et rien ne sort -----
	for (const int Floor : { ArcMap::VillageFloor, ArcMap::TrainFloor })
	{
		const bool bTrain = Floor == ArcMap::TrainFloor;
		ArcMap::FMap T;
		ArcMap::Generate(T, 7, Floor);
		std::vector<FBox> B = Boxes(T);
		if (bTrain)
		{
			B.clear(); // comme AArcArena
			for (const ArcTrain::FCar& C : ArcTrain::Train)
			{
				B.push_back({ -ArcTrain::HalfWide, ArcTrain::HalfWide, C.Rear, C.Front(), 0 });
				if (C.High()) B.push_back({ C.bDeck ? ArcTrain::DeckX : -ArcTrain::HalfWide, ArcTrain::HalfWide, C.Rear, C.Front(), 4 });
			}
		}
		const FView W = ViewOf(T, B);
		PaintRooms(B, W, Picture, Paint);
		Seen.Clear(150);
		Seen.Look(0, 0, bTrain ? 3000.f : 2500.f);
		Veil(Paint, W, Seen, Picture, Shown);
		FPage P;
		P.X = 335; P.Y = 70; P.View = W; P.Title = bTrain ? "Le train" : "Le village"; P.CloseKey = "M"; P.Seen = &Seen;
		for (const FMark& K : Marks(T)) { P.Marks.push_back(K); P.Known.push_back(Seen.Has(K.P.X, K.P.Y)); Check(K.P.X > W.X0 && K.P.X < W.X0 + W.Side && K.P.Y > W.Y0 && K.P.Y < W.Y0 + W.Side, "sur la carte : " + K.Name); }
		P.Heroes = { { 0, 0, 1, 0, { 0x4F, 0xA8, 0xFF }, true, false } };
		P.Foes = { { 0, 700 } };
		Write(To + (bTrain ? "/carte_train" : "/carte_village"), P, Shown, Picture, 1920.f);
	}
	std::printf("%d échec(s)\n", Failures);
	return Failures;
}
