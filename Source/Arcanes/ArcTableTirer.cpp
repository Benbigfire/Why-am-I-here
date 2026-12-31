// Les armes que l'on étire, et celles qui gardent l'empreinte d'un objet du décor. Quelques nombres (FPull) ou un objet (EMold) suffisent à les
// refaire : c'est ce que garde la sauvegarde. Elles deviennent des morceaux ordinaires, donc la peau, les chiffres et la prise en main ne changent pas.
#include "ArcTableCore.h"

#include <algorithm>
#include <cmath>

namespace ArcTable
{
	namespace
	{
		constexpr double PullPi = 3.14159265358979323846;

		/** Une forme pleine, d'après ses coins. */
		FPiece Solid1(const FPoints& Corners, int Color)
		{
			FPoints Q;
			for (size_t I = 0; I < Corners.size(); ++I)
			{
				const auto &A = Corners[I], &B = Corners[(I + 1) % Corners.size()];
				const int N = std::max(1, int(std::hypot(B[0] - A[0], B[1] - A[1]) / .15));
				for (int K = 0; K < N; ++K) Q.push_back({ A[0] + (B[0] - A[0]) * K / N, A[1] + (B[1] - A[1]) * K / N });
			}
			return MakeStroke(Q, 1, Color, 1);
		}
		FPiece Roll1(const FPoints& Q, int Size, int Color) { return MakeStroke(Q, Size, Color, 0); }
		FPoints Bend(double Ax, double Ay, double Mx, double My, double Bx, double By, int N = 14)
		{
			FPoints Q;
			for (int I = 0; I <= N; ++I) { const double T = double(I) / N, S = 1 - T; Q.push_back({ S * S * Ax + 2 * S * T * Mx + T * T * Bx, S * S * Ay + 2 * S * T * My + T * T * By }); }
			return Q;
		}
		FPoints Oval1(double X, double Y, double Rx, double Ry, int N = 28)
		{
			FPoints Q;
			for (int I = 0; I < N; ++I) Q.push_back({ X + Rx * std::cos(2 * PullPi * I / N), Y + Ry * std::sin(2 * PullPi * I / N) });
			return Q;
		}
		FPiece Wood1(double Top) { FPiece P = Handle(Top < 1.5 ? 0 : Top < 3.5 ? 1 : 2); P.L = Top + .5; P.Y = Top / 2 - .25; return P; }

		struct FMoldInfo { const char* Id; const char* Name; const char* Object; const char* Says; int Form; };
		constexpr FMoldInfo Molds[NumMolds] = {
			{ "", "", "", "", Rien },
			{ "cactus", "Massue cactus", "Le cactus", "Ses épines font mal encore un moment.", Marteau },
			{ "roue", "Roue qui revient", "La roue du chariot", "Elle traverse les ennemis, puis elle revient.", Arbalete },
			{ "cornes", "Hache à cornes", "Le crâne", "Elle encorne et repousse très loin.", Hache },
			{ "echelle", "Échelle de combat", "L'échelle", "Très, très longue.", Lance },
			{ "tonneau", "Tonneau bouclier", "Le tonneau", "Pousse et sonne tous ceux qui sont devant.", Bouclier },
			{ "piano", "Marteau piano", "Le piano", "Énorme. Personne ne reste debout.", Marteau },
			{ "helice", "Hélice", "L'éolienne", "Un tour complet : elle fauche tout autour de toi.", Hache },
			{ "cloche", "Marteau cloche", "La cloche de l'église", "DONG. Tous ceux qui sont autour restent sonnés.", Guitare },
			{ "fer", "Fer porte-bonheur", "Le fer à cheval", "Un coup sur cinq fait tomber une pièce.", Epee }
		};
	}

	// ------------------------------------------------------------------------------------------------
	// Étirer
	// ------------------------------------------------------------------------------------------------

	int PullForm(const FPull& P)
	{
		if (P.bHand) return P.U > .4 ? int(Poings) : int(Rien);
		if (P.R > 0) return P.R == 1 ? Guitare : P.R == 2 ? Bouclier : Baton;
		const bool bA = P.A > .5, bB = P.B > .5;
		if (P.E > .5) return bA || bB ? Arbalete : Arc;
		if (bA && bB) return P.D < -.55 ? Pioche : P.D > .55 ? Lancepierre : Marteau;
		if (bA || bB) return Hache;
		return P.U >= 3.3 ? int(Lance) : P.U > .5 ? int(Epee) : int(Rien);
	}

	double PullCost(const FPull& P)
	{
		if (PullForm(P) == Rien) return 0;
		return .9 + .95 * (P.U * (P.E > .5 ? 0 : 1) + P.A + P.B + P.E) + .2 * std::abs(P.D) + (P.R == 3 ? .5 : P.R > 0 ? 1.4 : 0);
	}

