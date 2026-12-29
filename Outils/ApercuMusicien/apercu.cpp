// Le musicien en images, hors d'Unreal : vraies animations, scène écrite à la main.
//   g++ -O1 -std=c++17 -I../../Source/Arcanes apercu.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp ../../Source/Arcanes/ArcHeroPose.cpp -o apercu
//   ./apercu poses N > p.json   (N = 0 à 5, quatre poses chacune)   ./apercu film > f.json   ./apercu danseurs > d.json (3 images)   puis rendu.js
#include "ArcHeroPose.h"
#include "ArcMonsterAnimCore.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
namespace H = ArcHeroPose;
namespace M = ArcMAnim;
static const char* HeroFaces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };

static void Part(int i, float X, float Y, float Z, float A, float B, float C, float W, float Sx, float Sy, float Sz) { printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", X, Y, Z, A, B, C, W, Sx, Sy, Sz); }
static void PutHero(const char* Model, const H::FResult& R, float X, float Y, float Yaw)
{
	printf("{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"f\":\"visage_%s\",\"p\":[", Model, X, Y, Yaw, HeroFaces[R.Face]);
	for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = R.Parts[i]; Part(i, P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
	printf("]}");
}
struct FFoe
{
	M::FAnimator A; M::FInput In; float X, Y, Yaw; const char* Model;
	FFoe(int Seed, float Px, float Py, float W, const char* Name = "gobelin", M::EKind Kind = M::EKind::Gobelin, int Age = 40) : X(Px), Y(Py), Yaw(W), Model(Name) { A.Init(Kind, Seed); In.Dt = 1 / 30.f; for (int i = 0; i < Age; ++i) A.Update(In); }
	void Put()
	{
		In.Dt = 1 / 30.f; A.Update(In); const M::FPose& P = A.GetPose();
		printf(",{\"m\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"w\":%.1f,\"f\":\"%s\",\"p\":[", Model, X, Y, Yaw, M::FaceName(P.Face));
		for (int i = 0; i < M::NbPieces; ++i) { const M::FPieceDelta& D = P.Pieces[i]; Part(i, D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ); }
		printf("]}");
	}
};
static void Names() { printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"noms\":["); for (int i = 0; i < M::NbPieces; ++i) printf("%s\"%s\"", i ? "," : "", M::PieceName(M::EPiece(i))); printf("]}\n"); }

int main(int Argc, char** Argv)
{
	printf("{\"frames\":[");
	if (Argc > 2 && !strcmp(Argv[1], "poses"))
	{
		struct FShot { const char* Id; float T; int Variant; float Speed; };
		const FShot All[] = { { "", 0, 0, 0 }, { "", 0, 0, 590 }, { "accord", .11f, 0, 0 }, { "accord", .11f, 1, 0 },
			{ "notes", .11f, 0, 0 }, { "notes", .11f, 1, 0 }, { "danse", .22f, 0, 0 }, { "danse", .52f, 0, 0 },
			{ "pinata", .22f, 0, 0 }, { "grito", .22f, 0, 0 }, { "fiesta", .24f, 0, 0 }, { "fiesta", .62f, 0, 0 },
			{ "mode_attaque", .2f, 0, 0 }, { "victoire", .32f, 0, 0 }, { "victoire", .9f, 0, 0 }, { "mort", 2.f, 0, 0 },
			{ "attente", .5f, 0, 0 }, { "attente", 1.0f, 1, 0 }, { "roulade", .16f, 0, 0 }, { "relique", .2f, 0, 0 },
			{ "danse_macabre", .30f, 0, 0 }, { "danse_macabre", .44f, 0, 0 }, { "danse_macabre", .78f, 0, 0 }, { "danse_macabre", .92f, 0, 0 },
			{ "echo", .22f, 0, 0 }, { "echo", .35f, 0, 0 }, { "echo", .62f, 0, 0 }, { "echo", .72f, 0, 0 },
			{ "berceuse", .20f, 0, 0 }, { "berceuse", .46f, 0, 0 }, { "berceuse", 1.0f, 0, 0 }, { "berceuse", 1.2f, 0, 0 },
			{ "bolero", .31f, 0, 0 }, { "bolero", 2.57f, 0, 0 }, { "bolero", 3.18f, 0, 0 }, { "bolero", 3.31f, 0, 0 } };
		for (int k = 0; k < 4; ++k)
		{
			const FShot& S = All[atoi(Argv[2]) * 4 + k];
			H::FAnimator A; A.Reset(H::Musicien); H::FInput In; In.MaxSpeed = 590; In.VelForward = S.Speed;
			for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
			if (*S.Id) { for (int v = 0; v <= S.Variant; ++v) A.Play(S.Id); In.bDead = !strcmp(S.Id, "mort"); for (float T = 0; T < S.T; T += 1 / 120.f) A.Update(1 / 120.f, In); }
			printf("%s{\"a\":[", k ? "," : ""); PutHero("musicien", A.Update(0.f, In), 0, 0, 0); printf("]}");
		}
		Names(); return 0;
	}
	if (Argc > 1 && !strcmp(Argv[1], "sommeil")) // la Berceuse : ils dorment debout, tassés, la tête qui tombe
	{
		H::FAnimator A; A.Reset(H::Musicien); H::FInput In; In.MaxSpeed = 590;
		for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
		A.Play("berceuse", .45f); for (int i = 0; i < 15; ++i) A.Update(1 / 30.f, In);
		printf("{\"s\":9,\"t\":0,\"cam\":[0.8,2.75,12.5,2.6,0.5],\"a\":["); PutHero("musicien", A.Update(0.f, In), 0, 0, 0);
		struct { const char* Model; M::EKind Kind; float X, Y; bool bSleep; } All[] = { { "gobelin", M::EKind::Gobelin, 260, -170, true }, { "gobelin", M::EKind::Gobelin, 330, 10, true }, { "squelette", M::EKind::Squelette, 250, 180, true }, { "gobelin", M::EKind::Gobelin, 480, -120, true }, { "squelette", M::EKind::Squelette, 520, 120, false } };
		int i = 0; for (auto& E : All) { FFoe D(i, E.X, E.Y, 185, E.Model, E.Kind); D.In.bAsleep = E.bSleep; for (int j = 0; j < 40 + 9 * i; ++j) D.A.Update(D.In); D.Put(); ++i; }
		printf("]}"); Names(); return 0;
	}
	if (Argc > 1 && !strcmp(Argv[1], "danseurs")) // les serviteurs de la Danse macabre : de près, en pleine pirouette, puis face aux ennemis
	{
		const char* Pair[] = { "danseuse_morte", "danseur_mort" };
		H::FAnimator A; A.Reset(H::Musicien); H::FInput In; In.MaxSpeed = 590;
		for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
		for (int k = 0; k < 3; ++k)
		{
			printf("%s{\"s\":9,\"t\":0,\"cam\":%s,\"a\":[", k ? "," : "", k < 2 ? "[0.42,0,5.4,0,0.7]" : "[0.98,3.14159,17,2.6,0.6]");
			if (k == 2) { A.Play("danse_macabre", .4f); for (int i = 0; i < 18; ++i) A.Update(1 / 30.f, In); }
			PutHero("musicien", A.Update(0.f, In), k < 2 ? -900.f : 0.f, 0, 0);
			if (k < 2) for (int i = 0; i < 2; ++i) { FFoe D(i, 0, i ? -72 : 72, i ? 14 : -14, Pair[i], M::EKind::Danseur, k ? 90 : 39); D.Put(); }
			else
			{
				for (int i = 0; i < 3; ++i) { FFoe D(i, 170 + 90 * (i == 1), (i - 1) * 190, (i - 1) * 12, Pair[i % 2], M::EKind::Danseur, 32 + i); if (i == 1) { D.A.Play(M::EAct::Attaque, .4f); for (int j = 0; j < 13; ++j) D.A.Update(D.In); } D.Put(); }
				FFoe(5, 470, 40, 185).Put(); FFoe(6, 640, -240, 160, "squelette", M::EKind::Squelette).Put(); FFoe(7, 660, 260, 200, "squelette", M::EKind::Squelette).Put();
			}
			printf("]}");
		}
		Names(); return 0;
	}
	// film : une scène par sort, 3 s chacune. « s » = numéro de scène, « t » = temps depuis l'effet (négatif avant)
	const char* Ids[] = { "accord", "notes", "danse", "pinata", "grito", "fiesta" };
	const float Wind[] = { .15f, .15f, .3f, .32f, .36f, .45f };
	bool bFirst = true;
	for (int s = 0; s < 6; ++s)
	{
		H::FAnimator A, Ally; A.Reset(H::Musicien); Ally.Reset(s == 5 ? H::Guerrier : H::Archer);
		H::FInput In, In2; In.MaxSpeed = 590; In2.MaxSpeed = 620;
		for (int i = 0; i < 40; ++i) { A.Update(1 / 30.f, In); Ally.Update(1 / 30.f, In2); }
		std::vector<FFoe> Foes;
		if (s != 0 && s != 5) for (int i = 0; i < 4; ++i) { const float W = s == 2 ? .8f + i * 1.57f : -.62f + i * .28f, D = s == 2 ? 240.f : 430.f + 60.f * (i % 2); Foes.emplace_back(i + 3, D * std::cos(W), D * std::sin(W), W * 57.3f + 180); }
		const bool bBase = s < 2;
		for (int f = 0; f < 90; ++f)
		{
			const float T = f / 30.f, Beat = bBase ? .6f : 9.f; const float Local = std::fmod(T + .001f, Beat);
			if (s == 1 && f == 0) A.Play("mode_attaque");
			else if (bBase ? (Local < 1 / 30.f) : f == 9) A.Play(Ids[s], Wind[s]);
			const float Fx = T - .3f - Wind[s];
			// l'allié tourne autour du musicien, plus vite une fois en rythme
			const float Fast = T > .6f ? 1.18f : .8f; static float Ang; if (f == 0) Ang = 2.4f;
			if (s == 0 || s == 5) { Ang += (s ? .35f : 1.f) * Fast * 2.1f / 30.f; In2.VelForward = (s ? .5f : 1.f) * 620 * Fast / 1.18f; }
			for (size_t i = 0; i < Foes.size(); ++i)
			{
				FFoe& E = Foes[i];
				E.In.bDancing = s == 2 && Fx > 0 && Fx < 2.2f;
				if (s == 4 && Fx > 0 && Fx < .25f) { E.X += 900 / 30.f; if (Fx < .034f) E.A.Hurt(1); }
				if (s == 1 && f > 24 && (f + int(i) * 5) % 18 == 0) E.A.Hurt(.3f);
				if (s == 3 && Fx > .3f && T < 2.6f) { const float Dx = 330 - E.X, Dy = -E.Y, L = std::hypot(Dx, Dy); E.Yaw = std::atan2(Dy, Dx) * 57.3f; if (L > 120) { E.X += Dx / L * 9; E.Y += Dy / L * 9; } else if ((f + int(i) * 4) % 16 == 0) E.A.Play(M::EAct::Attaque, .2f); }
				if (s == 3 && f == 78) E.A.Hurt(1);
			}
			printf("%s{\"s\":%d,\"t\":%.3f,\"fx\":\"\",\"a\":[", bFirst ? "" : ",", s, Fx); bFirst = false;
			PutHero("musicien", A.Update(1 / 30.f, In), 0, 0, s == 0 || s == 5 ? 55.f : 0.f);
			if (s == 0 || s == 5) { const float R = s ? 210.f : 260.f; printf(","); PutHero(s ? "guerrier" : "archer", Ally.Update(1 / 30.f, In2), R * std::cos(Ang), R * std::sin(Ang), Ang * 57.3f + 90); }
			for (FFoe& E : Foes) E.Put();
			printf("]}");
		}
	}
	Names();
	return 0;
}
