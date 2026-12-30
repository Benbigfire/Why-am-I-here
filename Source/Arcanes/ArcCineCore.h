// Les cinématiques, sans aucune dépendance à Unreal (Outils/VerifCine les vérifie et les dessine) : où est la caméra à chaque
// instant, à quelle vitesse passe le temps, comment le nom d'un boss s'imprime, et la lecture de Content/Arc/Textes/boss.txt.
// Les temps sont en secondes vraies : un plan de 2 s au ralenti dure 2 s pour celui qui regarde.
#pragma once

#include "ArcParoleCore.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace ArcCine
{
	// ----- Réglages -----
	constexpr float SlowIn = 0.22f;     // le temps ralentit et repart en douceur
	constexpr float SlowMin = 0.05f;    // plus lent, le réseau ne suivrait plus
	constexpr float BandIn = 0.35f, BandOut = 0.3f;
	constexpr float Deaf = 0.6f;        // au tout début, un appui parti en plein combat ne passe pas la scène
	constexpr float Skim = 0.15f;       // le même appui peut arriver deux fois
	constexpr float Confirm = 2.5f;     // première fois : le second appui doit venir avant
	constexpr float StepMax = 0.1f;     // une image très longue (chargement) ne mange pas un plan entier

	struct FV
	{
		float X = 0.f, Y = 0.f, Z = 0.f;
		FV operator+(const FV& O) const { return { X + O.X, Y + O.Y, Z + O.Z }; }
		FV operator-(const FV& O) const { return { X - O.X, Y - O.Y, Z - O.Z }; }
		FV operator*(float S) const { return { X * S, Y * S, Z * S }; }
	};
	struct FView { FV Eye, Look; float Fov = 50.f; };

	/** Un plan. Tout est en cm, dans le repère de la carte. */
	struct FShot
	{
		float Time = 2.f;
		FV From, To, LookFrom, LookTo;
		float FovFrom = 50.f, FovTo = 50.f;
		float Glide = 0.f;   // 0 : coupe franche ; sinon, secondes de glissement depuis le plan d'avant
		float Slow = 1.f;
		float Shake = 0.f;   // cm au début du plan, calmée à la fin
	};

	inline float Clamp01(float X) { return X < 0.f ? 0.f : X > 1.f ? 1.f : X; }
	inline float Smooth(float X) { X = Clamp01(X); return X * X * (3.f - 2.f * X); }
	inline float Mix(float A, float B, float K) { return A + (B - A) * K; }
	inline FV Mix(const FV& A, const FV& B, float K) { return A + (B - A) * K; }
	inline FView Mix(const FView& A, const FView& B, float K) { return { Mix(A.Eye, B.Eye, K), Mix(A.Look, B.Look, K), Mix(A.Fov, B.Fov, K) }; }

	/** Le plan seul, à U (0 à 1) de sa durée. */
	inline FView ViewOf(const FShot& S, float U)
	{
		U = Clamp01(U);
		return { Mix(S.From, S.To, U), Mix(S.LookFrom, S.LookTo, U), Mix(S.FovFrom, S.FovTo, U) };
	}

	template <class TShots> float Length(const TShots& Shots)
	{
		float T = 0.f;
		for (const auto& S : Shots) T += std::max(0.01f, S.Time);
		return T;
	}

	/** Quel plan à T, et depuis combien de temps. Après la fin : le dernier, terminé. */
	template <class TShots> int Which(const TShots& Shots, float T, float& Local)
	{
		int i = 0, Num = 0;
		for (const auto& S : Shots) { (void)S; ++Num; }
		Local = std::max(0.f, T);
		for (const auto& S : Shots)
		{
			const float Long = std::max(0.01f, S.Time);
			if (Local < Long || i + 1 >= Num) { Local = std::min(Local, Long); return i; }
			Local -= Long;
			++i;
		}
		return -1;
	}

	/** Une secousse calme et sans hasard : la même sur tous les écrans. */
	inline FV Tremble(float T, float Size)
	{
		return { Size * (0.6f * std::sin(T * 31.f) + 0.4f * std::sin(T * 53.f + 1.3f)), Size * (0.6f * std::sin(T * 37.f + 2.1f) + 0.4f * std::sin(T * 61.f)), Size * (0.7f * std::sin(T * 43.f + 0.7f) + 0.3f * std::sin(T * 71.f)) };
	}

	/** La vue à T. Game : celle du jeu au départ, d'où glisse le premier plan s'il n'est pas une coupe. */
	template <class TShots> FView At(const TShots& Shots, float T, const FView& Game)
	{
		float L = 0.f;
		const int i = Which(Shots, T, L);
		if (i < 0) return Game;
		const FShot& S = Shots[i];
		FView V = ViewOf(S, L / std::max(0.01f, S.Time));
		if (S.Glide > 0.f && L < S.Glide) V = Mix(i > 0 ? ViewOf(Shots[i - 1], 1.f) : Game, V, Smooth(L / S.Glide));
		if (S.Shake > 0.f)
		{
			const FV D = Tremble(T, S.Shake * (1.f - Clamp01(L / std::max(0.01f, S.Time))));
			V.Eye = V.Eye + D;
			V.Look = V.Look + D;
		}
		return V;
	}

	/** Vitesse du jeu à T : 1 = normale. */
	template <class TShots> float Speed(const TShots& Shots, float T)
	{
		float L = 0.f;
		const int i = Which(Shots, T, L);
		if (i < 0) return 1.f;
		const auto Want = [&Shots](int k) { return k < 0 ? 1.f : std::min(1.f, std::max(SlowMin, float(Shots[k].Slow))); };
		return Mix(Want(i - 1), Want(i), Smooth(L / SlowIn));
	}

	inline float Bands(float T, float Long) { return Smooth(T / BandIn) * (1.f - Smooth((T - (Long - BandOut)) / BandOut)); }

	/** Un texte affiché de 0 à Long : il arrive et repart en fondu. */
	inline float Fade(float T, float Long, float In = 0.15f, float Out = 0.2f) { return T < 0.f || T > Long ? 0.f : Clamp01(std::min(T / In, (Long - T) / Out)); }

	/** Passer. La première fois qu'on voit une scène, il faut appuyer deux fois ; ensuite, une seule. */
	struct FSkip
	{
		float Last = -100.f;
		bool bAsked = false;
		/** Vrai : on veut passer. */
		bool Press(float T, bool bSeen)
		{
			if (bAsked || T < Deaf || T - Last < Skim) return false;
			bAsked = bSeen || T - Last < Confirm;
			Last = T;
			return bAsked;
		}
		bool IsWarning(float T) const { return !bAsked && T - Last < Confirm; }
	};

	// ----- Le nom d'un boss, imprimé dans une plaque de pâte -----
	/** La plaque tombe et s'écrase ; largeur et hauteur, 1 = posée. */
	inline void Slab(float T, float& W, float& H)
	{
		const float K = Smooth(T / 0.14f), B = T < 0.14f ? 0.f : std::exp(-(T - 0.14f) * 9.f) * std::cos((T - 0.14f) * 26.f);
		W = Mix(0.35f, 1.f, K) + 0.09f * B;
		H = Mix(1.9f, 1.f, K) - 0.24f * B;
	}
	constexpr float FirstLetter = 0.2f, AllLetters = 0.55f; // le nom s'imprime dans ce temps, court ou long
	inline float LetterAt(int i, int Num) { return FirstLetter + AllLetters * float(i) / float(std::max(1, Num)); }
	/** Taille d'une lettre : elle arrive de près et s'enfonce. 0 : pas encore là. */
	inline float LetterSize(float T, int i, int Num)
	{
		const float L = T - LetterAt(i, Num);
		return L < 0.f ? 0.f : 1.f + 0.9f * (1.f - Smooth(L / 0.11f));
	}
	/** Chacune un peu de travers, toujours pareil : posée à la main. En part de la taille de la lettre. */
	inline float LetterLift(int i) { return 0.045f * std::sin(float(i) * 2.399f + 0.5f); }
	constexpr float NickAt = 0.95f; // puis le surnom glisse dessous
	inline float NickIn(float T) { const float K = Clamp01((T - NickAt) / 0.22f); return 1.f - (1.f - K) * (1.f - K) * (1.f - K); }

	// ----- Présentation des boss : Content/Arc/Textes/boss.txt -----
	struct FBossCard
	{
		std::string Id, Name, Nick, Line;
		int Row = 0;
	};
	struct FBossBook
	{
		std::vector<FBossCard> Cards;
		std::vector<std::string> Notes;
		const FBossCard* Find(const std::string& Id) const
		{
			for (const FBossCard& C : Cards) if (C.Id == Id) return &C;
			return nullptr;
		}
	};
	constexpr int NameLong = 26, NickLong = 48, LineLong = 90; // lettres : au-delà, ça ne tient plus ou ne se lit pas à temps

	/** « [forge] » puis « nom : », « surnom : », « phrase : ». Une erreur est notée avec sa ligne, le reste marche. */
	inline FBossBook ReadBosses(std::string Text)
	{
		using namespace ArcParole;
		FBossBook B;
		auto Note = [&B](int Row, const std::string& What) { B.Notes.push_back("ligne " + std::to_string(Row) + " : " + What); };
		if (Text.compare(0, 3, "\xEF\xBB\xBF") == 0) Text.erase(0, 3);
		if (!IsUtf8(Text)) Text = FromAnsi(Text);
		int Row = 0;
		bool bOpen = false;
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
				bOpen = IsId(Id) && !B.Find(Id);
				if (!IsId(Id)) Note(Row, "nom de boss illisible ; il faut par exemple [forge]");
				else if (!bOpen) Note(Row, "le boss [" + Id + "] est déjà plus haut");
				if (bOpen) { FBossCard C; C.Id = Id; C.Row = Row; B.Cards.push_back(C); }
				continue;
			}
			const size_t Colon = L.find(':');
			const std::string Key = Colon == std::string::npos ? std::string() : Lower(Trim(L.substr(0, Colon)));
			const std::string What = Colon == std::string::npos ? std::string() : Trim(L.substr(Colon + 1));
			if (Key != "nom" && Key != "surnom" && Key != "phrase") { Note(Row, "je ne comprends pas ; il faut commencer par nom :, surnom : ou phrase :"); continue; }
			if (!bOpen) { if (B.Cards.empty()) Note(Row, "il manque [un boss] au-dessus"); continue; }
			FBossCard& C = B.Cards.back();
			const int Max = Key == "nom" ? NameLong : Key == "surnom" ? NickLong : LineLong;
			if (Letters(What) > Max) Note(Row, "trop long pour l'écran (" + std::to_string(Letters(What)) + " lettres, " + std::to_string(Max) + " au plus)");
			(Key == "nom" ? C.Name : Key == "surnom" ? C.Nick : C.Line) = Typeset(What);
		}
		for (const FBossCard& C : B.Cards) if (C.Name.empty()) Note(C.Row, "[" + C.Id + "] n'a pas de nom");
		return B;
	}

	// ----- Cadrages -----
	/** Ce qu'il faut savoir d'un boss pour le filmer. */
	struct FStar
	{
		FV Feet;                 // le sol sous lui (pour la Matriarche, la surface de l'eau)
		float Yaw = 180.f;       // vers où il regarde, degrés
		float Tall = 300.f;      // hauteur de sa tête
		float Far = 300.f;       // sa taille à l'image : la distance de la caméra en dépend
		float Most = 1400.f;     // premier plan : recul le plus grand, sans sortir de la salle
		float Side = 1.f;        // le côté libre pour la caméra : 1 à sa gauche, -1 à sa droite
	};
	constexpr float Reveal = 1.7f, Speak = 2.5f, Card = 3.1f;

	/** À Angle degrés de son regard, à Far cm, Up cm au-dessus de ses pieds. */
	inline FV Around(const FStar& S, float Angle, float Far, float Up)
	{
		const float A = (S.Yaw + Angle * S.Side) * 0.01745329f;
		return { S.Feet.X + std::cos(A) * Far, S.Feet.Y + std::sin(A) * Far, S.Feet.Z + Up };
	}

	/**
	 * Un boss en trois plans : on le découvre des pieds à la tête ; de près, il parle ; puis le temps se fige presque,
	 * il est d'un côté de l'image et son nom de l'autre.
	 */
	inline std::vector<FShot> Present(const FStar& S)
	{
		const float Big = S.Far;
		std::vector<FShot> Out(3);
		FShot& A = Out[0];
		A.Time = Reveal;
		A.From = Around(S, 24.f, std::min(Big * 2.6f, S.Most), Big * 0.22f);
		A.To = Around(S, 14.f, std::min(Big * 2.1f, S.Most * 0.9f), Big * 0.42f);
		A.LookFrom = Around(S, 0.f, 0.f, Big * 0.18f);
		A.LookTo = Around(S, 0.f, 0.f, S.Tall * 0.72f);
		A.FovFrom = 44.f; A.FovTo = 48.f;
		FShot& B = Out[1];
		B.Time = Speak;
		B.From = Around(S, -20.f, Big * 1.55f, S.Tall * 0.66f);
		B.To = Around(S, -14.f, Big * 1.3f, S.Tall * 0.72f);
		B.LookFrom = B.LookTo = Around(S, 0.f, Big * 0.1f, S.Tall * 0.8f);
		B.FovFrom = 42.f; B.FovTo = 36.f;
		FShot& C = Out[2];
		C.Time = Card;
		C.Slow = 0.06f;
		C.Shake = 14.f;
		C.From = Around(S, 34.f, Big * 2.0f, S.Tall * 0.3f);
		C.To = Around(S, 40.f, Big * 1.85f, S.Tall * 0.33f);
		// on vise à côté de lui : il laisse la place à son nom
		const float R = (S.Yaw + 37.f * S.Side) * 0.01745329f;
		const FV Left = { -std::sin(R), std::cos(R), 0.f }; // la gauche de l'image
		C.LookFrom = C.LookTo = Around(S, 0.f, 0.f, S.Tall * 0.56f) + Left * (-Big * 0.5f);
		C.FovFrom = 50.f; C.FovTo = 47.f;
		return Out;
	}
}
