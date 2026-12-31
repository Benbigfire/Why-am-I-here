// Les quêtes, sans aucune dépendance à Unreal (Outils/VerifQuetes les vérifie) : lire Content/Arc/Textes/quetes.txt, savoir où en est
// chaque quête, ce que chacun a à en dire, et ce qui la fait avancer. Tout est en UTF-8.
// Le format est expliqué en haut du fichier de textes ; la page « Atelier des quêtes » l'écrit toute seule.
// Une erreur n'arrête jamais le jeu : elle est notée, avec sa ligne, et le reste marche.
//
// Une quête : quelqu'un la donne, une ou plusieurs étapes, puis on revient le voir. Chaque étape a une ou plusieurs solutions,
// et une seule suffit : retrouver la pioche, ou en fabriquer une.
#pragma once

#include "ArcMapCore.h"
#include "ArcParoleCore.h"

#include <set>

namespace ArcQuete
{
	// ----- Réglages -----
	constexpr float PickAt = 120.f;      // on ramasse un objet en passant dessus (cm)
	constexpr float DigAt = 170.f;       // on creuse d'aussi près du X
	constexpr float ReachAt = 600.f;     // « aller » quelque part : assez près
	constexpr float AmbushAt = 1300.f;   // les vagues arrivent quand le héros est à cette distance du lieu
	constexpr float NearZone = 900.f;    // plus près, la flèche s'efface : à lui de chercher
	constexpr int MostFoes = 12;         // d'un coup, au plus
	constexpr int MostWaves = 5;

	// ----- Ce qu'une quête peut utiliser. L'atelier des quêtes lit ces listes (Outils/VerifQuetes, « catalogue »). -----
	struct FBankPerson { const char* Id; const char* Model; const char* Name; };
	/** La banque : les mêmes noms de code que ArcPassantCore.h. Ils peuvent servir plusieurs fois. */
	constexpr FBankPerson Bank[] = {
		{ "dandy", "citoyen_dandy", "Le dandy" }, { "poule", "citoyenne_poule", "La dame à la poule" }, { "fermier", "citoyen_fermier", "Le fermier" },
		{ "vachere", "citoyenne_vachere", "La vachère" }, { "croquemort", "citoyen_croquemort", "Le croque-mort" }, { "mamie", "citoyenne_mamie", "La grand-mère" },
		{ "cuisinier", "citoyen_cuisinier", "Le cuisinier" }, { "gamin", "citoyen_gamin", "Le gamin" } };
	struct FFoeKind { const char* Id; const char* Model; const char* Name; const char* Many; };
	/** Id : celui de AArcMonster::ParseKind. */
	constexpr FFoeKind Foes[] = {
		{ "bandit", "bandit_revolver", "Bandit au revolver", "bandits au revolver" }, { "tromblon", "bandit_fusil", "Bandit au tromblon", "bandits au tromblon" },
		{ "dynamiteur", "bandit_dynamite", "Dynamiteur", "dynamiteurs" }, { "squelette", "squelette", "Squelette archer", "squelettes archers" },
		{ "gobelin", "gobelin", "Gobelin", "gobelins" }, { "armure", "armure", "Armure creuse", "armures creuses" }, { "follet", "follet", "Feu follet", "feux follets" },
		{ "mutant", "mutant", "Mutant toxique", "mutants toxiques" }, { "ogre", "ogre", "Ogre", "ogres" } };
	struct FThing { const char* Id; const char* Model; const char* Name; float Scale; };
	constexpr FThing Things[] = {
		{ "pioche", "quete_pioche", "La pioche", 1.f }, { "bagages", "western_bagages", "Les bagages", 0.6f }, { "sac_or", "train_sacs_or", "Le sac d'or", 0.6f },
		{ "crane_vache", "desert_crane_vache", "Le crâne de vache", 0.8f }, { "fanal", "western_fanal", "Le fanal", 0.7f }, { "tonneau", "western_tonneau", "Le tonneau", 0.7f },
		{ "dynamite", "train_dynamite", "La dynamite", 1.f }, { "champignons", "champignons", "Les champignons", 0.8f }, { "trophee", "trophee", "Le trophée", 0.6f },
		{ "medaillon", "medaillon", "Le médaillon", 0.6f }, { "cloche", "cloche", "La cloche", 0.5f }, { "couronne", "western_couronne", "La couronne de fleurs", 0.7f },
		{ "caisse", "caisse", "La caisse", 0.6f }, { "petit_coffre", "western_petit_coffre", "Le petit coffre", 0.8f } };
	/** Ce qu'on peut fabriquer : les formes de la table (UArcForge, Form), sans modèle ici. */
	constexpr FThing Forms[] = {
		{ "pioche", "", "Une pioche", 1.f }, { "epee", "", "Une épée", 1.f }, { "marteau", "", "Un marteau", 1.f }, { "lance", "", "Une lance", 1.f }, { "hache", "", "Une hache", 1.f },
		{ "arc", "", "Un arc", 1.f }, { "bouclier", "", "Un bouclier", 1.f }, { "arbalete", "", "Une arbalète", 1.f }, { "lancepierre", "", "Un lance-pierre", 1.f },
		{ "guitare", "", "Une guitare", 1.f }, { "baton", "", "Un bâton", 1.f }, { "poings", "", "Des gros poings", 1.f }, { "truc", "", "Un truc bizarre", 1.f } };
	template <class T, size_t N> const T* Known(const T (&List)[N], const std::string& Id)
	{
		for (const T& E : List) if (Id == E.Id) return &E;
		return nullptr;
	}

