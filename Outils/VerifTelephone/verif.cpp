// Vérifie le téléphone du sage sans Unreal : la lecture du fichier, le fil sans fin, les gestes, ce qui est dessiné.
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I../../Source/Arcanes verif.cpp -o /tmp/verif_tel
//   /tmp/verif_tel ../../Content/Arc/Textes/telephone.txt ../../Content/Arc/Telephone     dit aussi ce qui ne va pas dans ces fichiers
//   /tmp/verif_tel dessin telephone.txt manette 1500                                      ce qu'il faut dessiner, pour apercu.py
#include "ArcQueteCore.h"
#include "ArcTelephoneCore.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
using namespace ArcTel;
struct FBox { float X0, Y0, X1, Y1; };
static int Bad = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What); } }
static std::string Load(const char* F) { std::ifstream I(F, std::ios::binary); return { std::istreambuf_iterator<char>(I), {} }; }
static int Size = 0; // taille des petits textes, comme dans Confort
static float Wide(const std::string& S, float Px) { return float(ArcParole::Letters(S)) * ArcConfort::TextPx(Px, Size) * 0.53f; } // à peu près Roboto Bold
/** Aucun texte ne sort de l'écran du téléphone, aucun n'en recouvre un autre. */
static bool Tidy(const FBook& B)
{
	FFeed F;
	F.TextSize = Size;
	F.Open(B, {}, 11, 0, {});
	for (int k = 0; k < 60; ++k)
	{
		for (int i = 0; i < 60; ++i) F.Tick(1 / 60.f, Wide, 1);
		const float X0 = (1728.f - PhoneW) / 2 + ScreenX, X1 = X0 + ScreenW;
		std::vector<FBox> Seen;
		for (const FDraw& D : F.Draws(1728.f, true))
		{
			if (D.What != FDraw::Text || D.X < X0 || D.X > X1) continue;
			const float H = ArcConfort::TextPx(D.H, Size), W = D.W > 0 ? std::min(D.W, Wide(D.S, D.H)) : Wide(D.S, D.H);
			const FBox R{ D.X - W * D.Align, D.Y - H * 0.42f, D.X + W * (1 - D.Align), D.Y + H * 0.42f };
			if (R.X0 < X0 - 1 || R.X1 > X1 + 1) { printf("  dehors : %s\n", D.S.c_str()); return false; }
			if (D.S == "Pousse-Pouce") continue; // l'en-tête passe devant le fil
			for (const FBox& O : Seen) if (R.X0 < O.X1 && O.X0 < R.X1 && R.Y0 < O.Y1 && O.Y0 < R.Y1) { printf("  recouvert : %s\n", D.S.c_str()); return false; }
			Seen.push_back(R);
		}
		F.Wheel(3.f);
	}
	return true;
}

