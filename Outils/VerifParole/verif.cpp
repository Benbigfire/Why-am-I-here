// Vérifie les dialogues sans Unreal : la lecture du fichier, le choix de la conversation, l'enchaînement des bulles.
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I../../Source/Arcanes verif.cpp ../../Source/Arcanes/ArcMapCore.cpp -o /tmp/verif_parole
//   /tmp/verif_parole ../../Content/Arc/Textes/dialogues.txt      dit aussi ce qui ne va pas dans ce fichier
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcParoleCore.h"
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
		FSpeaker S{ "x", "X", {} }; FTalk T; T.Id = "t"; T.Lines = { "1", "2" };
		FScene E;
		Check(!E.IsOn() && !E.IsResting(0), "au repos");
		E.Start(S, T, 10); Check(E.IsOn() && !E.IsLast() && E.Key == "x.t", "premiere bulle");
		E.Press(10.1); Check(E.At == 0, "un double appui ne saute rien");
		E.Press(10.5); Check(E.IsLast(), "derniere bulle");
		E.Press(11); Check(!E.IsOn() && E.IsResting(11.3) && !E.IsResting(11.7), "fin, puis un repos");
		T.bAlways = true; E.Start(S, T, 20); Check(E.Key.empty(), "toujours n'est pas retenue"); E.Stop(21); Check(!E.IsOn(), "quitter");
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
	}
	printf("%d faute(s)\n", Bad);
	return Bad != 0;
}
