// Vérifie les objets à briser sans Unreal, et écrit le mouvement des morceaux et des pièces pour l'aperçu (film.py).
//   g++ -O2 -std=c++17 -I../../Source/Arcanes verif.cpp -o verif && ./verif
//   ./verif json 0 160 60 115 2       objet 0 (caisse) ; un héros dont le torse est à (160, 60, 115) cm ; 2 pièces
#include "ArcCasseCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ArcCasse;

int main(int Argc, char** Argv)
{
	if (Argc > 6 && !strcmp(Argv[1], "json"))
	{
		const int K = atoi(Argv[2]), N = atoi(Argv[6]); const FVec To{ float(atof(Argv[3])), float(atof(Argv[4])), float(atof(Argv[5])) };
		printf("[");
		for (int f = 0; f <= 48; ++f)
		{
			const float T = f / 30.f;
			printf("%s{\"t\":%.3f,\"m\":[", f ? ",\n" : "", T);
			for (int i = 0; i < Chunks; ++i) { const FBit B = Chunk(i, T, Of(K), 0.8f, 0.6f); printf("%s[%.1f,%.1f,%.1f,%.1f,%.3f]", i ? "," : "", B.P.X, B.P.Y, B.P.Z, B.Turn, B.Size); }
			printf("],\"p\":[");
			for (int i = 0; i < N; ++i) { const FBit B = Coin(i, T, Of(K), To); printf("%s[%.1f,%.1f,%.1f,%.1f,%.3f]", i ? "," : "", B.P.X, B.P.Y, B.P.Z, B.Turn, B.Size); }
			printf("]}");
		}
		printf("]\n");
		return 0;
	}
	int Bad = 0;
	auto Ask = [&](bool bOk, const char* What) { if (!bOk) { ++Bad; printf("RATE : %s\n", What); } };
	for (int K = 0; K < Kinds; ++K)
	{
		bool bLow = false, bLate = false, bJump = false, bShown = false;
		for (int i = 0; i < 24; ++i)
		{
			const FVec To{ 400.f, -250.f, 110.f };
			FVec Was = Coin(i, 0, Of(K), To).P;
			for (float T = 0; T <= Life; T += 1 / 60.f)
			{
				const FBit C = Coin(i, T, Of(K), To), M = Chunk(i % Chunks, T, Of(K), 1, 0);
				bLow |= C.P.Z < 3 || M.P.Z < 3;
				if (C.Size > 0 && T > 0) bJump |= std::hypot(C.P.X - Was.X, C.P.Y - Was.Y, C.P.Z - Was.Z) > 90; // 60 images par seconde
				Was = C.P;
			}
			const FBit End = Coin(i, Paid, Of(K), To);
			bLate |= End.Size > 0 || std::hypot(End.P.X - To.X, End.P.Y - To.Y, End.P.Z - To.Z) > 1;
			bShown |= Chunk(i % Chunks, Life, Of(K), 1, 0).Size > 0;
		}
		Ask(!bLow, "un morceau ou une piece passe sous le sol"); Ask(!bLate, "une piece n'est pas arrivee quand l'argent est verse");
		Ask(!bJump, "une piece se teleporte"); Ask(!bShown, "un morceau disparait d'un coup a la fin");
	}
	for (int Total = 0; Total < 40; ++Total) for (int N = 1; N < 9; ++N) { int S = 0; for (int i = 0; i < N; ++i) S += Share(Total, N, i); Ask(S == Total, "le partage des pieces n'est pas juste"); }
	for (int i = 0; i < 40; ++i) for (float T = 0; T < 60; T += .05f) for (float S = 0; S <= 1; S += .5f) { const FBit B = Fly(i, T, S); Ask(B.P.Z > 10 && std::hypot(B.P.X, B.P.Y) < 220, "une mouche s'egare"); }
	printf("objets a briser : %d erreur(s)\n", Bad);
	return Bad;
}