	FPieces Pulled(const FPull& P, int Color, int Form)
	{
		if (Form == Rien) Form = PullForm(P);
		const double U = std::max(P.U, 0.), A = std::max(P.A, 0.), B = std::max(P.B, 0.);
		FPieces O;
		const auto Spike = [&](double H) { if (U > .5) O.push_back(Solid1({ { -.2, H }, { 0, H + .3 + U * .45 }, { .2, H } }, Color)); };
		switch (Form)
		{
		case Epee:
		{
			const double L = std::max(U, .7);
			O = { Wood1(.8), Solid1({ { -.28, .7 }, { -.34, .75 + L * .74 }, { 0, 1.1 + L }, { .34, .75 + L * .74 }, { .28, .7 } }, Color), Roll1({ { -.75, .82 }, { .75, .82 } }, 1, Color) };
			break;
		}
		case Lance: { const double H = std::max(U, 2.6); O = { Wood1(H), Solid1({ { -.42, H - .15 }, { 0, H + 1.25 }, { .42, H - .15 } }, Color) }; break; }
		case Hache:
		{
			const double S = A >= B ? 1 : -1, M = std::max({ A, B, .6 }), H = 2.5 + U * .25;
			FPoints Q = Bend(.05 * S, H - .05, S * M * .55, H, S * M, H + .7);
			for (const auto& V : Bend(S * M, H + .7, S * (M + .5), H - .4, S * M, H - 1.5)) Q.push_back(V);
			for (const auto& V : Bend(S * M, H - 1.5, S * M * .55, H - .85, .05 * S, H - .75)) Q.push_back(V);
			O = { Wood1(H + .15), Solid1(Q, Color) };
			Spike(H);
			break;
		}
		case Marteau: { const double H = 2.5 + U * .25; O = { Wood1(H), Solid1({ { -std::max(B, .5) - .15, H - .52 }, { std::max(A, .5) + .15, H - .52 }, { std::max(A, .5) + .15, H + .52 }, { -std::max(B, .5) - .15, H + .52 } }, Color) }; Spike(H + .4); break; }
		case Pioche:
		{
			const double H = 2.6 + U * .2, D = std::min(P.D, -.5), L = std::max(B, .5) + .2, R = std::max(A, .5) + .2;
			FPoints Q = Bend(-L, H + D, 0, H + .95, R, H + D, 20);
			for (const auto& V : Bend(R, H + D, 0, H + .15, -L, H + D, 20)) Q.push_back(V);
			O = { Wood1(H + .1), Solid1(Q, Color) };
			break;
		}
		case Lancepierre:
		{
			const double H = 1.1, T = H + std::max(.9, P.D + .7), L = std::max(B, .5), R = std::max(A, .5);
			FPoints Q = Bend(-L, T, -L, H, 0, H, 8);
			for (const auto& V : Bend(0, H, R, H, R, T, 8)) Q.push_back(V);
			O = { Wood1(H), Roll1(Q, 1, Color) };
			break;
		}
		case Arc: { const double L = Clip(P.E, 1.2, 3.4); O = { Handle(0), Roll1(Bend(-.7, L + .15, 1.05, .15, -.7, .15 - L, 20), 1, Color) }; break; }
		case Arbalete: { const double L = Clip(std::max({ A, B, P.E * .7 }), .9, 2.4); O = { Wood1(2.4), Roll1(Bend(-L, 1.5, 0, 2.95, L, 1.5, 18), 1, Color) }; break; }
		case Guitare:
		{
			const double K = .9 + .12 * U; // les hanches, puis les épaules : fondues, elles font une taille
			O = { Wood1(2.2), Solid1(Oval1(0, 1.75 + 1.75 * K, 1.12 * K, .98 * K), Color), Solid1(Oval1(0, 1.75 + .12 * K, .78 * K, .62 * K), Color) };
			break;
		}
		case Bouclier: { const double R = 1.25 + .16 * U; O = { Handle(0), Solid1(Oval1(0, .35, R, R), Color) }; break; }
		case Baton: { const double H = std::max(U, 3.3); O = { Wood1(H), Solid1(Oval1(0, H + .35, .62, .62, 20), Color), Roll1({ { -.45, H - .35 }, { .45, H - .35 } }, 0, Color) }; break; }
		case Poings:
		{
			FPiece H = Hand(), K;
			H.E = std::min(2.3, 1 + .28 * U); H.Y = .25 * H.E;
			K.K = Boule; K.L = .55 * H.E; K.X = 0; K.Y = .62 * H.E; K.C = uint8_t(Clip(Color, 0, NumClay - 1));
			O = { H, K };
			break;
		}
		default: // la boule du début, qui suit déjà la main
			return { Handle(0), Solid1(Oval1((A - B) / 2, 1.3 + (U - P.E) / 2, .6 + (A + B) / 2, .6 + (U + P.E) / 2, 24), Color) };
		}
		for (FPiece& Q : O) { Q.Shape = uint8_t(Form + 1); Q.Pay = 0; }
		O[1].Pay = PullCost(P);
		O[0].Pull = { P.U, P.A, P.B, P.D, P.E, double(P.R), P.bHand ? 1. : 0. };
		return O;
	}

