// Les gestes du pistolero en images, hors d'Unreal : quatre poses par fichier, avec la bonne arme en main.
//   ./apercu N > p.json   (N = 0 à 6), puis ../ApercuParade/rendu.js planche
#include "ArcHeroPose.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace H = ArcHeroPose;

int main(int Argc, char** Argv)
{
	static const char* const Faces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };
	// ce qui est caché : revolver en main, tromblon en main, deux revolvers
	static const char* const Hidden[] = { "\"tromblon_main\",\"revolver_etui\",\"revolver_g\"", "\"arme\",\"tromblon_dos\",\"revolver_g\"", "\"tromblon_main\",\"revolver_etui\",\"banane\"" };
	struct FShot { const char* Id; float T; int Variant; float Speed; int Arms; };
	static const FShot All[] = {
		{ "", 0, 0, 0, 0 }, { "", 0, 0, 590, 0 }, { "", 0, 0, 0, 1 }, { "", 0, 0, 590, 2 },
		{ "revolver", .05f, 0, 0, 0 }, { "revolver", .05f, 1, 0, 0 }, { "akimbo", .05f, 0, 0, 2 }, { "akimbo", .05f, 1, 0, 2 },
		{ "tromblon", .07f, 0, 0, 1 }, { "tromblon", .13f, 0, 0, 1 }, { "barillet", .3f, 0, 0, 0 }, { "barillet", .95f, 0, 0, 0 },
		{ "dynamite", .12f, 0, 0, 0 }, { "dynamite", .22f, 0, 0, 0 }, { "lasso", .11f, 0, 0, 0 }, { "lasso", .26f, 0, 0, 0 },
		{ "recul", .14f, 0, 0, 1 }, { "recul", .3f, 0, 0, 1 }, { "ricochet", .1f, 0, 0, 0 }, { "ricochet", .25f, 0, 0, 0 },
		{ "midi_pile", .28f, 0, 0, 0 }, { "midi_pile", .4f, 0, 0, 0 }, { "recharge", .45f, 0, 0, 0 }, { "attente", .6f, 1, 0, 0 },
		{ "saut_attaque", .16f, 0, 0, 0 }, { "victoire", .5f, 0, 0, 0 }, { "vers_tromblon", .06f, 0, 0, 0 }, { "mort", 2.4f, 0, 0, 0 } };
	const int Page = Argc > 1 ? atoi(Argv[1]) : 0;
	if (Page < 0 || size_t(Page) * 4 + 4 > sizeof(All) / sizeof(All[0])) return 1;
	printf("{\"frames\":[");
	for (int k = 0; k < 4; ++k)
	{
		const FShot& S = All[Page * 4 + k];
		H::FAnimator A;
		A.Reset(H::Pistolero);
		H::FInput In;
		In.MaxSpeed = 590;
		In.VelForward = S.Speed;
		for (int i = 0; i < 40; ++i) A.Update(1 / 30.f, In);
		if (*S.Id)
		{
			for (int v = 0; v <= S.Variant; ++v) if (!A.Play(S.Id)) { fprintf(stderr, "geste absent : %s\n", S.Id); return 1; }
			In.bDead = !strcmp(S.Id, "mort");
			for (float T = 0; T < S.T; T += 1 / 120.f) A.Update(1 / 120.f, In);
		}
		const H::FResult& R = A.Update(0.f, In);
		printf("%s{\"a\":[{\"m\":\"pistolero\",\"x\":0,\"y\":0,\"w\":0,\"f\":\"visage_%s\",\"h\":[%s],\"p\":[", k ? "," : "", Faces[R.Face], Hidden[S.Arms]);
		for (int i = 0; i < H::NumJoints; ++i)
		{
			const H::FPart& P = R.Parts[i];
			printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z);
		}
		printf("]}]}");
	}
	printf("],\"heros\":[\"racine\",\"corps\",\"tete\",\"visage\",\"bras_g\",\"bras_d\",\"arme\",\"bouclier\",\"jambe_g\",\"jambe_d\"],\"noms\":[]}\n");
	return 0;
}
