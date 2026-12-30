// Vérifie les dialogues sans Unreal : la lecture du fichier, le choix de la conversation, l'enchaînement des bulles.
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/verif_parole
//   /tmp/verif_parole ../../Content/Arc/Textes/dialogues.txt      dit aussi ce qui ne va pas dans ce fichier
#include "ArcMapCore.h"
#include "ArcIndiceCore.h"
#include "ArcOuestCore.h"
#include "ArcParoleCore.h"
#include "ArcPassantCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <set>
using namespace ArcParole;
static int Bad = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What); } }
static bool Has(const FBook& B, const char* Row) { for (const std::string& L : B.Notes) if (L.rfind(Row, 0) == 0) return true; return false; }

int main(int C, char** V)
{
	std::set<std::string> Told;
	auto Heard = [&Told](const std::string& K) { return Told.count(K) > 0; };
	{
		const FBook B = Read("\xEF\xBB\xBF# rien\r\n[Barman]  Le barman \r\n> un\r\nBonjour !\r\n  Deux.\r\n\r\n> deux apr\xC3\xA8s sherif.salut, un\nTrois\n> toujours\nA\n> toujours\nB\n[sherif] Le sh\xC3\xA9rif\n> salut\nHalte");
		Check(B.Notes.empty() && B.Speakers.size() == 2 && B.Speakers[0].Name == "Le barman", "lecture simple");
		const FSpeaker& S = *B.Find("barman");
		Check(S.Talks.size() == 4 && S.Talks[0].Lines.size() == 2 && S.Talks[0].Lines[0] == "Bonjour\xC2\xA0!" && S.Talks[0].Lines[1] == "Deux.", "bulles et espace insecable");
		Check(S.Talks[1].After.size() == 2 && S.Talks[1].After[1] == "barman.un", "apres : le personnage est sous-entendu");
		Check(Pick(S, Heard, 0)->Id == "un", "la premiere d'abord");
		Told.insert("barman.un");
		Check(Pick(S, Heard, 0)->Lines[0] == "A" && Pick(S, Heard, 1)->Lines[0] == "B" && Pick(S, Heard, 2)->Lines[0] == "A", "toujours, a tour de role");
		Told.insert("sherif.salut");
		Check(Pick(S, Heard, 0)->Id == "deux", "la suite s'ouvre");
		Check(Pick(*B.Find("sherif"), Heard, 5)->Id == "salut", "sans toujours, il repete la derniere");
	}
	{
		// chaque erreur est notée à sa ligne, et le reste du fichier marche encore
		const FBook B = Read("perdue\n> seule\nx\n[pas bon] X\n> a\nz\n[ok] Lui\nperdue\n> \xC3\xA9t\xC3\xA9\nx\n> a\nBien\n> a\ndouble\n> b avant a\nx\n> c apres nulle.part\nx\n> vide\n[ok] Encore\n> d\nx\n[sans_nom]\n> e\nFin");
		for (const char* R : { "ligne 1 ", "ligne 2 ", "ligne 4 ", "ligne 8 ", "ligne 9 ", "ligne 13 ", "ligne 15 ", "ligne 17 ", "ligne 19 ", "ligne 20 ", "ligne 23 " }) Check(Has(B, R), R);
		Check(B.Notes.size() == 11, "une seule remarque par erreur");
		const FSpeaker* S = B.Find("ok");
		Check(S && S->Talks[0].Lines.size() == 1 && Pick(*S, Heard, 0)->Lines[0] == "Bien" && B.Find("sans_nom")->Talks[0].Lines[0] == "Fin", "le reste marche");
		Check(Pick(FSpeaker{}, Heard, 0) == nullptr, "rien a dire");
	}
	{
		Check(Read("[a] Sh\xE9rif \x9C\n> b\nx").Speakers[0].Name == "Sh\xC3\xA9rif \xC5\x93", "fichier ANSI");
		Check(Typeset("\xC2\xAB a \xC2\xBB : b ?") == "\xC2\xAB\xC2\xA0" "a\xC2\xA0\xC2\xBB\xC2\xA0: b\xC2\xA0?", "guillemets");
		Check(Read("").Speakers.empty() && Read("[").Notes.size() == 1 && Read(">").Notes.size() == 1 && Read("\n\n#").Notes.empty(), "fichiers presque vides");
		// n'importe quoi ne le fait jamais tomber
		unsigned S = 7; const char Set[] = "[]>#. ,ab\n\n\xC3\xA9\x80\xFF toujours";
		for (int k = 0; k < 20000; ++k) { std::string T; for (int i = 0; i < 60; ++i) { S = S * 1664525u + 1013904223u; T += Set[(S >> 16) % (sizeof Set - 1)]; } const FBook B = Read(T); for (const FSpeaker& P : B.Speakers) Pick(P, Heard, k); }
	}
	{
		FSpeaker S; S.Id = "x"; S.Name = "X"; FTalk T; T.Id = "t"; T.Lines = { "1", "2" };
		FScene E;
		Check(!E.IsOn() && !E.IsResting(0), "au repos");
		E.Start(S, T, 10); Check(E.IsOn() && !E.IsLast() && E.Key == "x.t", "premiere bulle");
		E.Press(10.1); Check(E.At == 0, "un double appui ne saute rien");
		E.Press(10.5); Check(E.IsLast(), "derniere bulle");
		E.Press(11); Check(!E.IsOn() && E.IsResting(11.3) && !E.IsResting(11.7), "fin, puis un repos");
		T.bAlways = true; E.Start(S, T, 20); Check(E.Key.empty(), "toujours n'est pas retenue"); E.Stop(21); Check(!E.IsOn(), "quitter");
	}
	{
		// les gestes, les murmures, sans argent, et la pate
		const FBook B = Read("[a] A\n> toujours\nUn pet ?\n* payer 2\n* bruit pet\nMerci.\n* recevoir 1\n> toujours\nIl y a {pate}.\n> sans_argent\nRien ?\n> murmure eglise\nMmh\nAmen\n> murmure\nHop\n");
		Check(B.Notes.empty(), "gestes : aucune remarque");
		const FSpeaker& S = B.Speakers[0];
		Check(S.Talks.size() == 2 && S.Talks[0].Acts.size() == 3 && S.Poor.size() == 1 && S.Murmurs.size() == 3 && S.Murmurs[1].Place == EPlace::Eglise && S.Murmurs[2].Place == EPlace::Partout, "gestes : tout est lu");
		Check(Pick(S, Heard, 1)->NeedsClay() && !Pick(S, Heard, 1, false)->NeedsClay(), "plus de pate : on n'en parle plus");
		FScene E; int Gold = 5, Noise = 0;
		auto Do = [&](const FAct& A) { if (A.Do == EAct::Payer) Gold -= A.Num; else if (A.Do == EAct::Recevoir) Gold += A.Num; else ++Noise; };
		E.Start(S, S.Talks[0], 0); Check(E.Price() == 2, "le prix est annonce");
		E.Press(1, Gold, Do); Check(Gold == 3 && Noise == 1 && E.IsLast() && !E.IsSaid() && E.Price() == 0, "on paie, il pete");
		E.Press(2, Gold, Do); Check(Gold == 4 && !E.IsOn(), "on recoit a la fin");
		E.Start(S, S.Talks[0], 3); E.Press(4, 1, Do); Check(E.IsOn() && E.Lines[0] == "Rien\xC2\xA0?" && Gold == 4, "sans argent"); E.Press(5, 1, Do); Check(!E.IsOn(), "puis c'est fini");
		E.Start(S, S.Talks[1], 6, "LA"); Check(E.Lines[0] == "Il y a LA.", "l'indice est dans la phrase");
		Check(Read("[a] A\n> b\n* payer 1\nx\n* payer 0\n* danser\n> murmure lune\ny\n> murmure\n* bruit pet\n").Notes.size() == 5, "gestes faux : une remarque chacun");
	}
	if (C > 1)
	{
		std::ifstream F(V[1], std::ios::binary);
		Check(bool(F), "fichier introuvable");
		const FBook B = Read(std::string(std::istreambuf_iterator<char>(F), {}));
		size_t Talks = 0; for (const FSpeaker& S : B.Speakers) Talks += S.Talks.size();
		printf("%zu personnages, %zu conversations\n", B.Speakers.size(), Talks);
		for (const std::string& Note : B.Notes) { ++Bad; printf("dialogues.txt, %s\n", Note.c_str()); }
		// ceux de la grande carte ont tous quelque chose à dire
		ArcMap::FMap M; ArcMap::Generate(M, 1, ArcMap::OuestFloor);
		for (const ArcMap::FFolk& P : M.Folks) if (!B.Find(P.Id)) { ++Bad; printf("[%s] est sur la carte, pas dans les textes\n", P.Id); }
		// tous les passants parlent, et connaissent la rue, l'eglise et le cimetiere
		for (int i = 0; i < ArcPassant::Strollers; ++i)
		{
			const FSpeaker* S = B.Find(ArcPassant::Bank[i].Id);
			if (!S || S->Talks.empty()) { ++Bad; printf("[%s] se promene, et n'a rien a dire\n", ArcPassant::Bank[i].Id); continue; }
			for (const EPlace P : { EPlace::Rue, EPlace::Eglise, EPlace::Tombe }) { bool bAny = false; for (const FMurmur& U : S->Murmurs) bAny |= U.Place == P || U.Place == EPlace::Partout; if (!bAny) { ++Bad; printf("[%s] n'a pas de murmure %d\n", S->Id.c_str(), int(P)); } }
		}
		// les indices : vrais, differents, et finis quand il n'y a plus rien
		std::set<std::string> Said; const int Num = int(std::size(ArcPate::Restes));
		for (int i = 0; i < 6; ++i) { const std::string T = ArcIndice::Clay(M, M.Quarters[0].In.X, M.Quarters[0].In.Y, [](int) { return false; }, i); Said.insert(T); printf("  J'ai vu %s.\n", T.c_str()); }
		Check(Said.size() >= 5, "ils disent tous la meme chose");
		for (int i = 0; i < Num; ++i) { const std::string T = ArcIndice::Clay(M, 0, 0, [i](int k) { return k != i; }, 3); Check(T.find(ArcIndice::Color(ArcPate::Restes[i].Balls[0])) != std::string::npos, "indice faux"); if (i > 5) printf("  %s : %s\n", ArcPate::Restes[i].Quarter, T.c_str()); }
		Check(ArcIndice::Clay(M, 0, 0, [](int) { return true; }, 0).empty(), "un indice sans pate");
		Check(!std::strcmp(ArcIndice::Way(1, 0), "au nord") && !std::strcmp(ArcIndice::Way(-1, -1), "au sud-ouest") && !std::strcmp(ArcIndice::Way(0, 1), "\xC3\xA0 l'est"), "directions");
	}
	printf("%d faute(s)\n", Bad);
	return Bad != 0;
}
