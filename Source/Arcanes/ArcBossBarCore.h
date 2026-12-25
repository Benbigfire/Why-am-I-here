// Barres de vie des boss : quelle image, où, avec quel angle. Calcul en C++ pur, sans Unreal, pour que l'aperçu
// (Outils/ApercuBarres) montre exactement ce que le jeu dessine. Dessin dans Unreal : ArcHUDBoss.cpp.
// Unité : un pixel d'un écran de 1080 de haut. Origine : le centre de la barre. Y vers le bas, angles dans le sens horaire.
#pragma once

namespace ArcBossBar
{
	enum class ETheme : unsigned char { Aucun, Matriarche, Micacael, Forge, Conservateur, Vorgath, Nombre };

	/** Ce que le combat dit de lui à chaque image. */
	struct FInput
	{
		ETheme Theme = ETheme::Aucun;
		float Pct = 1.f;       // vie, de 0 à 1
		bool bExposed = true;  // pieuvre à la surface, dragon au sol : c'est le moment de frapper
		bool bFury = false;    // deuxième phase de Micacaël
	};

	/** Une image à dessiner. Px, Py : centre de rotation, en fraction de l'image. U0 > U1 : image retournée. */
	struct FQuad
	{
		int Image = -1;
		float X = 0, Y = 0, W = 0, H = 0;
		float U0 = 0, V0 = 0, U1 = 1, V1 = 1;
		float Angle = 0, Px = 0.5f, Py = 0.5f;
		float R = 1, G = 1, B = 1, A = 1;
	};

	const char* ImageName(int Image); // « T_Boss_vorgath_cadre »
	int NumImages();
	/** Vrai si cette image sert à ce boss : pour la charger avant le combat. */
	bool ImageBelongsTo(int Image, ETheme Theme);

	/** Place occupée autour du centre de la barre. */
	constexpr float HalfWidth = 480.f, Above = 112.f;

	class FBar
	{
	public:
		/** Le boss est là. */
		void Update(const FInput& In, float Dt);
		/** Il vient de tomber : la barre joue sa mort toute seule. */
		void Die();
		void Reset() { *this = FBar(); }
		bool IsVisible() const { return In.Theme != ETheme::Aucun; }
		bool IsDying() const { return DeadAge >= 0.f; }
		/** Barre sans boss vivant : fait avancer la mort. */
		void UpdateDeath(float Dt);
		/** Opacité générale, aussi pour les textes. */
		float Alpha() const;
		void Draw();

		static constexpr int MaxQuads = 64;
		FQuad Quads[MaxQuads];
		int Num = 0;

	private:
		struct FPut { float X = 0, Y = 0, Angle = 0, Sx = 1, Sy = 1, A = 1, Tint = 1, ClipY = 1e9f; };
		void Put(const char* Name, const FPut& P);
		void Advance(float Dt);
		void Fill();
		/** Barre pleine ou vide : pas de bout de matière à montrer. */
		bool HasEnd() const { return Shown > 0.01f && Shown < 0.985f; }
		void Face(const char* Set, FPut P);
		void Grain(const char* Name, int I, int Count, float X, float Y, float Rise, float Spread, float Life, float Size);
		void Matriarche();
		void Micacael();
		void Forge();
		void Conservateur();
		void Vorgath();

		FInput In;
		float Age = 0.f;
		float Shown = 1.f;      // vie affichée
		float Trail = 1.f;      // ce qui vient d'être perdu, en clair
		float TrailWait = 0.f;
		float Recent = 0.f;     // vie perdue depuis peu
		float HurtAge = 10.f;   // depuis la dernière grimace
		float StrikeAge = 10.f; // dernier coup de marteau
		float Open = 1.f;       // 1 = à découvert
		float FuryAge = -1.f;
		float DeadAge = -1.f;
		float Scroll = 0.f;     // la matière coule dans la barre
		float Flap = 0.f;
		float Swing = 0.f, SwingV = 0.f; // tableau pendu à son clou
		float EndX = 0.f;       // bout de la vie
		float OffY = 0.f;
	};
}
