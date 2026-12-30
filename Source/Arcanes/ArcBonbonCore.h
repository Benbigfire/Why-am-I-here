// Le bonbon magique : ses réglages et ses mouvements, sans Unreal (Outils/ApercuDistillerie les vérifie). La couleur du héros est dans
// Art/source/sucre.hlsl. Rien ne clignote : les couleurs glissent lentement, et l'effet s'éteint en fondu.
#pragma once

#include <algorithm>
#include <cmath>

namespace ArcBonbon
{
	constexpr float Seconds = 8.f;        // durée de l'effet ; un deuxième bonbon la remet au départ
	constexpr float FadeIn = 0.25f, FadeOut = 2.f;
	constexpr float Speed = 1.35f;        // vitesse de marche
	constexpr float Grow = 1.15f;         // taille du héros
	constexpr float Touch = 45.f;         // entre les deux corps : ce qu'il frôle s'envole
	constexpr float Damage = 34.f;        // par choc, au niveau 1
	constexpr float Blast = 900.f;        // vitesse à laquelle un ennemi est projeté
	constexpr float Again = 0.6f;         // avant de retoucher le même
	constexpr float Reach = 85.f;         // pour ramasser le bonbon
	constexpr float HueSpeed = 0.2f;      // tours de couleurs par seconde, comme dans sucre.hlsl

	/** 0 à 1 : la force de l'effet, T secondes après le bonbon. */
	inline float Force(float T, float Total = Seconds) { const float K = std::clamp(std::min(T / FadeIn, (Total - T) / FadeOut), 0.f, 1.f); return K * K * (3 - 2 * K); }

	constexpr int Colors = 6;
	/** Framboise, orange, jaune, vert, turquoise, violet : les mêmes que sucre.hlsl. Pas de rose vif, il annonce le danger. */
	constexpr float Candy[Colors][3] = { { 0.80f, 0.06f, 0.14f }, { 0.95f, 0.30f, 0.04f }, { 0.90f, 0.62f, 0.06f }, { 0.15f, 0.55f, 0.12f }, { 0.04f, 0.50f, 0.50f }, { 0.35f, 0.14f, 0.80f } };
	/** Glisse d'une couleur à l'autre. K : tours. */
	inline void Hue(float K, float Out[3])
	{
		const float S = (K - std::floor(K)) * Colors, F = S - std::floor(S);
		const int A = int(S) % Colors, B = (A + 1) % Colors;
		for (int c = 0; c < 3; ++c) Out[c] = Candy[A][c] + (Candy[B][c] - Candy[A][c]) * F;
	}

	// ----- La traînée : des miettes qui sautent derrière lui -----
	constexpr int Crumbs = 18;
	constexpr float CrumbEvery = 0.055f, CrumbLife = Crumbs * CrumbEvery * 0.95f;
	struct FCrumb { float X, Y, Z, Turn, Size; };
	inline float Rnd(int I, int K) { const float S = std::sin(I * 127.1f + K * 311.7f + 3.1f) * 43758.5453f; return S - std::floor(S); }
	/** La miette I, T secondes après être tombée de lui : place par rapport à ses pieds à ce moment-là. */
	inline FCrumb Crumb(int I, float T)
	{
		const float A = 6.2831853f * Rnd(I, 0), Out = 25.f + 40.f * Rnd(I, 1), Up = 130.f + 160.f * Rnd(I, 2), K = std::clamp(T / CrumbLife, 0.f, 1.f);
		return { std::cos(A) * Out * (1 + T), std::sin(A) * Out * (1 + T), std::max(5.f, 40.f + 70.f * Rnd(I, 3) + Up * T - 420.f * T * T), 360.f * Rnd(I, 4) + 420.f * T, (0.9f + 0.7f * Rnd(I, 5)) * std::min(1.f, (1 - K) / 0.4f) };
	}

	/** Le bonbon par terre : il flotte et tourne doucement. */
	inline float Float(float T) { return 38.f + 9.f * std::sin(T * 2.4f); }
	constexpr float Spin = 80.f;          // degrés par seconde
}
