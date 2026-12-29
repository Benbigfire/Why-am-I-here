// Joue des petites scènes avec le code du jeu et écrit ce qu'il faut pour les dessiner (rendu.js).
//   ./scenes eau /tmp/scene      écrit /tmp/scene/eau.json et eau.bin (une image du sol par pas)
#include "ArcElementsCore.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
using namespace ArcMap;
using namespace ArcElem;

struct FSceneRun
{
	const char* Name; unsigned Seed; int Floor; FPt C; float Dist, Time;
	std::function<void(FField&, float T, float Prev)> Play;   // événements
	std::function<float(float)> Speed;                         // secondes de jeu par seconde de film
	std::string Chars;                                         // nom x y yaw échelle [touché à]
};

static bool Now(float T, float Prev, float At) { return Prev < At && T >= At; }

int main(int Argc, char** Argv)
{
	if (Argc < 3) return 1;
	const float Fps = 12.f; // les pièces en pâte ne changent de pose que douze fois par seconde
	auto Real = [](float) { return 1.f; };
	std::vector<FNode> Path; float Struck = -1.f; FPt Bolt;
	const std::string Want = Argv[1];
	FSceneRun S;
	FMap M;
	auto Find = [&](const char* Name, int Skip) { for (const FItem& I : M.Items) if (!strcmp(I.Name, Name) && Skip-- == 0) return FPt{ I.X, I.Y }; return FPt{ 0, 0 }; };
	auto Load = [&](unsigned Seed, int Floor) { S.Seed = Seed; S.Floor = Floor; Generate(M, Seed, Floor); };
	auto Open = [&](int Room, float R) // endroit dégagé d'une salle
	{
		FPt Best = M.Enter[Room]; float Score = -1;
		for (float X = -Half; X < Half; X += 50) for (float Y = -Half; Y < Half; Y += 50)
		{
			if (M.RoomAt(X, Y) != Room || !M.Walkable(X, Y)) continue;
			float D = std::min(R, M.WallGap(X, Y));
			for (const FPost& P : M.Posts) D = std::min(D, std::hypot(P.X - X, P.Y - Y) - P.R);
			if (D > Score) { Score = D; Best = { X, Y }; }
		}
		return Best;
	};
	char Buf[400];
	if (Want == "eau")
	{
		Load(3, 2); S.C = Open(1, 900); S.Dist = 1150; S.Time = 18;
		S.Play = [&](FField& F, float T, float P)
		{
			const FPt C = S.C;
			if (Now(T, P, 1.f)) F.Spill(C.X + 40, C.Y - 60, 150, 1);
			if (Now(T, P, 2.2f)) F.Spill(C.X - 80, C.Y + 150, 130, 1);
		};
		S.Speed = [](float F) { return F < 6 ? 1.f : F < 9 ? 7.6f : 1.f; };
		snprintf(Buf, sizeof Buf, "[\"guerrier\",%f,%f,150,1.18],[\"mage\",%f,%f,20,1.18]", S.C.X + 210, S.C.Y - 130, S.C.X - 120, S.C.Y - 260); S.Chars = Buf;
	}
	else if (Want == "feu")
	{
		Load(4, 4); const FPt T0 = Find("tapis", 0); S.C = { T0.X, T0.Y + 130 }; S.Dist = 1150; S.Time = 15;
		S.Play = [&](FField& F, float T, float P)
		{
			if (Now(T, P, 1.f)) { F.Ignite(S.C.X, S.C.Y - 170, 90, 1); F.Ignite(S.C.X, S.C.Y + 230, 120, 1); }
		};
		S.Speed = [](float F) { return F < 7 ? 1.f : F < 12 ? 6.f : 1.f; };
	}
	else if (Want == "eau-feu")
	{
		Load(4, 4); const FPt T0 = Find("tapis", 0); S.C = { T0.X, T0.Y + 60 }; S.Dist = 1000; S.Time = 10;
		S.Play = [&](FField& F, float T, float P)
		{
			if (P <= 0.f) { F.Ignite(S.C.X, S.C.Y - 60, 150, 1); for (int i = 0; i < 40; ++i) F.Advance(0.1f); }
			if (Now(T, P, 2.f)) F.Spill(S.C.X + 30, S.C.Y + 130, 120, 1);
			if (Now(T, P, 4.f)) F.Spill(S.C.X, S.C.Y - 110, 130, 1);
			if (Now(T, P, 5.5f)) { F.Spill(S.C.X + 180, S.C.Y - 40, 120, 1); F.Spill(S.C.X - 180, S.C.Y - 90, 120, 1); }
		};
		S.Speed = Real;
	}
	else if (Want == "courant")
	{
		Load(3, 2); S.C = Open(1, 900); S.Dist = 1250; S.Time = 9;
		S.Play = [&](FField& F, float T, float P)
		{
			const FPt C = S.C;
			if (P <= 0.f)
			{
				for (int i = 0; i < 6; ++i) F.Spill(C.X + 120 * std::sin(i * 1.1f), C.Y - 380 + i * 150, 120, 1);
				for (int i = 0; i < 20; ++i) F.Advance(0.1f);
			}
			for (float At : { 1.5f, 4.f, 6.5f }) if (Now(T, P, At)) { Bolt = { C.X, C.Y - 400 }; Path = F.Current(Bolt.X, Bolt.Y, 120, unsigned(At * 10)); Struck = At; }
		};
		// deuxième coup au ralenti
		S.Speed = [](float F) { return F > 3.9f && F < 6.2f ? 0.25f : 1.f; };
		snprintf(Buf, sizeof Buf, "[\"gobelin\",%f,%f,-100,1.1],[\"squelette\",%f,%f,-90,1.15],[\"gobelin\",%f,%f,-80,1.1],[\"gobelin\",%f,%f,-90,1.1]", S.C.X + 60, S.C.Y - 60, S.C.X - 60, S.C.Y + 190, S.C.X + 40, S.C.Y + 390, S.C.X - 260, S.C.Y + 40); S.Chars = Buf;
	}
	else if (Want == "vent")
	{
		Load(3, 2); S.C = Open(1, 900); S.Dist = 1150; S.Time = 9;
		S.Play = [&](FField& F, float T, float P)
		{
			const FPt C = S.C;
			if (P <= 0.f) { F.Spill(C.X + 90, C.Y - 160, 130, 1); for (int i = 0; i < 15; ++i) F.Advance(0.1f); }
			if (Now(T, P, 1.6f)) F.Ignite(C.X - 170, C.Y - 60, 110, 1);
			for (float At : { 2.2f, 3.2f, 4.2f }) if (Now(T, P, At)) { F.Blow({ C.X, C.Y - 420, 0, 1, 1000, 0.72f, 0.8f, 0 }); }
		};
		S.Speed = Real;
		snprintf(Buf, sizeof Buf, "[\"archer\",%f,%f,90,1.18]", S.C.X, S.C.Y - 420); S.Chars = Buf;
	}
	else return 1;

	FField F; F.Build(M);
	const std::string Base = std::string(Argv[2]) + "/" + Want;
	const char* Title = Want == "eau" ? "L'eau reste 30 secondes, puis descend entre les pierres" : Want == "feu" ? "Le feu tient sur le tapis, presque pas sur la pierre"
		: Want == "eau-feu" ? "L'eau éteint le feu peu à peu et s'évapore" : Want == "courant" ? "La foudre est un courant qui court dans l'eau" : "Le vent pousse l'eau et souffle les flammes";
	FILE* J = fopen((Base + ".json").c_str(), "w"); FILE* B = fopen((Base + ".bin").c_str(), "wb");
	fprintf(J, "{\"titre\":\"%s\",\"g\":%d,\"demi\":%.0f,\"seed\":%u,\"floor\":%d,\"c\":[%.1f,%.1f,%.1f],\"dist\":%.0f,\"fps\":%.0f,\"chars\":[%s],\n\"items\":[", Title, G, Half, S.Seed, S.Floor, S.C.X, S.C.Y, M.FloorAt(S.C.X, S.C.Y), S.Dist, Fps, S.Chars.c_str());
	bool First = true;
	for (const FItem& I : M.Items)
	{
		if (std::fabs(I.X - S.C.X) > S.Dist * 1.1f || std::fabs(I.Y - S.C.Y) > S.Dist * 1.3f) continue;
		fprintf(J, "%s[\"%s\",%.1f,%.1f,%.1f,%.1f,%.3f,%.3f,%.3f,%d]", First ? "" : ",\n", I.Name, I.X, I.Y, I.Z, I.Yaw, I.SX, I.SY, I.SZ, int(I.Tint)); First = false;
	}
	fprintf(J, "],\n\"fires\":["); First = true;
	for (const FPt& P : M.Fires) { fprintf(J, "%s[%.0f,%.0f,%.0f]", First ? "" : ",", P.X, P.Y, M.FloorAt(P.X, P.Y)); First = false; }
	fprintf(J, "],\n\"sol\":["); for (int I = 0; I < G * G; ++I) fprintf(J, "%s%.0f", I ? "," : "", F.Floor(I));
	fprintf(J, "],\n\"images\":[\n");
	std::vector<std::uint8_t> Tex; std::vector<FFlame> Fl;
	float T = 0, Prev = -1;
	const int Count = int(S.Time * Fps);
	for (int K = 0; K < Count; ++K)
	{
		S.Play(F, T, Prev);
		fprintf(J, "%s{\"t\":%.3f,\"v\":%.2f,\"w\":%d,\"f\":[", K ? ",\n" : "", T, S.Speed(K / Fps), F.NumWet);
		F.Flames(Fl);
		for (size_t i = 0; i < Fl.size(); ++i) { float VX, VY; F.WindAt(Fl[i].X, Fl[i].Y, VX, VY); fprintf(J, "%s[%.0f,%.0f,%.0f,%.2f,%d,%.2f,%.2f]", i ? "," : "", Fl[i].X, Fl[i].Y, Fl[i].Z, Fl[i].H, Fl[i].Seed, VX, VY); }
		fprintf(J, "],\"p\":["); const auto Pf = F.TakePuffs();
		for (size_t i = 0; i < Pf.size(); ++i) fprintf(J, "%s[%.0f,%.0f,%.0f]", i ? "," : "", Pf[i].X, Pf[i].Y, Pf[i].Z);
		fprintf(J, "]");
		if (Struck >= 0 && T - Struck < 1.f)
		{
			fprintf(J, ",\"age\":%.3f,\"bolt\":[%.0f,%.0f],\"n\":[", T - Struck, Bolt.X, Bolt.Y);
			for (size_t i = 0; i < Path.size(); ++i) fprintf(J, "%s[%d,%d,%.3f]", i ? "," : "", Path[i].Cell, Path[i].From, Path[i].At);
			fprintf(J, "]");
		}
		fprintf(J, "}");
		F.Paint(Tex); fwrite(Tex.data(), 1, Tex.size(), B);
		Prev = T; const float D = S.Speed(K / Fps) / Fps; for (float Rest = D; Rest > 0.f; Rest -= Dt) F.Advance(std::min(Rest, Dt)); T += D;
	}
	fprintf(J, "]}\n"); fclose(J); fclose(B);
	printf("%s : %d images, centre %.0f %.0f\n", Want.c_str(), Count, S.C.X, S.C.Y);
}
