// Les dialogues, sans aucune dépendance à Unreal (Outils/VerifParole les vérifie) : lire Content/Arc/Textes/dialogues.txt,
// choisir ce qu'un personnage dit maintenant, et avancer bulle par bulle. Tout est en UTF-8.
// Le format est expliqué en haut du fichier de textes. Une erreur n'arrête jamais le jeu : elle est notée, avec sa ligne, et le reste marche.
#pragma once

#include <algorithm>
#include <string>
#include <vector>

namespace ArcParole
{
	// ----- Réglages -----
	constexpr float Reach = 280.f;     // on peut lui parler jusque-là (cm, d'un milieu à l'autre) : plus près et devant lui, on le cacherait
	constexpr float Leave = 430.f;     // plus loin, on est parti : la bulle se ferme
	constexpr double Skim = 0.22;      // un double appui ne saute pas une bulle
	constexpr double Rest = 0.6;       // après la dernière bulle, le bouton ne recommence pas tout de suite
	constexpr int LongLine = 130;      // lettres : au-delà, la bulle est trop grosse à l'écran
	constexpr int LongMurmur = 48;     // une petite bulle, une ou deux lignes
	constexpr int ManyLines = 4;

	// ----- Les gestes (« * payer 1 ») et les murmures -----
	enum class EAct { Payer, Recevoir, Soin, Bruit };
	/** Il a lieu quand on quitte la bulle d'avant : Before est le rang de la bulle d'après. */
	struct FAct { EAct Do = EAct::Bruit; int Num = 0; std::string What; int Before = 0; };
	enum class EPlace { Partout, Rue, Maison, Eglise, Tombe };
	struct FMurmur { EPlace Place = EPlace::Partout; std::string Line; };
	constexpr int MostGold = 500;
	const char* const ClayWord = "{pate}";  // remplacé par un vrai indice (ArcIndiceCore.h)
	const char* const PoorTalk = "sans_argent";

	struct FTalk
	{
		std::string Id;
		std::vector<std::string> After; // « personnage.conversation » déjà entendues
		std::vector<std::string> Lines;
		std::vector<FAct> Acts;
		int Row = 0;
		bool NeedsClay() const { for (const std::string& L : Lines) if (L.find(ClayWord) != std::string::npos) return true; return false; }
		bool bAlways = false;           // « toujours » : répétée, jamais retenue
	};
	struct FSpeaker
	{
		std::string Id, Name;
		std::vector<FTalk> Talks;
		std::vector<std::string> Poor;   // « sans_argent » : quand on n'a pas de quoi payer
		std::vector<FMurmur> Murmurs;    // ce qu'il dit tout seul
	};
	struct FBook
	{
		std::vector<FSpeaker> Speakers;
		std::vector<std::string> Notes; // « ligne 12 : ... », pour celui qui écrit les textes

		const FSpeaker* Find(const std::string& Id) const
		{
			for (const FSpeaker& S : Speakers) if (S.Id == Id) return &S;
			return nullptr;
		}
	};

	/** Le nom d'une conversation dans la sauvegarde. */
	inline std::string KeyOf(const FSpeaker& S, const FTalk& T) { return S.Id + "." + T.Id; }

	inline int Letters(const std::string& S)
	{
		int Num = 0;
		for (const char C : S) Num += (static_cast<unsigned char>(C) & 0xC0) != 0x80;
		return Num;
	}

	inline std::string Trim(const std::string& S)
	{
		const size_t A = S.find_first_not_of(" \t\r"), B = S.find_last_not_of(" \t\r");
		return A == std::string::npos ? std::string() : S.substr(A, B - A + 1);
	}

	inline bool IsUtf8(const std::string& S)
	{
		for (size_t i = 0; i < S.size(); ++i)
		{
			const unsigned char C = static_cast<unsigned char>(S[i]);
			const int More = C < 0x80 ? 0 : C >= 0xC2 && C < 0xE0 ? 1 : C >= 0xE0 && C < 0xF0 ? 2 : C >= 0xF0 && C < 0xF5 ? 3 : -1;
			if (More < 0) return false;
			for (int k = 0; k < More; ++k) if (++i >= S.size() || (static_cast<unsigned char>(S[i]) & 0xC0) != 0x80) return false;
		}
		return true;
	}