	bool IsPulled(const FPieces& Ps) { return !Ps.empty() && Ps[0].Shape && !Ps[0].Mold; }

	FPull PullFrom(const std::array<double, 7>& V)
	{
		FPull P;
		const auto Ok = [](double X, double Lo, double Hi) { return std::isfinite(X) ? Clip(X, Lo, Hi) : 0.; };
		P.U = Ok(V[0], 0, MostUp); P.A = Ok(V[1], 0, MostSide); P.B = Ok(V[2], 0, MostSide); P.D = Ok(V[3], -1.5, 1.5); P.E = Ok(V[4], 0, MostDown);
		P.R = int(Ok(V[5], 0, 3)); P.bHand = Ok(V[6], 0, 1) > .5;
		return P;
	}

	FPull PullOf(int Form)
	{
		FPull P;
		switch (Form)
		{
		case Epee: P.U = 2; break;
		case Lance: P.U = 3.6; break;
		case Hache: P.A = 1.5; break;
		case Marteau: P.A = P.B = 1.1; break;
		case Pioche: P.A = P.B = 1.3; P.D = -1; break;
		case Lancepierre: P.A = P.B = .9; P.D = .9; break;
		case Arc: P.E = 2; break;
		case Arbalete: P.E = 1; P.A = 1.4; break;
		case Guitare: P.R = 1; P.U = .8; break;
		case Bouclier: P.R = 2; P.U = .8; break;
		case Baton: P.R = 3; P.U = 3.5; break;
		case Poings: P.bHand = true; P.U = 2; break;
		default: break;
		}
		return P;
	}

	// ------------------------------------------------------------------------------------------------
	// L'empreinte
	// ------------------------------------------------------------------------------------------------

	const char* ClayPlural(int C) { return C == Grise ? "grises" : C == Orange ? "orange" : C == Bleue ? "bleues" : "jaunes"; }

	const char* MoldId(int M) { return M > 0 && M < NumMolds ? Molds[M].Id : ""; }
	const char* MoldName(int M) { return M > 0 && M < NumMolds ? Molds[M].Name : ""; }
	const char* MoldObject(int M) { return M > 0 && M < NumMolds ? Molds[M].Object : ""; }
	const char* MoldSays(int M) { return M > 0 && M < NumMolds ? Molds[M].Says : ""; }
	int MoldForm(int M) { return M > 0 && M < NumMolds ? Molds[M].Form : int(Rien); }
	int FindMold(const std::string& Id) { for (int M = 1; M < NumMolds; ++M) if (Id == Molds[M].Id) return M; return NoMold; }

	int MoldFrom(const std::string& Model)
	{
		const auto Is = [&Model](const char* Start) { return Model.rfind(Start, 0) == 0; };
		return Is("desert_cactus") || Is("western_cactus") ? Cactus : Model == "western_chariot" ? Roue : Is("desert_crane_vache") || Is("desert_carcasse") ? Cornes
			: Model == "western_echelle" ? Echelle : Model == "western_tonneau" ? Tonneau : Model == "western_piano" ? Piano : Model == "desert_eolienne" ? Helice
			: Model == "western_eglise" ? Cloche : Model == "western_attache" ? Fer : NoMold;
	}

