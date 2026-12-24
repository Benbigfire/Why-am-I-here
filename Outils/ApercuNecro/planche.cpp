// Les gestes du nécromancien au moment de l'impact, pour rendu.js planche.
//   g++ -O1 -std=c++17 -I../../Source/Arcanes planche.cpp ../../Source/Arcanes/ArcHeroPose.cpp -o planche && ./planche > p.json
#include "ArcHeroPose.h"
#include <cstdio>
namespace H = ArcHeroPose;
int main()
{
	const char* Ids[] = { "", "drain", "relever", "lance_sang", "mare_sang", "sacrifice", "morsure", "vol", "festin", "festin2", "attente", "course" };
	const char* Faces[] = { "neutre", "attaque", "touche", "mort", "content", "peur" };
	printf("[");
	for (int k = 0; k < 12; ++k)
	{
		H::FAnimator A; A.Reset(H::Necromancien); H::FInput In; In.MaxSpeed = 560;
		const std::string Id = Ids[k];
		In.bRide = Id == "vol";
		if (Id == "course") In.VelForward = 560;
		for (int i = 0; i < 50; ++i) A.Update(1 / 60.f, In);
		if (Id == "festin2") { A.Play("festin", .5f); for (int i = 0; i < 62; ++i) A.Update(1 / 60.f, In); }
		else if (Id == "attente") for (int i = 0; i < 60 * 5 + 24; ++i) A.Update(1 / 60.f, In);
		else if (k && A.Play(Id, .3f)) for (int i = 0; i < 20; ++i) A.Update(1 / 60.f, In);
		const H::FResult& R = A.Update(0.f, In);
		printf("%s{\"n\":\"%s\",\"f\":\"visage_%s\",\"p\":[", k ? "," : "", Ids[k], Faces[R.Face]);
		for (int i = 0; i < H::NumJoints; ++i) { const H::FPart& P = R.Parts[i]; printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", i ? "," : "", P.Loc.X, P.Loc.Y, P.Loc.Z, P.Rot.X, P.Rot.Y, P.Rot.Z, P.Rot.W, P.Scale.X, P.Scale.Y, P.Scale.Z); }
		printf("]}");
	}
	printf("]\n");
}
