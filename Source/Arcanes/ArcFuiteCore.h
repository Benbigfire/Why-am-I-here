// L'arrivée au village : les habitants se sauvent, sans dépendance à Unreal (Outils/ApercuVillage vérifie et dessine la même chose).
// Chacun a son chemin, calculé une fois pour toutes sur le plan de la rue : où il en est ne dépend que du temps, toutes les
// machines voient donc la même fuite. L'un d'eux s'arrête devant les héros, dit sa phrase, et repart. Affichage : ArcFuite.
#pragma once

#include "ArcTroupeCore.h"
#include "ArcVillageCore.h"

#include <vector>

namespace ArcFuite
{
	using ArcMap::FMap;
	using ArcMap::FPt;

	// ----- Réglages (cm, s) -----
	/** Ce que crie celui qui s'arrête. Rien de plus : on ne sait pas encore qui est revenu. */
	constexpr const char* Cry = "Oh mon Dieu… ils sont revenus !";
	constexpr float CryStop = 2.9f;        // il reprend son souffle, crie, regarde derrière lui
	constexpr float CrySay = 0.7f;         // quand il parle, après s'être arrêté
	constexpr float Lane = 330.f;          // on passe à côté des héros, sous le portail
	constexpr float Gone = -7200.f;        // derrière la caméra
	constexpr float Body = 45.f;
	constexpr float CryAt = 6.1f;          // il s'arrête quand la caméra est sur lui
	constexpr float FirstGo = -4.f;        // personne n'est parti plus tôt : parti de loin, on court plus vite

	struct FRunner
	{
		const char* Model = "";
		float Wait = 0, Pace = 400;        // quand il part, depuis le début de la scène, parfois avant ; vitesse
		bool bCries = false;               // il s'arrête devant les héros
		bool bIndoors = false;             // il sort d'un bâtiment : on ne le voit pas avant
		int Door = 0;                      // il finit par s'enfermer dans ce bâtiment ; 0 : il quitte le village
		std::vector<FPt> Path;
		std::vector<float> At;             // distance depuis le départ, à chaque point
		float StopAt = -1;                 // distance de l'arrêt

		float Long() const { return At.empty() ? 0.f : At.back(); }
		/** Secondes, depuis le début de la scène, où il s'arrête ; puis où il a disparu. */
		float StopTime() const { return Wait + StopAt / Pace; }
		float End() const { return Wait + Long() / Pace + (StopAt >= 0 ? CryStop : 0.f); }
	};

	struct FWhere { FPt P; float Yaw = 180, Run = 1, Stop = -1; bool bShown = false; }; // Run : 0 arrêté, 1 en courant ; Stop : secondes depuis son arrêt

	/** Le chemin à pied d'un point à l'autre, sans rien traverser. Faux s'il se coince. */
	inline bool Walk(const FMap& M, ArcMap::FNav& Nav, FPt P, FPt To, std::vector<FPt>& Out)
	{
		float Since = 1e9f;
		for (int k = 0; k < 1500; ++k)
		{
			if (std::hypot(P.X - To.X, P.Y - To.Y) < 60.f) { Out.push_back(To); return true; }
			const FPt A = Nav.Steer(P, To, Body);
			const float A0 = std::atan2(A.Y - P.Y, A.X - P.X);
			bool bMoved = false;
			for (const float O : { 0.f, 0.35f, -0.35f, 0.7f, -0.7f, 1.05f, -1.05f, 1.4f, -1.4f })
			{
				const FPt Q{ P.X + std::cos(A0 + O) * 14.f * std::cos(O), P.Y + std::sin(A0 + O) * 14.f * std::cos(O) };
				if (!M.Free(Q.X, Q.Y, Body)) continue;
				P = Q; Since += 14.f; bMoved = true;
				break;
			}
			if (!bMoved) return false;
			if (Since > 90.f) { Out.push_back(P); Since = 0; }
		}
		return false;
	}

	inline FWhere Where(const FRunner& R, float T);
	inline std::vector<ArcVillage::FShot> Shots(const FMap& M);
	constexpr float EyeRoom = 150.f;       // la place laissée autour de la caméra quand elle est à hauteur d'homme

	/** Passe-t-il dans la caméra ? */
	inline bool HitsEye(const FRunner& R, const std::vector<ArcVillage::FShot>& Views)
	{
		float Start = 0;
		for (const ArcVillage::FShot& V : Views)
		{
			if (V.To[2] < 260.f) for (float T = 0; T <= V.Time; T += 0.04f)
			{
				const FWhere W = Where(R, Start + T);
				const float K = T / V.Time;
				if (W.bShown && std::hypot(W.P.X - V.From[0] - (V.To[0] - V.From[0]) * K, W.P.Y - V.From[1] - (V.To[1] - V.From[1]) * K) < EyeRoom) return true;
			}
			Start += V.Time;
		}
		return false;
	}