	FPieces Molded(int M, int Color)
	{
		FPieces O;
		const auto Line = [&](const FPoints& Q, int Size) { O.push_back(Roll1(Q, Size, Color)); };
		const auto Fill = [&](const FPoints& Q) { O.push_back(Solid1(Q, Color)); };
		switch (M)
		{
		case Cactus:
			O = { Wood1(1.4) };
			Line({ { 0, 1.5 }, { 0, 2.8 }, { 0, 4.2 } }, 2);
			Line({ { 0, 2.1 }, { -.6, 2.15 }, { -.98, 2.4 }, { -1, 3.2 } }, 1);
			Line({ { 0, 2.7 }, { .6, 2.75 }, { .98, 3 }, { 1, 3.8 } }, 1);
			for (const auto& V : { std::array<double, 2>{ -.38, 3.5 }, { .4, 2.1 }, { -.36, 2.75 }, { .38, 3.6 }, { -1.26, 2.9 }, { 1.26, 3.4 }, { 0, 4.6 } }) Line({ { V[0] * .7, V[1] }, { V[0] * 1.25, V[1] + .04 } }, 0);
			break;
		case Roue:
			O = { Handle(0) };
			{ FPoints Q = Oval1(0, 1.9, 1.25, 1.25); Q.push_back(Q[0]); Line(Q, 1); }
			for (int I = 0; I < 4; ++I) { const double T = PullPi * I / 4; Line({ { -1.2 * std::cos(T), 1.9 - 1.2 * std::sin(T) }, { 0, 1.9 }, { 1.2 * std::cos(T), 1.9 + 1.2 * std::sin(T) } }, 0); }
			Fill(Oval1(0, 1.9, .3, .3, 14));
			break;
		case Cornes:
			O = { Wood1(1.9) };
			Fill({ { -.2, 1.5 }, { .2, 1.5 }, { .36, 2.2 }, { .62, 2.9 }, { .5, 3.35 }, { -.5, 3.35 }, { -.62, 2.9 }, { -.36, 2.2 } });
			for (const int S : { -1, 1 }) Line(Bend(S * .4, 3.1, S * 1.75, 2.9, S * 1.65, 4.2, 10), 1);
			break;
		case Echelle:
			O = { Wood1(1.3) };
			for (const int S : { -1, 1 }) Line({ { S * .5, .95 }, { S * .5, 3 }, { S * .5, 5.4 } }, 0);
			for (int I = 0; I < 6; ++I) Line({ { -.5, 1.25 + I * .75 }, { .5, 1.25 + I * .75 } }, 0);
			break;
		case Tonneau:
			O = { Handle(0) };
			Fill({ { -.8, -.9 }, { .8, -.9 }, { 1.12, .3 }, { .8, 1.5 }, { -.8, 1.5 }, { -1.12, .3 } });
			for (const double Y : { -.4, 1. }) Line({ { -1, Y }, { 1, Y } }, 0);
			break;
		case Piano:
			O = { Wood1(2.2) };
			Fill({ { -1.4, 1.9 }, { 1.4, 1.9 }, { 1.4, 3.9 }, { -1.4, 3.9 } });
			Line({ { -1.75, 2.75 }, { 1.75, 2.75 } }, 1);
			for (const int S : { -1, 1 }) Line({ { S * 1.55, 2.7 }, { S * 1.55, 1.6 } }, 0);
			break;
		case Helice:
			O = { Wood1(2.6) };
			for (int I = 0; I < 6; ++I)
			{
				const double T = PullPi * (I / 3. + 1 / 6.), C = std::cos(T), S = std::sin(T);
				const auto Pt = [&](double R, double W) { return std::array<double, 2>{ C * R - S * W, 2.8 + S * R + C * W }; };
				Fill({ Pt(.15, -.08), Pt(1.5, -.36), Pt(1.6, .3), Pt(.15, .08) });
			}
			Fill(Oval1(0, 2.8, .3, .3, 14));
			break;
		case Cloche:
		{
			O = { Wood1(1.7) };
			FPoints Q = Bend(-1.25, 1.35, -.75, 1.7, -.72, 2.7, 8);
			for (const auto& V : Bend(-.7, 2.8, -.6, 3.75, 0, 3.75, 8)) Q.push_back(V);
			for (const auto& V : Bend(0, 3.75, .6, 3.75, .7, 2.8, 8)) Q.push_back(V);
			for (const auto& V : Bend(.72, 2.7, .75, 1.7, 1.25, 1.35, 8)) Q.push_back(V);
			Fill(Q);
			Fill(Oval1(0, 1.15, .26, .26, 12));
			break;
		}
		case Fer: O = { Wood1(1) }; { FPoints Q = Bend(-.55, 3, -1.25, 1, 0, .95, 10); for (const auto& V : Bend(0, .95, 1.25, 1, .55, 3, 10)) Q.push_back(V); Line(Q, 1); } break;
		default: return {};
		}
		for (FPiece& P : O) { P.Shape = uint8_t(MoldForm(M) + 1); P.Mold = uint8_t(M); P.Pay = 0; }
		O[1].Pay = MoldClay;
		return O;
	}

	bool IsMolded(const FPieces& Ps) { return !Ps.empty() && Ps[0].Mold; }
	std::string Says(int Form, const FPieces& Ps) { return IsMolded(Ps) ? MoldSays(Ps[0].Mold) : Gesture(Form); }
}
