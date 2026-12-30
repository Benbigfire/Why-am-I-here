// Le téléphone du sage, sans aucune dépendance à Unreal (Outils/VerifTelephone le vérifie et le dessine) : lire Content/Arc/Textes/telephone.txt,
// faire défiler les publications sans fin, et dire quoi dessiner, pour un écran de 1080 de haut. Tout est en UTF-8.
// Le format est expliqué en haut du fichier de textes. Une erreur n'arrête jamais le jeu : elle est notée, avec sa ligne, et le reste marche.
#pragma once

#include "ArcParoleCore.h"
#include <cmath>
#include <functional>
#include <map>
#include <set>

namespace ArcTel
{
	// ----- Mesures, pour un écran de 1080 de haut -----
	constexpr float PhoneW = 560.f, PhoneH = 1040.f; // l'image cadre.png
	constexpr float ScreenX = 28.f, ScreenY = 70.f, ScreenW = 504.f, ScreenH = 884.f; // l'écran, dans cette image
	constexpr float HeadH = 64.f;
	constexpr float FeedH = ScreenH - HeadH;
	constexpr float TextPx = 28.f, ComPx = 25.f, BigPx = 36.f, NamePx = 28.f; // sur la Deck, une unité fait 0,74 pixel
	constexpr float Edge = 16.f;
	// ----- Gestes -----
	constexpr float StickSpeed = 1900.f, Glide = 3.2f, Snap = 13.f, WheelStep = 190.f;
	constexpr int AdMin = 5, AdMax = 8; // une pub après tant de publications, au hasard entre les deux
	constexpr int LongText = 160, LongCom = 110, ManyComs = 5;

	struct FCom { std::string Who, Text; };
	struct FPost
	{
		std::string Id, Who, Photo, Text; // Photo vide : un message
		std::string Back; // le fond d'un message : une couleur (BackOf), ou une image, fond_<nom>.jpg
		std::vector<FCom> Coms;
		int Likes = 0, Row = 0;
		bool bAd = false; // une ligne « pub » : elle ne passe que de temps en temps, avec son étiquette
	};
	struct FBook
	{
		std::map<std::string, std::string> Faces; // compte -> visage
		std::vector<FPost> Posts;
		std::vector<std::string> Notes;
	};

	/** Un compte : ce qu'on peut taper dans un nom, sans espace ni deux-points. */
	inline bool IsAccount(const std::string& S) { return !S.empty() && S.find_first_of(" \t:[]") == std::string::npos; }

