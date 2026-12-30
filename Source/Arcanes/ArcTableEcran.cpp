// L'écran de la table de fabrication, sans Unreal : ce que font les boutons, et ce qui se dessine. Voir ArcTableCore.h.
#include "ArcTableCore.h"

#include <algorithm>
#include <cmath>

namespace ArcTable
{
	namespace
	{
		constexpr double Notch = 3.14159265358979323846 / 12; // un cran de rotation : 15 degrés
		constexpr double Fine = .075, Rough = .11;
		constexpr int MostClay = 12, FirstClay = 5;
		constexpr const char* PieceNames[5] = { "Boudin", "Boule", "Plaque", "Pointe", "Croissant" };
		constexpr const char* ClayNames[NumClay] = { "grise", "orange", "bleue", "jaune" };
		constexpr const char* ClaySays[NumClay] = { "Grise : neutre", "Orange : brûle", "Bleue : mouille, éteint le feu", "Jaune : électrise les ennemis mouillés" };
		constexpr std::array<float, 4> Bone{ .90f, .80f, .62f, 1 }, Soft{ .62f, .52f, .42f, 1 }, Gold{ 1.f, .62f, .10f, 1 }, Night{ .018f, .012f, .026f, 1 }, Red{ 1.f, .20f, .10f, 1 }, White{ 1, 1, 1, 1 };
		double Angle(double A) { return std::floor(A / Notch + .5) * Notch; }

		/** Coupe un texte en lignes d'environ Max lettres. */
		std::vector<std::string> Lines(const std::string& S, size_t Max)
		{
			std::vector<std::string> Out(1);
			size_t N = 0, At = 0;
			while (At < S.size())
			{
				size_t End = S.find(' ', At);
				if (End == std::string::npos) End = S.size();
				const std::string Word = S.substr(At, End - At);
				const size_t Len = size_t(std::count_if(Word.begin(), Word.end(), [](char C) { return (C & 0xC0) != 0x80; })); // des lettres, pas des octets
				if (N && N + 1 + Len > Max) { Out.emplace_back(); N = 0; }
				if (N) { Out.back() += ' '; ++N; }
				Out.back() += Word;
				N += Len;
				At = End + 1;
			}
			return Out;
		}
	}

	// ------------------------------------------------------------------------------------------------
	// Ouvrir, changer d'arme
	// ------------------------------------------------------------------------------------------------

	void FTable::Open(const std::string& InClass, const std::vector<FWeapon>& InMine, const std::array<int, NumClay>& InHave, int Now, bool bInFirst)
	{
		*this = FTable();
		Class = InClass;
		Mine = InMine;
		Bag = InHave;
		bFirst = bInFirst;
		if (bFirst) Bag.fill(-1); // la pâte est fournie
		for (int I = 0; I < 5; ++I)
		{
			FPiece P;
			P.K = uint8_t(Boudin + I);
			P.R = P.K == Boudin || P.K == Plaque ? -.7 : 0;
			Icons[size_t(I)] = Front(Melt({ P }, Fine), .05);
		}
		for (int C = 0; C < NumClay; ++C)
		{
			FPiece P;
			P.K = Boule; P.C = uint8_t(C);
			Balls[size_t(C)] = Front(Melt({ P }, Fine), .06);
		}
		Load(bFirst ? -1 : Now);
	}

	void FTable::Load(int I)
	{
		At = I >= 0 && I < int(Mine.size()) ? I : -1;
		bHeld = bDrag = false;
		Undos.clear();
		Chosen = -1;
		Forced = Rien;
		Have = Bag;
		Arme = { Handle(0) };
		if (At >= 0)
		{
			Arme = Mine[size_t(At)].Ps;
			const std::array<int, NumClay> Mix = Clay(Arme);
			for (size_t C = 0; C < NumClay; ++C) if (Have[C] >= 0) Have[C] += Mix[C];
		}
		Change(false);
		if (At >= 0 && Guess.Form != Mine[size_t(At)].Form) Forced = Mine[size_t(At)].Form;
		Mid = 1e9; // la vue se place tout de suite
	}