	/** Tous ceux qui se sauvent. Celui dont le chemin ne passe pas reste chez lui. */
	inline std::vector<FRunner> Plan(const FMap& M)
	{
		using namespace ArcVillage;
		std::vector<FRunner> Out;
		ArcMap::FNav Nav; // le même calcul que pour les monstres
		Nav.Build(M);
		const std::vector<ArcVillage::FShot> Views = Shots(M);
		const auto Door = [&](int Room) { const FPt F = M.Gates[Room - 1].Front; return F; };
		// Pass : quand il arrive à la hauteur des héros, ou devant sa porte
		const auto Add = [&](const char* Model, FPt From, int Home, float Pass, float Pace, float Y, bool bCries = false)
		{
			FRunner R;
			R.Model = Model; R.Pace = Pace; R.Door = Home; R.bCries = bCries;
			// d'une place libre, tout près de celle qu'on voulait
			for (int k = 0; k < 40 && !M.Free(From.X, From.Y, Body); ++k) From = { From.X + 37.f, From.Y * 0.93f };
			for (const ArcMap::FGate& G : M.Gates) R.bIndoors |= std::hypot(G.Front.X - From.X, G.Front.Y - From.Y) < 60.f;
			R.Path.push_back(From);
			bool bOk = true;
			FPt Stop;
			if (bCries)
			{
				Stop = { M.Hero.X + 330.f, 20.f };
				bOk = Walk(M, Nav, From, Stop, R.Path);
			}
			const FPt Last = R.Path.back();
			if (Home > 0) { bOk = bOk && Walk(M, Nav, Last, Door(Home), R.Path); R.Path.push_back(M.Gates[Home - 1].P); }
			else
			{
				// il s'écarte bien avant les héros
				FPt Aside{ M.Hero.X + (bCries ? 230.f : 750.f), Y };
				for (int k = 1; k < 24 && !M.Free(Aside.X, Aside.Y, Body + 8.f); ++k) Aside.Y = Y + (k & 1 ? 22.f : -22.f) * k; // un tonneau à cet endroit : juste à côté
				bOk = bOk && Walk(M, Nav, Last, Aside, R.Path) && Walk(M, Nav, Aside, { M.Hero.X - 60.f, Y }, R.Path);
				R.Path.push_back({ GateX, Y });
				R.Path.push_back({ Gone, Y * 1.7f });
			}
			if (!bOk) return;
			float L = 0;
			for (size_t i = 0; i < R.Path.size(); ++i)
			{
				if (i) L += std::hypot(R.Path[i].X - R.Path[i - 1].X, R.Path[i].Y - R.Path[i - 1].Y);
				R.At.push_back(L);
				if (bCries && R.StopAt < 0 && R.Path[i].X == Stop.X && R.Path[i].Y == Stop.Y) R.StopAt = L;
			}
			// parti juste assez tôt pour passer au bon moment
			const float Far = bCries ? R.StopAt : Home > 0 ? L : L - (M.Hero.X - Gone);
			const auto Leave = [&](float When) { R.Pace = std::max(Pace, Far / (When - FirstGo)); R.Wait = When - Far / R.Pace; };
			Leave(Pass);
			// s'il passait dans la caméra, un peu plus tôt ou un peu plus tard ; celui qui crie a son heure à lui
			if (!bCries && HitsEye(R, Views))
			{
				bool bClear = false;
				for (int k = 1; k <= 12 && !bClear; ++k) for (const float Way : { 1.f, -1.f })
				{
					Leave(Pass + Way * 0.2f * k);
					bClear = !HitsEye(R, Views);
					if (bClear) break;
				}
				if (!bClear) Leave(Pass);
			}
			Out.push_back(R);
		};
		// ceux qui sortent de la banque et du poste, où les bandits viennent d'entrer ; chacun reste de son côté : la caméra est au milieu
		const auto Along = [&](int Room, float More) { return SideOf(M, Room) > 0 ? Lane + 230.f + More * 0.5f : -Lane - 40.f - More; };
		Add("citoyen_dandy", Door(Bank), 0, 5.6f, 400, Along(Bank, 0));
		Add("citoyenne_poule", Door(Bank), 0, 7.6f, 380, Along(Bank, 110));
		Add("citoyen_gamin", Door(Sheriff), 0, 6.3f, 470, Along(Sheriff, 60));
		// ceux qui étaient dans la rue
		Add("citoyen_fermier", { -1500, 60 }, 0, CryAt, 460, -Lane, true);
		Add("citoyenne_vachere", { -1300, -260 }, 0, 6.6f, 410, -Lane - 90);
		Add("citoyen_cuisinier", { -900, 330 }, 0, 7.1f, 420, Lane + 230);
		Add("citoyenne_mamie", { 900, -90 }, 0, 8.3f, 690, -Lane - 60);    // la plus rapide de tous
		// et ceux qui s'enferment chez eux
		Add("citoyen_croquemort", { M.Gates[Coffins - 1].Front.X + 900.f, 120 }, Coffins, 4.9f, 360, 0);
		Add("citoyen_mineur", { M.Gates[Store - 1].Front.X + 700.f, -80 }, Store, 5.2f, 380, 0);
		return Out;
	}