int main(int C, char** V)
{
	if (C >= 5 && std::string(V[1]) == "dessin")
	{
		FFeed F;
		if (std::getenv("ARC_TEXTE")) F.TextSize = Size = std::atoi(std::getenv("ARC_TEXTE")); // 2 : « Très grands »
		const FBook B = Read(Load(V[2]));
		std::set<std::string> Trails;
		if (std::getenv("ARC_PISTE")) for (const FPost& P : B.Posts) if (P.Id == std::getenv("ARC_PISTE")) Trails.insert(P.Trail); // une publication qui mène à une quête : apercu.py la montre
		F.Open(B, { "lave" }, 11, 0, Trails);
		for (int i = 0; i < 90; ++i) F.Tick(1 / 60.f, Wide, 1);
		if (C > 5) F.Haunt(std::atoi(V[5])); // en plus : le degré du noir
		F.Wheel(float(std::atof(V[4])) / WheelStep);
		for (int i = 0; i < 240; ++i) F.Tick(1 / 60.f, Wide, 1);
		for (int k = 0; k < 40 && !Trails.empty() && !F.IsTrail(F.Looked()); ++k) { F.Step(1); for (int i = 0; i < 90; ++i) F.Tick(1 / 60.f, Wide, 1); }
		for (const FDraw& D : F.Draws(1728.f, std::string(V[3]) == "manette")) printf("%d\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%f\t%d\t%s\n", D.What, D.X, D.Y, D.W, D.H, D.C.R, D.C.G, D.C.B, D.C.A, D.V0, D.V1, D.Align, D.bInk, D.S.c_str());
		return 0;
	}
	{
		const FBook B = Read("\xEF\xBB\xBF@bob : Ancien\r\n@os : os\r\n[Lave] bob\r\nphoto : lave\r\nj'aime : 1204\r\nDeux : trois.\r\nFin !\r\n> os : Salut : toi\r\n[mot] os\nBonjour\n");
		Check(B.Notes.empty() && B.Posts.size() == 2 && B.Faces.at("bob") == "ancien", "lecture simple");
		Check(B.Posts[0].Id == "lave" && B.Posts[0].Photo == "lave" && B.Posts[0].Likes == 1204 && B.Posts[0].Text == "Deux\xC2\xA0: trois.\nFin\xC2\xA0!" , "photo, nombre, légende avec deux-points");
		Check(B.Posts[0].Coms.size() == 1 && B.Posts[0].Coms[0].Who == "os" && B.Posts[1].Photo.empty(), "commentaire, message sans photo");
		const FBook E = Read("perdu\n[A b] x\nsauté\n[un] x\nphoto : Été.jpg\nj'aime : beaucoup\n> sans\n[un] x\n@a b\n[vide] x\n");
		const auto Has = [&E](const char* L) { return std::any_of(E.Notes.begin(), E.Notes.end(), [L](const std::string& N) { return N.rfind(L, 0) == 0; }); };
		for (const char* L : { "ligne 1 ", "ligne 2 ", "ligne 5 ", "ligne 6 ", "ligne 7 ", "ligne 8 ", "ligne 9 ", "ligne 10 " }) Check(Has(L), L);
		Check(!Has("ligne 3 "), "une seule remarque par erreur");
		Check(Read("").Posts.empty() && Count(1204051) == "1\xC2\xA0" "204\xC2\xA0" "051" && Count(12) == "12", "fichier vide, nombres");
	}
	for (int Num = 0; Num <= 7; ++Num)
	{
		FBook B;
		for (int i = 0; i < Num; ++i) { FPost P; P.Id = "p" + std::to_string(i); P.Who = "x"; P.Text = "Un message assez long pour prendre plusieurs lignes."; if (i % 2) P.Photo = "f" + std::to_string(i); if (i % 3) P.Coms.push_back({ "un_compte_long", "Une réponse un peu plus longue que la place qui reste." }); B.Posts.push_back(P); }
		FFeed F;
		F.Open(B, {}, 1234u + unsigned(Num));
		Check(F.Looked() == -1 && F.HeartAt(0, 0, 1728) == -1, "ouvert, rien n'est encore rangé");
		F.Step(1); F.Like(0); // avant la première image
		F.Tick(0.016f, Wide, 1);
		if (!Num) { Check(!F.Draws(1728, true).empty(), "vide : un mot quand même"); F.Stick(1); F.Tick(1, Wide, 1); continue; }
		for (int i = 0; i < 120; ++i) F.Tick(1 / 60.f, Wide, 1);
		F.Step(-1);
		for (int i = 0; i < 120; ++i) F.Tick(1 / 60.f, Wide, 1);
		Check(F.GetAt() == 0.0, "rien avant la première");
		F.Step(1);
		for (int i = 0; i < 120; ++i) F.Tick(1 / 60.f, Wide, 1);
		const double One = F.GetAt();
		Check(One > 100 && F.Looked() == 1, "croix du bas : la suivante, calée");
		F.Step(-1);
		for (int i = 0; i < 120; ++i) F.Tick(1 / 60.f, Wide, 1);
		Check(F.GetAt() == 0.0, "croix du haut : la précédente");
		// dix minutes de défilement, à 30 images par seconde
		F.Stick(1.f);
		size_t Most = 0;
		for (int i = 0; i < 18000; ++i)
		{
			F.Tick(1 / 30.f, Wide, i < 9000 ? 1.f : 2.f);
			if (i % 40) continue;
			Most = std::max(Most, F.Wanted().size());
			for (const FDraw& D : F.Draws(1728, true)) if (D.What == FDraw::Image && D.S != "cadre.png") Check(D.Y >= 20 + ScreenY + HeadH - 0.1f && D.Y + D.H <= 20 + ScreenY + ScreenH + 0.1f && D.V0 >= -1e-4 && D.V1 <= 1.0001 && D.V1 > D.V0, "les images restent dans l'écran du téléphone");
		}
		Check(F.GetAt() > 600000, "ça ne finit jamais");
		Check(Most <= 3 + 14, "peu d'images à la fois");
		// la suite, avec un fil neuf : dix minutes plus tôt, le noir n'est pas encore venu
		F.Open(B, {}, 77u + unsigned(Num));
		F.Stick(1.f);
		for (int i = 0; i < 90; ++i) F.Tick(1 / 30.f, Wide, 2);
		F.Stick(0.f);
		const double Let = F.GetAt();
		for (int i = 0; i < 300; ++i) F.Tick(1 / 60.f, Wide, 2);
		const double Done = F.GetAt();
		F.Tick(1 / 60.f, Wide, 2);
		Check(Done > Let + 100 && F.GetAt() == Done, "lâché, il glisse puis s'arrête");
		const int Look = F.Looked();
		const size_t Before = F.Liked.size();
		Check(F.Like(Look) != (Before == 1 && F.Liked.empty()) , "aimer");
		F.Like(Look);
		Check(F.Liked.size() == Before, "aimer deux fois : plus rien");
	}
	{
		FBook B = Read("[a] x\nun\n[b] x\ndeux\n[c] x\ntrois\n[p] x\npub\nAchetez.\n[q] x\nPub\nEncore.\n[r] x\npub : le mot reste\n");
		Check(B.Posts[3].bAd && B.Posts[3].Text == "Achetez." && B.Posts[4].bAd && !B.Posts[0].bAd && !B.Posts[5].bAd && !B.Posts[5].Text.empty(), "une ligne « pub »");
		for (unsigned Seed = 1; Seed < 40; ++Seed)
		{
			FFeed F;
			F.Open(B, {}, Seed * 7919u);
			F.Tick(0.016f, Wide, 1);
			F.Wheel(400.f);
			for (int i = 0; i < 200; ++i) F.Tick(1 / 60.f, Wide, 1);
			int Since = 0, Num = 0;
			for (int i = 0; i < F.NumShown(); ++i)
			{
				if (!F.IsAd(i)) { ++Since; Check(Since <= AdMax, "une pub de temps en temps"); continue; }
				Check(Since >= AdMin, "jamais deux pubs trop proches, ni au début");
				Since = 0; ++Num;
			}
			Check(Num > 10, "les pubs passent");
		}
		const FBook K = Read("@x : os\n[a] x\nfond : Bleu\nun\n[b] x\nfond : lave\ndeux\n[c] x\nfond : bleu clair\ntrois\n");
		Check(K.Posts[0].Back == "bleu" && !IsPicture("bleu") && IsPicture(K.Posts[1].Back) && !IsPicture("") && K.Notes.size() == 1, "fonds");
		FFeed G;
		G.Open(K, {}, 3);
		G.Tick(0.016f, Wide, 1);
		Check(G.Wanted().count("fond_lave.jpg") == 1 && G.Wanted().count("fond_bleu.jpg") == 0, "l'image du fond arrive");
		for (FPost& P : B.Posts) P.bAd = true;
		FFeed F;
		F.Open(B, {}, 5);
		F.Tick(0.016f, Wide, 1);
		Check(F.NumShown() > 3, "rien que des pubs : elles défilent quand même");
	}
	{
		// le carré noir : quelqu'un qui passe à la suivante toutes les trois secondes, pendant vingt-cinq minutes
		FBook B;
		for (int i = 0; i < 30; ++i) { FPost P; P.Id = "p" + std::to_string(i); P.Who = "x"; P.Text = "Un message."; if (i % 2) P.Photo = "f"; B.Posts.push_back(P); }
		for (unsigned Try = 1; Try <= 12; ++Try)
		{
			FFeed F;
			F.Open(B, {}, Try * 7919u);
			F.Tick(0.016f, Wide, 1);
			int Dark[5] = {}, Quiet = 0, Longest = 0, Faded = 0, Deep = 0, Was = -1;
			float First = -1.f, Scream = -1.f, White = 0.f, Before = 0.f;
			int Cries = 0, Flashes = 0;
			bool bJump = false;
			for (int i = 0; i < 1500 * 20; ++i)
			{
				if (i % 60 == 59) F.Step(1);
				F.Tick(0.05f, Wide, 1);
				const int Look = F.Looked();
				if (F.IsDark(Look) && !F.IsGone(Look)) { ++Dark[i / 6000]; if (First < 0.f) First = float(i) * 0.05f; Quiet = 0; }
				else Longest = std::max(Longest, ++Quiet);
				if (Was >= 0 && F.IsDark(Was) && F.IsGone(Was)) ++Faded;
				Was = Look;
				if (F.TakeCry()) { ++Cries; Scream = 0.f; } else if (Scream >= 0.f) Scream += 0.05f;
				if (F.TakeDeep())
				{
					++Deep;
					bool bLeft = false;
					for (int k = 0; k < F.NumShown(); ++k) bLeft |= F.IsDark(k) && !F.IsGone(k);
					Check(!bLeft && !F.IsDark(F.Looked()) && F.Looked() >= 0, "hop : plus rien de noir, une vraie publication");
					Check(Scream > CryTime - 0.1f && Scream < CryTime + 0.15f, "le cri dure juste ce qu'il faut");
					Scream = -1.f;
				}
				White = 0.f;
				for (const FDraw& D : F.Draws(1728, true)) if (D.What == FDraw::Rect && D.W > 1700 && D.C.R > 0.9f) White = D.C.A;
				Check(White <= FlashPeak, "le flash reste doux");
				if (White > 0.f && Before <= 0.f) ++Flashes;
				Before = White;
				if (F.IsDark(Look) && F.Like(Look)) bJump = true;
				for (const FDraw& D : F.Draws(1728, true)) if (D.What == FDraw::Image && (D.V0 < -1e-4 || D.V1 > 1.0001)) bJump = true;
			}
			Check(First >= DarkFirst && First < DarkFirst + 60.f, "le noir ne vient pas avant longtemps");
			Check(Dark[4] > Dark[0] * 3 && Dark[4] > 0, "plus on reste, plus il vient");
			Check(Dark[4] < 6000 * 0.8, "ça redevient normal");
			Check(Deep >= 1 && Faded > 0, "le bout du noir, et des noirs qui s'effacent");
			Check(Cries == Deep && Flashes == Deep, "un cri et un seul flash à chaque fois");
			Check(!bJump, "le noir ne s'aime pas, et reste dans l'écran");
			if (Try == 1) printf("noir : première fois à %.0f s, part du temps par 5 min %d %d %d %d %d %%, %d fois au bout\n", double(First), Dark[0] / 60, Dark[1] / 60, Dark[2] / 60, Dark[3] / 60, Dark[4] / 60, Deep);
			// à toute vitesse : on ne peut pas le passer
			for (int How = 0; How < 3; ++How)
			{
				F.Open(B, {}, Try * 31u);
				F.Tick(0.016f, Wide, 1);
				F.Haunt(DarkStages - 1);
				bool bHeld = false, bDone = false;
				int Lock = 0;
				double Still = 0.0;
				for (int i = 0; i < 60 * 40 && !bDone; ++i)
				{
					if (How == 0) F.Stick(1.f); else if (How == 1) F.Wheel(9.f); else if (i % 4 == 0) F.Step(1);
					F.Tick(1 / 60.f, Wide, 1);
					if (F.IsHeld()) { ++Lock; bHeld = true; if (Lock == 60) Still = F.GetAt(); if (Lock > 60) Check(std::fabs(F.GetAt() - Still) < 1.0 && F.IsDark(F.Looked()), "pris sur lui, rien ne défile"); }
					bDone = F.TakeDeep();
				}
				Check(bHeld && bDone && Lock > 60 * 2.2 && Lock < 60 * 2.5, "impossible de passer le carré noir, puis il nous rend");
				F.Stick(0.f);
				F.Tick(1 / 60.f, Wide, 1);
				Check(!F.IsHeld(), "libre après");
			}
			// sans le flash
			F.Open(B, {}, Try);
			F.bFlash = false;
			F.Tick(0.016f, Wide, 1);
			F.Haunt(DarkStages - 1);
			bool bWhite = false, bEnd = false;
			for (int i = 0; i < 3000; ++i)
			{
				if (i % 40 == 39) F.Step(1);
				F.Tick(0.05f, Wide, 1);
				bEnd |= F.TakeDeep();
				for (const FDraw& D : F.Draws(1728, true)) bWhite |= D.What == FDraw::Rect && D.W > 1700 && D.C.R > 0.9f;
			}
			Check(bEnd && !bWhite, "flash coupé dans les options");
			F.bFlash = true;
			// posé sur une table : rien
			F.Open(B, {}, Try);
			for (int i = 0; i < 1500 * 5; ++i) F.Tick(0.2f, Wide, 1);
			Check(F.GetSeen() == 0, "oublié sur une table, le noir ne vient pas");
		}
	}
	{
		// les pistes de quête
		FBook B = Read("@x : os\n[a] x\nUn\n[b] x\nDeux\n[c] x\nTrois\n[d] x\npub\nQuatre\n[p] x\npiste : Quete_P\nCinq\n[q] x\npiste : quete_q\nSix\n");
		Check(B.Notes.empty() && B.Posts[4].Trail == "quete_p", "une ligne piste");
		Check(!Read("@x : os\n[a] x\npiste : pas bon\nUn").Notes.empty() && !Read("@x : os\n[a] x\npub\npiste : a\nUn").Notes.empty(), "piste illisible, ou dans une pub");
		for (unsigned Try = 1; Try < 30; ++Try) for (const std::set<std::string>& Can : { std::set<std::string>{}, { "quete_p" }, { "quete_p", "quete_q" } })
		{
			FFeed F;
			F.Open(B, {}, Try, 0, Can);
			std::set<std::string> Followed;
			int First = -1, Late = 0;
			for (int i = 0; i < 60; ++i)
			{
				for (int k = 0; k < 30; ++k) F.Tick(1 / 30.f, Wide, 1);
				const int L = F.Looked();
				if (F.IsTrailOpen(L))
				{
					if (First < 0) First = L;
					float X = -1, Y = -1; // le bouton, là où il est dessiné
					for (const FDraw& D : F.Draws(1728, true)) if (D.What == FDraw::Text && D.S == "Suivre la piste" && D.Align == 0.5f) { X = D.X; Y = D.Y; }
					Check(X > 0 && F.TrailAt(X, Y, 1728) == L && F.HeartAt(X, Y, 1728) == -1 && F.TrailAt(X - 200, Y, 1728) == -1, "le bouton est sous la souris, pas sur le coeur");
					const std::string Id = F.Follow(L);
					Check(Can.count(Id) && Followed.insert(Id).second, "suivie une seule fois");
					Check(F.Follow(L).empty() && F.IsTrail(L) && !F.IsTrailOpen(L), "le bouton dit : sur ta carte");
				}
				else if (F.IsTrail(L)) ++Late;
				F.Step(1);
			}
			Check(Followed == Can && Late == 0, "chaque piste passe, et plus après qu'on l'a suivie");
			Check(Can.empty() || (First >= TrailFirst && First <= TrailFirst + 3), "la première arrive tôt");
		}
		FBook Only; for (int i = 0; i < 2; ++i) { FPost P; P.Id = "p" + std::to_string(i); P.Who = "x"; P.Text = "Un"; P.Trail = "q"; Only.Posts.push_back(P); }
		FFeed F; F.Open(Only, {}, 3); F.Tick(0.1f, Wide, 1); F.Step(1); F.Tick(0.1f, Wide, 1);
		Check(F.NumShown() > 2 && F.Follow(0).empty(), "rien que des pistes fermées : il défile quand même");
	}
	if (C > 1)
	{
		const FBook B = Read(Load(V[1]));
		{
			// chaque piste mène à une quête « donnée par : téléphone », et chacune de ces quêtes a sa publication
			const ArcQuete::FBook Q = ArcQuete::Read(Load((std::filesystem::path(V[1]).parent_path() / "quetes.txt").string().c_str()));
			for (const FPost& P : B.Posts) if (!P.Trail.empty()) { const ArcQuete::FQuest* T = Q.Find(P.Trail); Check(T && T->ByPhone(), ("[" + P.Id + "] : pas de quête du téléphone " + P.Trail).c_str()); }
			for (const ArcQuete::FQuest& T : Q.Quests) if (T.ByPhone()) Check(std::any_of(B.Posts.begin(), B.Posts.end(), [&T](const FPost& P) { return P.Trail == T.Id; }), ("aucune publication ne mène à " + T.Id).c_str());
		}
		for (const std::string& N : B.Notes) printf("%s, %s\n", V[1], N.c_str());
		Check(!B.Posts.empty(), "le fichier a des publications");
		if (C > 2)
		{
			std::set<std::string> Need{ "cadre.png", "coeur.png", "coeur_plein.png" };
			for (const auto& [Who, Face] : B.Faces) Need.insert("visage_" + Face + ".png");
			for (const FPost& P : B.Posts) { if (!P.Photo.empty()) Need.insert(P.Photo + ".jpg"); else if (IsPicture(P.Back)) Need.insert("fond_" + P.Back + ".jpg"); }
			for (int i = 0; i < DarkPictures; ++i) Need.insert("noir_" + std::to_string(i) + ".jpg");
			for (const std::string& N : Need) if (!std::filesystem::exists(std::filesystem::path(V[2]) / N)) { ++Bad; printf("FAUTE : image absente, %s\n", N.c_str()); }
		}
		for (Size = 0; Size < 3; ++Size) Check(Tidy(B), "les textes agrandis restent dans l'écran, sans se recouvrir");
		Size = 0;
		printf("%zu publications, %zu comptes, %zu remarques\n", B.Posts.size(), B.Faces.size(), B.Notes.size());
	}
	printf(Bad ? "%d FAUTES\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