	int FTable::Budget() const { return bFirst ? FirstClay : MostClay; }
	int FTable::Left(int C) const
	{
		const int Free = Budget() - Cost(Arme);
		if (C < 0 || C >= NumClay || Have[size_t(C)] < 0) return Free;
		return Have[size_t(C)] - Clay(Arme)[size_t(C)];
	}
	bool FTable::Fits(const FPieces& Ps)
	{
		if (Cost(Ps) > Budget()) { Say(bFirst ? "Plus de pâte. Presse ton arme !" : "12 boules au maximum pour une arme."); return false; }
		const std::array<int, NumClay> Mix = Clay(Ps), Was = Clay(Arme);
		for (size_t C = 0; C < NumClay; ++C) if (Have[C] >= 0 && Mix[C] > Have[C] && Mix[C] > Was[C])
		{
			Say(std::string("Pas assez de pâte ") + ClayNames[C] + " dans ton sac.");
			return false;
		}
		return true;
	}

	void FTable::Remember() { Undos.push_back(Arme); if (Undos.size() > 60) Undos.erase(Undos.begin()); }
	void FTable::Change(bool bMelt)
	{
		Hold(Arme);
		Guess = Recognize(Arme, Class);
		if (Forced != Rien)
		{
			const std::vector<int> N = Names();
			if (std::find(N.begin(), N.end(), Forced) == N.end()) Forced = Rien;
		}
		if (Chosen >= int(Arme.size())) Chosen = -1;
		Fuse = bMelt ? 0 : 1;
		bDirty = true;
	}

	int FTable::Form() const { return Guess.Form == Rien ? int(Rien) : Forced != Rien ? Forced : Guess.Form; }
	bool FTable::CanPress() const { return Form() != Rien || IsMelting(); }

	std::vector<int> FTable::Names() const
	{
		std::vector<int> N;
		if (Guess.Form == Rien) return N;
		N.push_back(Guess.Form);
		const double Best = Guess.All.empty() ? 0 : Guess.All[0].second;
		for (size_t I = 0; I < Guess.All.size() && N.size() < 4; ++I)
		{
			const auto& [F, S] = Guess.All[I];
			if (F == Guess.Form || F == Poings) continue;
			if (F == Pioche || S < std::max(Best, .45) * 1.35) N.push_back(F);
		}
		return N;
	}

	// ------------------------------------------------------------------------------------------------
	// Prendre, coller, changer
	// ------------------------------------------------------------------------------------------------

	void FTable::ToTable(double X, double Y, double& Ox, double& Oy) const
	{
		double Mx0, My0;
		Center(Mx0, My0);
		Ox = Clip((X - Mx0) / Scale, -5., 5.);
		Oy = Clip(Mid - (Y - My0) / Scale, -2.6, 8.5);
	}

	void FTable::Point(double X, double Y)
	{
		Mx = X; My = Y;
		ToTable(X, Y, Cx, Cy);
		Follow();
	}
	void FTable::Nudge(double Dx, double Dy)
	{
		if (Dx == 0 && Dy == 0) return;
		Cx = Clip(Cx + Dx, -4., 4.);
		Cy = Clip(Cy + Dy, -2.2, 7.5);
		Follow();
	}

	void FTable::Follow()
	{
		if (!bHeld) return;
		Held.X = Cx; Held.Y = Cy;
		Shown = Held;
		bStuck = Stick(Shown, Arme) < 1.;
		if (!bStuck) Shown = Held;
	}

	void FTable::Pick(int NewKind)
	{
		PutBack();
		Kind = Clip(NewKind, int(Boudin), int(Croissant));
		Held = FPiece();
		Held.K = uint8_t(Kind); Held.T = uint8_t(Size); Held.C = uint8_t(Color);
		if (Kind == Boudin) Held.R = 6 * Notch;
		bHeld = bNew = bHeldDirty = true;
		Chosen = -1;
		Follow();
	}

