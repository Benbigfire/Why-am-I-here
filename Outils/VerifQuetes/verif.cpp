// Vérifie les quêtes sans Unreal : la lecture du fichier, le déroulement, les lieux de la grande carte.
//   S=../../Source/Arcanes
//   g++ -O2 -std=c++20 -Wall -Wextra -Wshadow -I$S verif.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp -o /tmp/verif_quetes
//   /tmp/verif_quetes ../../Content/Arc/Textes          dit aussi ce qui ne va pas dans quetes.txt
//   /tmp/verif_quetes catalogue ../../Content/Arc/Textes   les listes de l'atelier des quêtes (lieux, banque, ennemis...), en JSON
#include "ArcOuestCore.h"
#include "ArcQueteCore.h"
#include <cstdio>
#include <fstream>
#include <iterator>
using namespace ArcQuete;
static int Bad = 0;
static void Check(bool bOk, const char* What) { if (!bOk) { ++Bad; printf("FAUTE : %s\n", What); } }
static std::string File(const std::string& Path) { std::ifstream F(Path, std::ios::binary); Check(bool(F), Path.c_str()); return std::string(std::istreambuf_iterator<char>(F), {}); }

struct FTry : FWorld
{
	std::set<std::string> Heard, Cleared;
	bool HasHeard(const std::string& K) const override { return Heard.count(K) > 0; }
	bool IsCleared(const std::string& K) const override { return Cleared.count(K) > 0; }
	void Reopen(const std::string& K) override { Cleared.erase(K); }
	std::string Made;
	bool Already(const FWay& Y) const override { return Y.Do == EWay::Fabriquer && Y.What == Made; }
};
using EC = FBoard::EChange;

static std::string Quote(const std::string& S) { std::string O = "\""; for (char C : S) { if (C == '"' || C == '\\') O += '\\'; O += C; } return O + "\""; }