	// ----- Une quête, telle qu'elle est écrite -----
	enum class EWay { Ramasser, Creuser, Fabriquer, Parler, Aller, Camp, Groupe, Vagues, Signal };
	struct FPack { std::string Kind; int Num = 1; };
	struct FWay
	{
		EWay Do = EWay::Aller;
		std::string What;                       // objet, personne, camp ou signal
		std::string Where;                      // lieu
		std::vector<std::vector<FPack>> Waves;  // groupe : une seule
	};
	/** Une énigme écrite dans le journal, tant que ce signal n'est pas arrivé. */
	struct FHint { std::string Until, Text; };
	struct FStep { std::string Text; std::vector<FWay> Ways; int Row = 0; std::vector<FHint> Hints; };
	struct FPerson { std::string Id, Bank, Where, Name; int Row = 0; };
	/** Des ennemis de la quête battus avant qu'on la reçoive. */
	enum class EEarly { Perdue, Comptee, Reviennent };
	struct FQuest
	{
		std::string Id, Title, Giver, Back; // Back : à qui on revient ; vide : à personne
		std::vector<std::string> After;     // « personnage.conversation » entendue, ou quête finie
		std::vector<FPerson> Cast;
		std::vector<FStep> Steps;
		std::vector<ArcParole::FTalk> Talks;
		EEarly Early = EEarly::Perdue;
		bool bSecret = false; // ni « ! », ni « ? », ni flèche
		int Gold = 0, Levels = 0, Spells = 0, Row = 0; // Spells : sorts de sa classe rendus au héros

		/** Donnée par une publication du téléphone du sage : personne ne la propose, et rien d'elle n'est sur la carte avant. */
		bool ByPhone() const { return Giver == "telephone"; }
		/** Celui qui en parle pendant et après. */
		const std::string& Voice() const { return ByPhone() ? Back : Giver; }
		const ArcParole::FTalk* Talk(const std::string& Name) const
		{
			for (const ArcParole::FTalk& T : Talks) if (T.Id == Name && !T.Lines.empty()) return &T;
			return nullptr;
		}
	};
	struct FBook
	{
		std::vector<FQuest> Quests;
		std::vector<std::string> Notes; // « ligne 12 : ... », pour celui qui écrit

		const FQuest* Find(const std::string& Id) const
		{
			for (const FQuest& Q : Quests) if (Q.Id == Id) return &Q;
			return nullptr;
		}
		const FPerson* Person(const std::string& Id) const
		{
			for (const FQuest& Q : Quests) for (const FPerson& P : Q.Cast) if (P.Id == Id) return &P;
			return nullptr;
		}
	};

	/** Sans majuscules ni accents : « Étape » et « etape » se valent. */
	inline std::string Plain(const std::string& S)
	{
		std::string Out;
		for (size_t i = 0; i < S.size(); ++i)
		{
			const unsigned char C = static_cast<unsigned char>(S[i]);
			if (C != 0xC3 || i + 1 >= S.size()) { Out += S[i]; continue; }
			unsigned char D = static_cast<unsigned char>(S[++i]);
			if (D < 0xA0) D = static_cast<unsigned char>(D + 0x20); // majuscule
			Out += D <= 0xA5 ? 'a' : D == 0xA7 ? 'c' : D >= 0xA8 && D <= 0xAB ? 'e' : D >= 0xAC && D <= 0xAF ? 'i' : D == 0xB1 ? 'n' : D >= 0xB2 && D <= 0xB6 ? 'o' : D >= 0xB9 && D <= 0xBC ? 'u' : '?';
		}
		return ArcParole::Lower(Out);
	}
	inline std::vector<std::string> Split(const std::string& S, char By)
	{
		std::vector<std::string> Out;
		for (size_t From = 0; From <= S.size();)
		{
			const size_t End = std::min(S.find(By, From), S.size());
			Out.push_back(ArcParole::Trim(S.substr(From, End - From)));
			From = End + 1;
		}
		return Out;
	}
	/** Un nombre de 1 à Most ; 0 : ce n'en est pas un. */
	inline int Count(const std::string& S, int Most)
	{
		if (S.empty() || S.size() > 5) return 0;
		int N = 0;
		for (const char C : S) { if (C < '0' || C > '9') return 0; N = N * 10 + (C - '0'); }
		return std::min(N, Most);
	}