	void FTable::PutBack()
	{
		if (!bHeld) return;
		bHeld = bDrag = false;
		if (bNew) return;
		Arme = Before; // il retourne à sa place
		Change(false);
	}

	void FTable::Drop()
	{
		if (!bHeld) return;
		FPiece P = Held;
		Stick(P, Arme);
		FPieces Try = Arme;
		Try.push_back(P);
		if (!Fits(Try)) { if (!bNew) PutBack(); return; }
		if (bNew) Remember();
		else { Undos.push_back(Before); }
		Arme = Try;
		bHeld = bDrag = false;
		Chosen = int(Arme.size()) - 1;
		Change();
		if (bPad) Pick(Kind); // à la manette, le même morceau revient tout de suite dans la main
		else if (bNew && !bTray) { const double R = P.R; Pick(Kind); Held.R = R; bHeldDirty = true; Follow(); }
	}

	int FTable::Under() const
	{
		for (size_t I = Arme.size(); I-- > 1;) if (Sd(Arme[I], Cx, Cy) < .12) return int(I);
		return -1;
	}

	void FTable::Edit(EAct A, int Arg)
	{
		auto To = [Arg](int Was, int Num) { return Arg >= 50 ? (Was + Arg - 100 + Num) % Num : Clip(Arg, 0, Num - 1); }; // 99 et 101 : le précédent, le suivant
		auto Apply = [&](FPiece& P)
		{
			if (A == EAct::Turn) P.R = Angle(P.R) + Arg * Notch;
			if (A == EAct::Size) P.T = uint8_t(Size);
			if (A == EAct::Color) P.C = uint8_t(Color);
		};
		const bool bOne = !bHeld && Chosen > 0 && Chosen < int(Arme.size());
		const int WasSize = Size, WasColor = Color;
		if (A == EAct::Size)
		{
			const int From = bOne ? Arme[size_t(Chosen)].T : Size;
			Size = Arg >= 50 ? Clip(From + Arg - 100, 0, 2) : Clip(Arg, 0, 2);
		}
		if (A == EAct::Color) Color = To(bOne ? Arme[size_t(Chosen)].C : Color, NumClay);
		if (bHeld) { Apply(Held); bHeldDirty = true; Follow(); return; }
		if (!bOne) return;
		FPieces Try = Arme;
		Apply(Try[size_t(Chosen)]);
		if (!Fits(Try)) { Size = WasSize; Color = WasColor; return; }
		Remember();
		Arme = Try;
		Change();
	}

	void FTable::SetHandle(int T)
	{
		T = Clip(T, 0, 3);
		const bool bHand = Arme[0].K == Paume;
		if (T == (bHand ? 3 : int(Arme[0].T))) return;
		Remember();
		if (T == 3 || bHand)
		{
			const FPiece New = T == 3 ? Hand() : Handle(T);
			const double Move = (T == 3 ? 1 : Length(New) - .5) - (bHand ? .75 : Length(Arme[0]) - .5);
			Arme[0] = New;
			for (size_t I = 1; I < Arme.size(); ++I) Arme[I].Y += Move;
		}
		else
		{
			const double Top = Length(Arme[0]) - .5;
			const FPiece New = Handle(T);
			const double Move = Length(New) - Length(Arme[0]);
			Arme[0] = New;
			for (size_t I = 1; I < Arme.size(); ++I) if (Arme[I].Y > Top * .55) Arme[I].Y += Move; // ce qui était en haut y reste
		}
		Change();
	}

