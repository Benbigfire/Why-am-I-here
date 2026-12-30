// La suite des petits films : les scènes 8 à 29. Ici chaque image porte aussi ses effets (E : une pièce de Art/effets, L : un éclair), rendu.js ne fait que les poser.
#pragma once
#include <string>
static std::string Fx, Bolts;
static const float PI = 3.14159265f;
static float Rnd(float N) { const float V = std::sin(N * 127.1f + 311.7f) * 43758.5453f; return V - std::floor(V); }
static float Unit(float U) { return std::clamp(U, 0.f, 1.f); }
/** Yaw : direction de la pièce, en degrés du jeu. Glow : ce qu'elle éclaire. */
static void E(const char* N, float X, float Y, float Z, float S, const char* C, float Glow = .35f, float Yaw = -90, float Rx = 0)
{
	if (S <= .01f) return;
	char B[200]; snprintf(B, sizeof B, "%s[\"%s\",%.1f,%.1f,%.1f,%.3f,\"%s\",%.2f,%.3f,%.3f]", Fx.empty() ? "" : ",", N, X, Y, Z, S, C, Glow, -(Yaw + 90) * PI / 180, Rx); Fx += B;
}
static void L(float X, float Y, float Z, float X2, float Y2, float Z2, int Seed, float W)
{
	char B[200]; snprintf(B, sizeof B, "%s[[%.1f,%.1f,%.1f],[%.1f,%.1f,%.1f],%d,%.3f]", Bolts.empty() ? "" : ",", X, Y, Z, X2, Y2, Z2, Seed, W); Bolts += B;
}
static const char* Fires[] = { "#ff3a00", "#ff7a00", "#ffb000" };
static void Boom(float X, float Y, float U, float R, const char* C = "#ff6a10", const char* Smoke = "#5a4540")
{
	if (U < 0 || U >= 16) return;
	const float T = U / 16, W = 1 - (1 - T) * (1 - T);
	E("onde", X, Y, 4, R * .01f * (.25f + .8f * W), C, .8f);
	if (U < 6) E("boule", X, Y, 60, R * .011f * (.4f + .5f * T * 2.6f) * (1 - U / 7), "#ffd24a", 1.f);
	for (int q = 0; q < 14; ++q) { const float A = q * .449f; E("fumee", X + std::cos(A) * R * W * .9f, Y + std::sin(A) * R * W * .9f, 35 + 60 * W, .8f * (1 - T), Smoke, .1f); E("boule", X + std::cos(A + .2f) * R * 1.2f * W, Y + std::sin(A + .2f) * R * 1.2f * W, 60 + 300 * W - 330 * W * W, .24f * (1 - T), C, .8f); }
}
static void Flames(float X, float Y, float R, int N, float K, int f, int Seed = 0)
{
	for (int q = 0; q < N; ++q) { const float A = q * 2.4f + Seed, D = R * std::sqrt((q + .5f) / N); E(q % 3 ? "flamme_sol" : "flamme_1", X + D * std::cos(A), Y + D * std::sin(A), 4, K * (.75f + .22f * std::sin(f * .8f + q * 2)), Fires[(q + Seed) % 3], .8f, q * 50.f); }
}
static void Burn(const FFoe& B, int f, float K = 1) { for (int q = 0; q < 4; ++q) E("flamme_1", B.X + 34 * std::cos(q * 1.57f + .4f), B.Y + 34 * std::sin(q * 1.57f + .4f), B.Z + 10 + 26 * (q % 2), K * (.95f + .2f * std::sin(f * .9f + q * 2)), Fires[q % 3], .8f, q * 90.f); }
static void Spark(const FFoe& B, float K, int f) { if (K > 0) for (int q = 0; q < 5; ++q) { const float A = q * 1.257f + f * .4f; E("eclat", B.X + 62 * std::cos(A), B.Y + 62 * std::sin(A), B.Z + 70 + 40 * std::sin(q * 2.f + f), .5f * K, "#ffd52a", 1.f, 0, 1.2f); } }
static void Stars(const FFoe& B, int f) { for (int q = 0; q < 3; ++q) { const float A = q * 2.094f + f * .16f; E("etoile", B.X + 46 * std::cos(A), B.Y + 46 * std::sin(A), 178, .22f, "#ffd52a", .7f, A * 57); } }
/** De la vie : des croix vertes montent. */
static void Heal(float X, float Y, float U) { if (U < 0 || U > 26) return; for (int q = 0; q < 5; ++q) { const float V = Unit(U / 26 - q * .05f); E("croix", X + 60 * std::cos(q * 1.257f), Y + 60 * std::sin(q * 1.257f), 60 + 170 * V, .58f * std::sin(V * PI), "#12d83a", .6f, 80); } }
static void Cloud(float X, float Y, float R, float K, int f)
{
	for (int q = 0; q < 8; ++q) { const float A = q * .898f + f * .03f, D = q ? R : 0; E("nuage_orage", X + std::cos(A) * D * K, Y + std::sin(A) * D * K, 420 + 16 * std::sin(q * 2 + f * .12f), (q ? 1.25f : 2.f) * K, q % 2 ? "#56689c" : "#6f82b8", .2f, A * 57); }
}
static void Rain(float X, float Y, float R, int f) { for (int q = 0; q < 34; ++q) { const float V = f * .09f + Rnd(q), U = V - std::floor(V), A = q * 2.4f, D = R * std::sqrt(q / 34.f); E("goutte", X + D * std::cos(A), Y + D * std::sin(A), 380 * (1 - U), .17f, "#2a8cf0", .5f); } }
/** Des lames qui tournent autour de lui. U : images depuis le départ. */
static void Whirl(float X, float Y, float U, float R, int f)
{
	if (U < 0 || U > 15) return;
	const float K = std::sin(Unit((U + 2) / 17) * PI);
	for (int q = 0; q < 3; ++q) E("croissant", X, Y, 45 + 32 * q, R * .01f * (.6f + .45f * K), q % 2 ? "#fff1dc" : "#ff5a48", .7f, U * 47 + q * 120 + f);
	for (int q = 0; q < 8; ++q) { const float A = q * .785f + U * .3f; E("fumee", X + R * .9f * std::cos(A), Y + R * .9f * std::sin(A), 18, .35f * K, "#e8c8a0", .1f); }
}
static void Dust(float X, float Y, int f, float K) { for (int q = 1; q < 7; ++q) E("fumee", X - q * 34, Y + (q % 2 ? 16 : -16), 16 + 4 * q, K * .42f * (1 - q / 8.f), "#e8c8a0", .1f, f * 9.f); }
static void Bone(float X, float Y, float U)
{
	if (U < 0 || U >= 16) return;
	const float W = 1 - (1 - U / 16) * (1 - U / 16); E("onde", X, Y, 4, .5f + 2.4f * W, "#30e080", .6f);
	for (int q = 0; q < 14; ++q) { const float A = q * .449f; E("pointe", X + std::cos(A) * 270 * W, Y + std::sin(A) * 270 * W, 60 + 260 * W - 300 * W * W, .7f * (1 - U / 18), "#f4ecd8", .4f, A * 57 + U * 30); }
}
static void Rise(float X, float Y, float U) { if (U < -14 || U > 12) return; const float K = std::sin(Unit((U + 14) / 26) * PI); E("mare", X, Y, 3, .7f * K, "#12c85a", .5f); for (int q = 0; q < 6; ++q) E("miette", X + 50 * std::cos(q * 1.05f), Y + 50 * std::sin(q * 1.05f), 10 + 70 * K * Rnd(q + X), .35f * K, "#7a5236", .1f); }
struct FCam { float El = .62f, Dist = 14.f, Z = 1.6f, Up = .7f; };
static void Walk(FFoe& W, float Tx, float Ty, float Step, float Stop = 80)
{
	const float Dx = Tx - W.X, Dy = Ty - W.Y, D = std::hypot(Dx, Dy); W.In.Speed = 0;
	if (D < Stop) return;
	W.X += Dx / D * Step; W.Y += Dy / D * Step; W.Yaw = std::atan2(Dy, Dx) * 180 / PI; W.In.Speed = Step * 30;
}