	/** Un lieu, quelqu'un ou un camp : où est-ce ? Faux : ce nom n'existe pas sur cette carte. */
	inline bool Locate(const ArcMap::FMap& M, const FBook& B, const std::string& Id, ArcMap::FPt& Out)
	{
		for (const ArcMap::FLieu& L : M.Lieux) if (Id == L.Id) { Out = L.P; return true; }
		for (const ArcMap::FFolk& F : M.Folks) if (Id == F.Id) { Out = F.P; return true; }
		for (const ArcMap::FErrant& G : M.Errants) if (Id == G.Id) { Out = G.P; return true; }
		for (const ArcMap::FCamp& C : M.Camps) if (Id == std::string(M.Quarters[size_t(C.Quarter)].Id) + "." + std::to_string(C.Id)) { Out = C.P; return true; }
		if (const FPerson* P = B.Person(Id)) for (const ArcMap::FLieu& L : M.Lieux) if (P->Where == L.Id) { Out = L.P; return true; }
		return false;
	}
	inline const ArcMap::FLieu* PlaceOf(const ArcMap::FMap& M, const std::string& Id)
	{
		for (const ArcMap::FLieu& L : M.Lieux) if (Id == L.Id) return &L;
		return nullptr;
	}

	inline FBook Read(std::string Text)
	{
		using namespace ArcParole;
		FBook B;
		auto Note = [&B](int Row, const std::string& What) { B.Notes.push_back("ligne " + std::to_string(Row) + " : " + What); };
		if (Text.compare(0, 3, "\xEF\xBB\xBF") == 0) Text.erase(0, 3);
		if (!IsUtf8(Text)) Text = FromAnsi(Text);

		bool bQuest = false, bTalk = false, bSkip = false;
		int Row = 0;
		// « 3 bandit » ou « bandit » ; faux : illisible
		auto Pack = [](const std::string& S, FPack& P)
		{
			const size_t Gap = S.find(' ');
			P.Num = Gap == std::string::npos ? 1 : Count(S.substr(0, Gap), MostFoes);
			P.Kind = Plain(Trim(Gap == std::string::npos ? S : S.substr(Gap + 1)));
			if (!Known(Foes, P.Kind) && !P.Kind.empty() && P.Kind.back() == 's') P.Kind.pop_back(); // « 3 bandits »
			return P.Num > 0 && Known(Foes, P.Kind) != nullptr;
		};
		for (size_t From = 0; From <= Text.size();)
		{
			const size_t End = std::min(Text.find('\n', From), Text.size());
			const std::string L = Trim(Text.substr(From, End - From));
			From = End + 1;
			++Row;
			if (L.empty() || L[0] == '#') continue;
			if (L[0] == '[')
			{
				const size_t Close = L.find(']');
				const std::string Id = Close == std::string::npos ? std::string() : Lower(Trim(L.substr(1, Close - 1)));
				bQuest = bTalk = false;
				bSkip = true;
				if (!IsId(Id)) { Note(Row, "nom de quête illisible ; il faut par exemple [pioche] La pioche du mineur"); continue; }
				if (B.Find(Id)) { Note(Row, "la quête [" + Id + "] est déjà plus haut"); continue; }
				const std::string Title = Trim(L.substr(Close + 1));
				if (Title.empty()) Note(Row, "[" + Id + "] n'a pas de titre");
				FQuest Q;
				Q.Id = Id;
				Q.Title = Typeset(Title.empty() ? Id : Title);
				Q.Row = Row;
				Q.Back = "?";
				B.Quests.push_back(Q);
				bQuest = true;
				bSkip = false;
				continue;
			}
			if (!bQuest)
			{
				if (!bSkip) Note(Row, "cette ligne n'est dans aucune quête : il manque [une quête] au-dessus");
				bSkip = true;
				continue;
			}
			FQuest& Q = B.Quests.back();
			if (L[0] == '>')
			{
				FTalk T;
				T.Id = Plain(Trim(L.substr(1)));
				T.Row = Row;
				bTalk = true;
				const bool bEnd = T.Id.compare(0, 5, "fini ") == 0 && Count(T.Id.substr(5), 9) > 0, bVisit = T.Id.compare(0, 7, "parler ") == 0 && IsId(T.Id.substr(7));
				if (T.Id != "proposer" && T.Id != "rappel" && T.Id != "fini" && T.Id != "ensuite" && T.Id != "trop tard" && !bEnd && !bVisit)
				{
					Note(Row, "je ne connais pas ce moment ; il faut proposer, rappel, parler quelqu_un, fini, fini 2, ensuite ou trop tard");
				}
				for (const FTalk& O : Q.Talks) if (O.Id == T.Id) Note(Row, "\"" + T.Id + "\" est déjà plus haut dans cette quête");
				Q.Talks.push_back(T);
				continue;
			}
			if (bTalk)
			{
				FTalk& T = Q.Talks.back();
				T.Lines.push_back(Typeset(L));
				if (Letters(L) > LongLine) Note(Row, "phrase longue (" + std::to_string(Letters(L)) + " lettres) : la couper en deux lignes");
				if (int(T.Lines.size()) == ManyLines + 1) Note(Row, "plus de " + std::to_string(ManyLines) + " bulles de suite : c'est beaucoup");
				continue;
			}

			const size_t Colon = L.find(':');
			const bool bWay = L[0] == '-';
			const std::string Key = Colon == std::string::npos ? std::string() : Plain(Trim(L.substr(bWay ? 1 : 0, Colon - (bWay ? 1 : 0)))), Value = Colon == std::string::npos ? std::string() : Trim(L.substr(Colon + 1));
			if (Key.empty() || Value.empty()) { Note(Row, "je ne comprends pas cette ligne ; il faut un mot, deux points, puis une valeur"); continue; }
			std::vector<std::string> Parts = Split(Value, ',');
			if (bWay)
			{
				if (Q.Steps.empty()) { Note(Row, "cette solution n'est dans aucune étape : il manque une ligne « étape : » au-dessus"); continue; }
				FWay W;
				for (size_t k = 0; k < Parts.size(); ++k) if (k < 2) Parts[k] = Lower(Parts[k]);
				bool bOk = true;
				if (Key == "ramasser") { W.Do = EWay::Ramasser; W.What = Parts[0]; bOk = Parts.size() == 2; if (bOk) W.Where = Parts[1]; }
				else if (Key == "creuser") { W.Do = EWay::Creuser; W.What = Parts[0]; bOk = Parts.size() == 2; if (bOk) W.Where = Parts[1]; }
				else if (Key == "fabriquer") { W.Do = EWay::Fabriquer; W.What = Parts[0]; bOk = Parts.size() == 1; }
				else if (Key == "parler") { W.Do = EWay::Parler; W.What = W.Where = Parts[0]; bOk = Parts.size() == 1; }
				else if (Key == "aller") { W.Do = EWay::Aller; W.Where = Parts[0]; bOk = Parts.size() == 1; }
				else if (Key == "camp") { W.Do = EWay::Camp; W.What = W.Where = Parts[0]; bOk = Parts.size() == 1; }
				else if (Key == "signal") { W.Do = EWay::Signal; W.What = Parts[0]; bOk = Parts.size() <= 2; if (bOk && Parts.size() == 2) W.Where = Parts[1]; }
				else if (Key == "groupe" || Key == "vagues")
				{
					W.Do = Key == "groupe" ? EWay::Groupe : EWay::Vagues;
					const size_t Comma = Value.find(',');
					W.Where = Parts[0];
					bOk = Comma != std::string::npos;
					for (const std::string& Wave : bOk ? Split(Value.substr(Comma + 1), '/') : std::vector<std::string>())
					{
						int Num = 0;
						W.Waves.push_back({});
						for (const std::string& One : Split(Wave, ','))
						{
							FPack P;
							if (!Pack(One, P)) { Note(Row, "ennemi inconnu : " + One); continue; }
							P.Num = std::min(P.Num, MostFoes - Num);
							Num += P.Num;
							if (P.Num > 0) W.Waves.back().push_back(P);
							else Note(Row, "plus de " + std::to_string(MostFoes) + " ennemis à la fois : les autres sont ignorés");
						}
						if (W.Waves.back().empty()) W.Waves.pop_back();
					}
					if (W.Do == EWay::Groupe && W.Waves.size() > 1) { Note(Row, "un groupe n'a pas de vagues : seule la première partie compte"); W.Waves.resize(1); }
					if (int(W.Waves.size()) > MostWaves) { Note(Row, "plus de " + std::to_string(MostWaves) + " vagues : les autres sont ignorées"); W.Waves.resize(size_t(MostWaves)); }
					if (bOk && W.Waves.empty()) { Note(Row, "personne à battre : cette solution est ignorée"); continue; }
				}
				else { Note(Row, "solution inconnue \"" + Key + "\" ; il faut ramasser, creuser, fabriquer, parler, aller, camp, groupe, vagues ou signal"); continue; }
				if (!bOk || (W.What.empty() && W.Where.empty())) { Note(Row, "il manque quelque chose, ou il y a un mot de trop, après \"" + Key + "\""); continue; }
				Q.Steps.back().Ways.push_back(W);
			}
			else if (Key == "donnee par") Q.Giver = Plain(Value) == "telephone" ? std::string("telephone") : Lower(Value);
			else if (Key == "rendre a") Q.Back = Plain(Value) == "personne" ? std::string() : Lower(Value);
			else if (Key == "apres") for (const std::string& P : Parts) Q.After.push_back(Lower(P));
			else if (Key == "etape") Q.Steps.push_back({ Typeset(Value), {}, Row, {} });
			else if (Key == "secrete")
			{
				Q.bSecret = Plain(Value) == "oui";
				if (!Q.bSecret && Plain(Value) != "non") Note(Row, "il faut oui ou non");
			}
			else if (Key == "indice")
			{
				const size_t Comma = Value.find(',');
				if (Q.Steps.empty()) Note(Row, "cet indice n'est dans aucune étape : il manque une ligne « étape : » au-dessus");
				else if (Comma == std::string::npos || !IsId(Lower(Parts[0])) || Trim(Value.substr(Comma + 1)).empty()) Note(Row, "il faut : signal, texte de l'indice");
				else Q.Steps.back().Hints.push_back({ Lower(Parts[0]), Typeset(Trim(Value.substr(Comma + 1))) });
			}
			else if (Key == "note") {}
			else if (Key == "deja vaincus")
			{
				const std::string V = Plain(Value);
				if (V == "perdue") Q.Early = EEarly::Perdue;
				else if (V == "comptee") Q.Early = EEarly::Comptee;
				else if (V == "reviennent") Q.Early = EEarly::Reviennent;
				else Note(Row, "il faut perdue, comptée ou reviennent");
			}
			else if (Key == "recompense")
			{
				for (const std::string& P : Parts)
				{
					const size_t Gap = P.find(' ');
					const int Num = Count(P.substr(0, Gap), 500);
					const std::string What = Gap == std::string::npos ? std::string() : Plain(Trim(P.substr(Gap + 1)));
					if (Num > 0 && (What == "pieces" || What == "piece")) Q.Gold = Num;
					else if (Num > 0 && (What == "niveaux" || What == "niveau")) Q.Levels = std::min(Num, 3);
					else if (Num > 0 && (What == "sorts" || What == "sort")) Q.Spells = std::min(Num, 3);
					else Note(Row, "récompense illisible ; il faut par exemple 20 pièces, 1 niveau, 1 sort");
				}
			}
			else if (Key == "personnage")
			{
				if (Parts.size() < 4 || !IsId(Lower(Parts[0]))) { Note(Row, "il faut : nom de code, modèle de la banque, lieu, nom affiché"); continue; }
				FPerson P{ Lower(Parts[0]), Lower(Parts[1]), Lower(Parts[2]), Parts[3], Row };
				for (size_t k = 4; k < Parts.size(); ++k) P.Name += ", " + Parts[k];
				P.Name = Typeset(P.Name);
				if (B.Person(P.Id)) { Note(Row, "le personnage \"" + P.Id + "\" existe déjà"); continue; }
				if (!Known(Bank, P.Bank)) Note(Row, "\"" + P.Bank + "\" n'est pas dans la banque : le dandy prend sa place");
				Q.Cast.push_back(P);
			}
			else Note(Row, "je ne connais pas \"" + Key + "\"");
		}

		for (size_t q = 0; q < B.Quests.size();)
		{
			FQuest& Q = B.Quests[q];
			if (Q.Back == "?") Q.Back = Q.ByPhone() ? std::string() : Q.Giver;
			for (size_t s = 0; s < Q.Steps.size();)
			{
				if (!Q.Steps[s].Ways.empty()) { ++s; continue; }
				Note(Q.Steps[s].Row, "cette étape n'a aucune solution : elle est ignorée");
				Q.Steps.erase(Q.Steps.begin() + std::ptrdiff_t(s));
			}
			if (Q.Giver.empty() || Q.Steps.empty())
			{
				Note(Q.Row, "la quête [" + Q.Id + "] est ignorée : il manque " + (Q.Giver.empty() ? "« donnée par : »" : "une étape"));
				B.Quests.erase(B.Quests.begin() + std::ptrdiff_t(q));
				continue;
			}
			if (!Q.ByPhone() && !Q.Talk("proposer")) Note(Q.Row, "[" + Q.Id + "] : il manque « > proposer », ce qu'il dit pour donner la quête");
			if (!Q.Back.empty() && !Q.Talk("fini")) Note(Q.Row, "[" + Q.Id + "] : il manque « > fini », ce qu'il dit à la fin");
			for (const FTalk& T : Q.Talks) if (T.Lines.empty()) Note(T.Row, "\"" + T.Id + "\" est vide");
			++q;
		}
		return B;
	}