	inline FBook Read(std::string Text)
	{
		using ArcParole::Trim;
		FBook B;
		const auto Note = [&B](int Row, const std::string& What) { B.Notes.push_back("ligne " + std::to_string(Row) + " : " + What); };
		if (Text.compare(0, 3, "\xEF\xBB\xBF") == 0) Text.erase(0, 3);
		if (!ArcParole::IsUtf8(Text)) Text = ArcParole::FromAnsi(Text);
		int Row = 0;
		bool bIn = false, bSkip = false;
		for (size_t From = 0; From <= Text.size();)
		{
			const size_t End = std::min(Text.find('\n', From), Text.size());
			const std::string L = Trim(Text.substr(From, End - From));
			From = End + 1;
			++Row;
			if (L.empty() || L[0] == '#') continue;
			const size_t Colon = L.find(':');
			const std::string Left = Trim(L.substr(0, std::min(Colon, L.size()))), Right = Colon == std::string::npos ? std::string() : Trim(L.substr(Colon + 1));
			if (L[0] == '@')
			{
				const std::string Who = Trim(Left.substr(1)), Face = ArcParole::Lower(Right);
				if (!IsAccount(Who) || !ArcParole::IsId(Face)) { Note(Row, "compte illisible ; il faut par exemple @bob_lave : ancien"); continue; }
				B.Faces[Who] = Face;
				continue;
			}
			if (L[0] == '[')
			{
				const size_t Close = L.find(']');
				FPost P;
				P.Id = Close == std::string::npos ? std::string() : ArcParole::Lower(Trim(L.substr(1, Close - 1)));
				P.Who = Close == std::string::npos ? std::string() : Trim(L.substr(Close + 1));
				P.Row = Row;
				bIn = false;
				bSkip = true;
				if (!ArcParole::IsId(P.Id)) { Note(Row, "nom de publication illisible ; il faut par exemple [lave] bob_lave"); continue; }
				if (std::any_of(B.Posts.begin(), B.Posts.end(), [&P](const FPost& O) { return O.Id == P.Id; })) { Note(Row, "la publication [" + P.Id + "] est déjà plus haut"); continue; }
				if (!IsAccount(P.Who)) { Note(Row, "[" + P.Id + "] : il manque le compte qui la publie"); continue; }
				B.Posts.push_back(P);
				bIn = true;
				bSkip = false;
				continue;
			}
			if (!bIn)
			{
				if (!bSkip) Note(Row, "cette ligne n'est dans aucune publication : il manque une ligne comme [lave] bob_lave");
				bSkip = true;
				continue;
			}
			FPost& P = B.Posts.back();
			const std::string Key = ArcParole::Lower(Left);
			if (Key == "pub" && Colon == std::string::npos) { P.bAd = true; continue; }
			if (L[0] == '>')
			{
				const std::string Who = Trim(Left.substr(1));
				if (Colon == std::string::npos || !IsAccount(Who) || Right.empty()) { Note(Row, "commentaire illisible ; il faut par exemple > os_court : Une phrase."); continue; }
				P.Coms.push_back({ Who, ArcParole::Typeset(Right) });
				if (ArcParole::Letters(Right) > LongCom) Note(Row, "commentaire long (" + std::to_string(ArcParole::Letters(Right)) + " lettres)");
				if (int(P.Coms.size()) == ManyComs + 1) Note(Row, "plus de " + std::to_string(ManyComs) + " commentaires : c'est beaucoup");
				continue;
			}
			if (Colon != std::string::npos && Key == "photo")
			{
				if (!ArcParole::IsId(Right)) Note(Row, "nom de photo illisible : minuscules sans accent, chiffres et _, sans .jpg");
				else P.Photo = Right;
				continue;
			}
			if (Colon != std::string::npos && Key == "fond")
			{
				if (!ArcParole::IsId(ArcParole::Lower(Right))) Note(Row, "fond illisible ; il faut par exemple fond : bleu");
				else P.Back = ArcParole::Lower(Right);
				continue;
			}
			if (Colon != std::string::npos && (Key == "j'aime" || Key == "j\xE2\x80\x99" "aime"))
			{
				if (Right.empty() || Right.size() > 7 || Right.find_first_not_of("0123456789") != std::string::npos) Note(Row, "le nombre de « j'aime » doit être un nombre, sans espace");
				else P.Likes = std::stoi(Right);
				continue;
			}
			P.Text += (P.Text.empty() ? "" : "\n") + ArcParole::Typeset(L);
		}
		for (const FPost& P : B.Posts)
		{
			if (P.Text.empty() && P.Photo.empty()) Note(P.Row, "[" + P.Id + "] est vide");
			if (ArcParole::Letters(P.Text) > LongText) Note(P.Row, "[" + P.Id + "] : légende longue (" + std::to_string(ArcParole::Letters(P.Text)) + " lettres)");
			for (const std::string& Who : [&P]() { std::vector<std::string> All{ P.Who }; for (const FCom& C : P.Coms) All.push_back(C.Who); return All; }())
				if (!B.Faces.count(Who)) Note(P.Row, "[" + P.Id + "] : le compte " + Who + " n'est pas dans la liste du haut");
		}
		return B;
	}

	struct FColor { float R, G, B, A = 1.f; };
	/** Couleur écrite comme dans une page web. */
	constexpr FColor Hex(unsigned V, float A = 1.f) { return { float((V >> 16) & 255) / 255.f, float((V >> 8) & 255) / 255.f, float(V & 255) / 255.f, A }; }
	constexpr FColor Ink = Hex(0x17121F), Paper = Hex(0xFBF1D8), Green = Hex(0x6FA84F), Sun = Hex(0xFFD98A), Soft = Hex(0x4A3D56), White = Hex(0xFFFFFF), Name = Hex(0xA83220), Wait = Hex(0xE3D0A4);

