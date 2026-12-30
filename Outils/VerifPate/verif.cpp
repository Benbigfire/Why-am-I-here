// Vérifie la pâte (ArcPateCore.h) sans Unreal, et la dessine : g++ -O2 -std=c++20 -I$S verif.cpp $S/ArcMapCore.cpp $S/ArcElementsCore.cpp
#include "ArcMapCore.h"
#include "ArcOuestCore.h"
#include "ArcPateCore.h"
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>
using namespace ArcPate;
int Bad = 0;
void Check(bool b, const std::string& S) { printf("%s %s\n", b ? "bon  " : "ECHEC", S.c_str()); Bad += !b; }

// Vue de trois quarts : chaque bosse est un ellipsoïde, lumière en haut à gauche, trait noir au bord.
struct FImage
{
	int W, H; std::vector<unsigned char> C; std::vector<float> Z;
	FImage(int w, int h) : W(w), H(h), C(w * h * 3, 205), Z(w * h, -1e9f) {}
	void Lump(const FLump& L, float Ox, float Oy, float S)
	{
		// caméra : regarde vers +X, plongée de 45 degrés. Écran : Y à droite ; le haut mêle X et Z.
		const float K = 0.70710678f; const FVec R = L.R;
		for (int j = 0; j < H; ++j) for (int i = 0; i < W; ++i)
		{
			const float U = (i - Ox) / S - L.P.Y, V = -(j - Oy) / S - (L.P.X * K + L.P.Z * K);
			if (std::fabs(U) > R.Y * 1.1f + 2 || std::fabs(V) > R.X + R.Z) continue;
			// point = V*(K,0,K) + (0,U,0) + T*(-K,0,K), vers la caméra
			auto Hit = [&](float Grow, float& T, FVec& P)
			{
				const float A = R.X + Grow, B = R.Y + Grow, Cc = R.Z + Grow;
				const float a = K * K / (A * A) + K * K / (Cc * Cc), b = 2 * (-V * K * K / (A * A) + V * K * K / (Cc * Cc)), c = V * V * K * K / (A * A) + V * V * K * K / (Cc * Cc) + U * U / (B * B) - 1, D = b * b - 4 * a * c;
				if (D < 0) return false;
				T = (-b + std::sqrt(D)) / (2 * a); P = { V * K - T * K, U, V * K + T * K };
				return true;
			};
			float T; FVec P; unsigned char* Px = &C[(j * W + i) * 3];
			const float Base = -L.P.X * K + L.P.Z * K;
			if (Hit(0, T, P))
			{
				if (Base + T < Z[j * W + i]) continue;
				Z[j * W + i] = Base + T;
				FVec N{ P.X / (R.X * R.X), P.Y / (R.Y * R.Y), P.Z / (R.Z * R.Z) }; const float M = std::sqrt(N.X * N.X + N.Y * N.Y + N.Z * N.Z);
				const float Lit = std::max(0.f, (-0.35f * N.X - 0.45f * N.Y + 0.82f * N.Z) / M) > 0.45f ? 1.f : 0.62f;
				const float* T3 = &Tint[L.Color].R;
				for (int k = 0; k < 3; ++k) Px[k] = (unsigned char)(255 * std::pow(std::min(1.f, T3[k] * Lit), 1 / 2.2f));
			}
			else if (Hit(2.2f, T, P) && Base + T - 30 > Z[j * W + i]) { Z[j * W + i] = Base + T - 30; Px[0] = Px[1] = Px[2] = 20; }
		}
	}
	void Pit(float X0, float X1, float Oy, float S) { for (int j = 0; j < H; ++j) { const float X = -(j - Oy) / S / 0.70710678f; if (X > X0 && X < X1) for (int i = 0; i < W; ++i) std::memset(&C[(j * W + i) * 3], 45, 3); } }
	void Save(const char* N) { FILE* F = fopen(N, "wb"); fprintf(F, "P6 %d %d 255\n", W, H); fwrite(C.data(), 1, C.size(), F); fclose(F); }
};

