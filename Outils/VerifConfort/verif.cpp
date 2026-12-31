// Vérifie sans Unreal les règles de confort et de plaisir (ArcConfortCore.h) :
//   g++ -O2 -std=c++17 -Wall -Wextra -Wshadow -I Source/Arcanes Outils/VerifConfort/verif.cpp -o /tmp/verifconfort && /tmp/verifconfort
#include "ArcConfortCore.h"

#include <cstdio>
#include <random>

using namespace ArcConfort;

static int Failures = 0;
static void Check(bool bOk, const char* What)
{
	std::printf("%s  %s\n", bOk ? "ok   " : "ECHEC", What);
	if (!bOk) ++Failures;
}

int main()
{
	std::mt19937 Rng(5);
	auto In = [&](float A, float B) { return A + (B - A) * float(Rng() % 100000) / 99999.f; };

	// réglages
	FSet S;
	Check(S.ShakeScale() == 1.f && S.HurtScale() == 1.f && TextPx(24, S.Text) == 24.f && S.Vision == Usual && S.Keys == Mouse && !S.bToggle && !S.bCalm, "au départ, rien ne change pour celui qui n'ouvre pas la page");
	S.Shake = 99; S.Text = -4; S.Vision = 7; S.Help = 12; S.Keys = -1; S.Settle();
	Check(S.Shake == 4 && S.Text == 0 && S.Vision == NumVisions - 1 && S.Help == 4 && S.Keys == 0, "un fichier de réglages abîmé est ramené à des valeurs permises");
	bool bGrow = true;
	for (int c = 0; c < 3; ++c) for (float p = 10; p < 110; p += 1) bGrow &= TextPx(p + 1, c) >= TextPx(p, c) && TextPx(p, c) >= p && TextPx(p, c) <= p * 1.33f;
	Check(bGrow, "texte : jamais plus petit qu'avant, et un titre reste plus grand qu'une note");
	Check(TextPx(90, 2) == 90.f && TextPx(24, 2) > 31.f, "texte : les titres ne bougent pas, une note de 24 passe à plus de 31");

	// combos
	Check(IsCombo(ElFire, false, OnOiled) && IsCombo(ElOil, false, OnBurning) && IsCombo(ElCold, false, OnWet) && IsCombo(ElLightning, false, OnWet) && IsCombo(ElNone, true, OnFrozen), "les cinq vrais combos sont reconnus");
	Check(!IsCombo(ElFire, false, OnWet) && !IsCombo(ElFire, true, OnFrozen) && !IsCombo(ElFire, false, OnOiled | OnWet) && !IsCombo(ElCold, false, OnBurning), "ceux qui gâchent un effet ne sont ni conseillés ni récompensés");
	Check(!IsCombo(ElCold, false, OnWet | OnImmune) && !IsCombo(ElLightning, false, OnWet | OnImmune) && IsCombo(ElFire, false, OnOiled | OnImmune), "un ennemi insensible au gel : on ne promet que l'explosion");
	bool bNone = true;
	for (int e = 0; e <= ElOther; ++e) for (int h = 0; h < 2; ++h) bNone &= !IsCombo(EEl(e), h, 0);
	Check(bNone, "sur un ennemi sans effet, aucun combo");

	// récompenses
	bool bNever = true;
	for (int i = 0; i < 20000; ++i)
	{
		const double T = In(0, 100), R = T + In(-20, 40);
		for (double A : { AfterCombo(T, R), AfterDodge(T, R) }) bNever &= A <= R + 1e-9 && (R <= T ? A == R : A >= T);
	}
	Check(bNever, "une récompense ne rallonge jamais une recharge et ne la fait pas passer sous zéro");

	// vibrations
	FBuzzer B;
	double T = 0; float On = 0;
	for (int i = 0; i < 6000; ++i, T += 0.01) if (B.Ask(T, i % 3 ? BuzzHit : BuzzHeavy)) On += BuzzOf(i % 3 ? BuzzHit : BuzzHeavy).Time;
	Check(On / 60.f < 0.42f, "vibration : cent coups par seconde ne font pas bourdonner la manette");
	std::printf("       elle vibre %.0f %% du temps dans ce cas extrême\n", 100 * On / 60);
	B = FBuzzer(); B.Ask(5, BuzzHit);
	Check(B.Ask(5.01, BuzzHurt) && !B.Ask(5.02, BuzzHit), "vibration : un coup reçu passe devant, un petit coup ne le coupe pas");
	Check(B.Ask(1.0, BuzzHit), "vibration : une nouvelle partie remet l'horloge");

	// flèches
	bool bIn = true, bSeen = true, bWay = true;
	for (const auto& Z : { std::pair<float, float>{ 1920, 1080 }, { 1280, 800 }, { 2560, 1080 } })
	{
		const float U = Z.second / 1080;
		for (int i = 0; i < 20000; ++i)
		{
			const float X = In(-4000, 6000), Y = In(-4000, 5000);
			const bool bBack = i % 5 == 0;
			const FArrow A = ArrowTo(X, Y, bBack, Z.first, Z.second, U);
			const bool bVisible = !bBack && X > 20 * U && X < Z.first - 20 * U && Y > 20 * U && Y < Z.second - 20 * U;
			bSeen &= A.bShow == !bVisible;
			if (!A.bShow) continue;
			bIn &= A.X >= 69 * U && A.X <= Z.first - 69 * U && A.Y >= 109 * U && A.Y <= Z.second - 299 * U && std::isfinite(A.Angle);
			if (!bBack && X < 0 && std::fabs(Y - Z.second * 0.4f) < 300) bWay &= A.X < Z.first * 0.5f;
		}
	}
	Check(bSeen, "flèches : seulement pour un ennemi hors de l'image");
	Check(bIn, "flèches : jamais sur les sorts, ni en haut, ni hors de l'écran");
	Check(bWay, "flèches : elles pointent du bon côté");

	// vie basse
	bool bGlow = LowGlow(0.31f, 1, false) == 0 && LowGlow(0, 1, false) == 0;
	for (int i = 0; i < 2000; ++i) { const float G = LowGlow(In(0.001f, 0.3f), In(0, 50), i % 2); bGlow &= G >= 0 && G <= 1; }
	Check(bGlow && LowGlow(0.1f, 0, true) == LowGlow(0.1f, 0.9, true), "vie basse : le voile reste entre 0 et 1, et ne bat pas en mode calme");

	// leçons
	FLessons L;
	int Most = 0, Saves = 0;
	bool bFightOnly = true;
	uint32_t Order = 0;
	for (int i = 0; i < 60 * 60; ++i)
	{
		const bool bFight = i > 600 && i < 2400;
		uint32_t Did = 0;
		if (L.Shown >= 0 && L.Age > 2.f) Did = 1u << L.Shown;
		const int Was = L.Shown;
		Saves += L.Step(1.f / 60, Did, bFight);
		if (L.Shown >= 0 && L.Shown != Was) { ++Most; Order = Order * 10 + uint32_t(L.Shown) + 1; if (L.Shown >= Attack && L.Shown <= Dodge) bFightOnly &= bFight; }
	}
	Check(L.bAll() && Most == NumLessons && Order == 12345 && Saves == NumLessons, "leçons : chacune une fois, dans l'ordre, puis plus jamais");
	Check(bFightOnly, "leçons : le combat s'apprend en combattant");
	FLessons Slow; // un joueur qui ne fait rien
	for (int i = 0; i < 60 * 200; ++i) Slow.Step(1.f / 60, 0, i % 7200 < 5400);
	Check(Slow.bAll() && Slow.Shown < 0, "leçons : elles s'effacent d'elles-mêmes si on les ignore");

	std::printf(Failures ? "\n%d échec(s)\n" : "\nTout est bon.\n", Failures);
	return Failures != 0;
}
