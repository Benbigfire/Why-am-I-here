// La parade du guerrier : quand le bouclier arrête un coup, et à quel prix.
// Aucune dépendance à Unreal : se compile avec g++ seul (Outils/ApercuParade), l'essai mesure donc la règle du jeu.
//
// Une seule touche. Tenue : le bouclier arrête tout ce qui vient de devant, contre de la rage.
// Pressée juste avant le coup : parade parfaite, rien ne passe, l'attaquant est sonné et le tir repart chez son tireur.
#pragma once

namespace ArcGuard
{
	/** Réglages retenus par comparaison de versions (Outils/ApercuParade). */
	struct FTuning
	{
		float Window = 0.22f;      // secondes après l'appui où la parade est parfaite
		float ArcDeg = 210.f;      // largeur couverte devant soi
		float Leak = 0.f;          // part des dégâts qui passe quand on bloque
		float RageCost = 140.f;    // rage perdue pour un coup bloqué qui aurait pris toute la vie
		float ParryRage = 15.f;    // rage gagnée par une parade parfaite
		float Reflect = 2.5f;      // force d'un tir renvoyé
		float Stun = 1.1f;         // l'attaquant reste sonné
		float Move = 0.6f;         // allure quand le bouclier est levé
		float Retry = 0.4f;        // appuyer sans arrêt ne donne pas de parade parfaite : délai après un essai raté
		float Chain = 0.15f;       // les coups qui arrivent ensemble sont parés ensemble
		float BreakStun = 0.8f;    // plus de rage : la garde se brise
	};

	enum class EResult : unsigned char { Passe, Bloque, Pare, Brise };

	struct FGuard
	{
		/** T : temps du jeu en secondes. */
		void Press(double T, const FTuning& R);
		void Release() { bHeld = false; }
		bool IsHeld() const { return bHeld; }
		/** Un coup arrive. AngleDeg : écart entre le regard et le coup. Share : dégâts du coup sur la vie totale. Rage est modifiée. */
		EResult Receive(double T, float AngleDeg, float Share, float& Rage, float MaxRage, const FTuning& R);
		/** La parade parfaite est possible à cet instant. */
		bool IsPerfect(double T) const { return bHeld && (T <= PerfectUntil || T <= ChainUntil); }

	private:
		bool bHeld = false;
		double PerfectUntil = -10.0;
		double ChainUntil = -10.0;
		double LastTry = -10.0;    // dernier appui qui n'a encore rien paré
	};
}