	/** Ce qu'elle nomme existe-t-il sur la grande carte et dans les dialogues ? À appeler une fois la carte faite. */
	inline std::vector<std::string> Verify(const FBook& B, const ArcMap::FMap& M, const ArcParole::FBook& Words)
	{
		std::vector<std::string> Out;
		for (const FQuest& Q : B.Quests)
		{
			auto Note = [&](const std::string& What) { Out.push_back("[" + Q.Id + "] : " + What); };
			ArcMap::FPt P;
			auto IsSomeone = [&](const std::string& Id) { bool bYes = B.Person(Id) != nullptr; for (const ArcMap::FFolk& F : M.Folks) bYes |= Id == F.Id; for (const ArcMap::FErrant& G : M.Errants) bYes |= Id == G.Id; return bYes; };
			auto Someone = [&](const std::string& Id) { if (!IsSomeone(Id)) Note("personne ne s'appelle \"" + Id + "\" sur la carte"); };
			if (!Q.ByPhone()) Someone(Q.Giver);
			if (!Q.Back.empty() && Q.Back != Q.Giver) Someone(Q.Back);
			for (const FPerson& C : Q.Cast)
			{
				if (!PlaceOf(M, C.Where)) Note("lieu inconnu, " + C.Where);
				for (const ArcMap::FFolk& F : M.Folks) if (C.Id == F.Id) Note("\"" + C.Id + "\" est déjà quelqu'un de la carte");
			}
			for (const std::string& A : Q.After)
			{
				bool bKnown = A.find('.') == std::string::npos ? A != Q.Id && B.Find(A) != nullptr : false;
				for (const ArcParole::FSpeaker& S : Words.Speakers) for (const ArcParole::FTalk& T : S.Talks) bKnown |= !T.bAlways && ArcParole::KeyOf(S, T) == A;
				if (!bKnown) Note("elle attend \"" + A + "\", qui n'existe pas : personne ne la donnera");
			}
			for (const FStep& S : Q.Steps) for (const FWay& W : S.Ways)
			{
				if (W.Do == EWay::Parler) Someone(W.What);
				else if (W.Do == EWay::Camp ? !Locate(M, B, W.What, P) || W.What.find('.') == std::string::npos : !W.Where.empty() && !PlaceOf(M, W.Where)) Note("lieu inconnu, " + W.Where);
				if ((W.Do == EWay::Ramasser || W.Do == EWay::Creuser) && !Known(Things, W.What)) Note("objet inconnu, " + W.What + " : des bagages prennent sa place");
				if (W.Do == EWay::Fabriquer && !Known(Forms, W.What)) Note("la table ne sait pas faire " + W.What);
			}
		}
		return Out;
	}