int main(int argc, char** argv)
{
	ArcMap::FMap M;
	ArcOuest::Plan(M);
	std::set<std::string> Seen;
	int Sum[Colors] = {}, All = 0;
	for (const ArcMap::FClay& S : M.Clays)
	{
		const std::string N = std::string(ArcOuest::Ids[S.Quarter]) + " " + std::to_string(S.Id);
		if (!Seen.insert(N).second) Check(false, "numero en double : " + N);
		const int Q = S.Quarter;
		bool bIn = false; for (const auto& H : M.Houses) bIn |= ArcOuest::Gap(H, S.P.X, S.P.Y) <= 0; // dedans, il peut toucher un meuble : on le brise
		const float R = S.bBig ? 62.f : 44.f;
		const ArcMap::FPt On = M.Surface(S.P.X, S.P.Y); // une cave compte pour le quartier du dessus
		bool Ok = Q >= 0 && ArcOuest::Gap(M.Quarters[Q].Box, On.X, On.Y) <= 0 && S.Num >= 1 && S.Num <= 3;
		float Near = 1e9f;
		for (const auto& P : M.Posts) Near = std::min(Near, std::hypot(P.X - S.P.X, P.Y - S.P.Y) - P.R - R);
		for (const auto& P : M.Stashes) Near = std::min(Near, std::hypot(P.P.X - S.P.X, P.P.Y - S.P.Y) - 57 - R);
		for (const auto& W : M.Inner) { const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, T = std::clamp(((S.P.X - W.A.X) * Dx + (S.P.Y - W.A.Y) * Dy) / std::max(1.f, Dx * Dx + Dy * Dy), 0.f, 1.f); Near = std::min(Near, std::hypot(W.A.X + Dx * T - S.P.X, W.A.Y + Dy * T - S.P.Y) - W.T - R); }
		if (!Ok || Near < (bIn ? 0 : 90)) Check(false, "reste mal pose : " + N + ", passage de " + std::to_string(int(Near)) + " cm");
		for (int b = 0; b < S.Num; ++b) { ++Sum[S.Balls[b]]; ++All; }
	}
	Check(true, std::to_string(Seen.size()) + " restes, " + std::to_string(All) + " boules : " + std::to_string(Sum[0]) + " grises, " + std::to_string(Sum[1]) + " orange, " + std::to_string(Sum[2]) + " bleues, " + std::to_string(Sum[3]) + " jaunes");

	// tout ce qu'un reste rendra se voit
	bool bShown = true;
	for (const ArcMap::FClay& S : M.Clays) for (int b = 0; b < S.Num; ++b) { bool f = false; for (int i = 0; i < LumpsOf(S.bBig); ++i) f |= Reste(i, S.Id, S.bBig, S.Balls, S.Num).Color == S.Balls[b]; bShown &= f; }
	Check(bShown, "chaque couleur rendue se voit sur le reste");

	// les boules : à 20, 60 et 240 images par seconde
	for (float Dt : { 0.05f, 1 / 60.f, 1 / 240.f })
	{
		float Far = 0, Long = 0; bool Low = false;
		for (int i = 0; i < 80; ++i)
		{
			FBall B = Throw({ 0, 0, 40 }, i % 4, i, 3, 1, 0);
			while (!B.bStill && B.Age < 10) { Fall(B, Dt, 0); Low |= B.P.Z < BallR - 0.01f; }
			Far = std::max(Far, std::hypot(B.P.X, B.P.Y)); Long = std::max(Long, B.Age);
		}
		Check(Long < 2 && Far < 330 && !Low, "boules posees en " + std::to_string(Long).substr(0, 4) + " s, a " + std::to_string(int(Far)) + " cm au plus, jamais sous le sol");
	}
	FBall B; B.From = { 300, 0, 13 }; B.Flight = 0; int F = 0; while (!Home(B, 1 / 60.f, { 0, 0, 90 }) && F < 200) ++F;
	Check(F < 30 && std::hypot(B.P.X, B.P.Y) < 1, "vol jusqu'au sac en " + std::to_string(F) + " images");

	// construire
	FWork W; W.A = { -250, 0, 0 }; W.B = { 250, 0, 0 }; W.Pile = { -420, -120, 0 };
	for (int Num = 1; Num <= MostBalls; ++Num) for (float Dt : { 0.05f, 1 / 60.f })
	{
		FBuild K; K.bHeld = true; float T = 0; int Done = 0;
		while (T < 10 && !K.bDone) { Done += K.Step(Dt, Num); T += Dt; }
		FBuild L; L.bHeld = true; for (int i = 0; i < 6; ++i) L.Step(Dt, Num);
		L.bHeld = false; bool bAll = L.Sent >= Num; for (int i = 0; i < 100; ++i) L.Step(Dt, Num);
		if (Done != 1 || !K.bDone || (!bAll && (L.Part(Num) > 0 || L.bDone))) Check(false, "construction de " + std::to_string(Num));
		if (Num == 4 && Dt < 0.05f) Check(true, "quatre boules : " + std::to_string(T).substr(0, 4) + " s ; relache, le tas se refait");
	}
	for (const FWorkSpot& S : Works)
	{
		const ArcMap::FPassage* K = nullptr;
		for (const auto& P : M.Passages) if (P.Kind == ArcMap::EPassage::Pont && P.Id == S.Id && !std::strcmp(M.Quarters[P.Quarter].Id, S.Quarter)) K = &P;
		Check(K != nullptr, std::string("un passage attend le tas : ") + S.Quarter);
		if (!K) continue;
		const FWork Real{ { K->A.X, K->A.Y, M.ReliefAt(K->A.X, K->A.Y) + 8 }, { K->B.X, K->B.Y, M.ReliefAt(K->B.X, K->B.Y) + 8 }, { S.X, S.Y, M.ReliefAt(S.X, S.Y) }, K->Half, {}, S.Num };
		W = Real;
		const float Dx = W.B.X - W.A.X, Dy = W.B.Y - W.A.Y, Len = std::hypot(Dx, Dy);
		int Open = 0, N = 0; float Over = -1e9f;
		for (float T = 0; T <= Len; T += 5) for (float Y = -W.Half; Y <= W.Half; Y += 5)
		{
			const float X0 = W.A.X + Dx / Len * T - Dy / Len * Y, Y0 = W.A.Y + Dy / Len * T + Dx / Len * Y; bool c = false;
			for (int i = 0; i < W.Num; ++i) for (int j = 0; j < Bits; ++j) { const FLump L = Bit(W, i, j, 1, 0); const float A = L.Yaw / 57.29578f, U = X0 - L.P.X, V = Y0 - L.P.Y; c |= std::pow((U * std::cos(A) + V * std::sin(A)) / L.R.X, 2) + std::pow((V * std::cos(A) - U * std::sin(A)) / L.R.Y, 2) < 1; }
			Open += !c; ++N; Over = std::max(Over, M.ReliefAt(X0, Y0) - (W.A.Z + (W.B.Z - W.A.Z) * T / Len));
		}
		Check(100.f * Open / N < 12 && Over < 25, "pont du ravin : " + std::to_string(int(Len)) + " cm, " + std::to_string(int(100.f * Open / N)) + " % de jour, le sol depasse de " + std::to_string(int(Over)) + " cm au plus");
		const ArcMap::FPt Mid{ (K->A.X + K->B.X) / 2, (K->A.Y + K->B.Y) / 2 };
		ArcMap::FMap Built = M; Built.Passages[size_t(K - M.Passages.data())].bOpen = true;
		bool bCross = true; for (float T = 0; T <= Len; T += 20) bCross &= Built.Free(K->A.X + Dx / Len * T, K->A.Y + Dy / Len * T, 60);
		Check(!M.Free(Mid.X, Mid.Y, 45) && bCross && M.Free(S.X, S.Y, 60), "ferme sans pont, libre d'un bout a l'autre avec ; la place du tas est libre");
	}
	W = FWork{}; W.A = { -250, 0, 0 }; W.B = { 250, 0, 0 }; W.Pile = { -420, -120, 0 };
	for (int Pass = 0; Pass < 2; ++Pass)
	{
		W.Num = Pass ? 6 : 4;
		float Top = -1e9f, Gap = 0; int Open = 0, N = 0;
		std::vector<FLump> L;
		for (int i = 0; i < W.Num; ++i) for (int j = 0; j < Bits; ++j) { L.push_back(Bit(W, i, j, 1, 0)); Top = std::max(Top, L.back().P.Z + L.back().R.Z); }
		for (float X = -250; X <= 250; X += 5) for (float Y = -150; Y <= 150; Y += 5) { bool c = false; for (auto& l : L) c |= std::pow((X - l.P.X) / l.R.X, 2) + std::pow((Y - l.P.Y) / l.R.Y, 2) < 1; Open += !c; ++N; }
		Gap = 100.f * Open / N;
		Check(Top < 4 && Gap < 12, "pont de " + std::to_string(W.Num) + " boules : dessus a " + std::to_string(Top).substr(0, 4) + " cm, " + std::to_string(int(Gap)) + " % de jour");
	}
	if (argc > 1)
	{
		const std::string Out = argv[1];
		W.Num = 4;
		FImage I(1500, 520);
		for (int k = 0; k < 3; ++k)
		{
			FImage P(500, 520); P.Pit(-250, 250, 270, 0.62f);
			for (int i = 0; i < W.Num; ++i) for (int j = 0; j < Bits; ++j) P.Lump(Bit(W, i, j, k == 0 ? 0.f : k == 2 ? 1.f : std::clamp(1.3f - i * 0.4f, 0.f, 1.f), 0), 250, 270, 0.62f);
			for (int j = 0; j < 520; ++j) std::memcpy(&I.C[(j * 1500 + k * 500) * 3], &P.C[j * 500 * 3], 1500);
		}
		I.Save((Out + "_pont.ppm").c_str());
		FImage R(1300, 260); int x = 110;
		for (int k : { 0, 1, 2, 3, 7, 9, 11 }) { const auto& S = Restes[k]; for (int i = 0; i < LumpsOf(S.bBig); ++i) R.Lump(Reste(i, int(std::fabs(S.X * 0.37f + S.Y * 0.73f)) % 997, S.bBig, S.Balls, S.Num), float(x), 170, 1.3f); x += 180; }
		R.Save((Out + "_restes.ppm").c_str());
	}
	printf("%d echec(s)\n", Bad);
	return Bad != 0;
}