/** Les morts : quatre gobelins tombés, puis Num serviteurs qui se lèvent et vont se battre. */
struct FDead { std::vector<FFoe> Fallen, Up; };
static FDead Raise(int Num, const char* Model, M::EKind Kind, bool bFallen = true)
{
	FDead D;
	if (bFallen) for (int i = 0; i < 4; ++i) { FFoe G(i, -40 + 95 * (i % 2), -210 + 140 * i, 180, "gobelin", M::EKind::Gobelin); G.bFlat = true; G.V = .16f; G.K = 1.35f; D.Fallen.push_back(G); }
	for (int i = 0; i < Num; ++i) { D.Up.emplace_back(i + 11, i < 4 ? -40 + 95 * (i % 2) : -130 + 40 * (i % 2), i < 4 ? -210 + 140 * i : i == 4 ? -120 : 120, 0, Model, Kind); D.Up.back().K = D.Up.back().V = 0; }
	return D;
}

static void Scene(int s, bool bFirst)
{
	const bool bMage = s <= 17 && s != 14, bWar = s >= 18 && s <= 23;
	const H::EHero Who = bMage ? H::Mage : s == 14 ? H::Archer : bWar ? H::Guerrier : s == 26 ? H::Musicien : H::Necromancien;
	const char* Name = bMage ? "mage" : s == 14 ? "archer" : bWar ? "guerrier" : s == 26 ? "musicien" : "necromancien";
	H::FAnimator A; A.Reset(Who); H::FInput In; In.MaxSpeed = 590; for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
	std::vector<FFoe> F, Up; FDead Dead; FCam Cam; float Hx = -290, Hy = 0, Yaw = 0;
	const auto Ring = [&](int N, float X, float Y, float R, float Face = 180) { for (int i = 0; i < N; ++i) F.emplace_back(i, X + R * std::cos(i * 2 * PI / N + .3f), Y + R * std::sin(i * 2 * PI / N + .3f), Face); };
	const auto Spots = [&](std::initializer_list<std::pair<float, float>> P) { int i = 0; for (const auto& Q : P) F.emplace_back(i++, Q.first, Q.second, 180); };
	const auto Face = [&](float X, float Y) { for (FFoe& B : F) B.Yaw = std::atan2(Y - B.Y, X - B.X) * 180 / PI; };
	switch (s)
	{
	case 8: Ring(5, 330, 0, 190); Cam = { .5f, 17.5f, 1.7f, 1.5f }; break;
	case 9: Spots({ { 130, -120 }, { 330, -230 }, { 560, -170 }, { 170, 130 }, { 400, 210 }, { 620, 110 } }); Cam.Z = 2; break;
	case 10: Ring(5, 330, 0, 180); Cam = { .52f, 17, 1.7f, 1.3f }; break;
	case 11: Ring(4, 340, 0, 130); break;
	case 12: Spots({ { 230, -110 }, { 330, 20 }, { 200, 110 }, { 520, -140 }, { 620, 10 }, { 520, 150 } }); Cam.Z = 2; break;
	case 13: Spots({ { 60, 0 }, { 210, -120 }, { 220, 110 }, { 390, -170 }, { 400, 0 }, { 390, 170 } }); break;
	case 14: Ring(5, 330, 0, 130); break;
	case 15: Spots({ { 260, 0 }, { 60, -230 }, { 330, -270 }, { 560, -80 }, { 470, 210 }, { 130, 240 } }); break;
	case 16: Spots({ { 250, -60 }, { 300, 80 }, { 720, -120 }, { 760, 20 }, { 720, 150 } }); break;
	case 17: Ring(4, 320, 0, 120); break;
	case 18: Hx = -420; Spots({ { -60, 10 }, { 110, -40 }, { 280, 30 }, { 430, -15 } }); Cam = { .6f, 14.5f, 1, .7f }; break;
	case 19: Hx = -520; Spots({ { -330, 30 }, { -110, -30 }, { 130, 30 }, { 390, -30 }, { 680, 30 } }); Cam = { .58f, 16, 1.2f, .7f }; break;
	case 20: Hx = 120; Ring(7, 120, 0, 200); Face(Hx, Hy); Cam.Z = 1.2f; Cam.Dist = 13; break;
	case 21: Hx = -420; Spots({ { 160, 0 }, { 190, -190 }, { 200, 190 }, { 350, -120 }, { 360, 120 }, { 40, -170 }, { 50, 180 } }); break;
	case 22: Hx = -330; Spots({ { -210, -140 }, { -200, 140 }, { 40, -150 }, { 60, 140 }, { 310, -140 }, { 330, 150 }, { 420, 0 } }); Cam.Z = .9f; break;
	case 23: Hx = 100; Spots({ { 235, 20 }, { 150, -150 }, { -40, -120 } }); Face(Hx, Hy); Cam = { .5f, 10.5f, 1.f, .8f }; break;
	case 24: Dead = Raise(4, "zombie_gobelin", M::EKind::Gobelin); Spots({ { 420, -170 }, { 450, 0 }, { 420, 170 } }); break;
	case 25: Dead = Raise(6, "zombie_gobelin", M::EKind::Gobelin, false); F.emplace_back(4, 440, 0, 180, "ogre", M::EKind::Ogre); Cam.Dist = 14.5f; break;
	case 26: Spots({ { 60, -190 }, { 330, -230 }, { 560, -60 }, { 500, 190 } }); for (int i = 0; i < 3; ++i) { Up.emplace_back(i + 4, i ? 330 : 150, i == 1 ? -70 : i == 2 ? 110 : 20, 0, i % 2 ? "danseuse_morte" : "danseur_mort", M::EKind::Danseur); Up.back().K = Up.back().V = 0; } break;
	case 27: Dead = Raise(6, "zombie_gobelin", M::EKind::Gobelin); Spots({ { 440, -200 }, { 470, -70 }, { 470, 70 }, { 440, 200 } }); break;
	case 28: Dead = Raise(5, "zombie_squelette", M::EKind::Squelette); Spots({ { 560, -160 }, { 600, 0 }, { 560, 160 } }); Cam.Z = 1.8f; break;
	default: Up.reserve(3); for (int i = 0; i < 3; ++i) Up.emplace_back(i + 3, 120 + 20 * (i % 2), -190 + 190 * i, 0, "zombie_gobelin", M::EKind::Gobelin); Spots({ { 260, -240 }, { 290, -130 }, { 270, 20 }, { 420, 90 }, { 290, 150 }, { 280, 260 } }); break;
	}
	if (Dead.Up.size()) Up = Dead.Up;
	std::vector<bool> Lit(F.size(), false);
	const auto Hit = [&](size_t i, float P = 1) { F[i].A.Hurt(P); };
	for (int f = 0; f < Len; ++f)
	{
		Fx.clear(); Bolts.clear(); In.VelForward = 0; const float Tx = Hx + 60, Ty = Hy + 35, Tz = 165;
		switch (s)
		{
		case 8:
			if (f == 6) A.Play("orage", .45f);
			if (f > 14) { Cloud(330, 0, 215, Pop((f - 14) / 18.f), f); if (f > 28) { Rain(330, 0, 270, f); E("mare", 330, 0, 1, 2.6f * Unit((f - 28) / 40.f), "#1478d8"); } }
			for (int i = 0; i < 5; ++i) { const int U = f - (44 + 13 * i); if (U == 0) F[i].Fling(330, 0, 950); if (U >= -1 && U < 9) { const float Gx = 330 + 190 * std::cos(i * 1.2566f + .3f), Gy = 190 * std::sin(i * 1.2566f + .3f); L(330 + (Gx - 330) * .5f, Gy * .6f, 390, Gx, Gy, 0, i * 13 + (f >> 1) * 5, .11f * (1 - U / 11.f)); E("onde", Gx, Gy, 4, .5f + .17f * U, "#ffd52a", .8f); } }
			break;
		case 9:
			if (f == 10 || f == 66) A.Play("chaine", .3f);
			for (int q : { 20, 76 }) for (int b = 0; b < 2; ++b) for (int k = 0; k < 3; ++k)
			{
				// le premier éclair, puis le deuxième qui part ailleurs
				const int U = f - q - b * 9 - 3 * k; FFoe& T = F[b * 3 + k]; if (U == 0) { T.A.Hurt(.9f); T.Shock = 22; }
				if (U >= 0 && U < 14) { const FFoe* P = k ? &F[b * 3 + k - 1] : nullptr; L(P ? P->X : Tx, P ? P->Y : Ty, P ? 80 : Tz, T.X, T.Y, 80, (b * 3 + k) * 17 + (f >> 1) * 5, .055f * (1 - U / 18.f)); }
				if (U >= 0 && U < 20) Spark(T, 1 - U / 20.f, f);
			}
			break;
		case 10:
		{
			if (f == 4) A.Play("orage", .45f);
			const float Go = 1 - Unit((f - 64) / 12.f);
			if (f > 12 && Go > 0) { Cloud(330, 0, 190, Pop((f - 12) / 16.f) * Go, f); if (f > 24) Rain(330, 0, 250, f); }
			E("mare", 330, 0, 1, 3.5f * Unit((f - 26) / 40.f), "#1478d8"); if (f > 30) E("onde_fine", 330, 0, 14, .6f + 2.6f * ((f % 24) / 24.f), "#7cc4ff", .4f);
			if (f == 78) A.Play("chaine", .3f);
			const int U = f - 88; if (U >= 0 && U < 24) for (int i = 0; i < 5; ++i) { if (!U) { F[i].A.Hurt(1); F[i].Shock = 30; } if (!i) L(Tx, Ty, Tz, F[0].X, F[0].Y, 80, f >> 1, .07f * (1 - U / 28.f)); const FFoe& N = F[(i + 1) % 5]; L(F[i].X, F[i].Y, 20, N.X, N.Y, 20, i * 31 + (f >> 1) * 7, .05f * (1 - U / 28.f)); Spark(F[i], 1 - U / 24.f, f); }
			break;
		}
		case 11:
		{
			E("mare", 340, 0, 1, 2.3f, "#1478d8");
			if (f == 6) A.Play("chaine", .3f);
			int U = f - 16; if (U >= 0 && U < 18) for (int i = 0; i < 4; ++i) { if (!U) { F[i].A.Hurt(1); F[i].Shock = 24; } if (!i) L(Tx, Ty, Tz, F[0].X, F[0].Y, 80, f >> 1, .07f * (1 - U / 22.f)); const FFoe& N = F[(i + 1) % 4]; L(F[i].X, F[i].Y, 60, N.X, N.Y, 60, i * 31 + (f >> 1) * 7, .05f * (1 - U / 22.f)); Spark(F[i], 1 - U / 18.f, f); }
			// tout de suite prêt : un anneau d'or monte sur lui
			U = f - 34; if (U >= 0 && U < 24) for (int q = 0; q < 3; ++q) { const float V = Unit(U / 24.f - q * .12f); E("anneau", Hx, Hy, 10 + 190 * V, .62f * std::sin(V * PI), "#ffc940", 1.f); }
			if (f == 52) A.Play("boule_feu", .35f);
			U = f - 63; if (U >= 0 && U < 12) { const float V = U / 12.f; E("boule_feu", Tx + (340 - Tx) * V, Ty * (1 - V), Tz - 90 * V, .8f, "#ff7a10", .9f, 0); }
			Boom(340, 0, f - 75, 270); if (f == 75) for (FFoe& B : F) B.Fling(330, 0, 1000);
			break;
		}
		case 12:
			for (int w = 0; w < 2; ++w)
			{
				const int Q = w * 54; const float Gx = w ? 550 : 250;
				if (f == 6 + Q) A.Play("boule_feu", .42f);
				const int U = f - 19 - Q; if (U >= 0 && U < 13) { const float V = U / 13.f; for (int q = 0; q < 5; ++q) if (V - q * .05f > 0) E(q ? "boule" : "boule_feu", Tx + (Gx - Tx) * (V - q * .05f), Ty * (1 - V), Tz - 90 * V, q ? .5f - .08f * q : .9f, Fires[q % 3], .9f, 0); }
				Boom(Gx, 0, f - 32 - Q, 330); if (f == 32 + Q) for (int i = 0; i < 3; ++i) F[w * 3 + i].Fling(Gx - 20, 0, 1000);
				const float K = Unit((f - 32 - Q) / 4.f) * Unit((60 + Q - f) / 12.f); if (K > 0) Flames(Gx, 0, 130, 9, K, f, w);
			}
			break;
		case 13:
		{
			// chacun allume les suivants en tombant
			const int On[] = { 6, 42, 42, 80, 80, 80 }, Off[] = { 34, 70, 72, 104, 107, 110 }, From[] = { 0, 0, 0, 1, 1, 2 };
			if (f == 0) A.Play("fier");
			for (int i = 0; i < 6; ++i)
			{
				FFoe& B = F[i]; B.In.bBurning = f >= On[i] && f < Off[i];
				if (f == Off[i]) { B.Fling(B.X - 1, B.Y, 420); B.Vx *= .1f; B.Vy = 0; } if (f == On[i]) B.A.Hurt(.5f);
				if (f >= On[i] && f < Off[i] + 14) Burn(B, f, Unit((f - On[i]) / 5.f) * Unit((Off[i] + 14 - f) / 10.f));
				Boom(B.X, B.Y, f - Off[i], 110);
				const FFoe& P = F[From[i]]; const int T = i ? On[i] - 8 : 0, U = f - T;
				if (i && U >= 0 && U < 14) for (int q = 0; q < 7; ++q) { const float V = q / 6.f; if (V * 8 <= U) E("flamme_sol", P.X + (B.X - P.X) * V, P.Y + (B.Y - P.Y) * V + 12 * std::sin(q * 2.f), 3, .55f * Unit((14 - U + 6 * V) / 7.f), Fires[q % 3], .9f); }
			}
			break;
		}
		case 14:
		{
			for (int w = 0; w < 2; ++w)
			{
				const int T = w ? 66 : 10; if (f == T) A.Play(w ? "tir" : "huile", .3f);
				const int U = f - T - 10; if (U >= 0 && U < 7) { const float V = U / 7.f; E("fleche", Tx + (320 - Tx) * V, Ty * (1 - V), 120 - 100 * V, .8f, w ? "#ff7a10" : "#4a3560", w ? .8f : .2f, 0); if (w) E("flamme_1", Tx + (320 - Tx) * V, Ty * (1 - V), 125 - 100 * V, .5f, "#ff9a10", 1.f); }
			}
			const float K = Pop((f - 27) / 12.f); if (f >= 27) { E("mare", 320, 0, 1, 2.3f * K, f > 86 ? "#5a1e08" : "#231430", .05f); if (f < 40) for (int q = 0; q < 10; ++q) { const float V = (f - 27) / 13.f, A2 = q * .63f; E("boule", 320 + 200 * V * std::cos(A2), 200 * V * std::sin(A2), 20 + 220 * V - 240 * V * V, .2f, "#231430", .05f); } }
			for (int i = 0; i < 5; ++i) { if (f == 28) F[i].A.Hurt(.3f); F[i].In.bBurning = f > 84 && f < 104; if (f > 84) { if (f < 114) Burn(F[i], f, Unit((114 - f) / 10.f)); } if (f == 104 + i) { F[i].Fling(320, 0, 380); F[i].Vx *= .2f; F[i].Vy *= .2f; } }
			Boom(320, 0, f - 83, 300); if (f >= 83) Flames(320, 0, 225, 20, Pop((f - 83) / 8.f) * .95f, f);
			break;
		}
		case 15:
		{
			if (f == 8) A.Play("boule_feu", .42f);
			const int U = f - 21; if (U >= 0 && U < 13) { const float V = U / 13.f; E("boule_feu", Tx + (260 - Tx) * V, Ty * (1 - V), Tz - 90 * V, .95f, "#ff7a10", .9f, 0); }
			Boom(260, 0, f - 34, 240); if (f == 34) F[0].Fling(240, 0, 1050);
			for (int i = 1; i < 6; ++i)
			{
				const int W = f - 36, T = 16; FFoe& B = F[i]; const float Ang = std::atan2(B.Y, B.X - 260) * 180 / PI;
				if (W >= 0 && W < T) for (int q = 0; q < 4; ++q) { const float V = W / float(T) - q * .06f; if (V > 0) E(q ? "boule" : "boule_feu", 260 + (B.X - 260) * V, B.Y * V, 70 + 330 * V * (1 - V), q ? .3f - .05f * q : .5f, Fires[q % 3], .9f, Ang); }
				Boom(B.X, B.Y, f - 52, 120); if (f == 52) B.A.Hurt(1);
				B.In.bBurning = f >= 52 && f < 84; if (f >= 52 && f < 96) Burn(B, f, Unit((96 - f) / 10.f)); if (f == 82 + 2 * i) { B.Fling(260, 0, 420); B.Vx *= .2f; B.Vy *= .2f; }
			}
			break;
		}
		case 16:
		{
			if (f == 6) A.Play("boule_feu", .42f);
			const int U = f - 19; if (U >= 0 && U < 13) { const float V = U / 13.f; E("boule_feu", Tx + (270 - Tx) * V, Ty * (1 - V), Tz - 90 * V, .95f, "#ff7a10", .9f, 0); }
			Boom(270, 0, f - 32, 270); if (f == 32) for (int i = 0; i < 2; ++i) F[i].Fling(240, 0, 1000);
			if (f >= 32) { E("mare", 270, 0, 1, 2.2f * Pop((f - 32) / 8.f), "#c23a08", .5f); Flames(270, 0, 215, 22, Pop((f - 34) / 9.f), f); }
			for (int i = 2; i < 5; ++i) { FFoe& B = F[i]; const int D = 88 + 5 * i; if (f > 40 && f < D) Walk(B, -100, B.Y * .4f, 8); else B.In.Speed = 0; if (B.X < 480 && !Lit[i]) { Lit[i] = true; B.A.Hurt(.5f); } B.In.bBurning = Lit[i] && f < D; if (Lit[i] && f < D + 12) Burn(B, f, Unit((D + 12 - f) / 10.f)); if (f == D) { B.Fling(B.X - 1, B.Y, 380); B.Vx = 20; } }
			break;
		}
		case 17:
		{
			In.Health = f < 60 ? .2f : 1.f;
			E("mare", 320, 0, 1, 2.1f, f > 26 ? "#5a1e08" : "#231430", .05f);
			if (f == 4) A.Play("boule_feu", .35f);
			const int U = f - 15; if (U >= 0 && U < 11) { const float V = U / 11.f; E("boule_feu", Tx + (320 - Tx) * V, Ty * (1 - V), Tz - 100 * V, .8f, "#ff7a10", .9f, 0); }
			Boom(320, 0, f - 26, 300); if (f == 27) for (FFoe& B : F) B.Fling(320, 0, 1000);
			if (f >= 26) Flames(320, 0, 200, 18, Pop((f - 26) / 8.f) * Unit((112 - f) / 24.f), f);
			// la vie sort du feu et court jusqu'à lui
			for (int q = 0; q < 12; ++q) { const float V = Unit((f - 38 - q * 3) / 20.f); if (V > 0 && V < 1) E(q % 2 ? "croix" : "boule", 320 + (Hx - 320) * V, 90 * std::sin(q * 2.f) * (1 - V), 50 + 190 * V * (1 - V) + 60 * V, q % 2 ? .52f : .2f, "#12d83a", .6f, 80); }
			Heal(Hx, Hy, f - 60); Heal(Hx, Hy, f - 78); if (f == 82) A.Play("victoire");
			break;
		}
		case 18:
			if (f == 10) A.Play("charge", .25f);
			if (f >= 18 && f < 48) { Hx += 32; In.VelForward = 900; Dust(Hx - 30, Hy, f, 1); E("sillage", Hx - 60, Hy, 80, 1.3f, "#f6dcae", .3f, 0); }
			for (size_t i = 0; i < F.size(); ++i) { FFoe& B = F[i]; if (!Lit[i] && Hx > B.X - 70 && f >= 18) { Lit[i] = true; B.A.Hurt(1); B.Y += 0; } if (Lit[i]) { const float Side = i % 2 ? -115 : 115; B.Y += (Side - B.Y) * .22f; B.In.bStunned = true; Stars(B, f); } }
			for (int i = 0; i < 4; ++i) { const float T = 18 + (F[i].X - 70 + 420) / 32; if (f >= T && f < T + 8) E("impact", F[i].X, 0, 90, .8f * (1 - (f - T) / 9), "#ffe08a", .8f, i * 60.f); }
			if (f > 50 && f < 58) { Yaw = 180 * Unit((f - 50) / 7.f); } if (f == 72) A.Play("fier");
			break;
		case 19:
		{
			int Got = 0; for (size_t i = 0; i < F.size(); ++i) Got += Lit[i];
			// chaque ennemi touché le fait courir plus vite
			const float Go = f < 6 ? 0 : 5.5f + 3.6f * Got; if (Hx < 860) { Hx += Go; In.VelForward = Go * 30; In.MaxSpeed = std::max(590.f, Go * 30); }
			for (size_t i = 0; i < F.size(); ++i) if (!Lit[i] && Hx > F[i].X - 125) { Lit[i] = true; A.Play("taille", .06f); F[i].Fling(Hx - 50, F[i].Y > 0 ? -30 : 30, 800); E("croissant", Hx + 20, Hy, 90, .9f, "#fff1dc", .7f, 0); E("impact", F[i].X, F[i].Y, 90, .9f, "#ffe08a", .8f); }
			if (Got && Hx < 860) { for (int q = 0; q < Got; ++q) E("sillage", Hx - 50 - 18 * q, Hy + (q % 2 ? 1 : -1) * 13 * q, 50 + 26 * q, .7f + .14f * Got, q % 2 ? "#ffd27a" : "#ff6a4a", .6f, 0); Dust(Hx, Hy, f, .5f + .2f * Got); }
			break;
		}
		case 20:
			for (int w = 0; w < 2; ++w) { const int T = 18 + 50 * w; if (f == T - 8) A.Play("tourbillon", .28f); Whirl(Hx, Hy, f - T, 235, f); if (f == T + 3) for (FFoe& B : F) { if (w) B.Fling(Hx, Hy, 780); else B.A.Hurt(1); } }
			if (f > 21 && f < 71) for (size_t i = 0; i < F.size(); ++i) for (int q = 0; q < 2; ++q) { const float V = f * .05f + q * .5f + i * .13f, U = V - std::floor(V); E("goutte", F[i].X + 22 * std::cos(q * 3.f + i), F[i].Y + 22 * std::sin(q * 3.f + i), 100 * (1 - U), .15f, "#d81e28", .3f); }
			break;
		case 21:
		{
			if (f == 10) A.Play("charge", .25f);
			if (f >= 18 && f < 38) { Hx += 28; In.VelForward = 840; Dust(Hx - 30, Hy, f, 1); E("sillage", Hx - 60, Hy, 80, 1.3f, "#f6dcae", .3f, 0); }
			const int U = f - 38; if (!U) for (FFoe& B : F) B.Fling(Hx - 10, 0, 1000);
			if (U >= 0 && U < 22) for (int q = 0; q < 3; ++q) { const float V = Unit((U - q * 4) / 14.f), W = 1 - (1 - V) * (1 - V); if (V > 0 && V < 1) E("onde", Hx, Hy, 5 + q, .6f + 3.6f * W, q % 2 ? "#fff1dc" : "#ff8a4a", .7f); }
			if (U >= 0 && U < 18) { const float W = 1 - (1 - U / 18.f) * (1 - U / 18.f); for (int q = 0; q < 16; ++q) { const float A2 = q * .393f; E("fumee", Hx + std::cos(A2) * (60 + 330 * W), std::sin(A2) * (60 + 330 * W), 30 + 50 * W, .8f * (1 - U / 18.f), "#e8c8a0", .1f); E("miette", Hx + std::cos(A2 + .2f) * 360 * W, std::sin(A2 + .2f) * 360 * W, 280 * W - 280 * W * W, .5f, "#9a6238", .1f); } }
			if (f == 74) A.Play("fier");
			break;
		}
		case 22:
			for (int w = 0; w < 3; ++w) { const int T = 20 + 26 * w; if (f == T - 6) A.Play("tourbillon", .2f); Whirl(Hx, Hy, f - T, 225, f); if (f >= T && f < T + 9) for (size_t i = 0; i < F.size(); ++i) if (!Lit[i] && std::hypot(F[i].X - Hx, F[i].Y - Hy) < 235) { Lit[i] = true; F[i].Fling(Hx, Hy, 760); } }
			if (f > 14 && f < 88) { Hx += 7.6f; In.VelForward = 230; }
			break;
		case 23:
			In.Health = f < 46 ? .12f : f < 68 ? .35f : f < 90 ? .6f : .85f;
			if (f == 6) F[0].A.Play(M::EAct::Attaque, .3f); if (f == 15) A.Play("recul");
			if (f < 46) E("anneau", Hx, Hy, 8, .75f + .12f * std::sin(f * .5f), "#ff2a2a", .9f);
			for (int k = 0; k < 3; ++k) { const int T = 34 + 24 * k; if (f == T - 6) { A.Play("taille", .2f); } if (f >= T && f < T + 7) E("croissant", Hx, Hy, 90, 1.25f, "#fff1dc", .7f, (k == 1 ? -70 : k == 2 ? -140 : 0) + (f - T) * 9.f - 25); if (f == T) { const int W = k == 0 ? 0 : k; F[W].Fling(Hx, Hy, 760); } Heal(Hx, Hy, f - T - 4); if (f > T && k < 2) Yaw += ((k ? -140.f : -70.f) - Yaw) * .2f; }
			if (f == 104) A.Play("fier");
			break;
		case 24: case 27: case 28:
		{
			if (f == 8) A.Play("relever", .45f);
			for (size_t i = 0; i < Up.size(); ++i)
			{
				FFoe& W = Up[i]; const int T = 26 + 3 * int(i); W.K = W.V = Pop((f - T) / 10.f) * (s == 28 ? .85f : 1.f); if (f < T) W.K = W.V = 0; Rise(W.X, W.Y, f < T + 12 ? f - T : 99);
				if (s == 28)
				{
					// ils restent loin et tirent chacun leur tour
					if (f == 50 + 4 * int(i) || f == 84 + 4 * int(i)) W.A.Play(M::EAct::Attaque, .3f);
					for (int q : { 60, 94 }) { const int U = f - q - 4 * int(i); FFoe& B = F[i % 3]; const float V = U / 8.f, Ang = std::atan2(B.Y - W.Y, B.X - W.X) * 180 / PI; if (U >= 0 && U < 8) E("fleche", W.X + (B.X - W.X) * V, W.Y + (B.Y - W.Y) * V, 95 + 60 * V * (1 - V), .8f, "#9dffb8", .6f, Ang); if (U == 8 && !B.bFlat) { if (q == 94 && i < 3) { B.Fling(W.X, W.Y, 500); B.Vx *= .5f; B.Vy *= .5f; } else B.A.Hurt(.7f); } }
				}
				else if (f > T + 14)
				{
					FFoe& B = F[i % F.size()]; const int At = 74 + 3 * int(i);
					Walk(W, B.X - 70, B.Y + (i >= F.size() ? 70.f : 0.f), 9, 20); if (f == At) W.A.Play(M::EAct::Attaque, .25f); if (f == At + 9 && i < F.size()) { B.Fling(W.X, W.Y, 720); }
				}
			}
			for (size_t i = 0; i < Dead.Fallen.size(); ++i) Dead.Fallen[i].K = f < 26 + 3 * int(i) ? 1.35f : 0;
			break;
		}
		case 25:
		{
			int N = 0;
			for (size_t i = 0; i < Up.size(); ++i)
			{
				FFoe& W = Up[i]; const int T = 8 + 9 * int(i); if (f < T) W.K = W.V = 0; else { ++N; W.K = W.V = Pop((f - T) / 10.f); } Rise(W.X, W.Y, f < T + 12 ? f - T : 99);
				if (f > 66) { const float A2 = PI * (.55f + .18f * i); Walk(W, 440 + 135 * std::cos(A2), 135 * std::sin(A2), 13, 22); if (std::hypot(W.X - 440, W.Y) < 165) W.Yaw = std::atan2(-W.Y, 440 - W.X) * 180 / PI; if (f == 88) W.A.Play(M::EAct::Attaque, .25f); }
			}
			// plus ils sont, plus ils brillent
			for (int i = 0; i < N; ++i) { FFoe& W = Up[i]; E("anneau", W.X, W.Y, 8, .3f + .05f * N + .03f * std::sin(f * .4f + i), "#12d86a", .12f * N); if (N > 3) for (int q = 0; q < 2; ++q) { const float V = f * .05f + q * .5f + i * .2f, U = V - std::floor(V); E("flamme_1", W.X + 25 * std::cos(q * 3.f + i), W.Y + 25 * std::sin(q * 3.f + i), 20 + 80 * U, .4f * (1 - U), "#20e870", .7f); } }
			const int U = f - 97; if (!U) { F[0].Fling(300, 0, 900); } Bone(440, 0, U);
			break;
		}
		case 26:
			if (f == 6) A.Play("danse_macabre", .4f);
			for (size_t i = 0; i < Up.size(); ++i) { FFoe& W = Up[i]; const int T = 22 + 4 * int(i); if (f < T) W.K = W.V = 0; else W.K = W.V = 1.25f * Pop((f - T) / 10.f); Rise(W.X, W.Y, f - T); W.In.bDancing = f < 74; W.Yaw = f < 74 ? f * 9.f + 120 * i : W.Yaw; if (f > 74) { FFoe& B = F[i + 1]; Walk(W, B.X, B.Y, 9, 85); if (f == 80 + 4 * int(i)) W.A.Play(M::EAct::Attaque, .25f); if (f == 90 + 4 * int(i)) B.Fling(W.X, W.Y, 720); } }
			for (size_t i = 0; i < F.size(); ++i) { F[i].In.bDancing = f > 26 && f < 76; if (F[i].In.bDancing) F[i].Yaw = 180 + 60 * std::sin(f * .25f + i); }
			if (f > 14 && f < 84) for (int q = 0; q < 9; ++q) { const float V = f * .022f + q / 9.f, U = V - std::floor(V), A2 = q * 2.4f + f * .03f; E("note", 220 + 300 * U * std::cos(A2), 300 * U * std::sin(A2), 60 + 190 * U, .75f * std::sin(U * PI), q % 2 ? "#12d86a" : "#ffd23a", .5f, 80); }
			break;
		default:
			for (int k = 0; k < 3; ++k)
			{
				// un serviteur tombe, ses os partent sur les ennemis autour
				FFoe& W = Up[k == 0 ? 0 : k == 1 ? 2 : 1]; const int T = 26 + 30 * k; const int Q = k == 0 ? 0 : k == 1 ? 2 : 1;
				if (f == T - 12) F[Q * 2].A.Play(M::EAct::Attaque, .3f); if (f == T - 14 || f == T - 26) W.A.Play(M::EAct::Attaque, .25f);
				if (f == T - 4) W.A.Hurt(1); if (f >= T - 4 && f < T) { W.K = 1 + .1f * (f - T + 4); W.V = W.K; } if (f >= T) W.K = 0;
				Bone(W.X, W.Y, f - T); if (f == T) for (int i = 0; i < 2; ++i) F[Q * 2 + i].Fling(W.X, W.Y, 900);
			}
			break;
		}
		printf("%s{\"s\":%d,\"i\":%d,\"cam\":[%.3f,%.2f,%.2f,%.2f],\"e\":[%s],\"l\":[%s],\"a\":[", bFirst && !f ? "" : ",", s, f, Cam.El, Cam.Dist, Cam.Z, Cam.Up, Fx.c_str(), Bolts.c_str());
		PutHero(Name, A.Update(1 / 30.f, In), Hx, Hy, 0, Yaw, 1);
		for (FFoe& B : F) B.Put();
		for (FFoe& B : Dead.Fallen) if (B.K > 0) B.Put();
		for (FFoe& B : Up) if (B.K > .02f) B.Put();
		printf("]}");
	}
}