	// ----- Où en est une quête -----
	struct FState
	{
		std::string Id;
		int Stage = 0;               // 0 pas encore reçue ; 1, 2... l'étape en cours ; une de plus que les étapes : à rendre ; Done : finie
		int Way = 0;                 // la solution de la dernière étape faite, à partir de 1
		bool bTold = false;          // « trop tard » a été dit
		std::set<std::string> Dead;  // groupes battus, « étape.solution »
	};
	constexpr int Done = -1;

	inline std::string GroupKey(size_t Step, size_t Way) { return std::to_string(Step + 1) + "." + std::to_string(Way + 1); }

	/** Ce que la partie sait par ailleurs. */
	struct FWorld
	{
		virtual ~FWorld() = default;
		virtual bool HasHeard(const std::string& Talk) const = 0;
		virtual bool IsCleared(const std::string& Camp) const = 0;
		/** Ce camp revient, ou ce groupe. */
		virtual void Reopen(const std::string&) {}
		/** Fabriqué, ou arrivé, avant qu'on en soit à cette étape : cela compte. */
		virtual bool Already(const FWay&) const { return false; }
	};

	enum class EMoment { Proposer, Parler, Fini, Rappel, Ensuite, TropTard };
	struct FCue
	{
		const FQuest* Quest = nullptr;
		EMoment Moment = EMoment::Rappel;
		std::vector<std::string> Lines;
	};

