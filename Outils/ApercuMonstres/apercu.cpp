// Aperçu hors Unreal : joue les animations avec le vrai code du jeu et écrit les poses, image par image.
// Compilation : g++ -std=c++17 -O1 -I../../Source/Arcanes apercu.cpp ../../Source/Arcanes/ArcMonsterAnimCore.cpp -o apercu
// Usage : ./apercu > poses.json ; puis rendu.js.
#include "ArcMonsterAnimCore.h"
#include "ArcDynamiteCore.h"
#include "ArcRideCore.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <vector>
using namespace ArcMAnim;

struct FEvent { float T; const char* What; float A; };
struct FScene { const char* Name; EKind Kind; const char* Model; float Length; std::vector<FEvent> Events; };

int main()
{
	const int Fps = 30;
	const float Sp[] = {470, 380, 340, 420, 430, 520, 330, 0, 0, 0};
	const float Wi[] = {.4f, .6f, .6f, .5f, .55f, .4f, .95f, .9f, 0, 0};
	const char* Mo[] = {"gobelin", "squelette", "armure", "follet", "mutant", "anguille", "ogre", "tentacule"};
	std::vector<FScene> Scenes;
	for (int K = 0; K < 8; ++K)
	{
		FScene S{Mo[K], EKind(K), Mo[K], 11.f, {}};
		S.Events = {{0.f, "vitesse", 0}, {2.4f, "vitesse", Sp[K]}, {4.6f, "vitesse", 0}, {4.9f, "attaque", Wi[K]}, {6.9f, "coup", 1}, {7.9f, "feu", 1}, {8.6f, "feu", 0}, {8.8f, "mort", 0}};
		if (K == 4 || K == 5) { S.Events.push_back({6.2f, "pouvoir", 0}); }
		Scenes.push_back(S);
	}
	Scenes.push_back({"pieuvre", EKind::Pieuvre, "pieuvre", 14.f, {{0, "immergee", 0}, {1.6f, "surface", 0}, {4.f, "invoque", 1}, {6.4f, "crache", 0.01f}, {7.6f, "encre", 0.01f}, {9.6f, "coup", 1}, {11.4f, "mort", 0}}});
	Scenes.push_back({"dragon", EKind::Dragon, "dragon", 19.f, {{0, "ciel", 0}, {1.6f, "soufflec", 1.3f}, {4.2f, "plonge", 0}, {4.9f, "sol", 0}, {7.f, "morsure", .7f}, {9.f, "queue", .9f}, {11.4f, "souffles", 1.f}, {13.8f, "coup", 1}, {14.8f, "monte", 0}, {16.1f, "ciel", 0}, {16.4f, "mort", 0}}});
	Scenes.push_back({"micacael", EKind::Micacael, "micacael", 15.2f, {{0, "vitesse", 300}, {2.2f, "merde", .8f}, {4.f, "nutella", .8f}, {5.6f, "vitesse", 0}, {6.1f, "poingg", .65f}, {6.75f, "poingd", .5f}, {8.4f, "cri", 1.7f}, {11.4f, "coup", 1}, {12.9f, "mue", 2.2f}}});
	Scenes.push_back({"micacael_volant", EKind::Micacael, "micacael_volant", 19.f, {{0, "colere", 0}, {1.4f, "vitesse", 435}, {2.6f, "merde", .6f}, {4.2f, "vitesse", 0}, {4.4f, "poingg", .65f}, {5.05f, "poingd", .5f}, {5.55f, "ecrase", .75f}, {7.6f, "tourbillon", 1.f}, {11.8f, "sonne", 1}, {13.8f, "sonne", 0}, {14.f, "cri", 1.7f}, {16.5f, "mort", 0}}});
	Scenes.push_back({"cavalier", EKind::Cavalier, "cavalier", 15.f, {{0, "vitesse", 0}, {1.4f, "vitesse", 330}, {3.2f, "vitesse", 0}, {3.4f, "charge", 1.15f}, {4.55f, "vitesse", 1250}, {5.8f, "vitesse", 0}, {5.8f, "fatigue", 0}, {8.f, "normal", 0}, {8.3f, "conedroite", .85f}, {10.f, "conegauche", .85f}, {11.8f, "coup", 1}, {12.6f, "chute", 2.f}}});
	Scenes.push_back({"chevalier", EKind::Cavalier, "chevalier", 11.f, {{0, "apied", 0}, {0, "vitesse", 0}, {1.4f, "vitesse", 130}, {4.f, "vitesse", 0}, {4.2f, "conedroite", .95f}, {5.9f, "sonne", 1}, {8.1f, "sonne", 0}, {8.4f, "coup", 1}, {9.2f, "mort", 0}}});
	Scenes.push_back({"cri", EKind::Cri, "cri", 9.f, {{0, "vitesse", 0}, {1.4f, "vitesse", 560}, {4.f, "vitesse", 0}, {4.1f, "hurle", .95f}, {6.2f, "coup", 1}, {7.f, "mort", 0}}});
	Scenes.push_back({"peintre_copie", EKind::Copie, "peintre_copie", 14.f, {{0, "vitesse", 0}, {1.2f, "vitesse", 380}, {3.f, "vitesse", 0}, {3.2f, "pinceau", .6f}, {5.f, "machoire", .95f}, {7.f, "jet", .8f}, {9.f, "protege", .7f}, {11.f, "coup", 1}, {12.f, "mort", 0}}});
	Scenes.push_back({"peintre", EKind::Peintre, "peintre", 14.f, {{0, "anime", 1.3f}, {3.2f, "colere2", .4f}, {5.6f, "saut", 1.8f}, {8.6f, "vitesse", 430}, {10.f, "vitesse", 0}, {10.1f, "pied", .5f}, {11.4f, "pinceau", .5f}, {12.4f, "mort", 0}}});

	Scenes.push_back({"maitre_forge", EKind::Forgeron, "maitre_forge", 15.f, {{0, "vitesse", 290}, {2.f, "vitesse", 0}, {2.2f, "balaieg", .85f}, {4.f, "balaied", .85f}, {5.8f, "marteau", 1.15f}, {8.3f, "piedface", 1.1f}, {10.6f, "enclume", 1.f}, {12.f, "coup", 1}, {12.6f, "mort", 0}}});
	Scenes.push_back({"maitre_forge_feu", EKind::Forgeron, "maitre_forge_feu", 9.f, {{0, "colere", 0}, {0, "vitesse", 450}, {2.f, "vitesse", 0}, {2.2f, "balaieg", .62f}, {3.4f, "balaied", .62f}, {4.8f, "marteau", .85f}, {7.f, "ragelave", 1.6f}}});

	for (const char* N : {"danseuse_morte", "danseur_mort"}) // serviteurs de la Danse macabre : vitesse et coup du gobelin
		Scenes.push_back({N, EKind::Danseur, N, 9.f, {{0, "vitesse", 0}, {3.6f, "vitesse", 540}, {5.6f, "vitesse", 0}, {5.7f, "attaque", .4f}, {7.f, "coup", 1}, {7.6f, "mort", 0}}});

	for (int K = 0; K < 3; ++K) // bandits du train, à pied puis en selle
	{
		const char* N[] = {"bandit_revolver", "bandit_fusil", "bandit_dynamite"}; const char* Se[] = {"bandit_revolver_selle", "bandit_fusil_selle", "bandit_dynamite_selle"};
		const EKind Es = EKind(int(EKind::BanditRevolver) + K); const float W[] = {.6f, .85f, .9f};
		Scenes.push_back({N[K], Es, N[K], 9.f, {{0, "vitesse", 0}, {1.8f, "vitesse", 390}, {3.4f, "vitesse", 0}, {3.6f, "attaque", W[K]}, {6.4f, "coup", 1}, {7.2f, "mort", 0}}});
		Scenes.push_back({K == 0 ? "bord_haut_revolver" : K == 1 ? "bord_haut_fusil" : "bord_haut_dynamite", Es, N[K], 2.6f, {{0, "bordhaut", 0}}});
		Scenes.push_back({K == 0 ? "bord_bas_revolver" : K == 1 ? "bord_bas_fusil" : "bord_bas_dynamite", Es, N[K], 1.9f, {{0, "bordbas", 0}}});
		Scenes.push_back({K == 0 ? "chariot_revolver" : K == 1 ? "chariot_fusil" : "chariot_dynamite", Es, N[K], 4.f, {{0, "chariot", 0}, {1.4f, "attaque", W[K]}}});
		Scenes.push_back({Se[K], Es, Se[K], 5.f, {{0, "selle", 0}, {1.4f, "attaque", W[K]}, {2.f, "selle", 80}, {4.f, "coup", 1}}});
	}

	printf("{");
	bool bFirst = true;
	for (const FScene& S : Scenes)
	{
		FAnimator A;
		A.Init(S.Kind, 7u + unsigned(S.Kind) * 31u);
		FInput In;
		In.Dt = 1.f / Fps;
		float Height = 0.f;
		if (S.Kind == EKind::Dragon) Height = 420.f;
		printf("%s\"%s\":{\"model\":\"%s\",\"frames\":[", bFirst ? "" : ",", S.Name, S.Model);
		bFirst = false;
		for (int F = 0; F < int(S.Length * Fps); ++F)
		{
			const float T = float(F) / Fps;
			for (const FEvent& E : S.Events)
			{
				if (!(E.T >= T - 0.001f && E.T < T + 1.f / Fps - 0.001f)) continue;
				auto Is = [&](const char* N) { return !strcmp(E.What, N); };
				if (Is("vitesse")) In.Speed = E.A;
				if (Is("selle")) { In.bRiding = true; In.Twist = E.A; }
				if (Is("bordhaut") || Is("bordbas")) { In.Leap = 0.f; In.bHighBoard = Is("bordhaut"); }
				if (Is("chariot")) In.bInCart = true;
				if (Is("attaque")) A.Play(EAct::Attaque, E.A);
				if (Is("pouvoir")) A.Play(EAct::Pouvoir, E.A);
				if (Is("coup")) A.Hurt(E.A);
				if (Is("feu")) In.bBurning = E.A > 0;
				if (Is("mort")) In.bDead = true;
				if (Is("immergee")) In.Boss = EBoss::Immergee;
				if (Is("surface")) In.Boss = EBoss::Surface;
				if (Is("invoque")) A.Play(EAct::PieuvreInvoque, E.A);
				if (Is("crache")) A.Play(EAct::PieuvreCrache, E.A);
				if (Is("encre")) A.Play(EAct::PieuvreEncre, E.A);
				if (Is("merde")) A.Play(EAct::MicaMerde, E.A);
				if (Is("nutella")) A.Play(EAct::MicaNutella, E.A);
				if (Is("poingg")) A.Play(EAct::MicaPoingG, E.A);
				if (Is("poingd")) A.Play(EAct::MicaPoingD, E.A);
				if (Is("ecrase")) A.Play(EAct::MicaEcrase, E.A);
				if (Is("cri")) A.Play(EAct::MicaCri, E.A);
				if (Is("mue")) A.Play(EAct::MicaMue, E.A);
				if (Is("tourbillon")) A.Play(EAct::MicaTourbillon, E.A);
				if (Is("colere")) In.Boss = EBoss::Colere;
				if (Is("sonne")) In.bStunned = E.A > 0;
				if (Is("fatigue")) In.Boss = EBoss::Fatigue;
				if (Is("normal")) In.Boss = EBoss::Normal;
				if (Is("apied")) In.Boss = EBoss::APied;
				if (Is("charge")) A.Play(EAct::CavCharge, E.A);
				if (Is("conegauche")) A.Play(EAct::CavConeG, E.A);
				if (Is("conedroite")) A.Play(EAct::CavConeD, E.A);
				if (Is("chute")) A.Play(EAct::CavChute, E.A);
				if (Is("hurle")) A.Play(EAct::CriHurle, E.A);
				if (Is("pinceau")) A.Play(EAct::PeintrePinceau, E.A);
				if (Is("machoire")) A.Play(EAct::PeintreMachoire, E.A);
				if (Is("jet")) A.Play(EAct::PeintreJet, E.A);
				if (Is("protege")) A.Play(EAct::PeintreProtege, E.A);
				if (Is("anime")) A.Play(EAct::PeintreAnime, E.A);
				if (Is("colere2")) A.Play(EAct::PeintreColere, E.A);
				if (Is("saut")) A.Play(EAct::PeintreSaut, E.A);
				if (Is("pied")) A.Play(EAct::PeintrePied, E.A);
				if (Is("balaieg")) A.Play(EAct::ForgeBalaieG, E.A);
				if (Is("balaied")) A.Play(EAct::ForgeBalaieD, E.A);
				if (Is("marteau")) A.Play(EAct::ForgeEcrase, E.A);
				if (Is("piedface")) A.Play(EAct::ForgePied, E.A);
				if (Is("enclume")) A.Play(EAct::ForgeEnclume, E.A);
				if (Is("ragelave")) A.Play(EAct::ForgeColere, E.A);
				if (Is("ciel")) In.Boss = EBoss::Ciel;
				if (Is("plonge")) In.Boss = EBoss::Plonge;
				if (Is("sol")) In.Boss = EBoss::Sol;
				if (Is("monte")) In.Boss = EBoss::Monte;
				if (Is("soufflec")) A.Play(EAct::DragonSouffleCiel, E.A);
				if (Is("morsure")) A.Play(EAct::DragonMorsure, E.A);
				if (Is("queue")) A.Play(EAct::DragonQueue, E.A);
				if (Is("souffles")) A.Play(EAct::DragonSouffleSol, E.A);
			}
			if (In.Boss == EBoss::Plonge || In.Boss == EBoss::Sol) Height = Height > 20.f ? Height - 20.f : 0.f;
			if (In.Boss == EBoss::Sol) Height = 0.f;
			if (In.Boss == EBoss::Monte) Height += 11.f;
			In.GroundDist = Height;
			if (In.bRiding) { const ArcGalop::FPose G = ArcGalop::At(T * ArcGalop::Hz); In.SeatZ = G.Rise; In.SeatPitch = G.Trunk; }
			if (In.bInCart) { const ArcRide::FJolt J = ArcRide::Jolt(T); In.SeatZ = J.Rise; In.SeatPitch = J.Pitch; }
			if (In.Leap >= 0.f) // le bord du wagon est à 200 cm au-dessus du sol de l'aperçu, ou à 60
			{
				In.Leap = T < ArcRide::Board(In.bHighBoard).End() + 0.4f ? T : -1.f;
				const ArcRide::FLeap M = ArcRide::LeapAt(T, In.bHighBoard);
				const float Top = In.bHighBoard ? 200.f : 60.f, Edge = In.bHighBoard ? Top - ArcRide::HangLow : Top;
				Height = Edge * M.Reach + M.Lob + (Top - Edge) * M.Up;
			}
			A.Update(In);
			const FPose& P = A.GetPose();
			printf("%s{\"f\":\"%s\",\"h\":%.1f,\"p\":[", F ? "," : "", FaceName(P.Face), Height);
			for (int I = 0; I < NbPieces; ++I)
			{
				const FPieceDelta& D = P.Pieces[I];
				printf("%s[%.2f,%.2f,%.2f,%.4f,%.4f,%.4f,%.4f,%.3f,%.3f,%.3f]", I ? "," : "", D.X, D.Y, D.Z, D.QX, D.QY, D.QZ, D.QW, D.SX, D.SY, D.SZ);
			}
			printf("]}");
		}
		printf("]}");
	}
	printf(",\"_noms\":[");
	for (int I = 0; I < NbPieces; ++I) printf("%s\"%s\"", I ? "," : "", PieceName(EPiece(I)));
	printf("]}\n");
	return 0;
}
