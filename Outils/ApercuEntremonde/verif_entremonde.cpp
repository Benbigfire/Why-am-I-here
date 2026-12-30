// Contrôle et dessin de l'entremonde, avec le code même du jeu (ArcEntremondeCore.h).
//   g++ -std=c++20 -O2 -I../../Source/Arcanes verif_entremonde.cpp -o /tmp/verif_entremonde
//   /tmp/verif_entremonde                     vérifie : rien ne saute, le héros reste dans l'image, le décor laisse la place de marcher, tout est coloré à la fin
//   /tmp/verif_entremonde json nuit 4.5       écrit une image du moment demandé, pour image.py
#include "ArcEntremondeCore.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace ArcEntremonde;
static int Bad = 0;
static void Check(bool Ok, const char* What, const char* Where = "", float V = 0) { if (!Ok) ++Bad; if (!Ok) std::printf("NON  %s  %s (%.2f)\n", What, Where, V); }
static float Len(FVec P) { return std::sqrt(P.X * P.X + P.Y * P.Y + P.Z * P.Z); }
static FVec Less(FVec A, FVec B) { return A + B * -1; }
/** Angle entre l'axe de la caméra et un point, en degrés. */
static float Off(const FView& V, FVec P)
{
	const FVec D = Less(V.Look, V.Eye), E = Less(P, V.Eye);
	return std::acos(std::clamp((D.X * E.X + D.Y * E.Y + D.Z * E.Z) / (Len(D) * Len(E)), -1.f, 1.f)) * 180 / Pi;
}
/** Temps du flottement au début d'un moment ; ceux que le joueur finit durent ici 8 s. */
static float ClockAt(EStep S, float T) { float C = T; for (int I = 0; I < int(S); ++I) C += Length(EStep(I)) > 0 ? Length(EStep(I)) : 8; return C; }
/** Le héros est-il à l'image, sur un écran de largeur / hauteur Wide ? Le champ du jeu est horizontal : un écran plus large montre moins en hauteur. */
static bool Shown(const FView& V, FVec P, float Wide)
{
	const FVec D = Less(V.Look, V.Eye), E = Less(P, V.Eye); const float H = std::hypot(D.X, D.Y), L = Len(D), Tan = std::tan(V.Fov * Pi / 360);
	const float Far = (D.X * E.X + D.Y * E.Y + D.Z * E.Z) / L, X = (-D.Y * E.X + D.X * E.Y) / H, Y = (E.Z * H - (E.X * D.X + E.Y * D.Y) / H * D.Z) / L, A = V.Roll * Pi / 180;
	return Far > 0 && std::abs(X * std::cos(A) - Y * std::sin(A)) < Far * Tan && std::abs(X * std::sin(A) + Y * std::cos(A)) < Far * Tan / Wide;
}
/** Comme FQuat::FindBetweenNormals(+Z, MouthAxis) dans le jeu. */
static FVec Facing(FVec P)
{
	const FVec U = MouthAxis; const float K = (U.X * P.X + U.Y * P.Y) / (1 + U.Z);
	return { P.X - U.X * K + U.X * P.Z, P.Y - U.Y * K + U.Y * P.Z, U.Z * P.Z - (U.X * P.X + U.Y * P.Y) };
}
static bool First = true;
static void Put(FVec P, FVec R, FRgb C) { if (R.X > 0.5f) { std::printf("%s[%g,%g,%g,%g,%g,%d,%d,%d]", First ? "" : ",", P.X, P.Y, P.Z, R.X, R.Z, C.R, C.G, C.B); First = false; } }
static void Put(FBall B, FRgb C) { Put(B.P, { B.R, B.R, B.R }, C); }
static void Json(EStep S, float T)
{
	const FView V = View(S, T, false); const FBodyPose B = Body(S, T); const FMouth M = Mouth(S, T); const FVeil W = Veil(S, T); const FPot P = Pot(S, T); const float C = ClockAt(S, T); const EWorld In = World(S);
	const FVec N = NightBall(T), From = S == EStep::Lift ? Spot : FVec();
	std::printf("{\"moment\":\"%s\",\"t\":%g,\"horloge\":%g,\"oeil\":[%g,%g,%g],\"vise\":[%g,%g,%g],\"roulis\":%g,\"fov\":%g,\"yeux\":%g,\"voile\":[%d,%d,%d,%g],", Name(S), T, C, V.Eye.X, V.Eye.Y, V.Eye.Z, V.Look.X, V.Look.Y, V.Look.Z, V.Roll, V.Fov, Eyes(S, T), W.C.R, W.C.G, W.C.B, W.A);
	std::printf("\"monde\":%d,\"base\":[%g,%g,%g],\"flotte\":%g,\"leve\":%g,\"nuit\":[%g,%g,%g],\"rayon\":%g,\"ciel\":%g,\"spot\":[%g,%g],", int(In), From.X, From.Y, From.Z, Floating(S, T), Raised(S, T), N.X, N.Y, N.Z, WaveRadius(S, T), SkyWave(S, T), Spot.X, Spot.Y);
	std::printf("\"heros\":[%g,%g,%g,%g,%g,%g,%g],\"trou\":[%d,%g,%g,%g,%g,%g],\"pot\":[%d,%g,%g,%g,%g],\"lumiere\":%g,\"decor\":[", B.Off.X, B.Off.Y, B.Off.Z, B.Yaw, B.Pitch, B.Roll, B.Lying, int(M.bShown), M.Place.X, M.Place.Y, M.Place.Z, M.Scale, M.Turn, int(P.bShown), P.Place.X, P.Place.Y, P.Place.Z, P.Turn, Light(S));
	for (int I = 0; In == EWorld::Page && I < PropCount; ++I)
	{
		const FPropPose Q = PropPose(I, S == EStep::Lift ? T : -100, C);
		if (Q.High > 0.01f) { std::printf("%s[\"%s\",%g,%g,%g,%g,%g,%g,%g,%g,%g]", First ? "" : ",", Props[I].Model, Q.Place.X, Q.Place.Y, Q.Place.Z, Props[I].Turn, Q.Pitch, Q.Roll, Props[I].Size, Q.Wide, Q.High); First = false; }
	}
	First = true; std::printf("],\"etoiles\":[");
	if (In == EWorld::River) for (int I = 0; I < SkyStars; ++I) Put(SkyStar(I), { 20 * (0.5f + Rnd(I + 900)), 0, 20 }, { 255, 245, 220 });
	if (In == EWorld::Tunnel) for (int I = 0; I < NightStars; ++I) Put(N + NightStar(I), { 9 * (0.5f + Rnd(I + 900)), 0, 9 }, { 255, 245, 220 });
	First = true; std::printf("],\"boules\":[");
	if (S == EStep::Aspire) for (int I = 0; I < Spiral; ++I) Put(Sucked(I, T, V.Eye), WaveColor(I));
	if (S == EStep::Waves) for (int I = 0; I < Lumps; ++I) Put(Lump(I, C), WaveColor(I));
	if (S == EStep::Dream) for (int I = 0; I < Dreams; ++I) { const FBall D = Dream(I, T); Put(D, ClayColor(D.Color)); }
	if (In == EWorld::River && S != EStep::Dream) for (int I = 0; I < Lumps; ++I) Put(Bubble(I, C), BubbleColor(I));
	if (S == EStep::Lift) for (int I = 0; I < Drops; ++I) { FBall D = Drop(I, T); D.P = D.P + Spot; Put(D, I ? WaveColor(I) : ClayColor(1)); }
	if (S == EStep::Rise || S == EStep::Gather) for (int I = 0; I < PickCount; ++I) Put(FBall{ PickPlace(I) + FVec{ 0, 0, 45 }, 30, 0 }, ClayColor(PickColor(I)));
	First = true; std::printf("],\"nuages\":[");
	for (int I = 0; M.bShown && I < Puffs; ++I) { const FPuff U = Puff(I); Put(M.Place + Facing(U.P), { U.R, U.R, U.Tall }, { 201, 196, 228 }); }
	for (int I = 0; I < Wisps; ++I) { const FCloud U = Wisp(I, S, T); Put(From + U.P, U.R, { 255, 247, 234 }); }
	std::printf("]}\n");
}
int main(int N, char** A)
{
	if (N > 3 && !std::strcmp(A[1], "json"))
	{
		int K = 0; while (K < int(EStep::Done) && std::strcmp(Name(EStep(K)), A[2])) ++K;
		if (K == int(EStep::Done)) { std::fprintf(stderr, "moment inconnu : %s\n", A[2]); return 1; }
		Json(EStep(K), float(std::atof(A[3]))); return 0;
	}
	for (int Calm = 0; Calm < 2; ++Calm) for (int K = 0; K < int(EStep::Done); ++K)
	{
		const EStep S = EStep(K); const float L = Length(S) > 0 ? Length(S) : 2; float Worst = 0, Roll = 0, Fast = 0, Hero = 0; FView P = View(S, 0, Calm); FBodyPose Q = Body(S, 0);
		for (float T = 0; T <= L; T += 1 / 60.f)
		{
			const FView V = View(S, T, Calm); const FBodyPose B = Body(S, T); const float D = Len(Less(V.Eye, P.Eye)) * 60, H = Len(Less(B.Off, Q.Off)) * 60;
			Fast = std::max(Fast, D); Hero = std::max(Hero, H); Roll = std::max(Roll, std::abs(V.Roll - P.Roll) * 60);
			const float O = Off(V, B.Off + FVec{ 0, 0, 80 });
			const bool Up = S == EStep::Fall && T > 2.4f; // là, on regarde le ciel : il peut toucher le bas de l'image
			if (!Up) { Worst = std::max(Worst, O); for (float Wide : { 1.6f, 16 / 9.f, 21 / 9.f }) if (!Shown(V, B.Off + FVec{ 0, 0, 80 }, Wide)) { char M[64]; std::snprintf(M, 64, "%s, ecran %.2f", Name(S), Wide); Check(false, "le heros sort de l'image", M, T); } }
			Check(V.Eye.Z > 40, "la camera est sous le sol", Name(S), T); Check(Eyes(S, T) >= 0 && Eyes(S, T) <= 1, "paupieres", Name(S), T);
			const float Z = Veil(S, T).A; Check(Z >= 0 && Z <= 1, "voile", Name(S), T);
			P = V; Q = B;
		}
		std::printf("%-8s %s  %4.1f s, heros a %2.0f degres du milieu au pire, camera %4.0f cm/s, heros %4.0f cm/s, roulis %3.1f degres/s\n", Name(S), Calm ? "calme" : "vif  ", L, Worst, Fast, Hero, Roll);
		if (Calm) Check(Roll < 15, "trop de roulis en mode calme", Name(S), Roll);
		if (Inside(S)) { Check(Fast < 700, "camera brusque", Name(S), Fast); Check(Hero < 600, "heros brusque", Name(S), Hero); Check(Roll < 12, "roulis brusque", Name(S), Roll); }
	}
	// d'un moment à l'autre, la caméra ne saute que derrière un voile ou des paupières fermées
	for (int K = 0; K < int(EStep::Fall); ++K)
	{
		const EStep S = EStep(K), Z = EStep(K + 1); if (Playable(S) || Playable(Z)) continue;
		const bool Hidden = (Eyes(S, Length(S)) < 0.05f || Veil(S, Length(S)).A > 0.95f) && (Eyes(Z, 0) < 0.05f || Veil(Z, 0).A > 0.95f);
		Check(Hidden || Len(Less(View(S, Length(S), false).Eye, View(Z, 0, false).Eye)) < 5, "coupure visible apres", Name(S));
	}
	for (EStep S : { EStep::Rise, EStep::Lift }) Check(Len(Less(View(S, S == EStep::Lift ? 0 : Length(S), false).Eye, GameView().Eye)) < 5, "ne rejoint pas la vue de jeu", Name(S));
	// aspiré : il va vers le milieu, sans jamais grossir à l'écran, dans la tour puis dans le tube
	for (EStep S : { EStep::Aspire, EStep::Waves })
	{
		float Near = 0; const bool bSky = S == EStep::Aspire; const float End = bSky ? 5.4f : 10.4f;
		for (float T = bSky ? 2.4f : 0; T < End; T += 1 / 60.f)
		{
			const FView V = View(S, T, false); const FVec H = Body(S, T).Off + FVec{ 0, 0, 80 }; const float D = Len(Less(H, V.Eye));
			Check(D > Near - 2, "il revient vers la camera", Name(S), T); Near = std::max(Near, D);
			if (!bSky) Check(Off(V, NightBall(T)) < 2, "le bout du tube quitte le milieu de l'ecran", "", T);
		}
		const FView V = View(S, End, false); const float He = Off(V, Body(S, End).Off + FVec{ 0, 0, 80 }), Bout = Off(V, bSky ? Mouth(S, End).Place : NightBall(End));
		std::printf("aspire, %s : a la fin, lui a %.1f et le bout a %.1f degres du milieu, %.0f cm\n", Name(S), He, Bout, Near); Check(He < 5 && Bout < 5, "il n'arrive pas au milieu", Name(S), He);
	}
	// la nuit, au bout du tube : la caméra n'y entre jamais, et à la fin elle remplit l'image jusqu'aux coins
	for (float T = 0; T <= 12; T += 1 / 60.f) for (int Calm = 0; Calm < 2; ++Calm)
	{
		const FView V = View(EStep::Waves, T, Calm); const float D = Len(Less(NightBall(T), V.Eye)); Check(D > NightR + 40, "la camera entre dans la nuit", "", T);
		const float Edge = std::asin(std::min(1.f, NightR * 0.98f / D)) * 180 / Pi - Off(V, NightBall(T)), Corner = std::atan(std::tan(V.Fov * Pi / 360) * std::hypot(1.f, 1 / 1.6f)) * 180 / Pi;
		if (T > 11.95f) Check(Edge > Corner + 2, "la nuit ne remplit pas l'image", "", Edge - Corner);
	}
	// la page blanche : le décor ne saute pas, laisse la place de marcher et ne passe pas devant la caméra
	for (int I = 0; I < PropCount; ++I)
	{
		const FProp& O = Props[I]; const float D = std::hypot(O.Side, O.Ahead), R = O.Size * 50; const FPropPose Q = PropPose(I, -100, 0); FPropPose P = PropPose(I, 0, 100);
		if (!O.bBorn) Check(std::hypot(Q.Place.X, Q.Place.Y) - R > IslandR, "le decor blanc empiete sur la place", O.Model, D); else Check(Q.High == 0, "visible trop tot", O.Model, D);
		for (float T = 0; T <= Length(EStep::Lift); T += 1 / 60.f)
		{
			const FPropPose B = PropPose(I, T, 100 + T); Check(Len(Less(B.Place, P.Place)) < 12 && std::abs(B.High - P.High) < 0.05f, "un decor saute", O.Model, T); P = B;
			const FVec E = Spot + View(EStep::Lift, T, false).Eye; Check(std::hypot(E.X - B.Place.X, E.Y - B.Place.Y) > R * 0.7f || B.High < 0.01f || E.Z > 2 * R + 60, "un decor sur la camera", O.Model, T);
		}
		Check(WaveAt(D) < 13.9f || WaveRadius(EStep::Lift, 13.7f) > D * 1.45f, "pas encore colore quand le voile arrive", O.Model, D); Check(!O.bBorn || P.High > 0.6f || D > 40, "pas fini de sortir du sol", O.Model, P.High);
	}
	{
		float P = WaveRadius(EStep::Lift, 0); for (float T = 0; T < 14; T += 1 / 60.f) { const float R = WaveRadius(EStep::Lift, T); Check(R >= P, "la couleur recule", "", T); P = R; }
		std::printf("couleur : %.0f m quand le voile arrive\n", WaveRadius(EStep::Lift, 13.7f));
	}
	Check(Lumps <= 48 && Drops <= Lumps && Dreams <= Lumps, "plus de boules que le jeu n'en cree");
	for (float T = 0; T < 60; T += 1 / 60.f) for (int I = 0; I < Lumps; ++I)
	{
		const FBall B = Lump(I, T), C = Lump(I, T + 1 / 60.f); if (B.R > 1 && C.R > 1) Check(Len(Less(B.P, C.P)) < 8, "un morceau de pate saute", "", T);
		const FBall D = Bubble(I, T), E = Bubble(I, T + 1 / 60.f); if (D.R > 1 && E.R > 1) Check(Len(Less(D.P, E.P)) < 5, "une bulle saute", "", T);
		if (I < Drops && T < 14.5f) { const FBall F = Drop(I, T), G = Drop(I, T + 1 / 60.f); if (F.R > 1 && G.R > 1) Check(Len(Less(F.P, G.P)) < 14, "une goutte saute", "", T); }
	}
	for (int I = 0; I < PickCount; ++I)
	{
		const FVec P = PickPlace(I); Check(std::hypot(P.X, P.Y) < IslandR - 60, "boule hors du plateau"); Check(std::hypot(P.X - TablePlace.X, P.Y - TablePlace.Y) > 130, "boule sous la table");
		Check(std::hypot(P.X, P.Y) > 250, "boule sous le heros"); for (int J = 0; J < I; ++J) { const FVec O = PickPlace(J); Check(std::hypot(P.X - O.X, P.Y - O.Y) > 150, "boules trop proches"); }
	}
	for (int I = 0; I < Dreams; ++I) { FBall P = Dream(I, 1.81f); for (float T = 1.81f; T < 18.3f; T += 1 / 60.f) { const FBall B = Dream(I, T); Check(Len(Less(B.P, P.P)) < 60, "une boule du reve saute", "", T); Check(B.P.Z > 60, "boule du reve trop basse", "", T); P = B; } }
	// uni : une seule fois couché, puis debout ; rien ne lui reprend la main avant l'arme ; paupières et voiles s'ouvrent et se ferment une seule fois, sans clignement ni éclair
	{
		int Beds = 0, Blinks = 0; float Lie = 0, Shut = 0, Slope = 0; bool Dark = false; const char* Where = "";
		for (int K = 0; K < int(EStep::Done); ++K)
		{
			const EStep S = EStep(K); const float L = Length(S) > 0 ? Length(S) : 1;
			for (float T = 0; T < L; T += 1 / 60.f)
			{
				const float Down = Body(S, T).Lying, Hide = std::max(1 - Eyes(S, T), Veil(S, T).A), Step = std::abs(Hide - Shut);
				if (Down > 0.5f && Lie <= 0.5f) ++Beds;
				if (Step > Slope) { Slope = Step; Where = Name(S); }
				if (Hide > 0.95f && !Dark) { Dark = true; ++Blinks; } else if (Hide < 0.05f) Dark = false;
				Check(!Dark || Hide > 0.02f, "eclair", Name(S), T); Check(!Playable(S) || (Down == 0 && Hide == 0), "le joueur commande couche ou sans voir", Name(S), T);
				Lie = Down; Shut = Hide;
			}
		}
		std::printf("uni : couche %d fois, image couverte %d fois, au plus %.3f par image (%s)\n", Beds, Blinks, Slope, Where);
		Check(Beds == 1, "couche plus d'une fois"); Check(Blinks == 5, "une couverture de trop", "", float(Blinks)); Check(Slope < 0.05f, "un voile ou des paupieres brusques", Where, Slope);
	}
	// le même déroulement que Tick, avec des images très longues à chaque changement de lieu et un moment passé n'importe quand : jamais d'éclair
	for (int Try = 0; Try < 400; ++Try)
	{
		const int Skip = Try ? int(Rnd(Try) * 9) : -1; const float When = Rnd(Try + 1000) * (Skip >= 0 ? std::max(1.f, Length(EStep(Skip))) : 1);
		FCover O; int Fresh = 3; float T = 0; bool bSkip = false; int K = 0; O.Move(EStep(0), 0, 0, false);
		for (int Frame = 0; K < int(EStep::Done) && Frame < 9000; ++Frame)
		{
			const EStep S = EStep(K); const FCover P = O; const float Dt = Fresh == 3 && K ? 0.2f + Rnd(Try * 7 + K) : 1 / 60.f; const bool bFresh = Fresh > 0; if (bFresh) --Fresh;
			if (K == Skip && T > When && !Playable(S)) bSkip = true;
			const float Shut = 1 - Eyes(S, T);
			T += bFresh ? std::min(Dt, 1 / 30.f) : Dt * (bSkip && Rushed(S) ? 4 : 1); O.Move(S, T, Dt, bSkip);
			if (bSkip && !Rushed(S) && O.Full()) T = std::max(T, Length(S) - 0.001f);
			if (Shut < 0.98f) { Check(std::abs(O.A - P.A) < 0.09f, "le voile saute", Name(S), T); if (P.A > 0.03f) Check(std::abs(O.R - P.R) + std::abs(O.G - P.G) + std::abs(O.B - P.B) < 300, "le voile change de couleur d'un coup", Name(S), T); }
			if (T < (Length(S) > 0 ? Length(S) : 1)) continue;
			const bool bCut = !Playable(S) && !Playable(EStep(K + 1)); if (K + 1 == int(EStep::Done)) break;
			if (bCut) Check(1 - Eyes(S, T) > 0.95f || O.A > 0.95f, "coupure visible", Name(S), T);
			if (bCut && Eyes(EStep(K + 1), 0) < 0.05f && Eyes(S, T) > 0.05f) Check(std::abs(O.R - LidColor.R) + std::abs(O.G - LidColor.G) + std::abs(O.B - LidColor.B) < 8, "le voile n'a pas la couleur des paupieres", Name(S), T);
			const FCover Q = O; ++K; T = 0; bSkip = false; Fresh = Playable(EStep(K)) || EStep(K) == EStep::Lift ? 0 : 3; O.Move(EStep(K), 0, 0, false);
			if (Q.A > 0.03f && Eyes(EStep(K), 0) > 0.02f) Check(std::abs(O.A - Q.A) < 0.09f && std::abs(O.R - Q.R) < 20, "eclair au changement", Name(EStep(K)), O.A - Q.A);
		}
		Check(K == int(EStep::Fall), "le passage ne finit pas");
	}
	for (const FProp& O : Props) if (O.bBorn) Check(std::hypot(Spot.X + O.Ahead * 100 - TablePlace.X, Spot.Y + O.Side * 100 - TablePlace.Y) > 175 + O.Size * 50, "un decor sortirait du sol sous lui", O.Model);
	// la musique tombe juste
	Check(std::abs(MusicAt(EStep::Lift, MusicFirstColor) - MusicFirstColor) < 0.01f && std::abs(MusicAt(EStep::Fall, LandAt) - MusicBoom) < 0.01f, "la musique ne tombe pas juste");
	std::printf(Bad ? "%d ERREURS\n" : "TOUT EST BON\n", Bad); return Bad ? 1 : 0;
}