	struct FBoard
	{
		std::vector<FState> States;

		FState& Of(const std::string& Id)
		{
			for (FState& S : States) if (S.Id == Id) return S;
			States.push_back({});
			States.back().Id = Id;
			return States.back();
		}
		const FState* Find(const std::string& Id) const
		{
			for (const FState& S : States) if (S.Id == Id) return &S;
			return nullptr;
		}
		/** L'étape en cours, même si le fichier a changé depuis. Vide : pas reçue, à rendre ou finie. */
		static const FStep* StepOf(const FQuest& Q, const FState* S) { return S && S->Stage > 0 && S->Stage <= int(Q.Steps.size()) ? &Q.Steps[size_t(S->Stage - 1)] : nullptr; }
		static bool IsToReturn(const FQuest& Q, const FState* S) { return S && S->Stage > int(Q.Steps.size()); }
		bool IsActive(const FQuest& Q) const { const FState* S = Find(Q.Id); return S && S->Stage > 0; }
		bool IsDone(const std::string& Id) const { const FState* S = Find(Id); return S && S->Stage == Done; }

		bool IsBeaten(const FQuest& Q, size_t Step, size_t Way, const FWorld& W) const
		{
			const FWay& Y = Q.Steps[Step].Ways[Way];
			const FState* S = Find(Q.Id);
			return Y.Do == EWay::Camp ? W.IsCleared(Y.What) : Y.Do == EWay::Groupe && S && S->Dead.count(GroupKey(Step, Way)) > 0;
		}
		/** Tous ses ennemis sont tombés avant qu'on la reçoive, et rien d'autre ne ferait avancer cette étape. */
		bool IsLost(const FQuest& Q, const FWorld& W) const
		{
			const FState* S = Find(Q.Id);
			if (Q.Early != EEarly::Perdue || (S && S->Stage != 0)) return false;
			for (size_t s = 0; s < Q.Steps.size(); ++s)
			{
				size_t Beaten = 0;
				for (size_t w = 0; w < Q.Steps[s].Ways.size(); ++w) Beaten += IsBeaten(Q, s, w, W);
				if (Beaten == Q.Steps[s].Ways.size()) return true;
			}
			return false;
		}
		/** Prête à être donnée (ou perdue) : ce qu'elle attend est arrivé. */
		bool IsReady(const FQuest& Q, const FWorld& W) const
		{
			const FState* S = Find(Q.Id);
			if (S && S->Stage != 0) return false;
			for (const std::string& A : Q.After) if (A.find('.') == std::string::npos ? !IsDone(A) : !W.HasHeard(A)) return false;
			return true;
		}