	struct FDraw
	{
		enum EWhat { Rect, Image, Text, Key } What = Rect;
		float X = 0, Y = 0, W = 0, H = 0; // texte : X, milieu en Y, H la taille des lettres, W la largeur au plus ; touche : son milieu
		FColor C = White;
		std::string S;                    // image : son fichier ; texte ; touche
		float V0 = 0, V1 = 1;             // la partie de l'image
		float Align = 0;
		bool bInk = false;                // texte bordé de noir
	};
	using FMeasure = std::function<float(const std::string&, float)>;

	/** Coupe un texte en lignes de cette largeur. First : la place déjà prise sur la première. */
	inline std::vector<std::string> Wrap(const std::string& S, float Px, float Wide, const FMeasure& Measure, float First = 0.f)
	{
		std::vector<std::string> Lines;
		for (size_t From = 0; From <= S.size();)
		{
			const size_t End = std::min(S.find('\n', From), S.size());
			std::string Line;
			for (size_t A = From; A < End;)
			{
				const size_t Stop = std::min(S.find(' ', A), End);
				const std::string Word = S.substr(A, Stop - A), Try = Line.empty() ? Word : Line + " " + Word;
				const float Room = Wide - (Lines.empty() ? First : 0.f);
				if (Measure(Try, Px) > Room && (!Line.empty() || (Lines.empty() && First > 0.f))) { Lines.push_back(Line); Line = Word; }
				else Line = Try;
				A = Stop + 1;
			}
			Lines.push_back(Line);
			From = End + 1;
		}
		return Lines;
	}

	/** 4051 : « 4 051 » */
	inline std::string Count(int N)
	{
		std::string S = std::to_string(N);
		for (int i = int(S.size()) - 3; i > 0; i -= 3) S.insert(size_t(i), "\xC2\xA0");
		return S;
	}

	/** Le fil. Un paquet de publications mélangées, puis un autre, sans fin ; on peut toujours remonter jusqu'au début. */
	/** Les couleurs de fond d'un message ; bDark : l'écriture est blanche, cernée. Sans rien : jaune. */
	struct FBack { const char* Name; FColor C; bool bDark; };
	inline const FBack* FindBack(const std::string& Id)
	{
		static const FBack All[] = { { "jaune", Sun, false }, { "blanc", Hex(0xFFFFFF), false }, { "rose", Hex(0xFFB3C7), false }, { "menthe", Hex(0xA9E0C4), false }, { "ciel", Hex(0xA9D8F5), false }, { "orange", Hex(0xFF9D3C), false },
			{ "rouge", Hex(0xC93A2E), true }, { "bleu", Hex(0x2F6FC4), true }, { "vert", Hex(0x3F8F4F), true }, { "violet", Hex(0x7D4BB0), true }, { "nuit", Hex(0x2B2338), true } };
		for (const FBack& B : All) if (Id == B.Name) return &B;
		return nullptr;
	}
	inline bool IsPicture(const std::string& Id) { return !Id.empty() && !FindBack(Id); }
	inline FBack BackOf(const std::string& Id) { const FBack* B = FindBack(Id.empty() ? "jaune" : Id); return B ? *B : FBack{ "", Hex(0x2B2338), true }; }

	class FFeed
	{
	public:
		std::set<std::string> Liked;

		void Open(const FBook& InBook, const std::set<std::string>& InLiked, unsigned InSeed)
		{
			Book = InBook;
			Liked = InLiked;
			Seed = InSeed | 1u;
			Order.clear(); Tops.clear(); Laid.clear(); Ads.clear();
			Gap = AdMin + int(Random() % size_t(AdMax - AdMin + 1));
			At = Speed = 0.0; Goal = -1.0; Push = 0.f; Slide = 0.f; Beat = 1.f;
			Key = -1.f;
		}
		bool IsEmpty() const { return Book.Posts.empty(); }
		double GetAt() const { return At; }
		int NumShown() const { return int(Order.size()); }
		bool IsAd(int Item) const { return Item >= 0 && Item < int(Order.size()) && Book.Posts[size_t(Order[size_t(Item)])].bAd; }