	EAsk FTable::Do(EAct A, int Arg)
	{
		switch (A)
		{
		case EAct::Take: Pick(Arg); break;
		case EAct::Color: case EAct::Size: case EAct::Turn: Edit(A, Arg); break;
		case EAct::Handle:
			PutBack();
			SetHandle(Arg >= 50 ? ((Arme[0].K == Paume ? 3 : int(Arme[0].T)) + Arg - 100 + 4) % 4 : Arg);
			if (bPad) Pick(Kind);
			break;
		case EAct::Remove:
		{
			if (bHeld && !bNew) { bHeld = false; Undos.push_back(Before); Change(); break; } // jeté
			const int Hit = Under();
			const int I = Arg == 1 && Hit < 0 ? -1 : Hit > 0 && (Arg == 1 || bPad) ? Hit : Chosen > 0 && Chosen < int(Arme.size()) ? Chosen : int(Arme.size()) - 1;
			if (I <= 0) break;
			Remember();
			Arme.erase(Arme.begin() + I);
			Chosen = -1;
			Change();
			break;
		}
		case EAct::Undo:
			PutBack();
			if (Undos.empty()) break;
			Arme = Undos.back();
			Undos.pop_back();
			Chosen = -1;
			Change(false);
			if (bPad) Pick(Kind);
			break;
		case EAct::Clear:
			PutBack();
			if (Arme.size() < 2) break;
			Remember();
			Arme.resize(1);
			Change(false);
			break;
		case EAct::Name:
		{
			const std::vector<int> N = Names();
			if (N.size() < 2) { Say("Rien d'autre ne lui ressemble."); break; }
			const auto It = std::find(N.begin(), N.end(), Form());
			Forced = N[size_t(It - N.begin() + 1) % N.size()];
			break;
		}
		case EAct::Weapon:
			if (bFirst) break;
			Load(Arg >= 50 ? (At + 1 + Arg - 100 + int(Mine.size()) + 1) % (int(Mine.size()) + 1) - 1 : Arg);
			if (bPad) Pick(Kind);
			break;
		case EAct::Press:
			PutBack();
			if (CanPress()) return EAsk::Press;
			Say("Colle au moins un morceau au manche.");
			break;
		case EAct::Leave:
			if (!bFirst) return EAsk::Leave;
			Say("Il te faut une arme pour la suite.");
			break;
		default: break;
		}
		return EAsk::None;
	}

	EAsk FTable::Click()
	{
		for (const FButton& B : Buttons) if (Mx >= B.X && Mx <= B.X + B.W && My >= B.Y && My <= B.Y + B.H)
		{
			const EAsk Ask = Do(B.Act, B.Arg);
			if (B.Act == EAct::Take) { bDrag = bTray = true; DownX = Mx; DownY = My; }
			return Ask;
		}
		if (bHeld) { bTray = false; Drop(); return EAsk::None; }
		const int I = Under();
		Chosen = -1;
		if (I < 0) return EAsk::None;
		// décollé tant qu'on le tire ; simplement touché, il reste en place et devient celui qu'on règle
		Before = Arme;
		Held = Arme[size_t(I)];
		Kind = Held.K; Size = Held.T; Color = Held.C;
		Arme.erase(Arme.begin() + I);
		Change(false);
		bHeld = bDrag = bHeldDirty = true;
		bNew = bTray = false;
		DownX = Mx; DownY = My;
		Chosen = I;
		Follow();
		return EAsk::None;
	}

	void FTable::Release()
	{
		if (!bDrag) return;
		bDrag = false;
		const bool bMoved = std::hypot(Mx - DownX, My - DownY) > 12;
		const int Was = Chosen;
		if (bMoved) { if (bNew && Mx < 310) PutBack(); else Drop(); }
		else if (!bNew) { PutBack(); Chosen = Was; }
		bTray = false;
	}
	void FTable::RightClick() { if (bHeld) PutBack(); else Do(EAct::Remove, 1); }

	EAsk FTable::PadA()
	{
		if (bHeld) { Drop(); return EAsk::None; }
		const int I = Under();
		if (I < 0) { Pick(Kind); return EAsk::None; }
		Before = Arme;
		Held = Arme[size_t(I)];
		Kind = Held.K; Size = Held.T; Color = Held.C;
		Arme.erase(Arme.begin() + I);
		Change(false);
		bHeld = bHeldDirty = true;
		bNew = false;
		Follow();
		return EAsk::None;
	}
	EAsk FTable::PadB()
	{
		if (bHeld) { PutBack(); return EAsk::None; }
		return Do(EAct::Leave);
	}
	void FTable::PadPiece(int Way) { Pick(Boudin + (Kind - Boudin + Way + 5) % 5); }