	/** Où il en est, T secondes après le début. */
	inline FWhere Where(const FRunner& R, float T)
	{
		FWhere W;
		float D = std::max(0.f, T - R.Wait) * R.Pace;
		if (R.StopAt >= 0 && D > R.StopAt)
		{
			const float S = T - R.StopTime();
			if (S < CryStop) { W.Stop = S; W.Run = 0; D = R.StopAt; }
			else D = R.StopAt + (S - CryStop) * R.Pace;
		}
		W.bShown = T < R.End() && (T >= R.Wait || !R.bIndoors);
		if (T < R.Wait) W.Run = 0;
		size_t i = 1;
		while (i + 1 < R.At.size() && R.At[i] < D) ++i;
		const FPt &A = R.Path[i - 1], &B = R.Path[i];
		const float K = std::clamp((D - R.At[i - 1]) / std::max(1.f, R.At[i] - R.At[i - 1]), 0.f, 1.f);
		W.P = { A.X + (B.X - A.X) * K, A.Y + (B.Y - A.Y) * K };
		// il regarde un peu plus loin sur son chemin : pas d'à-coup à chaque point
		size_t j = i;
		while (j + 1 < R.At.size() && R.At[j] < D + 140.f && !(R.StopAt >= 0 && D <= R.StopAt && R.At[j] >= R.StopAt)) ++j;
		const FPt& C = R.Path[j];
		if (std::hypot(C.X - W.P.X, C.Y - W.P.Y) > 5.f) W.Yaw = std::atan2(C.Y - W.P.Y, C.X - W.P.X) * 57.29578f;
		if (W.Stop >= 0) W.Yaw = 180.f; // face aux héros
		return W;
	}

	/** Ses gestes. */
	inline ArcTroupe::FShow Show(const FRunner& R, const FWhere& W, float T)
	{
		using ArcTroupe::Hold;
		ArcTroupe::FShow O;
		O.Face = ArcTroupe::FacePeur;
		if (W.Stop >= 0)
		{
			// plié en deux, il souffle ; il lève les bras et crie ; il regarde derrière lui, et repart
			const float S = W.Stop, Puff = Hold(-0.3f, CrySay, 0.25f, S), Yell = Hold(CrySay - 0.1f, 2.2f, 0.16f, S), Back = Hold(2.1f, CryStop + 0.3f, 0.2f, S);
			const float Shake = std::sin(S * 31.f);
			O.Body.Pitch = -24 * Puff + 5 * Yell; O.Head.Pitch = -10 * Puff + 9 * Yell; O.Head.Yaw = 78 * Back;
			O.Left.Pitch = 34 * Puff + 148 * Yell + 8 * Shake * Yell; O.Right.Pitch = 34 * Puff + 148 * Yell - 8 * Shake * Yell;
			O.Left.Roll = -20 * Yell; O.Right.Roll = 20 * Yell;
			O.Hat.U = 16 * Hold(CrySay - 0.1f, 1.1f, 0.12f, S);
			O.Up = 3 * Puff * std::sin(S * 14.f);
			return O;
		}
		if (W.Run <= 0) { O.Body.Pitch = 2 * std::sin(T * 9.f); O.Head.Yaw = 40 * std::sin(T * 5.f); return O; } // il a entendu quelque chose
		// les bras en l'air, les jambes sous le menton
		const float A = (T - R.Wait) * (R.Pace / 34.f), S = std::sin(A), C = std::cos(A);
		O.FootL.F = 27 * S; O.FootL.U = 15 * std::max(0.f, C); O.FootL.Pitch = -26 * C;
		O.FootR.F = -27 * S; O.FootR.U = 15 * std::max(0.f, -C); O.FootR.Pitch = 26 * C;
		O.Up = 7 * std::fabs(C);
		O.Body.Pitch = -11; O.Body.Roll = 5 * S;
		O.Left.Pitch = 142 + 26 * S; O.Right.Pitch = 142 - 26 * S; O.Left.Roll = -14; O.Right.Roll = 14;
		O.Head.Pitch = 8; O.Head.Yaw = 9 * std::sin(A * 0.5f);
		O.Hat.U = 5 * std::fabs(S);
		return O;
	}

	/** Les plans de l'arrivée : le portail et son nom, la rue qui se vide, celui qui s'arrête, puis plus personne. */
	inline std::vector<ArcVillage::FShot> Shots(const FMap& M)
	{
		const float H = M.Hero.X;
		return {
			{ 2.8f, { -5350, -330, 150 }, { -5120, -230, 175 }, { ArcVillage::GateX, 0, 590 }, { ArcVillage::GateX, 0, 500 }, 58, 52, 0 },
			{ 2.6f, { H + 420, 120, 125 }, { H + 360, 100, 140 }, { -1500, -60, 130 }, { -1700, -40, 125 }, 44, 36, 0 },
			{ 3.7f, { H + 60, 400, 150 }, { H + 110, 300, 145 }, { H + 340, 0, 108 }, { H + 330, 20, 122 }, 46, 36, 0 },
			{ 2.4f, { H - 700, -110, 330 }, { H - 880, -90, 400 }, { H + 1300, 0, 110 }, { H + 1300, 0, 110 }, 54, 54, 0 } };
	}
}