		/** Stick : -1 (vers le haut) à 1 (vers le bas). */
		void Stick(float V) { Push = std::fabs(V) < 0.2f ? 0.f : (V > 0 ? 1.f : -1.f) * std::pow((std::min(1.f, std::fabs(V)) - 0.2f) / 0.8f, 1.6f); if (Push != 0.f) Goal = -1.0; }
		void Wheel(float Clicks) { Goal = std::max(0.0, (Goal >= 0.0 ? Goal : At) + Clicks * WheelStep); Speed = 0.0; }
		/** La publication suivante ou précédente, calée en haut. */
		void Step(int Dir)
		{
			if (Tops.empty()) return;
			const double From = Goal >= 0.0 ? Goal : At;
			Speed = 0.0;
			if (Dir > 0) { for (const double T : Tops) if (T > From + 4.0) { Goal = T; break; } }
			else { Goal = 0.0; for (const double T : Tops) if (T < From - 4.0) Goal = T; }
		}
		/** Celle qu'on regarde : elle couvre un point un peu au-dessus du milieu. */
		int Looked() const
		{
			int Best = Order.empty() ? -1 : 0;
			for (size_t i = 0; i < Tops.size() && Tops[i] <= At + FeedH * 0.42; ++i) Best = int(i);
			return Best;
		}
		/** Vrai : elle est aimée maintenant. */
		bool Like(int Item)
		{
			if (Item < 0 || Item >= int(Order.size())) return false;
			const std::string& Id = Book.Posts[size_t(Order[size_t(Item)])].Id;
			Beat = 0.f;
			if (Liked.erase(Id)) return false;
			Liked.insert(Id);
			return true;
		}
		/** Le coeur sous la souris, dans l'écran de 1080 ; -1 : aucun. */
		int HeartAt(float X, float Y, float Wide) const
		{
			const float Sx = Left(Wide) + ScreenX, Sy = Top() + ScreenY + HeadH;
			if (X < Sx || X > Sx + 170.f || Y < Sy || Y > Sy + FeedH) return -1;
			for (size_t i = 0; i < Order.size(); ++i)
			{
				const float Hy = Sy + float(Tops[i] - At) + Laid[size_t(Order[i])].Heart;
				if (Y >= Hy && Y <= Hy + 56.f) return int(i);
			}
			return -1;
		}
		/** Le gros bouton rouge du téléphone. */
		bool IsButton(float X, float Y, float Wide) const { return std::fabs(X - Left(Wide) - 280.f) < 54.f && std::fabs(Y - Top() - 992.f) < 34.f; }

		/** Measure : largeur d'un texte. InKey : change quand elle change (taille de la fenêtre). */
		void Tick(float Dt, const FMeasure& Measure, float InKey)
		{
			if (IsEmpty()) { Slide += (1.f - Slide) * (1.f - std::exp(-Dt * 12.f)); return; }
			if (InKey != Key) Relay(Measure, InKey);
			Slide += (1.f - Slide) * (1.f - std::exp(-Dt * 12.f));
			Beat = std::min(1.f, Beat + Dt * 4.f);
			if (Goal >= 0.0)
			{
				At += (Goal - At) * (1.0 - std::exp(-double(Dt) * Snap));
				if (std::fabs(Goal - At) < 0.5) { At = Goal; Goal = -1.0; }
			}
			else
			{
				// tenu, il file ; lâché, il glisse encore un peu, comme avec le pouce
				if (Push != 0.f) Speed += (double(Push) * StickSpeed - Speed) * (1.0 - std::exp(-double(Dt) * 10.0));
				else { Speed *= std::exp(-double(Dt) * Glide); if (std::fabs(Speed) < 12.0) Speed = 0.0; }
				At += Speed * double(Dt);
			}
			if (At < 0.0) { At = 0.0; Speed = 0.0; }
			Fill();
		}

		/** Les images à avoir maintenant : à l'écran, et un écran plus loin de chaque côté. */
		std::set<std::string> Wanted() const
		{
			std::set<std::string> Out{ "cadre.png", "coeur.png", "coeur_plein.png" };
			for (size_t i = 0; i < Order.size(); ++i)
			{
				const FPost& P = Book.Posts[size_t(Order[i])];
				if (Tops[i] > At + FeedH * 2.0 || Tops[i] + Laid[size_t(Order[i])].Height < At - FeedH) continue;
				if (!P.Photo.empty()) Out.insert(P.Photo + ".jpg");
				else if (IsPicture(P.Back)) Out.insert("fond_" + P.Back + ".jpg");
				Out.insert(FaceOf(P.Who));
			}
			return Out;
		}