		/** Ce que cette personne a à dire d'une quête. bUrgent : seulement ce qui fait avancer une quête en cours ; sinon tout le reste, dans l'ordre d'importance. */
		FCue CueFor(const FBook& B, const std::string& Who, const FWorld& W, bool bUrgent) const
		{
			auto Cue = [](const FQuest& Q, EMoment M, const std::string& Name, const std::string& Spare) -> FCue
			{
				const ArcParole::FTalk* T = Q.Talk(Name);
				if (!T && Spare.empty()) return {};
				return { &Q, M, T ? T->Lines : std::vector<std::string>{ Spare } };
			};
			if (bUrgent)
			{
				for (const FQuest& Q : B.Quests)
				{
					const FState* S = Find(Q.Id);
					if (IsToReturn(Q, S) && Q.Back == Who)
					{
						const std::string Own = "fini " + std::to_string(S->Way);
						return Cue(Q, EMoment::Fini, Q.Talk(Own) ? Own : std::string("fini"), "Merci !");
					}
					if (const FStep* E = StepOf(Q, S)) for (const FWay& Y : E->Ways) if (Y.Do == EWay::Parler && Y.What == Who) return Cue(Q, EMoment::Parler, "parler " + Who, E->Text);
				}
				return {};
			}
			for (const FQuest& Q : B.Quests) if (Q.Giver == Who && IsReady(Q, W) && !IsLost(Q, W)) return Cue(Q, EMoment::Proposer, "proposer", Q.Title);
			for (const FQuest& Q : B.Quests)
			{
				const FState* S = Find(Q.Id);
				if (Q.Giver == Who && Q.Talk("trop tard") && IsReady(Q, W) && IsLost(Q, W) && !(S && S->bTold)) return Cue(Q, EMoment::TropTard, "trop tard", "");
			}
			for (const FQuest& Q : B.Quests) if (Q.Voice() == Who && Q.Talk("rappel") && IsActive(Q)) return Cue(Q, EMoment::Rappel, "rappel", "");
			for (size_t q = B.Quests.size(); q-- > 0;) if (B.Quests[q].Voice() == Who && B.Quests[q].Talk("ensuite") && IsDone(B.Quests[q].Id)) return Cue(B.Quests[q], EMoment::Ensuite, "ensuite", "");
			return {};
		}

		/** Ce qui vient de changer, pour l'afficher et donner la récompense. */
		enum class EChange { None, Started, Advanced, Finished };

