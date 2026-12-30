// Les cinématiques sans Unreal : les textes des boss, les plans, passer une scène.
//   g++ -O2 -std=c++20 -Wall -Wextra -I../../Source/Arcanes verif.cpp -o /tmp/verif_cine && /tmp/verif_cine       (depuis ce dossier)
// Les piliers devant la caméra : ../ApercuCine, film verif 60.
#include "ArcBossCineCore.h"
#include "ArcTrainCineCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace ArcCine;

static int Wrong = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Wrong; printf("NON  %s\n", What); } }

int main()
{
	std::ifstream F("../../Content/Arc/Textes/boss.txt", std::ios::binary);
	const FBossBook Book = ReadBosses(std::string(std::istreambuf_iterator<char>(F), {}));
	for (const std::string& N : Book.Notes) { ++Wrong; printf("boss.txt, %s\n", N.c_str()); }
	for (const ArcBossCine::FRole& R : ArcBossCine::Roles)
	{
		const FBossCard* C = Book.Find(R.Id);
		Check(C && !C->Name.empty() && !C->Nick.empty() && !C->Line.empty(), R.Id);
		FStar S; S.Tall = R.Tall; S.Far = R.Far;
		const std::vector<FShot> Shots = Present(S);
		Check(std::fabs(Length(Shots) - Reveal - Speak - Card) < 0.001f, "la plaque dure autant que son plan");
		Check(R.Lead < Speak, "le geste commence pendant la phrase");
		Check(Speed(Shots, Reveal + Speak * 0.5f) == 1.f && Speed(Shots, Reveal + Speak + 1.f) < 0.2f, "au ralenti seulement quand le nom s'ecrit");
	}

	// un fichier mal écrit n'arrête rien et dit où regarder
	const FBossBook Bad = ReadBosses("nom : perdu\n[forge]\nnom : A\nbla\n[forge]\nnom : B\n[x]\nsurnom : " + std::string(60, 'a') + "\n");
	Check(Bad.Find("forge") && Bad.Find("forge")->Name == "A", "le premier [forge] gagne");
	Check(Bad.Notes.size() == 5, "cinq remarques : texte perdu, ligne inconnue, boss en double, surnom trop long, nom absent");
	Check(ReadBosses("").Cards.empty(), "fichier vide");

	const std::vector<FShot> Train = ArcTrainCine::Shots();
	Check(Length(Train) < 6.f, "les cavaliers : court");
	for (float T = 0.f; T < Length(Train); T += 0.02f) Check(At(Train, T, {}).Eye.Z > ArcTrainCine::Sand + 30.f, "la camera reste au-dessus du sable");

	FSkip Once;
	Check(!Once.Press(0.05f, true) && Once.Press(1.f, true), "deja vue : un seul appui");
	FSkip Twice;
	Check(!Twice.Press(1.f, false) && Twice.Press(1.8f, false), "premiere fois : deux appuis");
	FSkip Slow;
	Check(!Slow.Press(1.f, false) && !Slow.Press(6.f, false), "trop espaces : ne passe pas");
	printf(Wrong ? "%d erreurs\n" : "Tout est bon\n", Wrong);
	return Wrong > 0;
}