		std::vector<FDraw> Draws(float Wide, bool bPad) const
		{
			std::vector<FDraw> D;
			const float X = Left(Wide), Y = Top(), Sx = X + ScreenX, Sy = Y + ScreenY, Ft = Sy + HeadH, Fb = Sy + ScreenH;
			const auto Rect = [&D](float Rx, float Ry, float W, float H, const FColor& C) { FDraw& R = D.emplace_back(); R.X = Rx; R.Y = Ry; R.W = W; R.H = H; R.C = C; };
			Rect(0, 0, Wide, 1080.f, Hex(0x0A0610, 0.55f * Slide));
			Rect(Sx, Sy, ScreenW, ScreenH, Paper);
			// tout ce qui dépasse du fil est coupé ; une ligne de texte à cheval passe sous le bandeau ou sous le bord du téléphone
			const auto Put = [&](FDraw E, float Oy)
			{
				E.X += Sx; E.Y += Oy;
				if (E.What == FDraw::Text) { if (E.Y > Ft - 14.f && E.Y < Fb + 14.f) D.push_back(E); return; }
				const float A = std::max(E.Y, Ft), B = std::min(E.Y + E.H, Fb);
				if (B <= A) return;
				const float V = E.V1 - E.V0;
				E.V1 = E.V0 + V * (B - E.Y) / E.H;
				E.V0 = E.V0 + V * (A - E.Y) / E.H;
				E.Y = A; E.H = B - A;
				D.push_back(E);
			};
			const int Look = Looked();
			for (size_t i = 0; i < Order.size(); ++i)
			{
				const FLaid& L = Laid[size_t(Order[i])];
				const float Oy = Ft + float(Tops[i] - At);
				if (Oy > Fb || Oy + L.Height < Ft) continue;
				for (const FDraw& E : L.All) Put(E, Oy);
				const FPost& P = Book.Posts[size_t(Order[i])];
				const bool bLiked = Liked.count(P.Id) > 0;
				const float Size = 40.f * (int(i) == Look && bLiked ? 1.f + 0.45f * std::sin(Beat * 3.14159f) : 1.f);
				FDraw H; H.What = FDraw::Image; H.S = bLiked ? "coeur_plein.png" : "coeur.png"; H.X = 36.f - Size / 2; H.Y = L.Heart + 28.f - Size / 2; H.W = H.H = Size;
				Put(H, Oy);
				FDraw T; T.What = FDraw::Text; T.S = Count(P.Likes + (bLiked ? 1 : 0)); T.X = 68.f; T.Y = L.Heart + 28.f; T.H = TextPx; T.C = Ink;
				Put(T, Oy);
			}
			const auto Say = [&D](const std::string& S, float Tx, float Ty, float Px, const FColor& C, float Align, bool bInk) { FDraw& T = D.emplace_back(); T.What = FDraw::Text; T.S = S; T.X = Tx; T.Y = Ty; T.H = Px; T.C = C; T.Align = Align; T.bInk = bInk; };
			if (IsEmpty()) Say("Rien de neuf.", Sx + ScreenW / 2, Sy + ScreenH / 2, TextPx, Soft, 0.5f, false);
			Rect(Sx, Sy, ScreenW, HeadH, Green);
			Rect(Sx, Sy + HeadH - 5.f, ScreenW, 5.f, Ink);
			Say("Pousse-Pouce", Sx + ScreenW / 2, Sy + HeadH / 2 - 2.f, 34.f, White, 0.5f, true);
			FDraw& F = D.emplace_back(); F.What = FDraw::Image; F.S = "cadre.png"; F.X = X; F.Y = Y; F.W = PhoneW; F.H = PhoneH;
			// les touches, à côté : jamais sur le fil
			const float Kx = X + PhoneW + 70.f;
			const char* const Keys[3][3] = { { "Stick", "Molette", "Défiler" }, { "A", "Espace", "J'aime" }, { "B", "Échap", "Ranger" } };
			for (int i = 0; i < 3; ++i)
			{
				const float Ky = Y + PhoneH - 210.f + 58.f * float(i);
				FDraw& K = D.emplace_back(); K.What = FDraw::Key; K.S = Keys[i][bPad ? 0 : 1]; K.X = Kx; K.Y = Ky; K.H = 1.f;
				Say(Keys[i][2], Kx + 52.f, Ky, 28.f, Paper, 0.f, true);
			}
			return D;
		}