int main(int C, char** V)
{
	ArcMap::FMap M; ArcMap::Generate(M, 1, ArcMap::OuestFloor);
	if (C > 2 && std::string(V[1]) == "catalogue")
	{
		const ArcParole::FBook Words = ArcParole::Read(File(std::string(V[2]) + "/dialogues.txt"));
		std::string O = "{\"lieux\":[";
		auto Sep = [&O] { if (O.back() != '[') O += ","; };
		for (const auto& L : M.Lieux) { Sep(); O += "{\"id\":" + Quote(L.Id) + ",\"nom\":" + Quote(L.Name) + ",\"quartier\":" + Quote(M.Quarters[size_t(L.Quarter)].Id) + "}"; }
		O += "],\"gens\":[";
		for (const auto& F : M.Folks) { Sep(); const auto* S = Words.Find(F.Id); O += "{\"id\":" + Quote(F.Id) + ",\"nom\":" + Quote(S ? S->Name : F.Id) + ",\"dit\":["; if (S) for (const auto& T : S->Talks) if (!T.bAlways) { Sep(); O += Quote(T.Id); } O += "]}"; }
		O += "],\"camps\":[";
		for (const auto& K : M.Camps) { Sep(); O += "{\"id\":" + Quote(std::string(M.Quarters[size_t(K.Quarter)].Id) + "." + std::to_string(K.Id)) + ",\"quartier\":" + Quote(M.Quarters[size_t(K.Quarter)].Id) + ",\"revolver\":" + std::to_string(K.Revolvers) + ",\"tromblon\":" + std::to_string(K.Rifles) + ",\"dynamiteur\":" + std::to_string(K.Bombers) + ",\"squelette\":" + std::to_string(K.Bones) + "}"; }
		O += "],\"banque\":["; for (const auto& P : Bank) { Sep(); O += "{\"id\":" + Quote(P.Id) + ",\"nom\":" + Quote(P.Name) + "}"; }
		O += "],\"ennemis\":["; for (const auto& P : Foes) { Sep(); O += "{\"id\":" + Quote(P.Id) + ",\"nom\":" + Quote(P.Name) + "}"; }
		O += "],\"objets\":["; for (const auto& P : Things) { Sep(); O += "{\"id\":" + Quote(P.Id) + ",\"nom\":" + Quote(P.Name) + "}"; }
		O += "],\"formes\":["; for (const auto& P : Forms) { Sep(); O += "{\"id\":" + Quote(P.Id) + ",\"nom\":" + Quote(P.Name) + "}"; }
		O += "]}"; puts(O.c_str());
		return Bad != 0;
	}
	{
		const FBook B = Read("[a] Une\r\nDonn\xC3\xA9""e par : mineur\napr\xC3\xA8s : mineur.bonjour\n\xC3\x89tape : Fais\n- ramasser : pioche, eolienne\n- fabriquer : pioche\nr\xC3\xA9""compense : 20 pi\xC3\xA8""ces, 1 niveau, 2 sorts\n> proposer\nVa !\nDeux : oui\n> rappel\nAlors ?\n> fini\nMerci\n> fini 2\nTiens\n> ensuite\nEncore merci");
		for (const auto& N : B.Notes) puts(N.c_str());
		Check(B.Notes.empty() && B.Quests.size() == 1, "lecture simple");
		const FQuest& Q = B.Quests[0];
		Check(Q.Gold == 20 && Q.Levels == 1 && Q.Spells == 2 && Q.Back == "mineur" && Q.Steps.size() == 1 && Q.Steps[0].Ways.size() == 2 && Q.Talk("proposer")->Lines.size() == 2, "champs");
		for (int Way = 1; Way <= 2; ++Way)
		{
			FTry W; FBoard D;
			Check(!D.CueFor(B, "mineur", W, false).Quest, "elle attend le bonjour");
			W.Heard.insert("mineur.bonjour");
			Check(D.CueFor(B, "mineur", W, false).Moment == EMoment::Proposer && !D.CueFor(B, "barman", W, false).Quest && !D.CueFor(B, "mineur", W, true).Quest, "proposee par lui seul");
			Check(D.Did(Q, EWay::Ramasser, "pioche", W) == EC::None, "pas avant de l'avoir recue");
			Check(D.Told(Q, EMoment::Proposer, "mineur", W) == EC::Started && Aim(Q, D.Find("a")) == "eolienne", "recue");
			Check(D.CueFor(B, "mineur", W, false).Moment == EMoment::Rappel, "rappel");
			Check(D.Did(Q, EWay::Fabriquer, "epee", W) == EC::None, "un autre objet ne compte pas");
			Check(D.Did(Q, Way == 1 ? EWay::Ramasser : EWay::Fabriquer, "pioche", W) == EC::Advanced && Aim(Q, D.Find("a")) == "mineur", "une solution suffit");
			const FCue E = D.CueFor(B, "mineur", W, true);
			Check(E.Moment == EMoment::Fini && E.Lines[0] == (Way == 1 ? "Merci" : "Tiens"), "la fin depend de la solution");
			Check(D.Told(Q, EMoment::Fini, "mineur", W) == EC::Finished && D.IsDone("a") && D.Told(Q, EMoment::Fini, "mineur", W) == EC::None, "finie une seule fois");
			Check(D.CueFor(B, "mineur", W, false).Moment == EMoment::Ensuite, "ensuite");
		}
	}
	{
		const FBook B = Read("[a] A\ndonn\xC3\xA9""e par : x\n\xC3\xA9tape : e\n- ramasser : pioche, puits\n- fabriquer : pioche\n> proposer\nb\n> fini\nc");
		FTry W; FBoard D; W.Made = "pioche"; D.Told(B.Quests[0], EMoment::Proposer, "x", W);
		Check(D.Find("a")->Stage == 2 && D.Find("a")->Way == 2, "deja fabriquee : elle compte");
	}
	for (const char* Early : { "perdue", "compt\xC3\xA9""e", "reviennent" })
	{
		// un groupe et un camp battus avant d'avoir la quête
		const FBook B = Read(std::string("[a] A\ndonn\xC3\xA9""e par : x\nd\xC3\xA9j\xC3\xA0 vaincus : ") + Early + "\n\xC3\xA9tape : un\n- groupe : rochers, 3 bandits, 1 ogre\n\xC3\xA9tape : deux\n- camp : desert.1\n> proposer\nb\n> fini\nc\n> trop tard\nd");
		Check(B.Notes.empty(), "lecture des ennemis");
		const FQuest& Q = B.Quests[0];
		FTry W; FBoard D;
		W.Cleared.insert("desert.1");
		D.Beaten(Q, 0, 0, W);
		const FCue E = D.CueFor(B, "x", W, false);
		if (Early[0] == 'p')
		{
			Check(E.Moment == EMoment::TropTard, "perdue");
			D.Told(Q, E.Moment, "x", W);
			Check(!D.CueFor(B, "x", W, false).Quest, "trop tard, dit une fois");
			// commencée d'abord, battre dans le désordre compte
			FTry W2; FBoard D2; D2.Told(Q, EMoment::Proposer, "x", W2); W2.Cleared.insert("desert.1");
			Check(D2.Did(Q, EWay::Camp, "desert.1", W2) == EC::None && D2.Beaten(Q, 0, 0, W2) == EC::Advanced && FBoard::IsToReturn(Q, D2.Find("a")), "dans le desordre");
		}
		else
		{
			Check(E.Moment == EMoment::Proposer, "donnee quand meme");
			D.Told(Q, E.Moment, "x", W);
			const int Stage = D.Find("a")->Stage;
			if (Early[0] == 'c') Check(Stage == 3, "tout est compte");
			else
			{
				Check(Stage == 1 && !D.IsBeaten(Q, 0, 0, W), "le groupe revient");
				D.Beaten(Q, 0, 0, W);
				Check(D.Find("a")->Stage == 2 && W.Cleared.empty(), "puis le camp");
			}
		}
	}
	{
		const FBook B = Read("[a] A\ndonn\xC3\xA9""e par : x\nrendre \xC3\xA0 : personne\n\xC3\xA9tape : un\n- parler : y\n> proposer\nb\n> parler y\nsalut\n[b] B\ndonn\xC3\xA9""e par : x\napr\xC3\xA8s : a\n\xC3\xA9tape : un\n- vagues : puits, 2 bandit / 1 ogre\n> proposer\nb\n> fini\nc");
		Check(B.Notes.empty() && B.Quests[1].Steps[0].Ways[0].Waves.size() == 2, "vagues");
		FTry W; FBoard D;
		D.Told(B.Quests[0], EMoment::Proposer, "x", W);
		Check(D.CueFor(B, "y", W, true).Lines[0] == "salut" && !D.CueFor(B, "x", W, false).Quest, "parler a quelqu'un d'autre");
		Check(D.Told(B.Quests[0], EMoment::Parler, "y", W) == EC::Finished, "personne a revoir : finie");
		Check(D.CueFor(B, "x", W, false).Quest == &B.Quests[1], "la suite s'ouvre");
		D.Of("b").Stage = 40; // le fichier a perdu des étapes depuis
		Check(D.CueFor(B, "x", W, true).Moment == EMoment::Fini, "fichier raccourci : elle se rend");
	}
	{
		// venue du téléphone : personne ne la propose ; à la fin, celui à qui on la rend en parle
		const FBook B = Read("[a] A\ndonn\xC3\xA9""e par : t\xC3\xA9l\xC3\xA9phone\npersonnage : g, vachere, grand_place, G\n\xC3\xA9tape : un\n- creuser : petit_coffre, eolienne\nrendre \xC3\xA0 : g\n> rappel\nr\n> fini\nf\n> ensuite\ne\n[b] B\ndonn\xC3\xA9""e par : telephone\n\xC3\xA9tape : un\n- creuser : petit_coffre, eolienne");
		Check(B.Notes.empty() && B.Quests.size() == 2 && B.Quests[0].ByPhone() && B.Quests[1].Back.empty() && Verify(B, M, {}).empty(), "quetes du telephone");
		FTry W; FBoard D;
		const FQuest& Q = B.Quests[0];
		Check(D.IsReady(Q, W) && !D.CueFor(B, "g", W, false).Quest && !D.CueFor(B, "", W, false).Quest, "personne ne la propose");
		Check(D.Told(Q, EMoment::Proposer, "", W) == EC::Started && Aim(Q, D.Find("a")) == "eolienne" && !D.IsReady(Q, W), "le telephone la commence");
		Check(D.CueFor(B, "g", W, false).Moment == EMoment::Rappel && D.Did(Q, EWay::Ramasser, "petit_coffre", W) == EC::None, "ramasser n'est pas creuser");
		Check(D.Did(Q, EWay::Creuser, "petit_coffre", W) == EC::Advanced && D.CueFor(B, "g", W, true).Lines[0] == "f" && D.Told(Q, EMoment::Fini, "g", W) == EC::Finished, "creusee, puis rendue");
		Check(D.CueFor(B, "g", W, false).Moment == EMoment::Ensuite, "elle en reparle");
		D.Told(B.Quests[1], EMoment::Proposer, "", W);
		Check(D.Did(B.Quests[1], EWay::Creuser, "petit_coffre", W) == EC::Finished, "personne a revoir : finie en creusant");
	}
	{
		// chaque erreur est notée à sa ligne, le reste marche
		const FBook B = Read("perdu\n[Pas bon] x\nrien\n[a] A\ndonn\xC3\xA9""e par : x\n- aller : puits\nbla\n\xC3\xA9tape : un\n- voler : puits\n- ramasser : pioche\n- groupe : puits, 3 licorne\n- aller : puits\nr\xC3\xA9""compense : beaucoup\npersonnage : z\nvie : 3\n> dire\nx\n> proposer\nb\n> fini\nc\n[a] encore\n[vide] V");
		for (const char* R : { "ligne 1 ", "ligne 2 ", "ligne 6 ", "ligne 7 ", "ligne 9 ", "ligne 10 ", "ligne 11 ", "ligne 13 ", "ligne 14 ", "ligne 15 ", "ligne 16 ", "ligne 22 ", "ligne 23 " })
		{
			bool bHas = false; for (const auto& N : B.Notes) bHas |= N.rfind(R, 0) == 0;
			Check(bHas, R);
		}
		Check(B.Quests.size() == 1 && B.Quests[0].Steps[0].Ways.size() == 1, "le reste marche");
		unsigned S = 7; const char* Bits[] = { "[a] A\n", "[", "]", "\n", "> ", "- ", " : ", ",", "/", "\xC3", "\xA9", "9", "groupe", "vagues", "donn\xC3\xA9""e par : x\n", "\xC3\xA9tape : e\n", "bandit", "puits", "proposer", "#", "12" };
		for (int k = 0; k < 30000; ++k)
		{
			std::string T; for (int i = 0; i < 40; ++i) { S = S * 1664525u + 1013904223u; T += Bits[(S >> 16) % (sizeof Bits / sizeof *Bits)]; }
			const FBook R = Read(T); FTry W; FBoard D;
			for (const auto& Q : R.Quests) { D.CueFor(R, "x", W, false); D.Told(Q, EMoment::Proposer, "x", W); for (const auto& E : Q.Steps) for (const auto& Y : E.Ways) Describe(Y, R, M, {}); Aim(Q, D.Find(Q.Id)); }
			Verify(R, M, {});
		}
	}
	// les lieux : nom unique, dans leur quartier, libres, et personne dessus
	std::set<std::string> Names;
	for (const auto& L : M.Lieux)
	{
		const std::string At = std::string("lieu ") + L.Id;
		Check(Names.insert(L.Id).second && ArcParole::IsId(L.Id), (At + " : nom").c_str());
		Check(ArcOuest::Gap(M.Quarters[size_t(L.Quarter)].Box, L.P.X, L.P.Y) <= 0, (At + " : quartier").c_str());
		Check(M.Free(L.P.X, L.P.Y, 120), (At + " : pas la place").c_str());
		for (const auto& K : M.Camps) Check(std::hypot(K.P.X - L.P.X, K.P.Y - L.P.Y) > 300, (At + " : sur un camp").c_str());
	}
	if (C > 1)
	{
		const ArcParole::FBook Words = ArcParole::Read(File(std::string(V[1]) + "/dialogues.txt"));
		const FBook B = Read(File(std::string(V[1]) + "/quetes.txt"));
		std::vector<std::string> Notes = B.Notes, More = Verify(B, M, Words);
		Notes.insert(Notes.end(), More.begin(), More.end());
		for (const std::string& N : Notes) { ++Bad; printf("quetes.txt, %s\n", N.c_str()); }
		for (const FQuest& Q : B.Quests) { printf("[%s] %s\n", Q.Id.c_str(), Q.Title.c_str()); for (const FStep& E : Q.Steps) { printf("   %s\n", E.Text.c_str()); for (const FWay& W : E.Ways) printf("      %s\n", Describe(W, B, M, Words).c_str()); } }
	}
	printf("%zu lieux, %d faute(s)\n", M.Lieux.size(), Bad);
	return Bad != 0;
}