	/** Un fichier enregistré « ANSI » par un vieux Bloc-notes : les accents redeviennent lisibles. */
	inline std::string FromAnsi(const std::string& S)
	{
		static const unsigned short High[32] = { 0x20AC, 0x20, 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, 0x20, 0x17D, 0x20,
			0x20, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, 0x20, 0x17E, 0x178 };
		std::string Out;
		for (const char Raw : S)
		{
			const unsigned B = static_cast<unsigned char>(Raw), C = B >= 0x80 && B < 0xA0 ? High[B - 0x80] : B;
			if (C < 0x80) Out += char(C);
			else if (C < 0x800) { Out += char(0xC0 | (C >> 6)); Out += char(0x80 | (C & 63)); }
			else { Out += char(0xE0 | (C >> 12)); Out += char(0x80 | ((C >> 6) & 63)); Out += char(0x80 | (C & 63)); }
		}
		return Out;
	}

	/** « Bonjour ! » : l'espace avant le signe devient insécable, le signe ne passe jamais seul à la ligne. */
	inline std::string Typeset(const std::string& S)
	{
		static const std::string Open = "\xC2\xAB", Shut = "\xC2\xBB", Hard = "\xC2\xA0";
		std::string Out;
		for (size_t i = 0; i < S.size(); ++i)
		{
			if (S[i] == '\t') { Out += ' '; continue; }
			const bool bBefore = i + 1 < S.size() && (std::string("!?:;").find(S[i + 1]) != std::string::npos || S.compare(i + 1, 2, Shut) == 0);
			const bool bAfter = i >= 2 && S.compare(i - 2, 2, Open) == 0;
			if (S[i] == ' ' && (bBefore || bAfter)) Out += Hard;
			else Out += S[i];
		}
		return Out;
	}

	inline bool IsId(const std::string& S)
	{
		if (S.empty()) return false;
		for (const char C : S) if (!((C >= 'a' && C <= 'z') || (C >= '0' && C <= '9') || C == '_')) return false;
		return true;
	}
	/** Les majuscules ne comptent pas, comme dans la sauvegarde. */
	inline std::string Lower(std::string S)
	{
		for (char& C : S) if (C >= 'A' && C <= 'Z') C = char(C - 'A' + 'a');
		return S;
	}

