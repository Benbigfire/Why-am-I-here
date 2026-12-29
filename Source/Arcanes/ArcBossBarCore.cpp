#include "ArcBossBarCore.h"
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ArcBossBar
{
	namespace
	{
		struct FImage { const char* Name; float X, Y, W, H; };
		const FImage Images[] = {
#include "ArcBossBarData.inl"
		};
		constexpr int Count = int(sizeof(Images) / sizeof(Images[0]));

		const char* const Prefix[] = { "commun", "matriarche", "micacael", "forge", "conservateur", "vorgath" };

		constexpr float Left = -295.f, Right = 335.f; // la fenêtre où l'on voit la vie
		constexpr float DeathTime = 2.6f;
		constexpr float Pi = 3.14159265f;

		float Clamp01(float V) { return V < 0.f ? 0.f : V > 1.f ? 1.f : V; }
		float Mix(float A, float B, float T) { return A + (B - A) * T; }
		float Ease(float T) { T = Clamp01(T); return T * T * (3.f - 2.f * T); }
		float Toward(float V, float Goal, float Rate, float Dt) { return V + (Goal - V) * (1.f - std::exp(-Rate * Dt)); }
		/** Arrive en dépassant un peu, comme un ressort. */
		float Pop(float T) { return T <= 0.f ? 0.f : T >= 1.f ? 1.f : 1.f - std::exp(-6.f * T) * std::cos(9.f * T) * (1.f - T); }
		float Frac(float V) { return V - std::floor(V); }
		float Hash(int I) { return Frac(std::sin(float(I) * 12.9898f) * 43758.547f); }

		int Find(const char* Name)
		{
			for (int i = 0; i < Count; ++i) if (std::strcmp(Images[i].Name, Name) == 0) return i;
			return -1;
		}
	}

	const char* ImageName(int Image) { return Images[Image].Name; }
	int NumImages() { return Count; }
	bool ImageBelongsTo(int Image, ETheme Theme)
	{
		const char* N = Images[Image].Name + 7; // après « T_Boss_ »
		return std::strncmp(N, Prefix[0], std::strlen(Prefix[0])) == 0 || std::strncmp(N, Prefix[int(Theme)], std::strlen(Prefix[int(Theme)])) == 0;
	}

	// --------------------------------------------------------------------------------------------
	// État
	// --------------------------------------------------------------------------------------------

	void FBar::Update(const FInput& New, float Dt)
	{
		if (New.Theme != In.Theme || IsDying())
		{
			Reset();
			Shown = Trail = New.Pct;
			Open = New.bExposed ? 1.f : 0.f;
			if (New.bFury) FuryAge = 10.f;
		}
		const float Lost = In.Theme == New.Theme ? In.Pct - New.Pct : 0.f;
		if (Lost > 0.f) { Recent += Lost; TrailWait = 0.45f; SwingV += 900.f * (Lost < 0.03f ? Lost : 0.03f); }
		if (New.bFury && FuryAge < 0.f) FuryAge = 0.f;
		In = New;
		// une vraie grimace pour un vrai coup : les petits dégâts répétés ne le figent pas
		if (Recent > 0.012f && HurtAge > 1.1f) { HurtAge = 0.f; Recent = 0.f; if (StrikeAge > 0.8f) StrikeAge = 0.f; }
		Advance(Dt);
	}

	void FBar::Die()
	{
		if (!IsVisible() || IsDying()) return;
		In.Pct = 0.f;
		TrailWait = 0.f;
		HurtAge = 0.f;
		DeadAge = 0.f;
	}

	void FBar::UpdateDeath(float Dt)
	{
		if (!IsDying()) return;
		DeadAge += Dt;
		if (DeadAge > DeathTime) { Reset(); return; }
		Advance(Dt);
	}

	void FBar::Advance(float Dt)
	{
		Age += Dt;
		HurtAge += Dt;
		StrikeAge += Dt;
		if (FuryAge >= 0.f) FuryAge += Dt;
		Recent *= std::exp(-1.5f * Dt);
		Shown = Toward(Shown, In.Pct, 14.f, Dt);
		TrailWait -= Dt;
		if (Trail < Shown) Trail = Shown;
		else if (Trail > Shown + 0.1f) Trail = Shown + 0.1f; // sous un feu nourri, elle ne doit pas passer pour de la vie
		if (TrailWait <= 0.f) Trail = Toward(Trail, Shown, 5.f, Dt);
		Open = Toward(Open, In.bExposed ? 1.f : 0.f, 6.f, Dt);
		Scroll = Frac(Scroll + Dt * 0.03f);
		Flap = Frac(Flap + Dt * (In.Theme == ETheme::Micacael ? 1.9f : Mix(1.5f, 0.4f, Open)));
		if (In.Theme == ETheme::Forge && StrikeAge > 2.6f && !IsDying()) StrikeAge = 0.f;
		// pas fixe : le ressort reste stable même si le jeu saccade
		float T = Dt < 0.1f ? Dt : 0.1f;
		for (; T > 0.f; T -= 0.01f)
		{
			const float H = T < 0.01f ? T : 0.01f;
			SwingV += (-60.f * Swing - 2.2f * SwingV) * H;
			Swing += SwingV * H;
		}
	}

	float FBar::Alpha() const
	{
		return IsDying() ? 1.f - Ease((DeadAge - 1.9f) / (DeathTime - 1.9f)) : Ease(Age * 4.f);
	}

	// --------------------------------------------------------------------------------------------
	// Dessin
	// --------------------------------------------------------------------------------------------

	void FBar::Put(const char* Name, const FPut& P)
	{
		const int I = Find(Name);
		if (I < 0 || Num >= MaxQuads || P.A <= 0.01f || P.Sy <= 0.01f) return;
		const FImage& M = Images[I];
		FQuad Q;
		Q.Image = I;
		const float Flip = P.Sx < 0.f ? -1.f : 1.f;
		Q.W = M.W * P.Sx * Flip;
		Q.H = M.H * P.Sy;
		if (Q.W < 0.5f) return;
		Q.X = P.X + (Flip > 0.f ? M.X * P.Sx : (M.X + M.W) * P.Sx);
		Q.Y = P.Y + M.Y * P.Sy;
		if (Flip < 0.f) { Q.U0 = 1.f; Q.U1 = 0.f; }
		if (Q.Y + Q.H > P.ClipY) // le bas est caché derrière la barre
		{
			const float Keep = (P.ClipY - Q.Y) / Q.H;
			if (Keep <= 0.02f) return;
			Q.H *= Keep;
			Q.V1 = Keep;
		}
		Q.Px = (P.X - Q.X) / Q.W;
		Q.Py = (P.Y - Q.Y) / Q.H;
		Q.Angle = P.Angle;
		Q.Y += OffY;
		Q.R = Q.G = Q.B = P.Tint;
		Q.A = P.A * Alpha();
		Quads[Num++] = Q;
	}

	void FBar::Fill()
	{
		Put("T_Boss_commun_fond", {});
		const float W = Right - Left;
		EndX = Left + W * Shown;
		char Name[48];
		std::snprintf(Name, sizeof(Name), "T_Boss_%s_vie", Prefix[int(In.Theme)]);
		const int I = Find(Name);
		if (I < 0) return;
		const float Lit = Mix(0.42f, 1.f, Open); // hors d'atteinte : la matière s'éteint
		const float Beat = In.Pct < 0.2f && !IsDying() ? 0.82f + 0.18f * std::cos(Age * 9.f) : 1.f;
		for (int Pass = 0; Pass < 2; ++Pass)
		{
			const float P = Pass ? Shown : Trail;
			if (P < 0.002f || (!Pass && Trail - Shown < 0.002f) || Num >= MaxQuads) continue;
			FQuad Q;
			Q.Image = I;
			Q.X = Pass ? Left : EndX;
			Q.W = Pass ? W * P : W * (Trail - Shown);
			Q.Y = Images[I].Y + OffY;
			Q.H = Images[I].H;
			Q.U0 = (Pass ? 0.f : Shown) - Scroll + 1.f;
			Q.U1 = Q.U0 + Q.W / W;
			Q.R = Q.G = Q.B = Pass ? Lit * Beat : 0.22f;
			Q.A = Alpha();
			Quads[Num++] = Q;
		}
	}

	void FBar::Face(const char* Set, FPut P)
	{
		const char* E = IsDying() ? "mort" : HurtAge < 0.4f ? "touche" : In.Pct < 0.2f ? "peur" : In.Pct < 0.5f || In.bFury ? "attaque" : "neutre";
		char Name[64];
		std::snprintf(Name, sizeof(Name), "T_Boss_%s_%s_%s", Prefix[int(In.Theme)], Set, E);
		if (HurtAge < 0.4f)
		{
			const float K = 1.f - HurtAge / 0.4f;
			P.X += 6.f * K * std::sin(HurtAge * 60.f);
			P.Sx *= 1.f + 0.1f * K;
			P.Sy *= 1.f - 0.08f * K;
		}
		else if (In.Pct < 0.2f && !IsDying()) P.X += 1.2f * std::sin(Age * 38.f); // il tremble
		Put(Name, P);
	}

	/** Petites choses qui montent (ou tombent si Rise < 0) d'un point, chacune à son rythme. */
	void FBar::Grain(const char* Name, int I, int N, float X, float Y, float Rise, float Spread, float Life, float Size)
	{
		const float T = Age / Life + float(I) / float(N);
		const int Turn = int(T) * 7 + I * 31;
		const float K = Frac(T);
		FPut P;
		P.X = X + Spread * (Hash(Turn) - 0.5f) * 2.f + 4.f * std::sin(K * 7.f + float(I));
		P.Y = Y - (Rise > 0.f ? Rise * K : Rise * K * K);
		P.Sx = P.Sy = Size * (0.6f + 0.5f * Hash(Turn + 3)) * (Rise > 0.f ? 1.f - 0.5f * K : 1.f);
		P.A = Clamp01(K * 8.f) * Clamp01((1.f - K) * 3.f);
		Put(Name, P);
	}

	void FBar::Matriarche()
	{
		// immergée, il ne dépasse que sa couronne et le bout de ses bras
		const float Dead = IsDying() ? Ease(DeadAge / 0.9f) : 0.f;
		FPut H;
		const float Out = IsDying() ? 1.f : Open; // vaincue, elle remonte une dernière fois
		H.X = -218.f + 4.f * std::sin(Age * 0.9f);
		H.Y = Mix(58.f, -20.f, Out) + 2.5f * std::sin(Age * 2.1f) + 70.f * Ease((DeadAge - 0.9f) / 0.9f);
		H.Tint = Mix(0.62f, 1.f, Out);
		H.ClipY = 14.f;
		Face("tete", H);
		// un bras tous les 14 % de vie : il se retire quand la vie passe sous lui
		for (int i = 0; i < 5; ++i)
		{
			const float X = -78.f + 82.f * float(i) - (i == 4 ? 14.f : 0.f);
			const float Up = Ease((Shown - (X - Left) / (Right - Left)) * 18.f + 0.5f) * (1.f - Dead);
			char Name[40];
			std::snprintf(Name, sizeof(Name), "T_Boss_matriarche_bras%d", 1 + (i * 2) % 3);
			FPut P;
			P.X = X;
			P.Y = -10.f;
			P.Sy = Up * Mix(0.62f, 1.f, Open) * (1.f + 0.05f * std::sin(Age * 2.3f + float(i) * 1.7f)) * (i % 2 ? 0.92f : 1.08f);
			P.Sx = (i == 3 ? -1.f : 1.f);
			P.Angle = (7.f + 5.f * (1.f - Open)) * std::sin(Age * (1.5f + 0.13f * float(i)) + float(i) * 1.9f) + (HurtAge < 0.5f ? 10.f * std::sin(HurtAge * 25.f) * (0.5f - HurtAge) * 2.f : 0.f);
			P.Tint = Mix(0.7f, 1.f, Open);
			Put(Name, P);
		}
		Fill();
		if (HasEnd()) { FPut E; E.X = EndX; E.Y = std::sin(Age * 3.f); E.Tint = Mix(0.5f, 1.f, Open); E.Sy = 0.8f + 0.06f * std::sin(Age * 4.f); E.Sx = 0.9f; Put("T_Boss_matriarche_bout", E); }
		Put("T_Boss_matriarche_cadre", {});
		if (!IsDying())
		{
			for (int i = 0; i < 2; ++i) Grain("T_Boss_matriarche_grain", i, 2, EndX, -8.f, 46.f, 10.f, 1.7f, 0.6f);
			if (Open < 0.6f) for (int i = 0; i < 4; ++i) Grain("T_Boss_matriarche_grain", i + 5, 4, -218.f, -30.f, 62.f, 40.f, 1.3f, 0.9f);
		}
	}

	void FBar::Micacael()
	{
		const bool bFury = FuryAge >= 0.f;
		const float K = bFury ? Pop(FuryAge / 0.8f) : 0.f;
		const float Hx = -345.f, Hy = 2.f * std::sin(Age * 2.4f) + 60.f * Ease((DeadAge - 0.5f) / 1.4f) + (bFury ? 2.f : 0.f);
		if (bFury)
		{
			// les ailes poussent, puis battent
			const float Beat = IsDying() ? 34.f : -14.f + 24.f * std::sin(Flap * 2.f * Pi);
			for (int s = -1; s <= 1; s += 2)
			{
				FPut P;
				P.X = Hx + 24.f * float(s);
				P.Y = Hy - 34.f;
				P.Sx = float(s) * 0.92f * K;
				P.Sy = K;
				P.Angle = Beat * float(s);
				Put("T_Boss_micacael_aile", P);
			}
		}
		Fill();
		if (HasEnd()) { FPut E; E.X = EndX; E.Sy = 0.82f; E.Sx = 0.9f + 0.08f * std::sin(Age * 3.3f); Put("T_Boss_micacael_bout", E); }
		Put("T_Boss_micacael_cadre", {});
		// ça goutte
		const float Drips[] = { -211.f, 196.f, -125.f };
		for (int i = 0; i < 3; ++i)
		{
			const float T = Frac(Age / 2.7f + 0.37f * float(i));
			if (T > 0.45f || IsDying()) continue;
			FPut P;
			P.X = Drips[i];
			P.Y = (i == 1 ? 62.f : 46.f) + 190.f * T * T;
			P.Sx = P.Sy = 0.75f;
			P.A = Clamp01(T * 12.f) * Clamp01((0.45f - T) * 8.f);
			Put("T_Boss_micacael_goutte", P);
		}
		FPut H;
		H.X = Hx;
		H.Y = Hy;
		H.Angle = 3.f * std::sin(Age * 1.7f) + (IsDying() ? 25.f * Ease(DeadAge) : 0.f);
		if (bFury) { H.Sx = 0.55f + 0.45f * K; H.Sy = 0.55f + 0.45f * K; }
		Face(bFury ? "furie" : "tete", H);
		// les mouches tournent autour, et passent derrière puis devant
		const int Flies = bFury ? 5 : 3;
		for (int i = 0; i < Flies; ++i)
		{
			const float A = Age * (1.6f + 0.35f * float(i)) + float(i) * 2.1f;
			FPut P;
			P.X = Hx + (70.f + 9.f * float(i % 3)) * std::cos(A);
			P.Y = Hy - 22.f + 26.f * std::sin(A * 1.3f + float(i)) + 4.f * std::sin(Age * 17.f + float(i));
			P.Sx = std::sin(A) > 0.f ? -0.78f : 0.78f;
			P.Sy = 0.78f;
			Put("T_Boss_micacael_grain", P);
		}
	}

	void FBar::Forge()
	{
		Fill();
		if (HasEnd()) { FPut E; E.X = EndX; E.Sy = 0.85f; E.Sx = 0.95f + 0.1f * std::sin(Age * 6.f); Put("T_Boss_forge_bout", E); }
		Put("T_Boss_forge_cadre", {});
		// le marteau : il s'arme, tombe sur l'enclume et rebondit
		const float T = StrikeAge;
		const float Rest = -16.f, Hit = 84.f;
		float A = Rest;
		if (T < 0.22f) A = Mix(Rest, -44.f, Ease(T / 0.22f));
		else if (T < 0.31f) { const float K = (T - 0.22f) / 0.09f; A = Mix(-44.f, Hit, K * K); }
		else if (T < 0.5f) A = Hit - 16.f * std::sin((T - 0.31f) / 0.19f * Pi);
		else if (T < 1.1f) A = Mix(Hit, Rest, Ease((T - 0.5f) / 0.6f));
		FPut M;
		M.X = 300.f;
		M.Y = -40.f + 90.f * Ease((DeadAge - 0.6f) / 0.8f);
		M.Angle = IsDying() ? Mix(A, 130.f, Ease(DeadAge / 0.9f)) : A;
		Put("T_Boss_forge_marteau", M);
		const float S = T - 0.31f;
		if (S > 0.f && S < 0.55f)
		{
			for (int i = 0; i < 8; ++i)
			{
				const float Dir = (-0.95f + 0.27f * float(i)) + 0.2f * (Hash(i) - 0.5f), V = 130.f + 90.f * Hash(i + 9);
				FPut P;
				P.X = 372.f + std::sin(Dir) * V * S;
				P.Y = -32.f - std::cos(Dir) * V * S + 330.f * S * S;
				P.Sx = P.Sy = 0.75f * (1.f - S / 0.55f) + 0.15f;
				P.Angle = 300.f * S;
				Put("T_Boss_forge_grain", P);
			}
		}
		if (!IsDying()) for (int i = 0; i < 4; ++i) Grain("T_Boss_forge_grain", i, 4, EndX - 14.f, -14.f, 44.f, 22.f, 1.5f, 0.42f);
		FPut H;
		H.X = -345.f;
		H.Y = 1.5f * std::sin(Age * 1.8f) + (T > 0.31f && T < 0.45f ? 4.f : 0.f) + 60.f * Ease((DeadAge - 0.6f) / 1.2f); // le coup fait sauter tout le monde
		H.Angle = 2.5f * std::sin(Age * 1.1f) - (IsDying() ? 20.f * Ease(DeadAge) : 0.f);
		const bool bFury = FuryAge >= 0.f; // couvert de lave : sa tête gonfle d'un coup
		if (bFury) H.Sx = H.Sy = 0.55f + 0.45f * Pop(FuryAge / 0.8f);
		Face(bFury ? "furie" : "tete", H);
	}

	void FBar::Conservateur()
	{
		Fill();
		Put("T_Boss_conservateur_cadre", {});
		// le pinceau est au bout de la peinture ; il tombe quand il n'y en a plus
		const float Drop = IsDying() ? DeadAge : 0.f;
		FPut E;
		E.X = EndX - 3.f + 2.f * std::sin(Age * 2.6f);
		E.Y = 3.f * std::sin(Age * 3.7f) + 220.f * Drop * Drop;
		E.Angle = 5.f * std::sin(Age * 2.6f + 0.6f) + (HurtAge < 0.4f ? 14.f * std::sin(HurtAge * 30.f) * (1.f - HurtAge / 0.4f) : 0.f) + 160.f * Drop;
		E.Sx = E.Sy = 0.72f;
		E.A = 1.f - Clamp01((Drop - 0.5f) * 3.f);
		Put("T_Boss_conservateur_bout", E);
		if (!IsDying()) for (int i = 0; i < 2; ++i) Grain("T_Boss_conservateur_grain", i, 2, EndX - 4.f, 22.f, -42.f, 5.f, 1.9f, 0.7f);
		// son portrait est pendu à un clou : chaque coup le fait balancer, et il finit de travers
		FPut H;
		H.X = -345.f;
		H.Y = -76.f + 260.f * Ease((DeadAge - 0.7f) / 1.4f) * Clamp01(DeadAge - 0.5f);
		H.Angle = 1.6f * std::sin(Age * 1.3f) + (Swing > 28.f ? 28.f : Swing < -28.f ? -28.f : Swing) - 9.f * Ease((0.5f - Shown) * 3.f) - (IsDying() ? 18.f * Ease(DeadAge * 1.4f) : 0.f);
		Face("tete", H);
	}

	void FBar::Vorgath()
	{
		const float Fly = IsDying() ? 0.f : 1.f - Open;
		const float Hx = -345.f, Hy = 6.f - 6.f * Fly + 2.f * std::sin(Age * 1.9f) + 50.f * Ease((DeadAge - 0.6f) / 1.2f);
		// en vol il bat des ailes ; au sol elles sont repliées
		const float Beat = std::sin(Flap * 2.f * Pi);
		for (int s = -1; s <= 1; s += 2)
		{
			FPut P;
			P.X = Hx + 30.f * float(s);
			P.Y = Hy - 14.f;
			P.Sx = float(s) * Mix(0.72f, 0.95f, Fly);
			P.Sy = Mix(0.78f, 0.95f, Fly) * (1.f + 0.14f * Beat * Fly);
			P.Angle = float(s) * (IsDying() ? 40.f : Mix(-22.f + 2.f * Beat, 4.f + 26.f * Beat, Fly));
			Put("T_Boss_vorgath_aile", P);
		}
		FPut Q;
		Q.X = 350.f;
		Q.Y = 2.f;
		Q.Angle = (6.f + 5.f * Fly) * std::sin(Age * 2.2f) + (HurtAge < 0.6f ? 16.f * std::sin(HurtAge * 5.2f) : 0.f) + (IsDying() ? 60.f * Ease(DeadAge) : 0.f);
		Put("T_Boss_vorgath_queue", Q);
		Fill();
		if (HasEnd())
		{
			for (int i = 0; i < 3; ++i)
			{
				FPut E;
				E.X = EndX - 4.f - 15.f * float(i);
				E.Y = 4.f;
				const float F = std::sin(Age * (11.f + 2.3f * float(i)) + float(i) * 2.f);
				E.Sx = (i % 2 ? -1.f : 1.f) * (0.95f - 0.2f * float(i));
				E.Sy = (1.f - 0.2f * float(i)) * (1.f + 0.14f * F) * Mix(0.7f, 1.f, Open);
				E.Angle = 7.f * std::sin(Age * 7.f + float(i));
				Put("T_Boss_vorgath_bout", E);
			}
		}
		Put("T_Boss_vorgath_cadre", {});
		if (!IsDying()) for (int i = 0; i < 4; ++i) Grain("T_Boss_vorgath_grain", i, 4, EndX - 16.f, -26.f, 44.f, 22.f, 1.2f, 0.6f);
		FPut H;
		H.X = Hx;
		H.Y = Hy;
		H.Angle = 3.f * std::sin(Age * 1.4f) - (IsDying() ? 18.f * Ease(DeadAge) : 0.f);
		Face("tete", H);
	}

	void FBar::Draw()
	{
		Num = 0;
		OffY = 190.f * (1.f - Pop(Age / 0.9f)); // elle sort de derrière les sorts
		if (HurtAge < 0.3f) OffY += 3.f * std::sin(HurtAge * 50.f) * (1.f - HurtAge / 0.3f);
		if (In.Theme == ETheme::Vorgath) OffY += 4.f * (1.f - Open) * std::sin(Flap * 2.f * Pi + 2.f);
		if (IsDying()) OffY += 26.f * Ease((DeadAge - 1.6f) / 1.f);
		switch (In.Theme)
		{
		case ETheme::Matriarche: Matriarche(); break;
		case ETheme::Micacael: Micacael(); break;
		case ETheme::Forge: Forge(); break;
		case ETheme::Conservateur: Conservateur(); break;
		case ETheme::Vorgath: Vorgath(); break;
		default: break;
		}
	}
}