		EChange Told(const FQuest& Q, EMoment M, const std::string& Who, FWorld& W)
		{
			FState& S = Of(Q.Id);
			if (M == EMoment::TropTard) { S.bTold = true; return EChange::None; }
			if (M == EMoment::Proposer && S.Stage == 0)
			{
				S.Stage = 1;
				const EChange After = Enter(Q, S, W);
				return After == EChange::Finished ? After : EChange::Started;
			}
			if (M == EMoment::Fini && IsToReturn(Q, &S)) { S.Stage = Done; return EChange::Finished; }
			if (M == EMoment::Parler) return Did(Q, EWay::Parler, Who, W);
			return EChange::None;
		}
		/** Quelque chose est arrivé : cela fait-il avancer cette quête ? What : l'objet, la personne, le lieu, le camp ou le signal. */
		EChange Did(const FQuest& Q, EWay Do, const std::string& What, FWorld& W)
		{
			FState& S = Of(Q.Id);
			if (const FStep* E = StepOf(Q, &S)) for (size_t w = 0; w < E->Ways.size(); ++w)
			{
				const FWay& Y = E->Ways[w];
				if (Y.Do == Do && (Do == EWay::Aller ? Y.Where : Y.What) == What) return Complete(Q, S, w, W);
			}
			return EChange::None;
		}
		/** Ce groupe ou ces vagues sont tombés. Un groupe compte même avant qu'on ait la quête. */
		EChange Beaten(const FQuest& Q, size_t Step, size_t Way, FWorld& W)
		{
			FState& S = Of(Q.Id);
			if (Step >= Q.Steps.size() || Way >= Q.Steps[Step].Ways.size()) return EChange::None;
			if (Q.Steps[Step].Ways[Way].Do == EWay::Groupe) S.Dead.insert(GroupKey(Step, Way));
			return S.Stage == int(Step) + 1 ? Complete(Q, S, Way, W) : EChange::None;
		}

	private:
		EChange Complete(const FQuest& Q, FState& S, size_t Way, FWorld& W)
		{
			S.Way = int(Way) + 1;
			++S.Stage;
			return Enter(Q, S, W);
		}
		/** On arrive à une étape : des ennemis déjà battus la font passer, ou reviennent. */
		EChange Enter(const FQuest& Q, FState& S, FWorld& W)
		{
			for (; S.Stage <= int(Q.Steps.size()); ++S.Stage)
			{
				const size_t Step = size_t(S.Stage - 1);
				int Passed = 0;
				for (size_t w = 0; w < Q.Steps[Step].Ways.size(); ++w)
				{
					if (W.Already(Q.Steps[Step].Ways[w])) { if (Passed == 0) Passed = int(w) + 1; continue; }
					if (!IsBeaten(Q, Step, w, W)) continue;
					if (Q.Early == EEarly::Reviennent)
					{
						if (Q.Steps[Step].Ways[w].Do == EWay::Camp) W.Reopen(Q.Steps[Step].Ways[w].What);
						S.Dead.erase(GroupKey(Step, w));
					}
					else if (Passed == 0) Passed = int(w) + 1;
				}
				if (Passed == 0) return EChange::Advanced;
				S.Way = Passed;
			}
			if (!Q.Back.empty()) return EChange::Advanced;
			S.Stage = Done;
			return EChange::Finished;
		}
	};

	/** Une solution, en une ligne du journal. */
	inline std::string Describe(const FWay& W, const FBook& B, const ArcMap::FMap& M, const ArcParole::FBook& Words)
	{
		const ArcMap::FLieu* L = PlaceOf(M, W.Where);
		const std::string At = L ? std::string(" (") + ArcParole::Lower(std::string(1, L->Name[0])) + (L->Name + 1) + ")" : std::string();
		const FThing* T = W.Do == EWay::Fabriquer ? Known(Forms, W.What) : Known(Things, W.What);
		// « La pioche » devient « la pioche » au milieu d'une phrase
		const std::string Thing = T ? ArcParole::Lower(std::string(1, T->Name[0])) + (T->Name + 1) : W.What;
		auto Someone = [&]() -> std::string
		{
			if (const FPerson* P = B.Person(W.What)) return P->Name;
			const ArcParole::FSpeaker* S = Words.Find(W.What);
			return S ? S->Name : W.What;
		};
		auto Foe = [&]() -> std::string
		{
			std::string Out;
			for (const std::vector<FPack>& Wave : W.Waves) for (const FPack& P : Wave)
			{
				const FFoeKind* K = Known(Foes, P.Kind);
				if (K && Out.find(K->Many) == std::string::npos) Out += (Out.empty() ? "" : ", ") + std::string(K->Many);
			}
			return Out;
		};
		switch (W.Do)
		{
		case EWay::Ramasser: return "Retrouver " + Thing + At;
		case EWay::Creuser: return "Creuser au X" + At;
		case EWay::Fabriquer: return "Fabriquer " + Thing;
		case EWay::Parler: return "Parler : " + Someone();
		case EWay::Aller: return "Aller voir" + At;
		case EWay::Camp: return "Nettoyer le camp";
		case EWay::Groupe: return "Battre : " + Foe() + At;
		case EWay::Vagues: return "Résister : " + Foe() + At;
		default: return std::string();
		}
	}

	/** Où la flèche mène. Vide : nulle part en particulier. */
	inline std::string Aim(const FQuest& Q, const FState* S)
	{
		if (FBoard::IsToReturn(Q, S)) return Q.Back;
		if (const FStep* E = FBoard::StepOf(Q, S)) for (const FWay& W : E->Ways) if (!W.Where.empty()) return W.Where;
		return std::string();
	}
}