	bool FTable::IsSame() const
	{
		if (At < 0 || Form() != Mine[size_t(At)].Form) return false;
		const FPieces& Was = Mine[size_t(At)].Ps;
		return Was.size() == Arme.size() && std::equal(Was.begin(), Was.end(), Arme.begin(), [](const FPiece& A, const FPiece& B)
		{
			return A.K == B.K && A.T == B.T && A.C == B.C && std::abs(A.X - B.X) + std::abs(A.Y - B.Y) + std::abs(A.R - B.R) < .02;
		});
	}

	void FTable::Tick(double Dt)
	{
		Age += Dt;
		NoteLeft = std::max(0., NoteLeft - Dt);
		if (Fuse < 1) { Fuse = std::min(1., Fuse + Dt * 2.6); bDirty = true; }
		if (bHeld || bDrag) return;
		// la vue suit l'arme, mais jamais pendant qu'on vise
		double Y0 = 9, Y1 = -9;
		for (const FPiece& P : Arme) for (const auto& V : Contour(P)) { Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); }
		const double M = (Y0 + Y1) / 2 + .35, S = Clip(760 / (Y1 - Y0 + 2.2), 84., 150.);
		const double K = Mid > 1e8 ? 1 : 1 - std::exp(-Dt * 6);
		if (Mid > 1e8) Mid = M;
		Mid += (M - Mid) * K;
		Scale += (S - Scale) * K;
	}

	// ------------------------------------------------------------------------------------------------
	// Ce qu'on voit
	// ------------------------------------------------------------------------------------------------

	void FTable::Layout(double InWide, bool bInPad)
	{
		Wide = InWide;
		if (Mid > 1e8) Tick(0);
		if (bInPad && !bPad && !bHeld) { bPad = true; Cx = 0; Cy = Length(Arme[0]) + .2; Pick(Kind); }
		if (!bInPad && bPad && bHeld && bNew) PutBack();
		bPad = bInPad;
		if (bDirty) { Skin = Front(Melt(Arme, Fuse < 1 ? Rough : Fine, Fuse), 5 / Scale); bDirty = false; }
		if (bHeld && bHeldDirty) { FPiece P = Held; P.X = P.Y = 0; HeldSkin = Front(Melt({ P }, Fine), 5 / Scale); bHeldDirty = false; }

		Drawn.clear();
		Buttons.clear();
		auto Box = [this](const char* Image, double X, double Y, double W, double H, std::array<float, 4> C = White) { FDraw D; D.What = FDraw::Piece; D.S = Image; D.X = X; D.Y = Y; D.W = W; D.H = H; D.C = C; Drawn.push_back(D); };
		auto Flat = [this](double X, double Y, double W, double H, std::array<float, 4> C) { FDraw D; D.X = X; D.Y = Y; D.W = W; D.H = H; D.C = C; Drawn.push_back(D); };
		auto Text = [this](const std::string& S, double X, double Y, double Px, std::array<float, 4> C, double Align = 0, double MaxW = 0) { FDraw D; D.What = FDraw::Text; D.S = S; D.X = X; D.Y = Y; D.H = Px; D.W = MaxW; D.C = C; D.Align = Align; D.bInk = true; Drawn.push_back(D); };
		auto Key = [this](const std::string& S, double X, double Y, double Size0 = 1) { FDraw D; D.What = FDraw::Key; D.S = S; D.X = X; D.Y = Y; D.H = Size0; D.bPadKey = bPad; Drawn.push_back(D); };
		auto Mesh = [this](const FFront& F, double X, double Y, double S) { FDraw D; D.What = FDraw::Mesh; D.Front = &F; D.X = X; D.Y = Y; D.W = S; Drawn.push_back(D); };
		auto Button = [this](double X, double Y, double W, double H, EAct A, int Arg) { Buttons.push_back({ X, Y, W, H, A, Arg }); return !bPad && !bHeld && Mx >= X && Mx <= X + W && My >= Y && My <= Y + H; };
		constexpr std::array<float, 4> Idle{ .55f, .55f, .55f, 1 };

		Flat(0, 0, Wide, 1080, { .030f, .016f, .034f, .97f });
		double Ox, Oy;
		Center(Ox, Oy);
		Flat(330, 116, Wide - 780, 860, { .11f, .060f, .045f, 1 });           // la planche
		for (int I = 1; I < 5; ++I) Flat(330, 116 + I * 172 - 2, Wide - 780, 4, { .060f, .032f, .026f, 1 });

		Text(bFirst ? "Ta première arme" : "Table de fabrication", 40, 58, 46, Bone);
		if (!bFirst)
		{
			// mes armes
			double X = 560;
			for (int I = -1; I < int(Mine.size()); ++I)
			{
				const FWeapon* M = I >= 0 ? &Mine[size_t(I)] : nullptr;
				const bool bOver = Button(X, 26, 168, 62, EAct::Weapon, I), bOn = I == At;
				Box("plaque", X, 26, 168, 62, bOn ? Gold : bOver ? White : Idle);
				Text(M ? NiceName(M->Form, M->Ps) : "Nouvelle", X + 84, 57, 25, bOn ? White : Bone, .5, 146);
				X += 178;
			}
			if (bPad) Key("Vue", X + 34, 57);
			else if (!Mine.empty()) Key("Tab", X + 44, 57);
		}

		// les morceaux
		for (int I = 0; I < 5; ++I)
		{
			const double Y = 116 + I * 174;
			const bool bOver = Button(36, Y, 270, 164, EAct::Take, Boudin + I), bOn = bHeld && bNew && Kind == Boudin + I;
			Box("carte", 36, Y, 270, 164, bOn ? Gold : bOver ? White : Idle);
			Mesh(Icons[size_t(I)], 171, Y + 66, I == 2 ? 50 : I == 3 ? 88 : I == 0 ? 56 : 66);
			Text(PieceNames[I], 171, Y + 137, 27, Bone, .5);
			if (!bPad) Key(std::string(1, char('1' + I)), 66, Y + 32, .8);
		}

		// l'arme, le morceau tenu
		Mesh(Skin, Ox, Oy + Mid * Scale, Scale);
		if (!bHeld && Chosen > 0 && Chosen < int(Arme.size())) // celui qu'on règle : quatre coins autour
		{
			double X0 = 1e9, X1 = -1e9, Y0 = 1e9, Y1 = -1e9;
			for (const auto& V : Contour(Arme[size_t(Chosen)])) { X0 = std::min(X0, V[0]); X1 = std::max(X1, V[0]); Y0 = std::min(Y0, V[1]); Y1 = std::max(Y1, V[1]); }
			X0 = Ox + X0 * Scale - 14; X1 = Ox + X1 * Scale + 14;
			const double Top = Oy - (Y1 - Mid) * Scale - 14, Low = Oy - (Y0 - Mid) * Scale + 14;
			for (const double X : { X0, X1 }) for (const double Y : { Top, Low })
			{
				Flat(X == X0 ? X : X - 22, Y - 2.5, 22, 5, Gold);
				Flat(X - 2.5, Y == Top ? Y : Y - 22, 5, 22, Gold);
			}
		}
		if (bHeld)
		{
			const double X = Ox + Shown.X * Scale, Y = Oy - (Shown.Y - Mid) * Scale;
			Mesh(HeldSkin, X, Y, Scale);
			if (bStuck) Text("+", Ox + Held.X * Scale, Oy - (Held.Y - Mid) * Scale, 40, Gold, .5);
		}
		else if (bPad) Text("+", Ox + (Cx) * Scale, Oy - (Cy - Mid) * Scale, 52, White, .5);

		// ce que c'est
		const double Rx = Wide - 424, Rw = 388;
		const int F = Form();
		Box("texte", Rx, 116, Rw, 372);
		const FStats St = Stats(Arme, F, Class);
		Text(F == Rien ? (Arme.size() < 2 ? "Un manche" : "...") : NiceName(F, Arme), Rx + Rw / 2, 158, 44, Gold, .5, Rw - 50);
		if (F != Rien)
		{
			Text("Niveau " + std::to_string(St.Level) + (St.Color ? std::string(", pâte ") + ClayNames[St.Color] : ""), Rx + Rw / 2, 202, 25, Bone, .5, Rw - 50);
			const std::string Why = St.bLiked ? Gesture(F) : "Pas une arme de ta classe : 40 % de dégâts en moins.";
			const std::vector<std::string> L = Lines(Why, 32);
			for (size_t I = 0; I < std::min<size_t>(L.size(), 2); ++I) Text(L[I], Rx + Rw / 2, 238 + double(I) * 28, 23, St.bLiked ? Soft : Red, .5, Rw - 44);
			const double Values[4] = { St.bFar ? 1. : St.Range / 520, .34 / St.Period, St.Damage / 62, (St.Stun * 500 + St.Push) / 900 };
			constexpr const char* Labels[4] = { "Portée", "Vitesse", "Dégâts", "Choc" };
			for (int I = 0; I < 4; ++I)
			{
				const double Y = 312 + I * 34, K = Clip(Values[I], .04, 1.);
				Text(Labels[I], Rx + 30, Y, 24, Bone);
				Flat(Rx + 140, Y - 9, 216, 18, Night);
				Flat(Rx + 142, Y - 7, 212 * K, 14, Gold);
			}
			if (Names().size() > 1)
			{
				const bool bOver = Button(Rx + 60, 446, Rw - 120, 34, EAct::Name, 0);
				Key(bPad ? "R3" : "N", Rx + 82, 463, .72);
				Text("C'est autre chose", Rx + Rw / 2 + 20, 463, 23, bOver ? White : Soft, .5);
			}
		}
		else
		{
			const std::vector<std::string> L = Lines(bFirst ? "Prends un morceau à gauche et colle-le au manche. La forme décide de ce que ça devient." : "Colle des morceaux dessus. La forme décide de ce que ça devient.", 30);
			for (size_t I = 0; I < L.size(); ++I) Text(L[I], Rx + Rw / 2, 232 + double(I) * 34, 26, Bone, .5, Rw - 44);
		}

		// la pâte : une boule par couleur, et ce qu'il en reste
		Text("Pâte", Rx + 6, 516, 27, Bone);
		const int Used = Cost(Arme);
		Text(std::to_string(Used) + " sur " + std::to_string(Budget()) + (St.Level < 3 && !bFirst ? ", niveau " + std::to_string(St.Level + 1) + " à " + std::to_string(St.Level * 4) : ""), Rx + Rw - 6, 516, 23, Soft, 1);
		for (int C = 0; C < NumClay; ++C)
		{
			const double X = Rx + C * 98;
			const bool bOver = Button(X, 538, 92, 104, EAct::Color, C), bOn = Color == C;
			Box("carte", X, 538, 92, 104, bOn ? Gold : bOver ? White : Idle);
			Mesh(Balls[size_t(C)], X + 46, 577, 42);
			if (Have[size_t(C)] >= 0) Text(std::to_string(Left(C)), X + 46, 622, 25, Left(C) > 0 ? White : Red, .5);
		}
		Text(ClaySays[Color], Rx + Rw / 2, 662, 23, Soft, .5, Rw - 10);

		constexpr const char* SizeNames[3] = { "Petit", "Moyen", "Grand" };
		constexpr const char* HandleNames[4] = { "Court", "Moyen", "Long", "Main" };
		Text("Taille", Rx + 6, 700, 27, Bone);
		for (int I = 0; I < 3; ++I)
		{
			const double X = Rx + 88 + I * 102;
			const bool bOver = Button(X, 678, 96, 44, EAct::Size, I), bOn = Size == I;
			Box("plaque", X, 678, 96, 44, bOn ? Gold : bOver ? White : Idle);
			Text(SizeNames[I], X + 48, 700, 23, Bone, .5, 84);
		}
		Text("Manche", Rx + 6, 756, 27, Bone);
		const int Grip = Arme[0].K == Paume ? 3 : Arme[0].T;
		for (int I = 0; I < 4; ++I)
		{
			const double X = Rx + 104 + I * 72;
			const bool bOver = Button(X, 734, 68, 44, EAct::Handle, I), bOn = Grip == I;
			Box("plaque", X, 734, 68, 44, bOn ? Gold : bOver ? White : Idle);
			Text(HandleNames[I], X + 34, 756, 21, Bone, .5, 58);
		}
		const struct { const char* S; const char* K; EAct A; int Arg; } Small[4] = { { "Tourner", bPad ? "RB" : "E", EAct::Turn, -1 }, { "Enlever", bPad ? "Y" : "X", EAct::Remove, 0 }, { "Annuler", bPad ? "L3" : "Z", EAct::Undo, 0 }, { "Vider", bPad ? "" : "V", EAct::Clear, 0 } };
		for (int I = 0; I < (bPad ? 3 : 4); ++I)
		{
			const double X = Rx + (I % 2) * 197, Y = 796 + (I / 2) * 52;
			const bool bOver = Button(X, Y, 191, 46, Small[I].A, Small[I].Arg);
			Box("plaque", X, Y, 191, 46, bOver ? White : Idle);
			if (*Small[I].K) Key(Small[I].K, X + 30, Y + 23, .72);
			Text(Small[I].S, X + 110, Y + 23, 24, Bone, .5, 120);
		}
		const bool bCan = CanPress(), bOverPress = Button(Rx, 906, Rw, 70, EAct::Press, 0);
		Box("plaque", Rx, 906, Rw, 70, bCan ? (bOverPress ? White : Gold) : std::array<float, 4>{ .3f, .3f, .3f, 1 });
		Key(bPad ? "Start" : "Entrée", Rx + 66, 941, .95);
		Text(IsMelting() ? "Refondre" : IsSame() ? "La prendre" : "Presser l'arme", Rx + Rw / 2 + 40, 941, 34, White, .5, 240);

		// en bas : ce qui vient de se passer, puis les touches
		if (NoteLeft > 0) { Box("plaque", Ox - 330, 896, 660, 64); Text(Note, Ox, 928, 30, Bone, .5, 610); }
		struct FHint { const char* K; const char* S; };
		const std::vector<FHint> Hints = bPad
			? std::vector<FHint>{ { "A", bHeld ? "Coller" : "Reprendre" }, { "LB", "" }, { "RB", "Tourner" }, { "LT", "" }, { "RT", "Taille" }, { "X", "Couleur" }, { "Croix", "Morceau, manche" }, { "B", bHeld ? "Reposer" : bFirst ? "" : "Quitter" } }
			: std::vector<FHint>{ { "Clic", bHeld ? "Coller" : "Prendre" }, { "Molette", "Tourner" }, { "Maj", "+ molette : taille" }, { "C", "Couleur" }, { "M", "Manche" }, { "Échap", bFirst ? "" : "Quitter" } };
		double X = 44;
		for (const FHint& H : Hints)
		{
			if (!*H.S && std::string(H.K) != "LB" && std::string(H.K) != "LT") continue;
			const size_t N = Lines(H.K, 99)[0].size();
			const double Kw = N > 2 ? 78 : 44;
			Key(H.K, X + Kw / 2, 1026);
			X += Kw + 10;
			if (*H.S) { Text(H.S, X, 1026, 26, Bone); X += double(std::string(H.S).size()) * 14 + 28; }
		}
		if (!bPad && !bFirst) Buttons.push_back({ X - 230, 1000, 230, 50, EAct::Leave, 0 });
	}
}