		std::string FaceOf(const std::string& Who) const { const auto F = Book.Faces.find(Who); return "visage_" + (F == Book.Faces.end() ? std::string("plant") : F->second) + ".png"; }

	private:
		struct FLaid { float Height = 0.f, Heart = 0.f; std::vector<FDraw> All; };

		static float Left(float Wide) { return (Wide - PhoneW) * 0.5f; }
		/** Il monte du bas de l'écran. */
		float Top() const { return 20.f + (1.f - Slide) * 1060.f; }

		FLaid Lay(const FPost& P, const FMeasure& Measure) const
		{
			FLaid L;
			const auto Add = [&L](FDraw::EWhat What, float X, float Y, float W, float H, const FColor& C, const std::string& S, float Align) { FDraw& D = L.All.emplace_back(); D.What = What; D.X = X; D.Y = Y; D.W = W; D.H = H; D.C = C; D.S = S; D.Align = Align; };
			const float Wide = ScreenW - 2 * Edge;
			Add(FDraw::Image, Edge, 10.f, 56.f, 56.f, White, FaceOf(P.Who), 0.f);
			Add(FDraw::Text, Edge + 70.f, 38.f, Wide - 70.f, NamePx, Ink, P.Who, 0.f);
			if (P.bAd)
			{
				const float W = Measure("PUB", ComPx) + 22.f;
				Add(FDraw::Rect, ScreenW - Edge - W, 21.f, W, 34.f, Name, "", 0.f);
				Add(FDraw::Text, ScreenW - Edge - W / 2, 38.f, 0, ComPx, White, "PUB", 0.5f);
			}
			float Y = 76.f;
			if (!P.Photo.empty())
			{
				Add(FDraw::Rect, 0, Y, ScreenW, ScreenW + 8.f, Ink, "", 0.f);
				Add(FDraw::Rect, 0, Y + 4.f, ScreenW, ScreenW, Wait, "", 0.f); // le temps que la photo arrive
				Add(FDraw::Image, 0, Y + 4.f, ScreenW, ScreenW, White, P.Photo + ".jpg", 0.f);
				Y += ScreenW + 8.f;
			}
			else
			{
				const std::vector<std::string> Lines = Wrap(P.Text, BigPx, Wide - 24.f, Measure);
				const bool bPicture = IsPicture(P.Back);
				const FBack Back = BackOf(P.Back);
				const float H = std::min(std::max(float(Lines.size()) * BigPx * 1.25f + (bPicture ? 130.f : 84.f), bPicture ? 330.f : 0.f), ScreenW + 8.f), Room = H - 8.f;
				Add(FDraw::Rect, 0, Y, ScreenW, H, Ink, "", 0.f);
				Add(FDraw::Rect, 0, Y + 4.f, ScreenW, Room, Back.C, "", 0.f);
				if (bPicture)
				{
					// l'image est carrée : on en montre le milieu
					Add(FDraw::Image, 0, Y + 4.f, ScreenW, Room, White, "fond_" + P.Back + ".jpg", 0.f);
					L.All.back().V0 = 0.5f - Room / ScreenW * 0.5f;
					L.All.back().V1 = 0.5f + Room / ScreenW * 0.5f;
				}
				for (size_t i = 0; i < Lines.size(); ++i)
				{
					Add(FDraw::Text, ScreenW / 2, Y + H / 2 + (float(i) + 0.5f - float(Lines.size()) * 0.5f) * BigPx * 1.25f, 0, BigPx, Back.bDark ? White : Ink, Lines[i], 0.5f);
					L.All.back().bInk = Back.bDark;
				}
				Y += H;
			}
			L.Heart = Y + 4.f;
			Y += 64.f;
			if (!P.Photo.empty() && !P.Text.empty())
			{
				for (const std::string& S : Wrap(P.Text, TextPx, Wide, Measure)) { Add(FDraw::Text, Edge, Y + TextPx * 0.6f, 0, TextPx, Ink, S, 0.f); Y += TextPx * 1.22f; }
				Y += 8.f;
			}
			for (const FCom& C : P.Coms)
			{
				const float First = Measure(C.Who, ComPx) + 10.f;
				const std::vector<std::string> Lines = Wrap(C.Text, ComPx, Wide, Measure, First);
				Add(FDraw::Text, Edge, Y + ComPx * 0.6f, 0, ComPx, Name, C.Who, 0.f);
				for (size_t i = 0; i < Lines.size(); ++i) { if (!Lines[i].empty()) Add(FDraw::Text, Edge + (i ? 0.f : First), Y + ComPx * 0.6f, 0, ComPx, Soft, Lines[i], 0.f); Y += ComPx * 1.2f; }
				Y += 6.f;
			}
			Y += 14.f;
			Add(FDraw::Rect, 0, Y, ScreenW, 8.f, Ink, "", 0.f);
			L.Height = Y + 8.f;
			return L;
		}
		/** Les lignes se coupent autrement : on garde sous les yeux la publication du haut. */
		void Relay(const FMeasure& Measure, float InKey)
		{
			int First = 0;
			for (size_t i = 0; i < Tops.size() && Tops[i] <= At; ++i) First = int(i);
			const double In = Tops.empty() ? 0.0 : (At - Tops[size_t(First)]) / std::max(1.0, double(Laid[size_t(Order[size_t(First)])].Height));
			Laid.clear();
			for (const FPost& P : Book.Posts) Laid.push_back(Lay(P, Measure));
			double Y = 0.0;
			for (size_t i = 0; i < Order.size(); ++i) { Tops[i] = Y; Y += Laid[size_t(Order[i])].Height; }
			if (!Tops.empty()) { At = Tops[size_t(First)] + In * Laid[size_t(Order[size_t(First)])].Height; Goal = -1.0; }
			Key = InKey;
			Fill();
		}
		void Fill()
		{
			double End = Tops.empty() ? 0.0 : Tops.back() + Laid[size_t(Order.back())].Height;
			while (End < std::max(At, Goal) + FeedH * 3.0)
			{
				const auto Show = [this, &End](int P) { Order.push_back(P); Tops.push_back(End); End += Laid[size_t(P)].Height; };
				std::vector<int> Pack = Shuffled(false);
				if (Pack.empty()) Pack = Shuffled(true); // rien que des pubs
				// jamais deux fois la même de suite
				if (!Order.empty() && Pack.size() > 1 && Pack[0] == Order.back()) std::swap(Pack[0], Pack[1 + Random() % (Pack.size() - 1)]);
				for (const int P : Pack)
				{
					Show(P);
					if (Book.Posts[size_t(P)].bAd || --Gap > 0) continue;
					Gap = AdMin + int(Random() % size_t(AdMax - AdMin + 1));
					if (Ads.empty()) Ads = Shuffled(true); // toutes les pubs passent avant de revenir
					if (!Ads.empty()) { Show(Ads.back()); Ads.pop_back(); }
				}
			}
		}
		std::vector<int> Shuffled(bool bAds)
		{
			std::vector<int> Pack;
			for (size_t i = 0; i < Book.Posts.size(); ++i) if (Book.Posts[i].bAd == bAds) Pack.push_back(int(i));
			for (size_t i = Pack.size(); i > 1; --i) std::swap(Pack[i - 1], Pack[Random() % i]);
			return Pack;
		}
		size_t Random() { Seed ^= Seed << 13; Seed ^= Seed >> 17; Seed ^= Seed << 5; return size_t(Seed); }

		FBook Book;
		std::vector<int> Order;
		std::vector<int> Ads; // celles qui n'ont pas encore passé
		int Gap = AdMin;
		std::vector<double> Tops;
		std::vector<FLaid> Laid; // une par publication, pas par passage
		double At = 0.0, Speed = 0.0, Goal = -1.0;
		float Push = 0.f, Slide = 0.f, Beat = 1.f, Key = -1.f;
		unsigned Seed = 1;
	};
}