	inline FBook Read(std::string Text)
	{
		FBook B;
		auto Note = [&B](int Row, const std::string& What) { B.Notes.push_back("ligne " + std::to_string(Row) + " : " + What); };
		if (Text.compare(0, 3, "\xEF\xBB\xBF") == 0) Text.erase(0, 3);
		if (!IsUtf8(Text)) Text = FromAnsi(Text);

		int Who = -1;           // personnage en cours
		bool bTalk = false;     // une conversation est ouverte : les lignes sont ses bulles
		bool bSkip = false;     // le titre était faux : ses lignes sont sautées, une seule remarque suffit
		int Into = 0;           // où vont les lignes : 0 une conversation, 1 les murmures, 2 « sans_argent »
		EPlace Where = EPlace::Partout;
		bool bLost = false;     // le nom du personnage était faux : pareil pour toutes ses conversations
		int Row = 0;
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
				bTalk = false;
				bSkip = bLost = true;
				Who = -1;
				if (!IsId(Id)) { Note(Row, "nom de personnage illisible ; il faut par exemple [barman] Le barman"); continue; }
				if (B.Find(Id)) { Note(Row, "le personnage [" + Id + "] est déjà plus haut"); continue; }
				const std::string Name = Trim(L.substr(Close + 1));
				if (Name.empty()) Note(Row, "[" + Id + "] n'a pas de nom à afficher");
				B.Speakers.push_back({ Id, Typeset(Name.empty() ? Id : Name), {}, {}, {} });
				Who = int(B.Speakers.size()) - 1;
				bSkip = bLost = false;
				continue;
			}
			if (L[0] == '>')
			{
				bTalk = false;
				if (Who < 0) { if (!bLost) Note(Row, "cette conversation n'est à personne : il manque [un personnage] au-dessus"); bSkip = true; continue; }
				bSkip = true;
				// des mots, séparés par des espaces ou des virgules
				std::vector<std::string> Words;
				std::string Word;
				for (const char C : L.substr(1) + " ")
				{
					if (C != ' ' && C != '\t' && C != ',') { Word += C; continue; }
					if (!Word.empty()) Words.push_back(Lower(Word));
					Word.clear();
				}
				FSpeaker& S = B.Speakers[size_t(Who)];
				if (Words.empty() || !IsId(Words[0])) { Note(Row, "nom de conversation illisible ; il faut par exemple > bonjour"); continue; }
				if (Words[0] == "murmure" || Words[0] == PoorTalk)
				{
					Into = Words[0] == "murmure" ? 1 : 2;
					Where = EPlace::Partout;
					static const char* const Places[] = { "", "rue", "maison", "eglise", "tombe" };
					bool bOk = Words.size() == 1;
					for (int k = 1; k < 5 && Into == 1 && Words.size() == 2; ++k) if (Words[1] == Places[k] || (k == 3 && Words[1] == "\xC3\xA9glise")) { Where = EPlace(k); bOk = true; }
					if (!bOk) { Note(Row, Into == 1 ? "lieu inconnu ; il faut rue, maison, eglise ou tombe, par exemple > murmure rue" : "rien ne suit > sans_argent"); continue; }
					bTalk = true;
					bSkip = false;
					continue;
				}
				Into = 0;
				FTalk T;
				T.Id = Words[0];
				T.Row = Row;
				T.bAlways = T.Id == "toujours";
				bool bBad = false;
				for (const FTalk& O : S.Talks) bBad |= !T.bAlways && O.Id == T.Id;
				if (bBad) { Note(Row, "[" + S.Id + "] a déjà une conversation \"" + T.Id + "\""); continue; }
				if (Words.size() > 1)
				{
					if ((Words[1] != "apr\xC3\xA8s" && Words[1] != "apres") || Words.size() == 2) { Note(Row, "je ne comprends pas la fin ; il faut par exemple > suite après sherif.bonjour"); continue; }
					for (size_t k = 2; k < Words.size(); ++k) T.After.push_back(Words[k].find('.') == std::string::npos ? S.Id + "." + Words[k] : Words[k]);
				}
				S.Talks.push_back(T);
				bTalk = true;
				bSkip = false;
				continue;
			}
			if (!bTalk)
			{
				if (!bSkip) Note(Row, "cette phrase n'est dans aucune conversation : il manque une ligne qui commence par >");
				bSkip = true;
				continue;
			}
			if (L[0] == '*')
			{
				if (Into != 0) { Note(Row, "un geste ne va que dans une conversation"); continue; }
				FAct A;
				const std::string Do = Trim(L.substr(1));
				const size_t Gap = Do.find(' ');
				const std::string Verb = Lower(Do.substr(0, Gap)), Rest1 = Gap == std::string::npos ? std::string() : Lower(Trim(Do.substr(Gap)));
				bool bNum = !Rest1.empty() && Rest1.size() < 5;
				for (const char D : Rest1) bNum &= D >= '0' && D <= '9';
				if (Verb == "bruit" && IsId(Rest1)) A.What = Rest1;
				else if ((Verb == "payer" || Verb == "recevoir" || Verb == "soin") && bNum && std::stoi(Rest1) > 0 && std::stoi(Rest1) <= MostGold)
				{
					A.Do = Verb == "payer" ? EAct::Payer : Verb == "recevoir" ? EAct::Recevoir : EAct::Soin;
					A.Num = std::stoi(Rest1);
				}
				else { Note(Row, "je ne comprends pas ce geste ; il faut par exemple * payer 1, * recevoir 1, * soin 10 ou * bruit pet"); continue; }
				FTalk& In = B.Speakers[size_t(Who)].Talks.back();
				A.Before = int(In.Lines.size());
				if (A.Before == 0) { Note(Row, "un geste vient après une phrase, jamais en premier"); continue; }
				In.Acts.push_back(A);
				continue;
			}
			if (Letters(L) > LongLine) Note(Row, "phrase longue (" + std::to_string(Letters(L)) + " lettres) : la couper en deux lignes");
			if (Into == 1)
			{
				if (Letters(L) > LongMurmur) Note(Row, "murmure long (" + std::to_string(Letters(L)) + " lettres) : " + std::to_string(LongMurmur) + " au plus");
				B.Speakers[size_t(Who)].Murmurs.push_back({ Where, Typeset(L) });
				continue;
			}
			if (Into == 2) { B.Speakers[size_t(Who)].Poor.push_back(Typeset(L)); continue; }
			FTalk& T = B.Speakers[size_t(Who)].Talks.back();
			T.Lines.push_back(Typeset(L));
			if (int(T.Lines.size()) == ManyLines + 1) Note(Row, "plus de " + std::to_string(ManyLines) + " bulles de suite : c'est beaucoup");
		}

		for (const FSpeaker& S : B.Speakers) for (const FTalk& T : S.Talks)
		{
			if (T.Lines.empty()) Note(T.Row, "la conversation \"" + T.Id + "\" est vide");
			for (const std::string& Key : T.After)
			{
				bool bKnown = false;
				for (const FSpeaker& O : B.Speakers) for (const FTalk& P : O.Talks) bKnown |= !P.bAlways && KeyOf(O, P) == Key;
				if (!bKnown) Note(T.Row, "\"" + Key + "\" n'existe pas : cette conversation ne sera jamais dite");
			}
		}
		return B;
	}

	/**
	 * Ce qu'il dit maintenant : la première conversation permise et pas encore entendue ; sinon un de ses « toujours », à tour de rôle (Turn) ;
	 * sinon la dernière qu'il a dite. bClay : il reste de la pâte à indiquer. Nul : il n'a rien à dire. Heard(clé) : déjà entendue ?
	 */
	template <class FHeard> const FTalk* Pick(const FSpeaker& S, FHeard Heard, int Turn, bool bClay = true)
	{
		std::vector<const FTalk*> Again;
		const FTalk* Last = nullptr;
		for (const FTalk& T : S.Talks)
		{
			if (T.Lines.empty() || (!bClay && T.NeedsClay()) || !std::all_of(T.After.begin(), T.After.end(), Heard)) continue;
			if (T.bAlways) { Again.push_back(&T); continue; }
			if (!Heard(KeyOf(S, T))) return &T;
			Last = &T;
		}
		return Again.empty() ? Last : Again[size_t(std::max(0, Turn)) % Again.size()];
	}

	/** Une conversation en cours. Ses phrases sont copiées : le fichier peut être relu pendant ce temps. */
	struct FScene
	{
		std::string Name, Key;          // Key vide : rien à retenir
		std::vector<std::string> Lines, Poor;
		std::vector<FAct> Acts;
		int At = -1;                    // bulle affichée ; -1 : personne ne parle
		double Since = -100.0;          // depuis quand elle l'est, ou depuis quand la conversation est finie

		bool IsOn() const { return At >= 0; }
		bool IsLast() const { return IsOn() && At + 1 >= int(Lines.size()); }
		/** Ce que le prochain appui coûte, en pièces. */
		int Price() const
		{
			int N = 0;
			for (const FAct& A : Acts) if (IsOn() && A.Before == At + 1 && A.Do == EAct::Payer) N += A.Num;
			return N;
		}
		/** Tout est dit, et il ne reste aucun geste à faire : on peut la retenir. */
		bool IsSaid() const
		{
			if (!IsLast()) return false;
			for (const FAct& A : Acts) if (A.Before > At) return false;
			return true;
		}

		void Start(const FSpeaker& S, const FTalk& T, double Now, const std::string& Clay = std::string())
		{
			Name = S.Name;
			Key = T.bAlways ? std::string() : KeyOf(S, T);
			Lines = T.Lines;
			for (std::string& L : Lines) for (size_t k; (k = L.find(ClayWord)) != std::string::npos;) L.replace(k, std::string(ClayWord).size(), Clay);
			Acts = T.Acts;
			Poor = S.Poor;
			if (Poor.empty()) Poor.push_back(Typeset("Tes poches sont vides. Reviens plus tard."));
			At = 0;
			Since = Now;
		}
		/** Le bouton, pendant une conversation : la bulle suivante, ou la fin. Do(geste) : à faire maintenant. Gold : ce qu'on a ; trop peu, il le dit. */
		template <class FDo> void Press(double Now, int Gold, FDo Do)
		{
			if (!IsOn() || Now - Since < Skim) return;
			Since = Now;
			if (Price() > Gold)
			{
				Lines = Poor;
				Acts.clear();
				Key.clear();
				At = 0;
				return;
			}
			const int Next = At + 1;
			At = IsLast() ? -1 : Next;
			for (const FAct& A : Acts) if (A.Before == Next) Do(A);
		}
		void Press(double Now) { Press(Now, 1 << 30, [](const FAct&) {}); }
		void Stop(double Now)
		{
			if (IsOn()) { At = -1; Since = Now; }
		}
		/** Vient-elle de finir ? Le même appui ne doit ni la recommencer, ni faire rouler le héros. */
		bool IsResting(double Now) const { return !IsOn() && Now - Since < Rest; }
	};
}
