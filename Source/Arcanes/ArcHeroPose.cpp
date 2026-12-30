#include "ArcHeroPose.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace ArcHeroPose
{
	namespace Detail
	{
		constexpr float Pi = 3.14159265f;
		constexpr float Tau = 6.2831853f;

		float Clamp(float V, float A, float B) { return std::max(A, std::min(B, V)); }
		float Mix(float A, float B, float K) { return A + (B - A) * K; }
		float Smooth(float U) { U = Clamp(U, 0.f, 1.f); return U * U * (3.f - 2.f * U); }
		float Approach(float V, float Target, float Rate, float Dt) { return Mix(Target, V, std::exp(-Rate * Dt)); }
		float Wrap180(float A) { A = std::fmod(A + 180.f, 360.f); return (A < 0.f ? A + 360.f : A) - 180.f; }

		/** Hasard lisse et reproductible entre -1 et 1. */
		float Hash(int N) { const float V = std::sin(float(N) * 127.1f) * 43758.547f; return (V - std::floor(V)) * 2.f - 1.f; }
		float Noise(double T, int Seed)
		{
			const double F = std::floor(T);
			const int I = int(F) % 9973;
			return Mix(Hash(I + Seed * 131), Hash(I + 1 + Seed * 131), Smooth(float(T - F)));
		}

		float EaseValue(EEase E, float U)
		{
			U = Clamp(U, 0.f, 1.f);
			switch (E)
			{
			case Lineaire: return U;
			case Accelere: return U * U * U;
			case Freine: { const float V = 1.f - U; return 1.f - V * V * V; }
			case Depasse: { const float V = U - 1.f; return 1.f + 2.9f * V * V * V + 1.9f * V * V; }
			default: return Smooth(U);
			}
		}

		void Add(FJoint& A, const FJoint& B, float K)
		{
			A.X += B.X * K; A.Y += B.Y * K; A.Z += B.Z * K;
			A.P += B.P * K; A.W += B.W * K; A.R += B.R * K; A.S += B.S * K;
		}

		FJoint MixJoint(const FJoint& A, const FJoint& B, float K)
		{
			FJoint O;
			Add(O, A, 1.f - K);
			Add(O, B, K);
			return O;
		}

		FPose MixPose(const FPose& A, const FPose& B, float K)
		{
			FPose O;
			for (int i = 0; i < NumJoints; ++i) O.J[i] = MixJoint(A.J[i], B.J[i], K);
			O.Pivot = Mix(A.Pivot, B.Pivot, K);
			O.Shake = Mix(A.Shake, B.Shake, K);
			O.Weight = Mix(A.Weight, B.Weight, K);
			return O;
		}

		FRot Mul(const FRot& A, const FRot& B)
		{
			FRot O;
			O.W = A.W * B.W - A.X * B.X - A.Y * B.Y - A.Z * B.Z;
			O.X = A.W * B.X + A.X * B.W + A.Y * B.Z - A.Z * B.Y;
			O.Y = A.W * B.Y - A.X * B.Z + A.Y * B.W + A.Z * B.X;
			O.Z = A.W * B.Z + A.X * B.Y - A.Y * B.X + A.Z * B.W;
			return O;
		}

		FVec Rotate(const FRot& Q, const FVec& V)
		{
			const FVec T{ 2.f * (Q.Y * V.Z - Q.Z * V.Y), 2.f * (Q.Z * V.X - Q.X * V.Z), 2.f * (Q.X * V.Y - Q.Y * V.X) };
			return { V.X + Q.W * T.X + Q.Y * T.Z - Q.Z * T.Y, V.Y + Q.W * T.Y + Q.Z * T.X - Q.X * T.Z, V.Z + Q.W * T.Z + Q.X * T.Y - Q.Y * T.X };
		}

		/** Roulis, puis tangage, puis lacet. */
		FRot FromAngles(float P, float W, float R)
		{
			const float H = Pi / 360.f;
			const FRot Qw{ 0.f, 0.f, std::sin(W * H), std::cos(W * H) };
			const FRot Qp{ 0.f, std::sin(P * H), 0.f, std::cos(P * H) };
			const FRot Qr{ -std::sin(R * H), 0.f, 0.f, std::cos(R * H) };
			return Mul(Qw, Mul(Qp, Qr));
		}

		FVec ClayScale(float S)
		{
			const float Z = Clamp(1.f + S, 0.08f, 2.2f);
			const float XY = Clamp(1.f / std::sqrt(Z), 0.5f, 1.75f);
			return { XY, XY, Z };
		}

		// ----------------------------------------------------------------------------------------
		// Écriture des gestes : chaque image clé part de la précédente, on ne note que ce qui change.
		// ----------------------------------------------------------------------------------------
		struct FMaker
		{
			FClip C;

			FMaker() { C.Keys.push_back(FKey()); C.Keys[0].Pose.Weight = 1.f; }
			FKey& K() { return C.Keys.back(); }

			FMaker& At(float T, EEase E = Doux)
			{
				FKey N = K();
				N.T = T;
				N.Ease = E;
				N.Pose.Weight = 1.f;
				C.Keys.push_back(N);
				return *this;
			}
			FMaker& Rot(EJoint J, float P, float W, float R) { FJoint& A = K().Pose.J[J]; A.P = P; A.W = W; A.R = R; return *this; }
			FMaker& Pos(EJoint J, float X, float Y, float Z) { FJoint& A = K().Pose.J[J]; A.X = X; A.Y = Y; A.Z = Z; return *this; }
			FMaker& Sq(EJoint J, float S) { K().Pose.J[J].S = S; return *this; }
			/** Déplace le livre du nécromancien et le tourne autour de son propre dos, pas autour de l'épaule qui le porte. */
			FMaker& Tome(float X, float Y, float Z, float P, float W, float R)
			{
				const FVec L{ 27.f, 44.6f, 13.5f }, D = Rotate(FromAngles(P, W, R), L); // de l'épaule au dos du livre
				Pos(BrasG, X + L.X - D.X, Y + L.Y - D.Y, Z + L.Z - D.Z);
				return Rot(BrasG, P, W, R);
			}
			/** Le livre du nécromancien, en deux moitiés articulées au dos : 0 ouvert comme il le tient, 1 fermé, un peu moins de 0 à plat. */
			FMaker& Book(float Close)
			{
				const float A = 76.f * Close * Pi / 360.f, S = std::sin(A);
				for (int i = 0; i < 2; ++i)
				{
					const float D = i ? -S : S;
					const FRot Q{ 0.9397f * D, 0.f, 0.342f * D, std::cos(A) }; // le dos est penché de 20 degrés
					const float ToDeg = 180.f / Pi;
					FJoint& J = K().Pose.J[i ? Bouclier : Arme];
					J.P = std::asin(Clamp(2.f * (Q.W * Q.Y - Q.X * Q.Z), -1.f, 1.f)) * ToDeg;
					J.R = -std::atan2(2.f * (Q.W * Q.X + Q.Y * Q.Z), 1.f - 2.f * (Q.X * Q.X + Q.Y * Q.Y)) * ToDeg;
					J.W = std::atan2(2.f * (Q.W * Q.Z + Q.X * Q.Y), 1.f - 2.f * (Q.Y * Q.Y + Q.Z * Q.Z)) * ToDeg;
				}
				return *this;
			}
			FMaker& Pivot(float H) { K().Pose.Pivot = H; return *this; }
			FMaker& Shake(float Cm) { K().Pose.Shake = Cm; return *this; }
			FMaker& Face(EFace F) { K().Face = F; return *this; }
			FMaker& Hit() { C.Strike = K().T; return *this; }
			/** Retour au repos : l'attente ou la course reprend. */
			FMaker& Rest(float T, EEase E = Doux)
			{
				Unwind();
				FKey N;
				N.T = T;
				N.Ease = E;
				N.Face = K().Face;
				C.Keys.push_back(N);
				return *this;
			}
			/** Après un tour complet, ramène les angles entre -180 et 180 sans bouger. */
			FMaker& Unwind()
			{
				FKey N = K();
				for (FJoint& A : N.Pose.J) { A.P = Wrap180(A.P); A.W = Wrap180(A.W); A.R = Wrap180(A.R); }
				C.Keys.push_back(N);
				return *this;
			}
			FMaker& Legs() { C.bUsesLegs = true; return *this; }
			/** À partir d'ici, les jambes sont rendues à la course. */
			FMaker& Free() { C.LegsEnd = K().T; return *this; }
			FClip Hold() { C.bHold = true; C.bUsesLegs = true; return C; }
		};

		using FBank = std::map<std::string, std::vector<FClip>>;

		// Les temps notés avant l'impact ne donnent que l'enchaînement des poses : en jeu, l'élan est étiré sur la
		// préparation du sort (FArcAbility::Windup) et l'impact tombe quand l'effet part. Deux coups de suite alternent les côtés : la fin de l'un arme l'autre.

		FBank BuildGuerrier()
		{
			FBank B;
			// Taille : droite à gauche, revers, puis gros coup vertical.
			B["taille"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -4, 38, 4).Pos(BrasD, -18, 12, 22).Rot(BrasD, 65, 75, 0).Pos(BrasG, -8, -6, 0).Rot(Tete, 0, -22, 0)
					.At(0.12f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 15, -48, -8).Sq(Corps, -0.12f).Pos(BrasD, 58, -62, 34).Rot(BrasD, 74, -48, 0).Pos(BrasG, -22, -14, 6).Rot(Tete, -8, 34, 0).Pos(JambeD, 20, 0, 0)
					.At(0.30f, Freine).Rot(Corps, 12, -60, -10).Sq(Corps, -0.03f).Pos(BrasD, 40, -84, 30).Rot(BrasD, 78, -88, 0).Rot(Tete, -8, 46, 6)
					.Rest(0.62f).C,
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, 0, -52, -6).Pos(BrasD, 34, -80, 32).Rot(BrasD, 78, -92, 0).Rot(Tete, 0, 36, 0)
					.At(0.12f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 10, 44, 10).Sq(Corps, -0.10f).Pos(BrasD, 48, 28, 28).Rot(BrasD, 88, 38, 0).Pos(BrasG, 22, 8, 0).Rot(Tete, -6, -30, -6).Pos(JambeG, 20, 0, 0)
					.At(0.30f, Freine).Rot(Corps, 6, 58, 12).Sq(Corps, -0.02f).Pos(BrasD, 18, 44, 34).Rot(BrasD, 80, 88, 0).Rot(Tete, -6, -42, -8)
					.Rest(0.62f).C,
				FMaker().At(0.07f, Freine).Face(Attaque).Pos(Racine, 0, 0, 26).Sq(Corps, 0.16f).Rot(Corps, -16, 8, 0).Pos(BrasD, 6, -18, 92).Rot(BrasD, -40, 0, 0).Pos(BrasG, -10, -10, 14)
					.At(0.14f, Accelere).Hit().Pos(Racine, 20, 0, 0).Sq(Corps, -0.24f).Rot(Corps, 30, -6, 0).Pos(BrasD, 62, -34, 58).Rot(BrasD, 44, -6, 0).Pos(BrasG, -26, -8, 16).Rot(Tete, -26, 0, 0)
					.At(0.36f, Freine).Sq(Corps, -0.10f).Rot(Corps, 24, -6, 0).Pos(BrasD, 60, -34, 48).Rot(BrasD, 48, -6, 0)
					.Rest(0.68f, Depasse).C
			};
			// Charge : tout derrière le bouclier, puis arrêt brutal.
			B["charge"] = {
				FMaker().Legs().At(0.04f, Freine).Face(Attaque).Rot(Corps, -14, 0, 0).Sq(Corps, -0.14f).Pos(BrasG, -14, 0, 0)
					.At(0.10f, Accelere).Hit().Rot(Corps, 34, 26, 0).Sq(Corps, 0.08f).Pos(BrasG, 48, 46, 46).Rot(BrasG, -26, -24, 0).Pos(BrasD, -46, 18, 20).Rot(BrasD, -70, 0, 0).Rot(Tete, -16, -20, 0).Pos(JambeG, 34, 0, 8).Pos(JambeD, -34, 0, 14)
					.At(0.17f, Lineaire).Pos(JambeG, -34, 0, 14).Pos(JambeD, 34, 0, 8)
					.At(0.24f, Lineaire).Pos(JambeG, 34, 0, 8).Pos(JambeD, -34, 0, 14)
					.At(0.31f, Lineaire).Pos(JambeG, -20, 0, 0).Pos(JambeD, 26, 0, 0)
					.At(0.38f, Freine).Rot(Corps, -20, 14, 0).Sq(Corps, -0.18f).Pos(BrasG, 30, 26, 10).Rot(Tete, 18, -8, 0).Pos(JambeG, 14, 0, 0).Pos(JambeD, 22, 0, 0)
					.Rest(0.72f, Depasse).C
			};
			// Tourbillon : trois tours, puis la tête continue de tourner.
			B["tourbillon"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Racine, 0, 40, 0).Sq(Corps, -0.16f).Pos(BrasD, -4, 16, 14).Rot(BrasD, 88, 80, 0)
					.At(0.14f, Accelere).Hit().Rot(Racine, 0, -160, 0).Rot(Corps, 0, 0, 10).Sq(Corps, 0.08f).Pos(BrasD, 6, 44, 26).Rot(BrasD, 90, 88, 0).Pos(BrasG, 0, -36, 24).Rot(BrasG, 0, 0, -30)
					.At(0.62f, Lineaire).Rot(Racine, 0, -960, 0).Rot(Corps, 0, 0, -8)
					.At(0.74f, Freine).Rot(Racine, 0, -1080, 0).Sq(Corps, -0.12f).Face(Touche).Rot(Tete, 0, -30, 14).Pos(BrasD, 8, 20, 0).Rot(BrasD, 40, 40, 0)
					.Unwind()
					.At(0.90f).Rot(Corps, 6, 0, 13).Rot(Tete, 10, 20, -18).Sq(Corps, 0)
					.At(1.06f).Rot(Corps, 0, 0, -11).Rot(Tete, 4, -14, 14)
					.Rest(1.26f).C
			};
			// Marteau lancé : grand moulinet par-dessus la tête, il manque de partir avec.
			B["marteau"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, -22, 30, 0).Sq(Corps, 0.1f).Pos(BrasD, -30, 0, 78).Rot(BrasD, -75, 0, 0).Pos(BrasG, 24, 0, 16)
					.At(0.13f, Accelere).Hit().Pos(Racine, 22, 0, 0).Rot(Corps, 32, -36, 0).Sq(Corps, -0.16f).Pos(BrasD, 62, -34, 66).Rot(BrasD, 34, -12, 0).Pos(BrasG, -28, -10, 20).Rot(Tete, -28, 26, 0).Pos(JambeD, -26, 0, 14)
					.At(0.34f, Freine).Pos(Racine, 30, 0, 0).Rot(Corps, 36, -44, 6).Sq(Corps, -0.05f).Pos(JambeD, -34, 0, 24).Rot(JambeD, 40, 0, 0)
					.Rest(0.76f, Depasse).C
			};
			// Cri de guerre : il se ramasse, puis hurle au plafond en vibrant.
			B["cri"] = {
				FMaker().At(0.09f, Freine).Face(Touche).Sq(Corps, -0.28f).Rot(Corps, 22, 0, 0).Rot(Tete, 14, 0, 0).Pos(BrasD, 6, -22, 0).Pos(BrasG, 6, 22, 0)
					.At(0.17f, Accelere).Hit().Face(Attaque).Sq(Corps, 0.2f).Sq(Tete, 0.1f).Pos(Racine, 0, 0, 12).Rot(Corps, -20, 0, 0).Rot(Tete, -20, 0, 0).Pos(BrasD, -16, 34, 62).Rot(BrasD, -10, 0, 24).Pos(BrasG, -16, -34, 52).Rot(BrasG, 0, 0, -26).Shake(3.2f)
					.At(0.26f).Pos(Racine, 0, 0, 0)
					.At(0.80f, Lineaire).Sq(Corps, 0.13f).Shake(2.f)
					.Rest(1.10f).C
			};
			// Bond écrasant : genoux ramassés, vol l'épée au ciel, puis il s'écrase.
			B["bond"] = {
				FMaker().Legs().At(0.07f, Freine).Face(Attaque).Sq(Corps, -0.26f).Rot(Corps, 18, 0, 0).Pos(BrasD, -20, 8, 10).Pos(BrasG, -18, -8, 8)
					.At(0.14f, Accelere).Hit().Sq(Corps, 0.2f).Rot(Corps, -16, 0, 0).Pos(BrasD, 4, -14, 92).Rot(BrasD, -46, 0, 0).Pos(BrasG, 6, 12, 76).Rot(Tete, 14, 0, 0).Pos(JambeD, -16, 0, 22).Pos(JambeG, 16, 0, 26)
					.At(0.42f, Lineaire).Rot(Corps, 6, 0, 0).Sq(Corps, 0.12f).Pos(JambeD, 10, 0, 28).Pos(JambeG, 18, 0, 28)
					.At(0.54f, Accelere).Sq(Corps, -0.32f).Rot(Corps, 30, 0, 0).Pos(BrasD, 58, -34, 20).Rot(BrasD, 58, -6, 0).Pos(BrasG, 34, 24, -4).Rot(Tete, -24, 0, 0).Pos(JambeD, -12, 6, 0).Pos(JambeG, 16, -6, 0)
					.At(0.68f, Freine).Sq(Corps, -0.12f).Rot(Corps, 20, 0, 0)
					.Rest(0.98f, Depasse).C
			};
			// Harpon : il le lance du bras, la chaîne se tend, puis il tire de tout son poids.
			B["harpon"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, -14, 36, 0).Sq(Corps, 0.06f).Pos(BrasD, -34, 4, 40).Rot(BrasD, -40, 20, 0).Pos(BrasG, 26, 0, 18)
					.At(0.13f, Accelere).Hit().Pos(Racine, 18, 0, 0).Rot(Corps, 18, -34, 0).Sq(Corps, -0.12f).Pos(BrasD, 60, -24, 36).Rot(BrasD, 70, -8, 0).Pos(BrasG, -20, -8, 14).Rot(Tete, -14, 26, 0)
					.At(0.24f).Pos(Racine, 18, 0, 0)
					.At(0.36f, Accelere).Pos(Racine, -16, 0, 0).Rot(Corps, -28, 22, 0).Sq(Corps, 0.08f).Pos(BrasD, -10, -6, 24).Rot(BrasD, 40, 30, 0).Pos(BrasG, 20, 20, 24).Rot(Tete, 16, -14, 0).Pos(JambeD, 24, 0, 0)
					.Rest(0.76f, Depasse).C
			};
			// Représailles : il se cale derrière le bouclier et provoque du menton.
			B["represailles"] = {
				FMaker().At(0.08f, Freine).Face(Attaque).Sq(Corps, 0.1f).Rot(Corps, -8, -14, 0).Pos(BrasG, 10, -16, 34).Pos(BrasD, -10, 14, 18)
					.At(0.16f, Accelere).Hit().Sq(Corps, -0.2f).Rot(Corps, 16, 22, 0).Pos(BrasG, 40, 34, 14).Rot(BrasG, -10, -20, 0).Pos(BrasD, -18, 10, 26).Rot(BrasD, -24, 0, 0).Rot(Tete, -12, -16, 0).Shake(1.8f)
					.At(0.34f, Freine).Shake(0).Sq(Corps, -0.1f)
					.At(0.46f).Rot(Tete, -20, -16, 8)
					.At(0.58f).Rot(Tete, -8, -16, 0)
					.Rest(0.88f).C
			};
			// Coup de grâce : l'épée monte à deux mains, un temps suspendu, puis tout tombe.
			B["coup_de_grace"] = {
				FMaker().At(0.09f, Freine).Face(Attaque).Pos(Racine, 0, 0, 30).Sq(Corps, 0.2f).Rot(Corps, -24, 0, 0).Pos(BrasD, 4, -26, 98).Rot(BrasD, -60, 0, 0).Pos(BrasG, 8, 26, 84).Rot(Tete, 10, 0, 0)
					.At(0.16f, Accelere).Hit().Pos(Racine, 26, 0, 0).Sq(Corps, -0.32f).Rot(Corps, 38, 0, 0).Pos(BrasD, 66, -38, 30).Rot(BrasD, 62, -4, 0).Pos(BrasG, 50, 34, 26).Rot(Tete, -30, 0, 0).Pos(JambeD, -24, 0, 6).Shake(2.6f)
					.At(0.44f, Freine).Shake(0).Sq(Corps, -0.18f).Rot(Corps, 32, 0, 0)
					.Rest(0.84f, Depasse).C
			};
			// Parade parfaite : le bouclier chasse le coup vers le haut. S'ajoute à la garde.
			B["parade"] = {
				FMaker().At(0.05f, Freine).Hit().Face(Attaque).Pos(Racine, 12, 0, 0).Rot(Corps, -14, 26, 0).Sq(Corps, 0.12f).Pos(BrasG, 26, -12, 34).Rot(BrasG, -30, -34, -14).Pos(BrasD, -14, 10, 10).Rot(Tete, -8, -18, 0)
					.At(0.20f, Freine).Pos(Racine, 8, 0, 0).Sq(Corps, 0.03f).Face(Content).Pos(BrasG, 20, -18, 30)
					.Rest(0.46f, Depasse).C
			};
			// Coup bloqué : il encaisse, repoussé d'un cran. S'ajoute à la garde.
			B["bloque"] = {
				FMaker().At(0.03f, Freine).Hit().Face(Touche).Pos(Racine, -12, 0, 0).Rot(Corps, -12, 0, 0).Sq(Corps, -0.12f).Pos(BrasG, -16, 0, 2).Rot(Tete, 12, 0, 0)
					.At(0.09f).Face(Attaque)
					.Rest(0.26f, Depasse).C
			};
			// Attente : l'épée est trop lourde, elle glisse, il la rattrape.
			B["attente"] = {
				FMaker().At(0.30f).Pos(BrasD, 6, 0, -8).Rot(BrasD, 18, 0, 0)
					.At(0.85f, Accelere).Pos(BrasD, 18, 0, -12).Rot(BrasD, 56, 0, 0).Rot(Corps, 14, 10, 10).Rot(Tete, 6, 14, 6).Face(Peur)
					.At(1.10f).Sq(Corps, -0.1f)
					.At(1.45f, Depasse).Pos(BrasD, 0, 4, 34).Rot(BrasD, -18, 0, 0).Rot(Corps, -8, 0, -4).Sq(Corps, 0.06f).Rot(Tete, -4, -10, 0).Face(Attaque)
					.At(1.90f).Pos(BrasD, 0, 4, 28)
					.Rest(2.4f).C,
				// Deux coups d'épée sur le bouclier, très fier.
				FMaker().At(0.25f).Face(Content).Pos(BrasG, 18, 34, 8).Pos(BrasD, 14, -10, 12).Rot(BrasD, 25, -20, 0).Rot(Corps, 0, -8, 0)
					.At(0.36f, Accelere).Pos(BrasD, 24, -44, 12).Rot(BrasD, 35, -55, 0).Sq(Corps, -0.06f)
					.At(0.56f).Pos(BrasD, 14, -10, 12).Rot(BrasD, 25, -20, 0).Sq(Corps, 0.02f)
					.At(0.67f, Accelere).Pos(BrasD, 24, -44, 12).Rot(BrasD, 35, -55, 0).Sq(Corps, -0.08f)
					.At(1.10f).Pos(BrasD, 0, 12, 26).Rot(BrasD, -10, 0, 10).Pos(BrasG, 0, -10, 8).Rot(Corps, -10, 0, 0).Rot(Tete, -6, 0, 0).Sq(Corps, 0.06f)
					.Rest(1.7f).C
			};
			B["victoire"] = {
				FMaker().Face(Content).At(0.12f, Freine).Sq(Corps, -0.2f)
					.At(0.30f, Freine).Sq(Corps, 0.16f).Pos(Racine, 0, 0, 46).Pos(BrasD, 0, 10, 80).Rot(BrasD, -14, 0, 8).Pos(BrasG, 0, -14, 46).Rot(Tete, -10, 0, 0)
					.At(0.46f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.16f)
					.At(0.62f, Freine).Sq(Corps, 0.1f).Pos(Racine, 0, 0, 22).Rot(Corps, 0, 0, 10)
					.At(0.76f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.1f).Rot(Corps, 0, 0, -6)
					.Rest(1.2f).C
			};
			// Mort : raide comme une planche, le casque sonne au sol.
			B["mort"] = {
				FMaker().Face(Touche).At(0.10f, Freine).Rot(Corps, -14, 0, 0).Sq(Corps, 0.12f).Pos(BrasD, -10, 20, 40).Pos(BrasG, -10, -20, 40)
					.At(0.42f).Face(Peur).Rot(Racine, -12, 0, 0).Rot(Corps, 4, 0, 0).Sq(Corps, 0)
					.At(0.72f, Accelere).Face(Mort).Rot(Racine, -84, 0, 0).Pos(Racine, 40, 0, 54).Rot(Corps, 0, 0, 0).Pos(BrasD, 0, 30, 20).Rot(BrasD, 0, 0, 80).Pos(BrasG, 0, -26, 10)
					.At(0.84f, Freine).Rot(Racine, -78, 0, 0).Pos(Racine, 40, 0, 62).Rot(Tete, 14, 0, 0)
					.At(0.96f, Accelere).Rot(Racine, -84, 0, 0).Pos(Racine, 40, 0, 54).Rot(Tete, -4, 0, 16)
					.At(1.30f).Rot(Tete, 0, 0, 24).Hold()
			};
			return B;
		}

		FBank BuildMage()
		{
			FBank B;
			// Trait : estoc du bâton, puis pichenette de l'autre main.
			B["trait"] = {
				FMaker().At(0.04f, Freine).Face(Attaque).Rot(Corps, -14, 30, 0).Pos(BrasD, -30, 6, 34).Rot(BrasD, -22, 0, 0).Pos(BrasG, 20, 0, 24).Rot(Tete, 0, -18, 0)
					.At(0.09f, Accelere).Hit().Pos(Racine, 6, 0, 0).Rot(Corps, 14, -24, 0).Sq(Corps, -0.09f).Pos(BrasD, 56, -30, 26).Rot(BrasD, 48, -8, 0).Pos(BrasG, -18, -8, 12).Rot(Tete, -12, 18, 0)
					.At(0.22f, Freine).Sq(Corps, 0).Pos(BrasD, 44, -26, 24).Rot(BrasD, 42, -6, 0)
					.Rest(0.48f).C,
				FMaker().At(0.04f, Freine).Face(Attaque).Rot(Corps, -12, -32, 0).Pos(BrasG, -30, -4, 40).Pos(BrasD, 14, 0, 10).Rot(Tete, 0, 20, 0)
					.At(0.09f, Accelere).Hit().Pos(Racine, 6, 0, 0).Rot(Corps, 12, 26, 0).Sq(Corps, -0.09f).Pos(BrasG, 56, 34, 36).Pos(BrasD, -18, 10, 10).Rot(BrasD, -16, 0, 10).Rot(Tete, -10, -20, 0)
					.At(0.22f, Freine).Sq(Corps, 0).Pos(BrasG, 44, 28, 40)
					.Rest(0.48f).C
			};
			// Éclair en chaîne : le courant passe aussi dans le mage.
			B["chaine"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -14, 0, 0).Pos(BrasD, 0, -10, 46).Rot(BrasD, -20, 0, 0).Sq(Corps, 0.1f)
					.At(0.11f, Accelere).Hit().Rot(Corps, 16, -14, 0).Sq(Corps, -0.12f).Pos(BrasD, 54, -36, 34).Rot(BrasD, 56, -6, 0).Pos(BrasG, 46, 30, 30).Shake(4.f).Rot(Tete, -14, 10, 0)
					.At(0.46f, Lineaire).Sq(Corps, 0.08f).Rot(Corps, 4, -8, 0).Shake(3.f).Face(Peur)
					.At(0.56f, Freine).Shake(0).Rot(Corps, -8, 0, 0).Sq(Corps, -0.08f)
					.Rest(0.84f, Depasse).C
			};
			// Nuage d'orage : il s'élève en appelant l'orage, bâton au ciel.
			B["orage"] = {
				FMaker().At(0.07f, Freine).Face(Attaque).Sq(Corps, -0.2f).Rot(Corps, 14, 0, 0)
					.At(0.20f, Freine).Hit().Pos(Racine, 0, 0, 34).Sq(Corps, 0.18f).Rot(Corps, -12, 0, 0).Rot(Tete, -14, 0, 0).Pos(BrasD, 12, -14, 76).Rot(BrasD, 0, 0, 0).Pos(BrasG, 4, -18, 78).Shake(1.2f)
					.At(0.62f, Lineaire).Pos(Racine, 0, 0, 42).Rot(Racine, 0, 360, 0)
					.Unwind()
					.At(0.76f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.18f).Shake(0).Rot(Corps, 6, 0, 0).Pos(BrasD, 14, 0, 0).Pos(BrasG, 10, -10, 0).Face(Content)
					.Rest(1.10f, Depasse).C
			};
			// Boule de feu : si grosse qu'elle le pousse en arrière. Il est le premier surpris.
			B["boule_feu"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, -18, 24, 0).Sq(Corps, -0.1f).Pos(BrasD, -24, 0, 26).Rot(BrasD, -20, 0, 0).Pos(BrasG, -20, 14, 26)
					.At(0.13f, Accelere).Hit().Rot(Corps, 24, 0, 0).Sq(Corps, 0.12f).Pos(BrasD, 58, -34, 24).Rot(BrasD, 74, -4, 0).Pos(BrasG, 58, 26, 30).Rot(Tete, -20, 0, 0)
					.At(0.28f, Freine).Face(Peur).Pos(Racine, -34, 0, 14).Rot(Corps, -26, 0, 0).Sq(Corps, -0.1f).Rot(Tete, 16, 0, 0).Pos(BrasD, 30, 6, 36).Rot(BrasD, 24, 0, 14).Pos(BrasG, 24, -14, 40).Pos(JambeG, 16, 0, 10).Pos(JambeD, 16, 0, 10)
					.At(0.40f, Accelere).Pos(Racine, -38, 0, 0).Sq(Corps, -0.16f).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0)
					.At(0.62f).Face(Content).Sq(Corps, 0.05f).Rot(Corps, -6, 0, 0).Rot(Tete, 0, 0, 0).Pos(BrasG, 12, 10, 34)
					.Rest(1.0f).C
			};
			// Pas de foudre : il se tasse comme un ressort, arrive étiré comme un fil, puis se retasse en boule.
			B["pas_foudre"] = {
				FMaker().Face(Attaque).At(0.04f, Freine).Sq(Racine, -0.38f).Rot(Racine, 0, 0, 0).Pos(BrasD, 6, -10, 0).Pos(BrasG, 6, 10, 0).Shake(2.f)
					.At(0.07f, Accelere).Hit().Face(Peur).Sq(Racine, 0.9f).Pos(BrasD, 0, -20, 30).Pos(BrasG, 0, 20, 30).Shake(3.f)
					.At(0.18f, Accelere).Sq(Racine, -0.42f).Shake(0).Pos(BrasD, 10, 26, 6).Rot(BrasD, 20, 0, 30).Pos(BrasG, 10, -26, 6)
					.At(0.32f, Freine).Sq(Racine, 0.2f).Face(Content)
					.At(0.44f).Sq(Racine, -0.08f)
					.Rest(0.62f).C
			};
			// Attente : le chapeau lui tombe sur les yeux, il le relève.
			B["attente"] = {
				FMaker().At(0.50f).Rot(Tete, 16, 0, 0)
					.At(0.75f, Accelere).Rot(Tete, 34, 0, 6).Pos(Tete, 4, 0, -5).Face(Peur)
					.At(1.05f).Pos(BrasG, 34, 14, 62).Rot(Corps, 4, 0, -4)
					.At(1.30f, Depasse).Rot(Tete, -10, 0, -4).Pos(Tete, 0, 0, 2).Pos(BrasG, 32, 10, 88).Sq(Corps, 0.06f).Face(Content)
					.At(1.75f).Rot(Tete, -4, 0, 0)
					.Rest(2.2f).C,
				// Il fait tourner son bâton, manque de le lâcher.
				FMaker().At(0.20f).Pos(BrasD, 34, -4, 76).Rot(BrasD, 0, 0, -10).Rot(Tete, 0, 16, 0)
					.At(0.85f, Lineaire).Rot(BrasD, 0, 0, 710).Face(Content)
					.At(1.00f, Freine).Rot(BrasD, 0, 0, 795).Pos(BrasD, 40, 26, 40).Face(Peur).Rot(Corps, 10, 14, 10)
					.Unwind()
					.At(1.30f, Depasse).Pos(BrasD, 6, 0, 4).Rot(BrasD, 0, 0, 0).Rot(Corps, -5, 0, 0).Rot(Tete, 0, -16, 0).Face(Neutre)
					.Rest(1.9f).C
			};
			B["victoire"] = {
				FMaker().Face(Content).At(0.12f, Freine).Sq(Corps, -0.2f)
					.At(0.50f, Freine).Pos(Racine, 0, 0, 44).Rot(Racine, 0, 360, 0).Sq(Corps, 0.14f).Pos(BrasD, 4, 8, 66).Pos(BrasG, 4, -8, 74)
					.At(0.70f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.18f)
					.At(0.86f, Freine).Sq(Corps, 0.06f)
					.Rest(1.25f).C
			};
			// Mort : il se dégonfle et fond ; le chapeau reste posé dessus.
			B["mort"] = {
				FMaker().Face(Touche).At(0.12f, Freine).Sq(Corps, 0.14f).Rot(Corps, -10, 0, 0).Pos(BrasG, 0, -16, 40)
					.At(0.50f).Face(Peur).Rot(Racine, 0, 200, 0).Rot(Corps, 0, 0, 10).Sq(Corps, 0.05f)
					.At(0.85f, Accelere).Face(Mort).Rot(Racine, 0, 330, 0).Rot(Corps, 0, 0, 0).Sq(Corps, -0.62f).Sq(Tete, 0.62f).Rot(Tete, 10, 0, 8).Pos(BrasG, 14, -24, -20).Pos(BrasD, 10, 30, -20).Rot(BrasD, 70, 60, 0)
					.At(1.0f, Freine).Sq(Corps, -0.54f).Sq(Tete, 0.5f)
					.At(1.25f).Sq(Corps, -0.64f).Sq(Tete, 0.58f).Rot(Tete, 16, 0, 14).Hold()
			};
			return B;
		}

		FBank BuildClerc()
		{
			FBank B;
			// Masse bénie : un gros « bonk », puis un revers.
			B["masse"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Pos(Racine, 0, 0, 18).Rot(Corps, -16, 10, 0).Sq(Corps, 0.14f).Pos(BrasD, 0, -14, 72).Rot(BrasD, -50, 0, 0)
					.At(0.13f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 26, -10, 0).Sq(Corps, -0.24f).Pos(BrasD, 54, -38, 46).Rot(BrasD, 44, -26, 0).Pos(BrasG, -20, -10, 20).Rot(Tete, -22, 8, 0)
					.At(0.21f, Freine).Rot(BrasD, 24, -26, 0).Sq(Corps, -0.05f)
					.At(0.36f).Rot(BrasD, 40, -26, 0).Rot(Corps, 18, -10, 0)
					.Rest(0.70f).C,
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, 0, 42, 6).Pos(BrasD, -18, 8, 26).Rot(BrasD, 60, 70, 0).Rot(Tete, 0, -26, 0)
					.At(0.13f, Accelere).Hit().Pos(Racine, 12, 0, 0).Rot(Corps, 12, -46, -10).Sq(Corps, -0.14f).Pos(BrasD, 52, -56, 24).Rot(BrasD, 86, -70, 0).Pos(BrasG, -20, -12, 10).Rot(Tete, -8, 32, 0)
					.At(0.34f, Freine).Rot(Corps, 8, -58, -14).Sq(Corps, 0).Pos(BrasD, 34, -72, 20).Rot(BrasD, 84, -105, 0).Pos(JambeD, 16, 0, 12)
					.Rest(0.70f, Depasse).C
			};
			// Vague : il ramasse l'eau derrière lui et la pousse du ventre.
			B["vague"] = {
				FMaker().At(0.07f, Freine).Face(Attaque).Rot(Corps, 18, 34, 0).Sq(Corps, -0.18f).Pos(BrasD, -36, 0, -14).Rot(BrasD, -30, 0, 0).Pos(BrasG, -34, 10, -10)
					.At(0.16f, Accelere).Hit().Pos(Racine, 20, 0, 10).Rot(Corps, -16, -10, 0).Sq(Corps, 0.2f).Pos(BrasD, 50, -18, 52).Rot(BrasD, 40, 0, 0).Pos(BrasG, 52, 14, 52).Rot(Tete, -6, 0, 0)
					.At(0.32f, Freine).Pos(Racine, 24, 0, 0).Sq(Corps, -0.08f).Pos(BrasD, 54, 14, 40).Rot(BrasD, 62, 20, 0).Pos(BrasG, 54, -14, 40)
					.Rest(0.76f).C
			};
			// Prière : il flotte, les mains jointes, enfin heureux.
			B["priere"] = {
				FMaker().At(0.10f, Freine).Face(Neutre).Sq(Corps, -0.16f).Rot(Corps, 16, 0, 0).Rot(Tete, 14, 0, 0).Pos(BrasD, 38, -44, 14).Pos(BrasG, 34, 40, 14)
					.At(0.28f, Freine).Hit().Face(Content).Pos(Racine, 0, 0, 30).Sq(Corps, 0.12f).Rot(Corps, -10, 0, 0).Rot(Tete, -14, 0, 0).Pos(BrasD, 40, -44, 40).Pos(BrasG, 36, 40, 40)
					.At(0.44f, Depasse).Pos(BrasD, 6, 30, 66).Rot(BrasD, 0, 0, 24).Pos(BrasG, 6, -30, 66)
					.At(0.90f, Lineaire).Pos(Racine, 0, 0, 34)
					.At(1.04f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.12f).Pos(BrasD, 4, 8, 10).Rot(BrasD, 0, 0, 0).Pos(BrasG, 4, -8, 10)
					.Rest(1.34f).C
			};
			// Marteau sacré : lancé par-dessus la tête avec un petit saut.
			B["marteau_sacre"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Pos(Racine, 0, 0, 14).Rot(Corps, -22, 26, 0).Sq(Corps, 0.12f).Pos(BrasD, -28, -4, 70).Rot(BrasD, -78, 0, 0).Pos(BrasG, 28, 4, 20)
					.At(0.13f, Accelere).Hit().Pos(Racine, 18, 0, 0).Rot(Corps, 28, -30, 0).Sq(Corps, -0.18f).Pos(BrasD, 58, -38, 54).Rot(BrasD, 40, -20, 0).Pos(BrasG, -26, -8, 16).Rot(Tete, -24, 22, 0).Pos(JambeD, -22, 0, 14)
					.At(0.32f, Freine).Rot(Corps, 24, -36, 4).Sq(Corps, -0.03f).Pos(JambeD, -28, 0, 20)
					.Rest(0.72f, Depasse).C
			};
			// Sanctuaire : la masse plantée au sol à deux mains.
			B["sanctuaire"] = {
				FMaker().At(0.10f, Freine).Face(Content).Pos(Racine, 0, 0, 40).Sq(Corps, 0.2f).Rot(Corps, -12, 0, 0).Pos(BrasD, 24, -34, 84).Rot(BrasD, -10, -10, -20).Pos(BrasG, 22, 34, 84)
					.At(0.20f, Accelere).Hit().Face(Attaque).Pos(Racine, 0, 0, 0).Sq(Corps, -0.32f).Rot(Corps, 20, 0, 0).Pos(BrasD, 44, -46, 8).Rot(BrasD, 6, -10, -26).Pos(BrasG, 44, 42, 20).Rot(Tete, -16, 0, 0).Shake(2.4f)
					.At(0.36f, Freine).Sq(Corps, -0.1f).Shake(0.6f).Rot(Corps, 10, 0, 0)
					.At(0.80f).Face(Content).Shake(0).Rot(Tete, -8, 0, 0)
					.Rest(1.16f).C
			};
			// Surf : debout de profil sur la vague, les bras en balancier.
			B["surf"] = {
				FMaker().Legs().At(0.06f, Freine).Face(Peur).Sq(Corps, -0.2f).Rot(Corps, 10, 20, 0).Pos(BrasD, -10, 10, 6).Pos(BrasG, -10, -10, 6)
					.At(0.14f, Accelere).Hit().Face(Content).Pos(Racine, 0, 0, 26).Rot(Racine, 0, 58, 0).Rot(Corps, 4, 0, -14).Sq(Corps, -0.08f).Pos(BrasD, 4, 26, 40).Rot(BrasD, 0, 0, 40).Pos(BrasG, 4, -26, 34).Rot(BrasG, 0, 0, -30).Rot(Tete, 0, -44, 0).Pos(JambeD, 0, 14, 4).Pos(JambeG, 0, -14, 4)
					.At(0.34f).Rot(Corps, -2, 0, 12).Pos(BrasD, 4, 26, 26).Pos(BrasG, 4, -26, 52)
					.At(0.58f).Rot(Corps, 2, 0, -10).Pos(BrasD, 4, 26, 48).Pos(BrasG, 4, -26, 30)
					.At(0.70f, Accelere).Pos(Racine, 0, 0, 0).Rot(Racine, 0, 0, 0).Sq(Corps, -0.2f).Rot(Corps, 14, 0, 0).Rot(Tete, -8, 0, 0)
					.Rest(1.0f, Depasse).C
			};
			// Bulles : il gonfle les joues, puis souffle dans l'anneau de sa masse.
			B["bulles"] = {
				FMaker().At(0.09f, Freine).Face(Neutre).Sq(Corps, 0.16f).Sq(Tete, 0.12f).Rot(Corps, -14, 0, 0).Rot(Tete, 6, 0, 0).Pos(BrasD, 28, -32, 44).Rot(BrasD, 10, -10, 0).Pos(BrasG, -10, -6, 12)
					.At(0.17f, Accelere).Hit().Face(Touche).Sq(Corps, -0.14f).Sq(Tete, -0.08f).Rot(Corps, 18, 0, 0).Rot(Tete, -12, 0, 0).Pos(BrasD, 46, -38, 46).Pos(BrasG, -18, -12, 20)
					.At(0.30f).Rot(Corps, 14, 12, 0)
					.At(0.44f).Rot(Corps, 16, -12, 0)
					.At(0.56f).Face(Content).Rot(Corps, 2, 0, 0).Sq(Corps, 0)
					.Rest(0.88f).C
			};
			// Ange gardien : genou ployé, puis les deux bras ouvrent le ciel.
			B["ange"] = {
				FMaker().At(0.12f, Freine).Face(Neutre).Sq(Corps, -0.2f).Rot(Corps, 18, 0, 0).Rot(Tete, 14, 0, 0).Pos(BrasD, 36, -42, 12).Pos(BrasG, 34, 40, 12)
					.At(0.26f, Depasse).Hit().Face(Content).Pos(Racine, 0, 0, 18).Sq(Corps, 0.18f).Rot(Corps, -16, 0, 0).Rot(Tete, -20, 0, 0).Pos(BrasD, 6, 24, 84).Rot(BrasD, -8, 0, 26).Pos(BrasG, 6, -24, 84)
					.At(0.72f, Lineaire).Pos(Racine, 0, 0, 22)
					.At(0.84f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.1f)
					.Rest(1.12f).C
			};
			// Arme bénie : la main passe le long de la masse, qui s'allume et se lève.
			B["arme_benie"] = {
				FMaker().At(0.10f, Freine).Face(Neutre).Rot(Corps, 8, -10, 0).Pos(BrasD, 34, -30, 26).Rot(BrasD, 20, -30, 0).Pos(BrasG, 42, 40, 18).Rot(Tete, 14, 10, 0)
					.At(0.24f).Hit().Pos(BrasG, 44, 48, 56).Rot(Tete, 2, 12, 0).Sq(Corps, 0.06f)
					.At(0.36f, Depasse).Face(Attaque).Sq(Corps, 0.16f).Rot(Corps, -12, 8, 0).Pos(BrasD, 4, 4, 88).Rot(BrasD, -14, 0, 8).Pos(BrasG, -8, -10, 14).Rot(Tete, -14, 0, 0)
					.At(0.62f).Pos(BrasD, 4, 4, 84)
					.Rest(0.92f).C
			};
			// Vin de messe : cul sec, la tête renversée, un hoquet, et le voilà d'attaque.
			B["vin_messe"] = {
				FMaker().At(0.12f, Freine).Face(Content).Rot(Corps, 6, -8, 0).Pos(BrasG, 40, 30, 30).Rot(Tete, 10, 8, 0).Pos(BrasD, -10, 8, 6)
					.At(0.24f, Freine).Face(Neutre).Sq(Corps, 0.14f).Rot(Corps, -16, 0, 0).Rot(Tete, -30, 0, 0).Pos(BrasG, 44, 50, 84).Rot(BrasG, -108, 0, 0)
					.At(0.34f).Hit().Sq(Corps, 0.02f).Sq(Tete, 0.08f).Rot(Tete, -36, 0, 0).Pos(BrasG, 44, 50, 90).Rot(BrasG, -120, 0, 0)
					.At(0.42f).Sq(Corps, 0.16f).Sq(Tete, 0).Rot(Tete, -32, 0, 0)
					.At(0.52f, Accelere).Face(Content).Sq(Corps, -0.16f).Rot(Corps, 14, 0, 8).Rot(Tete, 8, 0, 10).Pos(BrasG, 20, -20, 14).Rot(BrasG, 0, 0, 0)
					.At(0.66f, Freine).Face(Touche).Pos(Racine, 0, 0, 16).Sq(Corps, 0.14f).Rot(Corps, -8, 0, -10).Rot(Tete, -12, 0, -12)
					.At(0.78f, Accelere).Face(Attaque).Pos(Racine, 0, 0, 0).Sq(Corps, -0.1f).Rot(Corps, 6, 0, 6)
					.Rest(1.05f).C
			};
			// Attente : il s'endort debout, puis fait comme si de rien n'était.
			B["attente"] = {
				FMaker().Face(Neutre).At(0.80f).Rot(Tete, 14, 0, 4).Rot(Corps, 4, 0, 2)
					.At(1.00f).Rot(Tete, 8, 0, 4)
					.At(1.80f).Rot(Tete, 28, 0, 10).Rot(Corps, 14, 0, 6).Pos(BrasD, 6, 0, -10).Rot(BrasD, 24, 0, 0).Pos(BrasG, 4, 0, -10).Sq(Corps, -0.08f)
					.At(1.92f, Freine).Face(Peur).Rot(Tete, -16, 0, 0).Rot(Corps, -10, 0, 0).Sq(Corps, 0.14f).Pos(Racine, 0, 0, 14).Pos(BrasD, 0, 12, 24).Rot(BrasD, 0, 0, 0).Pos(BrasG, 0, -12, 26)
					.At(2.04f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.1f)
					.At(2.35f).Rot(Tete, -2, 36, 0).Rot(Corps, 0, 6, 0).Sq(Corps, 0).Pos(BrasD, 0, 0, 4).Pos(BrasG, 0, 0, 4)
					.At(2.80f).Rot(Tete, -2, -36, 0).Rot(Corps, 0, -6, 0)
					.At(3.10f).Face(Content).Rot(Tete, -4, 0, 6).Rot(Corps, 0, 0, 0)
					.Rest(3.7f).C,
				// Il consulte son livre et approuve.
				FMaker().At(0.35f).Face(Neutre).Pos(BrasG, 30, 26, 30).Rot(BrasG, -20, 30, 0).Rot(Tete, 12, -14, 0)
					.At(0.90f).Rot(Tete, 13, -4, 0)
					.At(1.40f).Rot(Tete, 14, -16, 0)
					.At(1.60f).Face(Content).Rot(Tete, 2, -8, 0)
					.At(1.76f).Rot(Tete, 14, -8, 0)
					.At(1.92f).Rot(Tete, 0, -8, 0)
					.Rest(2.4f).C
			};
			B["victoire"] = {
				FMaker().Face(Content).At(0.12f, Freine).Sq(Corps, -0.2f)
					.At(0.30f, Freine).Pos(Racine, 0, 0, 36).Sq(Corps, 0.14f).Pos(BrasD, 0, 12, 56).Rot(BrasD, 0, 0, 14).Pos(BrasG, 0, -12, 56).Rot(Corps, 0, 0, 12)
					.At(0.44f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.14f)
					.At(0.60f, Freine).Pos(Racine, 0, 0, 28).Sq(Corps, 0.1f).Rot(Corps, 0, 0, -12)
					.At(0.74f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.12f).Rot(Corps, 0, 0, 0)
					.Rest(1.2f).C
			};
			// Mort : à genoux, une dernière prière, puis face contre terre.
			B["mort"] = {
				FMaker().Face(Touche).At(0.10f, Freine).Rot(Corps, -14, 0, 0).Sq(Corps, 0.1f)
					.At(0.36f, Accelere).Face(Peur).Sq(Corps, -0.26f).Rot(Corps, 8, 0, 0).Pos(BrasD, 36, -44, 10).Pos(BrasG, 32, 40, 10)
					.At(0.72f).Rot(Tete, -14, 0, 0)
					.At(1.02f, Accelere).Face(Mort).Rot(Racine, 82, 0, 0).Pos(Racine, -44, 0, 52).Sq(Corps, 0).Rot(Corps, 0, 0, 0).Rot(Tete, -10, 0, 0).Pos(BrasD, 0, 30, 30).Rot(BrasD, 0, 0, 60).Pos(BrasG, 0, -30, 30)
					.At(1.12f, Freine).Rot(Racine, 77, 0, 0).Pos(Racine, -44, 0, 58)
					.At(1.24f, Accelere).Rot(Racine, 82, 0, 0).Pos(Racine, -44, 0, 52).Rot(Tete, -24, 0, 26).Hold()
			};
			return B;
		}

		/** Pose de tir : de profil, arc tendu devant, tête vers la cible. Up = angle vers le haut. */
		FMaker& Aim(FMaker& M, float Up, float Draw)
		{
			const float Rise = Up * 0.75f;
			M.Rot(Corps, -Up * 0.3f, 48, 0).Rot(Tete, -Up * 0.35f, -46, 0);
			M.Pos(BrasG, 30 - Rise * 0.2f, -8 + Rise * 0.2f, 30 + Rise).Rot(BrasG, -Up, -48, 0);
			M.Pos(BrasD, 21 - 10 * Draw, -104 + 14 * Draw, 38 - Rise * 0.1f).Rot(BrasD, 0, 0, 0);
			return M;
		}

		/** Un tir : la corde se tend, claque, la main part en arrière puis va chercher la flèche suivante. */
		FMaker Shot(float Up, EFace After)
		{
			FMaker M;
			M.At(0.012f, Freine).Face(Attaque);
			Aim(M, Up, 0.f);
			M.At(0.04f, Freine);
			Aim(M, Up, 1.6f).Sq(Corps, 0.08f);
			M.At(0.08f, Accelere).Hit();
			Aim(M, Up, 1.f).Pos(BrasD, -6, -34, 48).Sq(Corps, -0.1f).Pos(Racine, -6, 0, 0);
			M.At(0.17f, Freine).Pos(BrasD, -22, -8, 50).Sq(Corps, 0).Rot(BrasG, -Up + 26, -48, 0).Face(After);
			return M;
		}

		FBank BuildArcher()
		{
			FBank B;
			{
				FMaker M = Shot(0, Attaque);
				M.At(0.30f).Pos(BrasD, -58, -4, 56);       // carquois
				M.At(0.42f);
				Aim(M, 0, 0.f).Pos(Racine, 0, 0, 0);       // encoche la suivante
				B["tir"] = { M.Rest(0.80f).C };
			}
			{
				FMaker M;
				M.At(0.012f, Freine).Face(Attaque);
				Aim(M, 0, 0.f);
				M.At(0.04f, Freine);
				Aim(M, 0, 1.9f).Sq(Corps, -0.12f);
				M.At(0.09f, Accelere).Hit().Pos(BrasD, -20, -30, 40).Sq(Corps, 0.1f).Pos(Racine, -10, 0, 0);
				M.At(0.40f, Freine).Sq(Corps, 0).Face(Content).Pos(BrasD, -26, 0, 60).Rot(BrasG, 0, -48, 0);
				B["givre"] = { M.Rest(0.78f).C };
			}
			{
				// Explosive : le recul le fait sauter en arrière.
				FMaker M = Shot(6, Peur);
				M.At(0.24f, Freine).Pos(Racine, -34, 0, 24).Rot(Corps, -18, 30, 0).Pos(BrasD, 0, 20, 60).Pos(BrasG, 20, -10, 50).Pos(JambeG, 18, 0, 8).Pos(JambeD, 22, 0, 12);
				M.At(0.38f, Accelere).Pos(Racine, -40, 0, 0).Sq(Corps, -0.2f).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0);
				M.At(0.56f).Face(Content).Sq(Corps, 0.05f).Rot(Corps, 0, 10, 0).Rot(Tete, 0, -10, 0);
				B["explosive"] = { M.Rest(0.95f).C };
			}
			{
				FMaker M = Shot(24, Touche);
				// L'huile coule sur ses gants : il secoue la main, dégoûté.
				M.At(0.34f).Rot(Corps, 4, -14, 0).Rot(Tete, 4, 26, 6).Rot(BrasG, 10, -10, 0).Pos(BrasG, 0, 0, 8).Pos(BrasD, 34, 0, 46).Rot(BrasD, 0, 0, 40);
				M.At(0.42f).Pos(BrasD, 34, 22, 26).Rot(BrasD, 0, 0, -40);
				M.At(0.50f).Pos(BrasD, 34, 0, 46).Rot(BrasD, 0, 0, 40);
				M.At(0.58f).Pos(BrasD, 34, 22, 26).Rot(BrasD, 0, 0, -40);
				B["huile"] = { M.Rest(0.92f).C };
			}
			{
				// Pluie : trois tirs vers le plafond, puis il se protège la tête.
				FMaker M;
				for (int i = 0; i < 3; ++i)
				{
					const float T = 0.17f * float(i);
					M.At(T + 0.05f, Freine).Face(Attaque);
					Aim(M, 58, 1.f).Sq(Corps, -0.1f).Pos(Racine, 0, 0, 0);
					M.At(T + 0.10f, Accelere).Pos(BrasD, -10, -30, 44).Sq(Corps, 0.12f).Pos(Racine, -4, 0, 8);
					if (i == 0) M.Hit();
				}
				M.At(0.66f).Face(Peur).Rot(Corps, 12, 0, 0).Rot(Tete, 8, 0, 0).Sq(Corps, -0.2f).Pos(Racine, 0, 0, 0).Pos(BrasD, 16, -4, 74).Pos(BrasG, 0, 8, 60).Rot(BrasG, 40, 0, 40);
				M.At(0.92f).Shake(0.8f);
				B["pluie"] = { M.Rest(1.24f, Depasse).Shake(0).C };
			}
			B["attente"] = {
				// Il guette : à gauche, à droite, un bruit derrière !
				FMaker().At(0.30f).Pos(BrasG, 0, 0, 16).Rot(Tete, 0, -40, 0).Rot(Corps, 0, -10, 0).Pos(BrasD, 40, -8, 66)
					.At(0.80f).Rot(Tete, 4, -44, 0)
					.At(1.05f).Rot(Tete, 0, 42, 0).Rot(Corps, 0, 12, 0)
					.At(1.50f).Rot(Tete, 4, 46, 0)
					.At(1.62f, Freine).Face(Peur).Pos(Racine, 0, 0, 20).Sq(Corps, 0.16f).Rot(Tete, -6, 80, 0).Rot(Corps, 0, 40, 0).Pos(BrasD, 10, 10, 40)
					.At(1.76f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.12f)
					.At(2.20f).Sq(Corps, 0)
					.At(2.50f).Face(Content).Rot(Tete, 0, 0, 8).Rot(Corps, 0, 0, 0).Pos(BrasD, 6, 0, 10)
					.Rest(3.0f).C,
				// Petite danse, il s'ennuie.
				FMaker().Face(Content).At(0.18f).Pos(BrasG, 0, 0, 16).Rot(Corps, 0, 0, 12).Rot(Tete, 0, 0, -16).Pos(JambeG, 0, 0, 10).Sq(Corps, 0.05f)
					.At(0.36f).Rot(Corps, 0, 0, -12).Rot(Tete, 0, 0, 16).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 10).Pos(BrasD, 6, 6, 24)
					.At(0.54f).Rot(Corps, 0, 0, 12).Rot(Tete, 0, 0, -16).Pos(JambeG, 0, 0, 10).Pos(JambeD, 0, 0, 0).Pos(BrasD, 6, 6, 6)
					.At(0.72f).Rot(Corps, 0, 0, -12).Rot(Tete, 0, 0, 16).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 10).Pos(BrasD, 6, 6, 24)
					.At(1.10f, Freine).Rot(Racine, 0, 360, 0).Rot(Corps, 0, 0, 0).Rot(Tete, 0, 0, 0).Pos(JambeD, 0, 0, 0)
					.Rest(1.5f).C
			};
			B["victoire"] = {
				// Salto arrière.
				FMaker().Legs().Face(Content).Pivot(80).At(0.12f, Freine).Sq(Corps, -0.24f).Pivot(80)
					.At(0.34f, Freine).Pos(Racine, 0, 0, 74).Rot(Racine, -190, 0, 0).Sq(Corps, 0.06f).Pos(BrasD, 10, -10, 20)
					.At(0.54f, Accelere).Pos(Racine, 0, 0, 0).Rot(Racine, -360, 0, 0)
					.Unwind()
					.At(0.62f, Freine).Sq(Corps, -0.24f).Pos(BrasD, 0, 20, 40)
					.At(0.80f, Depasse).Sq(Corps, 0.08f).Pos(BrasD, 0, 16, 66).Pos(BrasG, 0, -10, 40)
					.Rest(1.25f).C
			};
			// Mort : beaucoup trop théâtrale.
			B["mort"] = {
				FMaker().Face(Touche).At(0.10f, Freine).Rot(Corps, -16, 0, 0).Sq(Corps, 0.1f)
					.At(0.34f).Face(Peur).Pos(BrasG, 0, 0, 34).Rot(Racine, 0, 90, 0).Rot(Corps, 8, 0, 12).Pos(BrasD, 20, -40, 24)
					.At(0.62f).Rot(Racine, 0, 200, 0).Rot(Corps, -14, 0, -14).Rot(Tete, -14, 0, 0).Pos(BrasD, 34, -10, 74)
					.At(0.92f, Accelere).Face(Mort).Rot(Racine, 0, 200, 84).Pos(Racine, 16, 42, 52).Rot(Corps, 0, 0, 0).Rot(Tete, 0, 0, 6).Pos(BrasD, 30, 6, 40)
					.At(1.02f, Freine).Rot(Racine, 0, 200, 78).Pos(Racine, 16, 42, 58)
					.At(1.14f, Accelere).Rot(Racine, 0, 200, 84).Pos(Racine, 16, 42, 52).Rot(Tete, 0, 0, -10)
					.At(1.50f).Pos(BrasD, 30, 4, 10).Hold()
			};
			return B;
		}

		/** Le nécromancien : son livre fait le travail et n'obéit pas toujours. BrasG porte le livre, BrasD est sa main libre. */
		FBank BuildNecromancien()
		{
			FBank B;
			// Rayon : tenu tant qu'il attaque ; le livre ouvert boit, les couvertures tremblent.
			B["drain"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, 6, 8, 0).Tome(20, -4, 14, 38, 0, 0).Book(0.06f).Pos(BrasD, 10, 16, 40).Rot(BrasD, -30, 0, 20)
					.At(0.10f, Accelere).Hit().Rot(Corps, 12, 10, 0).Sq(Corps, -0.05f).Tome(30, -4, 18, 52, 0, 4).Book(-0.12f).Pos(BrasD, 24, 14, 48).Rot(BrasD, -44, 0, 16).Shake(1.6f)
					.At(0.42f, Lineaire).Tome(30, -4, 18, 50, 0, -4).Book(-0.04f)
					.Rest(0.70f).C,
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, 8, 4, 0).Tome(24, -4, 18, 44, 0, 0).Book(0.1f).Pos(BrasD, 16, 14, 46).Rot(BrasD, -36, 0, 20)
					.At(0.10f, Accelere).Hit().Rot(Corps, 13, 2, 0).Sq(Corps, -0.05f).Tome(32, -4, 20, 54, 0, -5).Book(-0.1f).Pos(BrasD, 28, 12, 54).Rot(BrasD, -50, 0, 12).Shake(1.6f)
					.At(0.42f, Lineaire).Tome(32, -4, 20, 50, 0, 4).Book(-0.02f)
					.Rest(0.70f).C
			};
			// Levée des morts : il ramasse quelque chose de très lourd, et l'arrache du sol.
			B["relever"] = {
				FMaker().At(0.10f, Freine).Face(Attaque).Sq(Corps, -0.2f).Rot(Corps, 26, 0, 0).Rot(Tete, -10, 0, 0).Pos(BrasD, 26, 10, -26).Rot(BrasD, 40, 0, 0).Tome(4, 0, -6, 0, 0, 0).Shake(1.f)
					.At(0.18f, Accelere).Hit().Sq(Corps, 0.2f).Pos(Racine, 0, 0, 10).Rot(Corps, -16, 0, 0).Rot(Tete, -16, 0, 0).Pos(BrasD, 18, 20, 84).Rot(BrasD, -50, 0, 14).Tome(0, 0, 24, 0, 0, 0).Book(-0.15f).Shake(2.6f)
					.At(0.30f).Pos(Racine, 0, 0, 0)
					.At(0.66f, Lineaire).Sq(Corps, 0.12f).Shake(1.2f)
					.Rest(1.0f, Depasse).C
			};
			// Lance de sang : il se la tire de la poitrine et la jette.
			B["lance_sang"] = {
				FMaker().At(0.07f, Freine).Face(Touche).Rot(Corps, -14, 34, 0).Sq(Corps, -0.08f).Pos(BrasD, 24, -30, 28).Rot(Tete, 0, -20, 0).Tome(-4, -6, 4, 0, 0, 0)
					.At(0.10f).Pos(BrasD, -22, 18, 52).Rot(BrasD, -40, 0, 0)
					.At(0.16f, Accelere).Hit().Face(Attaque).Pos(Racine, 12, 0, 0).Rot(Corps, 14, -34, 0).Sq(Corps, -0.12f).Pos(BrasD, 66, -34, 44).Rot(BrasD, 60, -8, 0).Rot(Tete, -16, 26, 0).Tome(-14, -10, 8, 0, 0, 0)
					.At(0.32f, Freine).Rot(Corps, 15, -42, 0)
					.Rest(0.66f, Depasse).C
			};
			// Mare de sang : la langue du livre dégoutte, il le retourne comme un seau.
			B["mare_sang"] = {
				FMaker().At(0.10f, Freine).Face(Attaque).Rot(Corps, -16, 0, 0).Sq(Corps, 0.12f).Tome(0, 0, 58, -20, 0, 0).Book(0.35f).Pos(BrasD, 6, -10, 60)
					.At(0.18f, Accelere).Hit().Rot(Corps, 14, 0, 0).Sq(Corps, -0.1f).Tome(44, 0, 34, 118, 0, 0).Book(-0.1f).Pos(BrasD, 40, -10, 40).Rot(Tete, -18, 0, 0)
					.At(0.34f).Tome(44, 0, 34, 112, 0, 10)
					.At(0.46f).Tome(44, 0, 34, 120, 0, -10)
					.At(0.60f).Tome(44, 0, 34, 118, 0, 0).Face(Content)
					.Rest(0.95f).C
			};
			// Sacrifice : il ferme le poing, et le livre se ferme avec.
			B["sacrifice"] = {
				FMaker().At(0.08f, Freine).Face(Attaque).Rot(Corps, -12, -14, 0).Sq(Corps, 0.1f).Pos(BrasD, 40, 14, 70).Rot(BrasD, -20, 0, 20).Rot(Tete, -8, 10, 0)
					.At(0.14f, Accelere).Hit().Rot(Corps, 10, 10, 0).Sq(Corps, -0.12f).Pos(BrasD, 34, -8, 30).Rot(BrasD, 40, 0, -20).Sq(BrasD, -0.35f).Book(1.f).Tome(6, 0, 28, 0, 0, 0).Shake(2.4f)
					.At(0.40f).Shake(0).Face(Content)
					.At(0.52f, Depasse).Sq(BrasD, 0).Book(0)
					.Rest(0.80f).C
			};
			// Le livre croque : il recule, ouvre grand, se jette en avant en traînant son maître. Une fois par ici, une fois par là.
			B["morsure"] = {
				FMaker().At(0.08f, Freine).Face(Attaque).Rot(Corps, -18, 16, 0).Sq(Corps, -0.08f).Tome(-10, -4, 20, 30, 0, 0).Book(-0.18f).Pos(BrasD, -14, 10, 24).Rot(Tete, 6, -10, 0)
					.At(0.14f, Accelere).Hit().Pos(Racine, 26, 0, 0).Rot(Corps, 15, -10, 0).Sq(Corps, 0.12f).Tome(62, 0, 26, 78, 0, 0).Book(1.f).Pos(BrasD, -36, 16, 34).Rot(BrasD, -40, 0, 0).Rot(Tete, -26, 6, 0).Pos(JambeD, -22, 0, 12)
					.At(0.24f).Tome(62, 0, 26, 78, 0, 22).Shake(2.f)
					.At(0.34f).Tome(62, 0, 26, 78, 0, -22)
					.At(0.46f).Shake(0).Tome(62, 0, 26, 60, 0, 0).Book(0.8f)
					.Rest(0.80f, Depasse).C,
				FMaker().At(0.08f, Freine).Face(Peur).Rot(Corps, -14, -24, 0).Tome(-6, -22, 24, 30, -30, 0).Book(-0.18f).Pos(BrasD, 14, 10, 40).Rot(Tete, 0, 20, 0)
					.At(0.14f, Accelere).Hit().Face(Attaque).Pos(Racine, 24, 0, 0).Rot(Corps, 14, 26, 6).Sq(Corps, 0.1f).Tome(58, 14, 34, 82, 14, 40).Book(1.f).Pos(BrasD, 20, 26, 60).Rot(Tete, -20, -20, 0).Pos(JambeG, -20, 0, 12)
					.At(0.30f).Shake(2.f).Tome(58, 14, 34, 82, 14, 20)
					.At(0.46f).Shake(0).Book(0.8f)
					.Rest(0.80f, Depasse).C
			};
			// Vol : il lâche le livre, saute dessus. La suite est tenue par l'état bRide.
			B["vol_livre"] = {
				FMaker().Legs().At(0.08f, Freine).Face(Attaque).Sq(Corps, -0.26f).Rot(Corps, 18, 0, 0).Tome(16, 0, -20, 0, 0, 0).Book(-0.18f).Pos(BrasD, -20, 14, 10)
					.At(0.16f, Accelere).Hit().Face(Content).Pos(Racine, 0, 0, 34).Sq(Corps, 0.22f).Rot(Corps, -8, 0, 0).Tome(0, -34, 56, 0, 0, 0).Pos(BrasD, 0, 34, 56).Pos(JambeG, 10, 0, 16).Pos(JambeD, -10, 0, 16)
					.At(0.34f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.2f).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0)
					.Rest(0.50f, Depasse).C
			};
			// Festin : le livre a si faim qu'il lui échappe presque, puis il rote.
			B["festin"] = {
				FMaker().At(0.10f, Freine).Face(Peur).Rot(Corps, -20, 0, 0).Tome(-6, 0, 44, 20, 0, 0).Book(-0.2f).Pos(BrasD, 16, -26, 48).Shake(4.f).Rot(Tete, 10, 0, 0)
					.At(0.18f, Accelere).Hit().Face(Attaque).Pos(Racine, 34, 0, 0).Rot(Corps, 18, 0, 0).Sq(Corps, 0.18f).Tome(74, 0, 44, 88, 0, 0).Sq(BrasG, 0.3f).Book(1.f).Pos(BrasD, 58, -20, 44).Rot(Tete, -34, 0, 0).Pos(JambeG, -24, 0, 18).Pos(JambeD, -30, 0, 10).Shake(0)
					.At(0.42f).Pos(Racine, 10, 0, 0).Rot(Corps, -10, 0, 0).Sq(Corps, -0.05f).Tome(10, 0, 22, 20, 0, 0).Sq(BrasG, 0).Pos(BrasD, 16, -26, 30).Rot(Tete, 6, 0, 0).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0)
					.At(0.62f).Sq(BrasG, 0.2f).Book(0.86f)
					.At(0.76f).Sq(BrasG, -0.12f).Book(1.f)
					.At(0.92f, Accelere).Sq(BrasG, 0.1f).Book(0.35f).Face(Touche).Rot(Tete, -10, 24, 0)
					.At(1.10f).Book(0).Face(Content)
					.Rest(1.45f).C
			};
			B["attente"] = {
				// Il lit ; le livre lui claque au nez.
				FMaker().At(0.40f).Rot(Tete, 22, 0, 0).Tome(0, 0, 14, -18, 0, 0).Pos(BrasD, 24, -14, 20)
					.At(0.80f).Pos(BrasD, 24, -4, 20).Rot(Tete, 24, 8, 0)
					.At(1.10f).Pos(BrasD, 24, -16, 20).Rot(Tete, 26, -6, 0)
					.At(1.18f, Accelere).Book(1.f).Face(Peur).Rot(Tete, -16, 0, 0).Rot(Corps, -14, 0, 0).Pos(Racine, -6, 0, 10).Pos(BrasD, -10, 22, 56).Sq(Corps, 0.12f)
					.At(1.30f, Accelere).Pos(Racine, -6, 0, 0).Sq(Corps, -0.1f)
					.At(1.75f).Face(Attaque).Rot(Tete, 14, 0, 10).Rot(Corps, 4, 0, 0).Sq(Corps, 0).Pos(BrasD, 6, 0, 10)
					.At(1.90f, Depasse).Book(0)
					.Rest(2.3f).C,
				// Il caresse la couverture : le livre ronronne.
				FMaker().Face(Content).At(0.30f).Pos(BrasD, 22, -34, 14).Rot(BrasD, 30, 0, -20).Rot(Tete, 14, 14, 0).Book(0.12f)
					.At(0.60f).Pos(BrasD, 34, -34, 10).Shake(0.8f).Book(-0.05f)
					.At(0.90f).Pos(BrasD, 16, -34, 14).Book(0.12f)
					.At(1.20f).Pos(BrasD, 34, -34, 10).Book(-0.05f)
					.At(1.50f).Pos(BrasD, 18, -30, 16).Book(0.1f)
					.Rest(1.95f).C
			};
			B["victoire"] = {
				FMaker().Face(Content).At(0.14f, Freine).Sq(Corps, -0.2f).Rot(Corps, 14, 0, 0)
					.At(0.34f, Freine).Sq(Corps, 0.18f).Rot(Corps, -20, 0, 0).Rot(Tete, -18, 0, 0).Tome(10, -10, 66, -30, 0, 0).Pos(BrasD, 6, 14, 78).Rot(BrasD, -40, 0, 16)
					.At(0.44f, Accelere).Book(0.9f)
					.At(0.54f, Accelere).Book(-0.1f)
					.At(0.64f, Accelere).Book(0.9f)
					.At(0.76f, Accelere).Book(-0.1f).Shake(1.4f)
					.At(1.0f).Shake(0)
					.Rest(1.4f).C
			};
			// Mort : il tombe à genoux ; le livre, vexé, se referme sur lui.
			B["mort"] = {
				FMaker().Face(Touche).At(0.12f, Freine).Rot(Corps, -14, 0, 0).Sq(Corps, 0.1f).Pos(BrasD, 0, 20, 50)
					.At(0.46f, Accelere).Face(Peur).Sq(Corps, -0.34f).Rot(Corps, 10, 0, 0).Tome(12, 0, -10, 0, 0, 0).Pos(BrasD, 24, 8, -20)
					.At(0.80f).Rot(Tete, 20, 0, 10)
					.At(1.05f, Accelere).Face(Mort).Rot(Racine, 78, 0, 0).Pos(Racine, -34, 0, 48).Sq(Corps, -0.1f).Pos(BrasD, 30, 24, 0)
					.At(1.40f)
					.At(1.50f, Accelere).Book(1.f).Hold()
			};
			return B;
		}

		/** Le musicien : la guitare tient au corps, la main droite gratte et la gauche glisse sur le manche.
		 *  « Bouclier » est son chapeau, posé sur la tête : il peut sauter ou se lever pour saluer. */
		FBank BuildMusicien()
		{
			FBank B;
			// Accord : un coup de main vers le bas, puis vers le haut. Court et léger, il joue sans arrêt.
			B["accord"] = {
				FMaker().At(0.05f, Freine).Face(Content).Rot(Corps, -5, 8, 5).Pos(BrasD, 2, 2, 22).Rot(Arme, 6, 0, 0).Rot(Tete, 0, -6, -9)
					.At(0.11f, Accelere).Hit().Rot(Corps, 5, -6, 7).Sq(Corps, -0.09f).Pos(BrasD, 6, 2, -20).Rot(Arme, -8, 0, 0).Pos(BrasG, 0, 6, -2).Rot(Tete, 4, 6, -12)
					.At(0.24f, Freine).Sq(Corps, 0.02f).Pos(BrasD, 4, 2, -14)
					.Rest(0.46f).C,
				FMaker().At(0.05f, Freine).Face(Content).Rot(Corps, 4, -8, -5).Pos(BrasD, 6, 2, -20).Rot(Arme, -6, 0, 0).Rot(Tete, 0, 6, 9)
					.At(0.11f, Accelere).Hit().Rot(Corps, -5, 6, -7).Sq(Corps, 0.09f).Pos(Racine, 0, 0, 6).Pos(BrasD, 2, 2, 24).Rot(Arme, 8, 0, 0).Pos(BrasG, 0, -6, 2).Rot(Tete, -6, -6, 12)
					.At(0.24f, Freine).Sq(Corps, -0.02f).Pos(Racine, 0, 0, 0).Pos(BrasD, 3, 2, 16)
					.Rest(0.46f).C
			};
			// Notes : il pointe le manche vers l'ennemi et gratte sec.
			B["notes"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -10, -14, 0).Pos(BrasD, 0, 8, 24).Rot(Arme, 0, 16, 10).Pos(BrasG, 8, 8, 8).Rot(Tete, 0, 12, 0)
					.At(0.11f, Accelere).Hit().Pos(Racine, 8, 0, 0).Rot(Corps, 13, 20, 0).Sq(Corps, -0.12f).Pos(BrasD, 12, 4, -20).Rot(Arme, -4, 34, 6).Pos(BrasG, 30, 18, 8).Rot(Tete, -8, -18, 0)
					.At(0.24f, Freine).Sq(Corps, 0.02f).Rot(Corps, 8, 16, 0)
					.Rest(0.46f).C,
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -8, 18, 4).Pos(BrasD, 8, 4, -22).Rot(Arme, 0, 28, 6).Pos(BrasG, 24, 14, 6).Rot(Tete, 0, -16, 0)
					.At(0.11f, Accelere).Hit().Pos(Racine, 8, 0, 5).Rot(Corps, 12, -8, -6).Sq(Corps, 0.10f).Pos(BrasD, 12, 6, 28).Rot(Arme, 6, 14, 10).Pos(BrasG, 16, 10, 14).Rot(Tete, -8, 8, 6)
					.At(0.24f, Freine).Sq(Corps, -0.02f).Pos(Racine, 6, 0, 0)
					.Rest(0.46f).C
			};
			// Danse endiablée : un tour sur lui-même, puis deux coups de talon.
			B["danse"] = {
				FMaker().Legs().At(0.08f, Freine).Face(Content).Sq(Corps, -0.2f).Rot(Racine, 0, -30, 0).Pos(BrasD, 2, 2, 20)
					.At(0.20f, Accelere).Hit().Pos(Racine, 0, 0, 24).Rot(Racine, 0, 200, 0).Sq(Corps, 0.16f).Pos(BrasD, 6, 2, -20).Rot(Tete, -8, 0, 0).Pos(Bouclier, 0, 0, 12).Pos(JambeD, 0, 8, 16).Rot(JambeD, 0, 0, 24)
					.At(0.38f, Freine).Rot(Racine, 0, 360, 0).Pos(Racine, 0, 0, 0).Sq(Corps, -0.14f).Pos(Bouclier, 0, 0, 0).Pos(JambeD, 0, 0, 0).Rot(JambeD, 0, 0, 0)
					.Unwind()
					.At(0.50f).Rot(Corps, 0, 0, 14).Rot(Tete, 0, 0, -16).Pos(BrasD, 2, 2, 20).Pos(JambeG, 12, 0, 16).Rot(JambeG, -24, 0, 0).Sq(Corps, 0.05f)
					.At(0.60f, Accelere).Pos(JambeG, 12, 0, 0).Rot(JambeG, 0, 0, 0).Pos(BrasD, 6, 2, -18).Sq(Corps, -0.08f)
					.At(0.72f).Rot(Corps, 0, 0, -14).Rot(Tete, 0, 0, 16).Pos(BrasD, 2, 2, 20).Pos(JambeG, 0, 0, 0).Pos(JambeD, 12, 0, 16).Rot(JambeD, -24, 0, 0).Sq(Corps, 0.05f)
					.At(0.82f, Accelere).Pos(JambeD, 12, 0, 0).Rot(JambeD, 0, 0, 0).Pos(BrasD, 6, 2, -18).Sq(Corps, -0.08f)
					.Rest(1.08f).C
			};
			// Piñata : il la lance par-dessus l'épaule, bien en l'air, et la regarde se balancer.
			B["pinata"] = {
				FMaker().At(0.08f, Freine).Face(Content).Rot(Corps, 14, 26, 0).Sq(Corps, -0.18f).Pos(BrasD, -30, 14, -14).Rot(Arme, 0, -14, 0)
					.At(0.18f, Accelere).Hit().Pos(Racine, 6, 0, 16).Rot(Corps, -14, -20, 0).Sq(Corps, 0.18f).Pos(BrasD, 34, 4, 74).Rot(Tete, -14, 14, 0)
					.At(0.36f, Freine).Pos(Racine, 6, 0, 0).Sq(Corps, -0.06f).Pos(BrasD, 28, 10, 66)
					.At(0.60f).Rot(Tete, -14, 14, 10)
					.Rest(0.90f).C
			};
			// Grito : il se ramasse, puis hurle la tête en arrière ; le chapeau s'envole et retombe.
			B["grito"] = {
				FMaker().At(0.09f, Freine).Face(Touche).Sq(Corps, -0.26f).Rot(Corps, 24, 0, 0).Rot(Tete, 14, 0, 0).Pos(BrasD, 2, 2, 20)
					.At(0.18f, Accelere).Hit().Face(Attaque).Pos(Racine, 10, 0, 8).Sq(Corps, 0.2f).Sq(Tete, 0.12f).Rot(Corps, 8, 0, 0).Rot(Tete, -30, 0, 0).Pos(BrasD, 6, 2, -20).Rot(Arme, 10, 0, 14).Pos(Bouclier, -8, 0, 34).Rot(Bouclier, -14, 0, 10).Shake(3.f)
					.At(0.34f, Freine).Pos(Racine, 10, 0, 0).Pos(Bouclier, -8, 0, 40).Rot(Bouclier, -8, 0, -10)
					.At(0.56f, Accelere).Pos(Bouclier, 0, 0, 0).Rot(Bouclier, 0, 0, 0).Sq(Corps, 0.08f).Shake(1.6f)
					.At(0.64f, Freine).Sq(Tete, -0.12f).Shake(0).Face(Content)
					.Rest(0.92f, Depasse).C
			};
			// Fiesta : la guitare brandie au ciel, puis trois grands accords.
			B["fiesta"] = {
				FMaker().At(0.10f, Freine).Face(Content).Sq(Corps, -0.22f).Rot(Corps, 12, 0, 0).Pos(BrasD, 2, 2, -12)
					.At(0.24f, Accelere).Hit().Pos(Racine, 0, 0, 32).Sq(Corps, 0.2f).Rot(Corps, -12, 0, 0).Rot(Tete, -14, 0, 0).Pos(Arme, 14, 0, 34).Rot(Arme, 16, 0, 20).Pos(BrasG, 14, 4, 56).Pos(BrasD, 14, 2, 34).Pos(Bouclier, 0, 0, 14)
					.At(0.40f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.2f).Pos(Bouclier, 0, 0, 0).Pos(Arme, 4, 0, 6).Rot(Arme, 0, 0, 0).Pos(BrasG, 4, 0, 6).Pos(BrasD, 8, 2, -18).Rot(Corps, 6, 0, 10).Rot(Tete, 0, 0, -12)
					.At(0.52f).Pos(BrasD, 4, 2, 24).Rot(Corps, -4, 0, 0).Sq(Corps, 0.06f)
					.At(0.62f, Accelere).Pos(BrasD, 8, 2, -18).Rot(Corps, 6, 0, -10).Rot(Tete, 0, 0, 12).Sq(Corps, -0.12f)
					.At(0.74f).Pos(BrasD, 4, 2, 24).Rot(Corps, -4, 0, 0).Sq(Corps, 0.06f)
					.At(0.84f, Accelere).Pos(BrasD, 8, 2, -18).Rot(Corps, 6, 0, 10).Rot(Tete, 0, 0, -12).Sq(Corps, -0.12f)
					.Rest(1.12f, Depasse).C
			};
			// Danse macabre : il dresse la guitare comme un violon, l'archet monte, et les morts se lèvent avec sa main.
			B["danse_macabre"] = {
				FMaker().At(0.12f, Freine).Face(Attaque).Sq(Corps, -0.24f).Rot(Corps, 24, 0, 0).Rot(Tete, 18, 0, 0).Pos(BrasD, 10, 8, -26).Pos(BrasG, 6, -8, -10).Rot(Arme, 0, 0, -10)
					.At(0.30f, Freine).Sq(Corps, -0.28f).Pos(BrasD, 26, 16, -26).Shake(1.2f)
					.At(0.42f, Accelere).Hit().Face(Content).Pos(Racine, 0, 0, 10).Sq(Corps, 0.2f).Rot(Corps, -14, 0, 0).Rot(Tete, -20, 0, 12).Pos(BrasD, 26, 26, 72).Pos(BrasG, 8, -6, 16).Rot(Arme, 14, 0, 22).Pos(Bouclier, 0, 0, 10).Shake(2.f)
					.At(0.62f, Freine).Pos(Racine, 0, 0, 0).Pos(Bouclier, 0, 0, 0).Rot(Tete, -18, 0, -12).Shake(0)
					.At(0.78f, Accelere).Rot(Corps, 4, 18, 8).Pos(BrasD, 6, 2, -20).Rot(Arme, 4, 0, 10).Sq(Corps, -0.12f).Rot(Tete, 4, -14, -12)
					.At(0.92f, Accelere).Rot(Corps, 4, -18, -8).Pos(BrasD, 4, 2, 22).Rot(Tete, 4, 14, 12).Sq(Corps, 0.06f)
					.Rest(1.20f, Depasse).C
			};
			// Écho : la main à l'oreille, il écoute l'allié, puis lui répond d'un grand coup de guitare.
			B["echo"] = {
				FMaker().At(0.12f, Freine).Face(Neutre).Rot(Corps, -4, 16, 12).Sq(Corps, -0.08f).Rot(Tete, 0, -30, 20).Pos(BrasD, -20, 24, 62).Pos(Bouclier, 0, 0, 6)
					.At(0.24f).Rot(Tete, 0, -32, 26).Pos(BrasD, -20, 24, 66)
					.At(0.33f, Accelere).Hit().Face(Content).Pos(Racine, 8, 0, 14).Rot(Corps, 8, -18, -8).Sq(Corps, 0.16f).Pos(BrasD, 8, 2, -22).Rot(Arme, 8, 0, 14).Rot(Tete, -12, -10, -10).Pos(Bouclier, 0, 0, 14)
					.At(0.48f, Freine).Pos(Racine, 6, 0, 0).Sq(Corps, -0.12f).Pos(Bouclier, 0, 0, 0)
					// la réponse, plus petite
					.At(0.62f).Pos(BrasD, 4, 2, 16).Rot(Corps, -2, 6, 6).Rot(Tete, 0, 8, 10).Sq(Corps, 0.02f)
					.At(0.70f, Accelere).Pos(BrasD, 6, 2, -12).Rot(Corps, 4, -6, -4).Sq(Corps, -0.05f)
					.Rest(0.98f, Depasse).C
			};
			// Berceuse : il berce la guitare dans ses bras comme un bébé, puis s'endort presque dessus.
			B["berceuse"] = {
				FMaker().At(0.16f, Freine).Face(Content).Rot(Corps, 4, 0, 13).Rot(Tete, 8, -14, 16).Pos(Arme, 6, 0, 12).Rot(Arme, 0, 0, -16).Pos(BrasG, 12, 2, 8).Pos(BrasD, 12, -2, 2)
					.At(0.46f).Hit().Rot(Corps, 4, 0, -13).Rot(Tete, 8, 10, -14).Rot(Arme, 0, 0, 14).Pos(BrasG, 12, 2, 2).Pos(BrasD, 12, -2, 8)
					.At(0.78f).Rot(Corps, 4, 0, 11).Rot(Tete, 10, -10, 16).Rot(Arme, 0, 0, -12).Pos(BrasG, 12, 2, 8).Pos(BrasD, 12, -2, 2)
					.At(1.02f).Rot(Corps, 10, 0, 0).Rot(Tete, 26, 0, 8).Sq(Corps, -0.12f).Rot(Arme, 0, 0, 0)
					.At(1.18f, Freine).Rot(Tete, -8, 0, 0).Sq(Corps, 0.06f).Face(Touche) // il se réveille en sursaut
					.Rest(1.45f, Depasse).C
			};
			// Boléro : six coups de guitare, chacun plus ample que le précédent, puis il saute et frappe de tout son poids.
			{
				FMaker M;
				M.At(0.12f, Freine).Face(Neutre).Rot(Corps, -4, 6, 3).Pos(BrasD, 2, 2, 14);
				for (int I = 0; I < 6; ++I)
				{
					const float T = 0.30f + 0.5f * I, K = 0.45f + 0.16f * I, S = I % 2 ? -1.f : 1.f; // les temps d'ArcAbilities : BeatTime (à sept notes ; avec plus de notes, le saut final tombe juste aussi)
					M.At(T, Accelere);
					if (I == 0) M.Hit();
					if (I == 3) M.Face(Attaque);
					M.Pos(Racine, 0, 0, 0).Rot(Corps, 8 * K, -10 * S * K, 9 * S * K).Sq(Corps, -0.13f * K).Pos(BrasD, 6, 2, -22 * K).Rot(Arme, -8 * K, 0, 6 * K).Rot(Tete, 8 * K, 6 * S * K, -14 * S * K);
					M.At(T + 0.27f, Freine).Pos(Racine, 0, 0, 13 * K).Rot(Corps, -7 * K, 0, 0).Sq(Corps, 0.10f * K).Pos(BrasD, 2, 4, 30 * K).Rot(Arme, 6 * K, 0, 0).Rot(Tete, -9 * K, 0, 0).Pos(Bouclier, 0, 0, 9 * K);
				}
				B["bolero"] = { M.At(3.18f, Freine).Pos(Racine, 0, 0, 46).Rot(Corps, -20, 0, 0).Sq(Corps, 0.2f).Pos(BrasD, 6, 14, 70).Rot(Tete, -18, 0, 0).Pos(Bouclier, 0, 0, 20)
					.At(3.30f, Accelere).Pos(Racine, 0, 0, 0).Rot(Corps, 22, 0, 0).Sq(Corps, -0.28f).Pos(BrasD, 10, 2, -26).Rot(Arme, -10, 0, 10).Rot(Tete, 6, 0, 0).Pos(Bouclier, 0, 0, 0).Shake(3.f)
					.At(3.52f, Freine).Sq(Corps, -0.06f).Shake(0).Face(Content).Pos(BrasD, 14, 22, 60).Rot(Corps, -6, 0, 0)
					.Rest(4.0f, Depasse).C };
			}
			// Changer de mode : la guitare fait un tour, il la rattrape de l'autre humeur.
			const auto Flip = [](EFace F, float Turn) {
				return FMaker().At(0.06f, Freine).Sq(Corps, -0.12f).Pos(BrasD, 4, 8, -10).Pos(BrasG, 6, -8, -8)
					.At(0.20f, Freine).Hit().Face(F).Sq(Corps, 0.12f).Pos(Arme, 12, 0, 30).Rot(Arme, 0, 0, Turn * 0.55f).Pos(BrasD, 10, 16, 20).Pos(BrasG, 10, -10, 20).Rot(Tete, -10, 0, 0)
					.At(0.34f, Accelere).Pos(Arme, 0, 0, 0).Rot(Arme, 0, 0, Turn).Pos(BrasD, 0, 0, 0).Pos(BrasG, 0, 0, 0).Sq(Corps, -0.12f).Rot(Tete, 4, 0, 0)
					.Unwind()
					.Rest(0.52f, Depasse).C; };
			B["mode_attaque"] = { Flip(Attaque, 360.f) };
			B["mode_soutien"] = { Flip(Content, -360.f) };
			B["attente"] = {
				// Il accorde sa guitare, l'oreille collée dessus. Une corde casse presque.
				FMaker().At(0.35f).Face(Neutre).Rot(Tete, 12, -20, -14).Pos(BrasG, -4, -16, 6).Rot(Corps, 4, -6, -4)
					.At(0.60f, Accelere).Pos(BrasD, 6, 2, -14)
					.At(0.95f).Pos(BrasD, 2, 2, 8).Rot(BrasG, 0, 0, 30)
					.At(1.20f, Accelere).Pos(BrasD, 6, 2, -14).Face(Touche).Rot(Tete, -8, -10, 6).Sq(Corps, 0.08f)
					.At(1.65f).Rot(BrasG, 0, 0, -20).Face(Neutre).Rot(Tete, 12, -20, -14).Pos(BrasD, 2, 2, 8).Sq(Corps, 0)
					.At(1.95f, Accelere).Pos(BrasD, 6, 2, -14).Face(Content).Rot(Tete, -6, 0, 10)
					.Rest(2.6f).C,
				// Petite sérénade, en se balançant d'un pied sur l'autre.
				FMaker().Face(Content).At(0.25f).Rot(Corps, 0, 0, 11).Rot(Tete, 0, 0, -13).Pos(BrasD, 6, 2, -14).Pos(JambeG, 0, 0, 9)
					.At(0.50f).Rot(Corps, 0, 0, -11).Rot(Tete, 0, 0, 13).Pos(BrasD, 2, 2, 14).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 9).Pos(BrasG, 0, 8, 0)
					.At(0.75f).Rot(Corps, 0, 0, 11).Rot(Tete, 0, 0, -13).Pos(BrasD, 6, 2, -14).Pos(JambeG, 0, 0, 9).Pos(JambeD, 0, 0, 0).Pos(BrasG, 0, 0, 0)
					.At(1.00f).Rot(Corps, 0, 0, -11).Rot(Tete, 0, 0, 13).Pos(BrasD, 2, 2, 14).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 9)
					.At(1.30f, Freine).Rot(Corps, -8, 0, 0).Rot(Tete, -12, 0, 0).Pos(JambeD, 0, 0, 0).Pos(BrasD, 10, 22, 40)
					.Rest(1.9f).C
			};
			// Victoire : grand accord, puis il salue du chapeau.
			B["victoire"] = {
				FMaker().Face(Content).At(0.12f, Freine).Sq(Corps, -0.2f).Pos(BrasD, 2, 2, 22)
					.At(0.30f, Freine).Pos(Racine, 0, 0, 38).Sq(Corps, 0.16f).Pos(BrasD, 6, 2, -20).Rot(Tete, -12, 0, 0).Pos(Bouclier, 0, 0, 16)
					.At(0.46f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.16f).Pos(Bouclier, 0, 0, 0).Pos(BrasD, 4, 18, 74)
					.At(0.66f, Freine).Rot(Corps, 24, 0, 0).Sq(Corps, 0).Pos(Bouclier, 22, 24, 26).Rot(Bouclier, 24, 0, 16).Pos(BrasD, 30, 34, 72)
					.At(1.00f).Rot(Corps, 26, 0, 0)
					.At(1.20f).Rot(Corps, -4, 0, 0).Pos(Bouclier, 0, 0, 0).Rot(Bouclier, 0, 0, 0).Pos(BrasD, 4, 16, 66)
					.Rest(1.5f, Depasse).C
			};
			// Mort : un dernier accord, il tombe sur le dos, le chapeau lui retombe sur la figure.
			B["mort"] = {
				FMaker().Face(Touche).At(0.10f, Freine).Rot(Corps, -14, 0, 0).Sq(Corps, 0.12f).Pos(BrasD, 6, 2, -20)
					.At(0.40f).Face(Peur).Rot(Racine, -12, 0, 0).Rot(Corps, 6, 0, 0).Sq(Corps, 0).Pos(BrasD, 2, 2, 20).Rot(Tete, -8, 0, 12)
					.At(0.74f, Accelere).Face(Mort).Rot(Racine, -84, 0, 0).Pos(Racine, 40, 0, 50).Rot(Corps, 0, 0, 0).Rot(Tete, 0, 0, 0).Pos(BrasD, -6, 30, 0).Pos(BrasG, -10, -14, 0).Pos(Bouclier, 10, 0, 70).Rot(Bouclier, 40, 0, 0)
					.At(0.86f, Freine).Rot(Racine, -78, 0, 0).Pos(Racine, 40, 0, 58).Pos(Bouclier, 60, 0, 60).Rot(Bouclier, 80, 0, 0)
					.At(1.02f, Accelere).Rot(Racine, -84, 0, 0).Pos(Racine, 40, 0, 50).Pos(Bouclier, 34, 0, -2).Rot(Bouclier, 100, 0, 0)
					.At(1.40f).Rot(Tete, 0, 0, 6).Hold()
			};
			return B;
		}

		/** Le pistolero : ses armes pointent déjà devant lui au repos. BrasD porte l'arme en main, BrasG est libre, ou porte le second revolver. */
		FBank BuildPistolero()
		{
			FBank B;
			// Revolver : il dégaine de la hanche, puis à bout de bras. Le recul remonte jusqu'au chapeau.
			B["revolver"] = {
				FMaker().At(0.03f, Freine).Face(Attaque).Rot(Corps, 6, -16, 0).Rot(Tete, -4, 14, 0).Pos(BrasD, 26, -12, 34)
					.At(0.05f, Accelere).Hit().Rot(Corps, -5, -12, 0).Pos(BrasD, 6, -10, 46).Rot(BrasD, -30, 0, 0).Pos(Bouclier, 0, 0, 4)
					.At(0.14f, Freine).Rot(Corps, 5, -14, 0).Pos(BrasD, 24, -12, 34).Rot(BrasD, 0, 0, 0).Pos(Bouclier, 0, 0, 0)
					.Rest(0.34f).C,
				FMaker().At(0.03f, Freine).Face(Attaque).Rot(Corps, 6, -22, 4).Rot(Tete, -4, 20, 0).Pos(BrasD, 30, -14, 26).Rot(BrasD, 0, 0, -24)
					.At(0.05f, Accelere).Hit().Rot(Corps, -4, -18, 2).Pos(BrasD, 10, -12, 38).Rot(BrasD, -34, 0, -24).Pos(Bouclier, 0, 0, 4)
					.At(0.14f, Freine).Rot(Corps, 5, -20, 2).Pos(BrasD, 28, -14, 26).Rot(BrasD, 0, 0, -16).Pos(Bouclier, 0, 0, 0)
					.Rest(0.34f).C
			};
			// Deux revolvers : gauche, droite, les bras se croisent presque.
			B["akimbo"] = {
				FMaker().At(0.03f, Freine).Face(Attaque).Rot(Corps, 6, -14, 0).Rot(Tete, -4, 12, 0).Pos(BrasD, 28, -14, 34).Pos(BrasG, 24, 12, 28)
					.At(0.05f, Accelere).Hit().Rot(Corps, -5, -18, 0).Pos(BrasD, 6, -10, 48).Rot(BrasD, -36, 0, 0).Pos(BrasG, 32, 14, 30).Pos(Bouclier, 0, 0, 5)
					.At(0.14f, Freine).Rot(Corps, 5, -8, 0).Pos(BrasD, 24, -12, 34).Rot(BrasD, 0, 0, 0).Pos(Bouclier, 0, 0, 0)
					.Rest(0.34f).C,
				FMaker().At(0.03f, Freine).Face(Attaque).Rot(Corps, 6, 14, 0).Rot(Tete, -4, -12, 0).Pos(BrasG, 28, 14, 34).Pos(BrasD, 24, -12, 28)
					.At(0.05f, Accelere).Hit().Rot(Corps, -5, 18, 0).Pos(BrasG, 6, 10, 48).Rot(BrasG, -36, 0, 0).Pos(BrasD, 32, -14, 30).Pos(Bouclier, 0, 0, 5)
					.At(0.14f, Freine).Rot(Corps, 5, 8, 0).Pos(BrasG, 24, 12, 34).Rot(BrasG, 0, 0, 0).Pos(Bouclier, 0, 0, 0)
					.Rest(0.34f).C
			};
			// Tromblon : l'arme est plus forte que lui. Il ferme les yeux et recule d'un pas à chaque coup.
			B["tromblon"] = {
				FMaker().At(0.07f, Freine).Face(Attaque).Rot(Corps, 14, -10, 0).Sq(Corps, -0.08f).Pos(BrasD, 24, -16, 26).Pos(BrasG, 52, 34, 34).Rot(Tete, -8, 8, 0)
					.At(0.11f, Accelere).Hit().Face(Touche).Pos(Racine, -16, 0, 6).Rot(Corps, -20, -6, 0).Sq(Corps, 0.10f).Pos(BrasD, -4, -14, 44).Rot(BrasD, -34, 0, 0).Pos(BrasG, 26, 30, 60).Pos(JambeG, 14, 0, 8).Pos(Bouclier, -4, 0, 12).Shake(2.4f)
					.At(0.24f, Freine).Pos(Racine, -18, 0, 0).Shake(0).Sq(Corps, -0.1f).Pos(JambeG, 0, 0, 0)
					.At(0.36f).Face(Content).Rot(Corps, 8, -6, 0).Pos(BrasD, 14, -14, 26).Rot(BrasD, 0, 0, 0).Pos(BrasG, 44, 30, 30).Pos(Bouclier, 0, 0, 0).Pos(Racine, -8, 0, 0)
					.Rest(0.62f).C
			};
			// Vide-barillet : l'autre main bat le chien, il tremble de partout.
			{
				FMaker M;
				M.At(0.12f, Freine).Face(Attaque).Rot(Corps, 14, -10, 0).Sq(Corps, -0.14f).Pos(BrasD, 24, -18, 18).Pos(BrasG, 30, 40, 38).Rot(Tete, -10, 8, 0);
				for (int i = 0; i < 6; ++i)
				{
					const float T = 0.16f + 0.08f * float(i), D = i % 2 ? 1.f : -1.f;
					M.At(T, Accelere).Rot(Corps, 2, -10 + 5 * D, 3 * D).Pos(BrasD, 14, -18, 24).Rot(BrasD, -16, 5 * D, 0).Pos(BrasG, 14, 42, 28).Pos(Bouclier, 0, 0, 5);
					if (i == 0) M.Hit().Shake(1.6f);
					M.At(T + 0.04f, Freine).Rot(Corps, 10, -10, 0).Pos(BrasD, 24, -18, 18).Rot(BrasD, 0, 4 * D, 0).Pos(BrasG, 32, 40, 40).Pos(Bouclier, 0, 0, 0);
				}
				// il souffle sur le canon
				M.At(0.82f, Freine).Shake(0).Face(Content).Rot(Corps, -4, 0, 0).Sq(Corps, 0).Pos(BrasD, 10, -30, 44).Rot(BrasD, -80, 0, 0).Pos(BrasG, 0, 0, 6).Rot(Tete, 6, 10, 0);
				M.At(1.02f).Sq(Corps, 0.06f);
				B["barillet"] = { M.Rest(1.30f, Depasse).C };
			}
			// Dynamite : de la main gauche, bien trop content.
			B["dynamite"] = {
				FMaker().At(0.12f, Freine).Face(Content).Rot(Corps, -20, -34, 0).Sq(Corps, 0.12f).Pos(BrasG, -30, 4, 78).Rot(BrasG, -40, 0, 0).Rot(Tete, 0, 26, 0).Pos(JambeG, 16, 0, 16).Pos(BrasD, 14, 6, 14)
					.At(0.20f, Accelere).Hit().Face(Attaque).Pos(Racine, 12, 0, 0).Rot(Corps, 24, 34, 0).Sq(Corps, -0.14f).Pos(BrasG, 60, 24, 46).Rot(BrasG, 70, 0, 0).Rot(Tete, -18, -24, 0).Pos(JambeG, 0, 0, 0).Pos(JambeD, -22, 0, 12)
					.At(0.36f, Freine).Face(Peur).Pos(BrasG, 48, 22, 20)
					// il se bouche une oreille
					.At(0.54f).Pos(Racine, 0, 0, 0).Pos(JambeD, 0, 0, 0).Rot(Corps, 10, -14, 0).Sq(Corps, -0.18f).Pos(BrasG, 8, 6, 62).Rot(BrasG, 0, 0, 0).Rot(Tete, 6, 10, 10).Pos(BrasD, 6, 4, 50)
					.At(0.78f).Shake(0.8f)
					.Rest(1.02f, Depasse).Shake(0).C
			};
			// Boum commandé : il serre le poing, ou plutôt il appuie sur un détonateur qui n'existe pas.
			B["detonation"] = {
				FMaker().At(0.07f, Freine).Face(Content).Sq(Corps, 0.16f).Rot(Corps, -8, 0, 0).Pos(BrasG, 24, 26, 72).Pos(BrasD, 6, 4, 30)
					.At(0.12f, Accelere).Hit().Sq(Corps, -0.24f).Rot(Corps, 18, 0, 0).Pos(BrasG, 30, 28, 4).Shake(2.f)
					.Rest(0.46f, Depasse).C
			};
			// Lasso : deux tours au-dessus du chapeau, il lance, il tire.
			B["lasso"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, -6, 14, 0).Pos(BrasG, 20, 8, 92).Pos(BrasD, 10, 6, 14)
					.At(0.11f, Lineaire).Pos(BrasG, -4, 34, 96).Rot(Corps, -8, 4, 6)
					.At(0.16f, Lineaire).Pos(BrasG, -30, 4, 94).Rot(Corps, -10, -16, -4)
					.At(0.24f, Accelere).Hit().Rot(Corps, 18, 28, 0).Sq(Corps, -0.1f).Pos(BrasG, 64, 20, 50).Rot(BrasG, 60, 0, 0).Pos(Racine, 10, 0, 0).Rot(Tete, -12, -18, 0)
					.At(0.34f).Pos(BrasG, 60, 20, 46)
					.At(0.44f, Accelere).Pos(Racine, -10, 0, 0).Rot(Corps, -22, -14, 0).Sq(Corps, 0.08f).Pos(BrasG, -10, 14, 34).Rot(BrasG, 0, 0, 0).Pos(JambeD, -20, 0, 0).Rot(Tete, 6, 8, 0)
					.Rest(0.80f, Depasse).C
			};
			// Recul : il s'arc-boute, tire, et s'envole les quatre fers en l'air.
			B["recul"] = {
				FMaker().Legs().At(0.14f, Freine).Face(Peur).Rot(Corps, 22, -8, 0).Sq(Corps, -0.24f).Pos(BrasD, 28, -18, 14).Pos(BrasG, 54, 34, 22).Pos(JambeG, 18, 0, 0).Pos(JambeD, -22, 0, 0).Rot(Tete, -14, 6, 0)
					.At(0.20f, Accelere).Hit().Face(Touche).Rot(Racine, -26, 0, 0).Pos(Racine, 0, 0, 18).Rot(Corps, -30, 0, 0).Sq(Corps, 0.16f).Pos(BrasD, 34, -14, 56).Rot(BrasD, -30, 0, 0).Pos(BrasG, 44, 20, 66).Pos(JambeG, 34, -6, 30).Rot(JambeG, -60, 0, 0).Pos(JambeD, 34, 6, 22).Rot(JambeD, -50, 0, 0).Pos(Bouclier, 10, 0, 26).Shake(3.f)
					.At(0.46f).Shake(0).Rot(JambeG, -30, 0, 0).Rot(JambeD, -70, 0, 0)
					.At(0.60f, Accelere).Rot(Racine, 0, 0, 0).Pos(Racine, 0, 0, 0).Rot(Corps, 20, 0, 0).Sq(Corps, -0.26f).Pos(JambeG, 10, 0, 0).Rot(JambeG, 0, 0, 0).Pos(JambeD, -10, 0, 0).Rot(JambeD, 0, 0, 0).Pos(BrasD, 14, -4, 16).Rot(BrasD, 0, 0, 0).Pos(BrasG, 4, -10, 40).Pos(Bouclier, 0, 0, 0)
					.At(0.74f).Face(Content).Free()
					.Rest(1.0f, Depasse).C
			};
			// Ricochet : le revolver tourne autour du doigt, et il tire en regardant ailleurs.
			B["ricochet"] = {
				FMaker().At(0.05f, Freine).Face(Content).Rot(Corps, -6, 20, 0).Pos(BrasD, 18, 6, 30).Rot(Arme, -120, 0, 0)
					.At(0.14f, Lineaire).Rot(Arme, -360, 0, 0)
					.At(0.20f, Accelere).Hit().Rot(Arme, -388, 0, 0).Rot(Corps, 4, -30, 6).Rot(Tete, -6, 70, 10).Pos(BrasD, 26, -20, 50).Rot(BrasD, -10, 0, -40).Pos(BrasG, -10, -8, 20)
					.Unwind()
					.At(0.42f, Freine).Rot(Arme, 0, 0, 0).Pos(BrasD, 22, -18, 44)
					.At(0.58f).Rot(Tete, -4, -10, 0).Rot(Corps, 0, 0, 0)
					.Rest(0.80f, Depasse).C
			};
			// Midi pile : plus rien ne bouge. Les doigts frétillent près de l'étui. Puis tout part.
			B["midi_pile"] = {
				FMaker().At(0.10f, Freine).Face(Attaque).Rot(Corps, 10, -24, 0).Sq(Corps, -0.12f).Rot(Tete, 6, 22, 0).Pos(BrasD, -10, 12, -4).Rot(BrasD, 50, 0, 0).Pos(BrasG, -8, -18, 10).Pos(JambeG, 6, -12, 0).Pos(JambeD, -4, 12, 0).Rot(Bouclier, 10, 0, 0)
					.At(0.20f).Pos(BrasD, -8, 16, -2)
					.At(0.28f).Pos(BrasD, -10, 10, -4)
					.At(0.34f, Accelere).Hit().Sq(Corps, 0.1f).Rot(Corps, -8, 0, 0).Rot(Tete, -6, 0, 0).Pos(BrasD, 34, -20, 44).Rot(BrasD, -22, 0, 0).Pos(BrasG, -26, -22, 40).Rot(Bouclier, 0, 0, 0).Pos(Bouclier, 0, 0, 14).Shake(3.f)
					.At(0.44f, Lineaire).Rot(Racine, 0, 180, 0).Rot(BrasD, -10, 0, 0)
					.At(0.54f, Lineaire).Rot(Racine, 0, 360, 0).Rot(BrasD, -22, 0, 0)
					.Unwind()
					.At(0.60f, Freine).Shake(0).Pos(Bouclier, 0, 0, 0).Rot(Corps, 4, -10, 0)
					.At(0.92f).Face(Content).Pos(BrasD, 8, -30, 46).Rot(BrasD, -76, 0, 0).Pos(BrasG, 0, 0, 4).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0)
					.Rest(1.30f, Depasse).C
			};
			// Changer d'arme : l'une passe par-dessus l'épaule, l'autre arrive.
			B["vers_tromblon"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, -8, 24, 0).Pos(BrasD, -26, -16, 66).Rot(BrasD, -70, 0, 0).Pos(BrasG, 16, 6, 20)
					.At(0.15f, Accelere).Rot(Corps, 10, -14, 0).Sq(Corps, -0.14f).Pos(BrasD, 24, -16, 24).Rot(BrasD, 8, 0, 0).Pos(BrasG, 52, 34, 32)
					.Rest(0.40f, Depasse).C
			};
			B["vers_revolver"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Rot(Corps, 6, 20, 6).Pos(BrasD, -16, 8, -6).Rot(BrasD, 50, 0, 0)
					.At(0.14f, Accelere).Rot(Corps, -4, -18, 0).Sq(Corps, 0.08f).Pos(BrasD, 28, -12, 34).Rot(BrasD, 0, 0, 0).Rot(Arme, -180, 0, 0)
					.At(0.24f, Lineaire).Rot(Arme, -360, 0, 0)
					.Unwind()
					.Rest(0.42f, Depasse).C
			};
			// Recharger : le nez sur l'arme, il pousse les balles une à une.
			B["recharge"] = {
				FMaker().At(0.12f, Freine).Face(Peur).Rot(Corps, 10, 0, 0).Rot(Tete, 14, -10, 0).Pos(BrasD, 14, -26, 24).Rot(BrasD, -50, 0, 0).Pos(BrasG, 24, 30, 40)
					.At(0.26f, Accelere).Pos(BrasG, 24, 36, 28).At(0.38f, Freine).Pos(BrasG, 20, 26, 42)
					.At(0.50f, Accelere).Pos(BrasG, 24, 36, 28).At(0.62f, Freine).Pos(BrasG, 20, 26, 42)
					.At(0.74f, Accelere).Pos(BrasG, 24, 36, 28)
					.At(0.90f, Freine).Face(Content).Rot(Tete, -6, 0, 0).Rot(Corps, -6, 0, 0).Rot(BrasD, -20, 0, 0).Sq(Corps, 0.08f)
					.Rest(1.10f, Depasse).C
			};
			B["attente"] = {
				// Il fait tourner son revolver, épate la galerie, manque de le lâcher.
				FMaker().Face(Content).At(0.25f).Pos(BrasD, 20, 0, 34).Rot(Tete, 6, 14, 0).Pos(BrasG, -4, -8, 6)
					.At(0.60f, Lineaire).Rot(Arme, -360, 0, 0)
					.At(0.95f, Lineaire).Rot(Arme, -720, 0, 0)
					.At(1.20f, Lineaire).Rot(Arme, -1080, 0, 0).Pos(BrasD, 24, 0, 48)
					.At(1.32f, Freine).Face(Peur).Rot(Arme, -1150, 0, 30).Pos(BrasG, 34, 40, 20).Rot(Corps, 14, 0, 0).Rot(Tete, 14, 10, 0)
					.At(1.50f).Rot(Arme, -1080, 0, 0).Unwind()
					.At(1.80f).Face(Neutre).Rot(Corps, -4, 0, 0).Rot(Tete, 0, -36, 0).Pos(BrasD, 0, 0, 4).Pos(BrasG, 0, 0, 0)
					.At(2.20f).Rot(Tete, 0, 34, 0)
					.Rest(2.6f).C,
				// Il rabat son chapeau d'un doigt et fait un signe de tête à personne.
				FMaker().Face(Neutre).At(0.30f).Pos(BrasG, 30, 30, 84).Rot(Corps, 0, 0, 6)
					.At(0.50f).Rot(Bouclier, 14, 0, 0).Rot(Tete, 14, 0, 0)
					.At(1.00f).Face(Content).Rot(Tete, 16, 0, 6)
					.At(1.25f, Depasse).Rot(Bouclier, 0, 0, 0).Rot(Tete, -8, 0, 0).Pos(BrasG, 24, 14, 96)
					.Rest(1.70f).C
			};
			// Victoire : coups de feu en l'air, puis il souffle sur le canon.
			B["victoire"] = {
				FMaker().Face(Content).At(0.10f, Freine).Sq(Corps, -0.2f).Pos(BrasD, 6, 0, 20)
					.At(0.26f, Freine).Pos(Racine, 0, 0, 36).Sq(Corps, 0.16f).Pos(BrasD, 4, 14, 84).Rot(BrasD, -84, 0, 0).Pos(BrasG, 0, -14, 70).Pos(Bouclier, 0, 0, 14)
					.At(0.40f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.16f).Pos(Bouclier, 0, 0, 0)
					.At(0.52f, Accelere).Pos(BrasD, 4, 14, 70).Sq(Corps, 0.04f).At(0.60f, Freine).Pos(BrasD, 4, 14, 86)
					.At(0.70f, Accelere).Pos(BrasD, 4, 14, 70).At(0.78f, Freine).Pos(BrasD, 4, 14, 86)
					.At(1.10f).Pos(BrasD, 10, -30, 46).Rot(BrasD, -80, 0, 0).Pos(BrasG, 0, 0, 4).Rot(Tete, 6, 8, 0)
					.At(1.40f).Sq(Corps, 0.05f)
					.Rest(1.7f, Depasse).C
			};
			// Mort de western : il tourne sur lui-même, tient son chapeau, tombe, se relève à moitié, retombe.
			B["mort"] = {
				FMaker().Face(Touche).At(0.10f, Freine).Rot(Corps, -20, 0, 0).Sq(Corps, 0.12f).Pos(BrasG, 20, 30, 30).Pos(BrasD, 10, 10, 40)
					.At(0.46f).Face(Peur).Rot(Racine, 0, 200, 0).Rot(Corps, 14, 0, 10).Pos(BrasG, 10, 24, 86).Pos(BrasD, 0, 14, 10)
					.At(0.80f).Rot(Racine, 0, 360, 0).Rot(Corps, -12, 0, -10).Rot(Tete, -12, 0, 10)
					.At(1.10f, Accelere).Face(Mort).Rot(Racine, -84, 360, 0).Pos(Racine, 40, 0, 50).Rot(Corps, 0, 0, 0).Rot(Tete, 0, 0, 0).Pos(BrasG, -8, -24, 0).Pos(BrasD, -6, 28, 0)
					.At(1.30f, Freine).Face(Touche).Rot(Racine, -64, 360, 0).Pos(Racine, 34, 0, 40).Pos(BrasD, 10, 0, 60)
					.At(1.60f, Accelere).Face(Mort).Rot(Racine, -84, 360, 0).Pos(Racine, 40, 0, 50).Pos(BrasD, -6, 30, 0).Pos(Bouclier, 34, 0, -2).Rot(Bouclier, 70, 0, 0)
					.At(1.80f).Rot(Tete, 0, 0, 6).Hold()
			};
			return B;
		}

		/** Gestes communs à tous. */
		void AddShared(FBank& B, EHero Hero)
		{
			// Roulade : la culbute, sauf le mage qui tourne comme une toupie.
			if (Hero == Mage)
			{
				B["roulade"] = { FMaker().Legs().Face(Peur).At(0.05f, Freine).Sq(Corps, -0.2f)
					.At(0.30f, Freine).Rot(Racine, 0, 720, 0).Pos(Racine, 0, 0, 18).Rot(Corps, 18, 0, 0).Sq(Corps, 0.05f).Pos(BrasD, 0, 20, 16).Rot(BrasD, 0, 0, 40).Pos(BrasG, 0, -20, 16)
					.Unwind()
					.At(0.38f, Accelere).Pos(Racine, 0, 0, 0).Sq(Corps, -0.2f)
					.Rest(0.58f, Depasse).C };
			}
			else
			{
				B["roulade"] = { FMaker().Legs().Face(Touche).Pivot(78).At(0.04f, Freine).Pivot(78).Sq(Corps, -0.16f).Rot(Racine, 24, 0, 0).Pos(BrasD, 16, -26, 4).Pos(BrasG, 16, 26, 4)
					.At(0.28f, Lineaire).Rot(Racine, 340, 0, 0).Pos(Racine, 0, 0, 26).Pos(JambeG, 0, 0, 14).Pos(JambeD, 0, 0, 14)
					.At(0.34f, Freine).Rot(Racine, 360, 0, 0).Pos(Racine, 0, 0, 0).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0).Sq(Corps, -0.22f)
					.Unwind()
					.Rest(0.56f, Depasse).C };
			}
			// Relique et sorts sans geste à eux.
			B["relique"] = { FMaker().At(0.07f, Freine).Face(Attaque).Rot(Corps, -16, 0, 0).Sq(Corps, 0.16f).Pos(BrasD, 0, -6, 62).Pos(BrasG, 0, 6, 62)
				.At(0.15f, Accelere).Hit().Rot(Corps, 24, 0, 0).Sq(Corps, -0.2f).Pos(BrasD, 46, -14, 40).Rot(BrasD, 34, 0, 0).Pos(BrasG, 46, 14, 40).Rot(Tete, -20, 0, 0).Shake(2.f)
				.At(0.42f, Freine).Sq(Corps, -0.04f).Shake(0)
				.Rest(0.80f).C };
			// Bagarre du saloon : gauche, droite, uppercut. Les mains sont vides, tout le corps suit le poing.
			B["poings"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -6, 30, 0).Pos(BrasG, -16, -6, 26).Rot(BrasG, 40, 0, 0).Pos(BrasD, 14, -8, 34).Rot(Tete, 0, -18, 0)
					.At(0.10f, Accelere).Hit().Pos(Racine, 16, 0, 0).Rot(Corps, 12, -34, 0).Sq(Corps, -0.10f).Pos(BrasG, 62, 18, 36).Rot(BrasG, 78, 0, 0).Pos(BrasD, 6, 0, 36).Rot(Tete, -6, 24, 0).Pos(JambeG, 18, 0, 0)
					.At(0.20f, Freine).Pos(BrasG, 50, 16, 36).Sq(Corps, -0.03f)
					.Rest(0.42f).C,
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -6, -34, 0).Pos(BrasD, -20, 8, 26).Rot(BrasD, 40, 0, 0).Pos(BrasG, 14, 8, 34).Rot(Tete, 0, 20, 0)
					.At(0.10f, Accelere).Hit().Pos(Racine, 18, 0, 0).Rot(Corps, 14, 38, 0).Sq(Corps, -0.12f).Pos(BrasD, 66, -18, 36).Rot(BrasD, 80, 0, 0).Pos(BrasG, 6, 0, 36).Rot(Tete, -6, -26, 0).Pos(JambeD, 18, 0, 0)
					.At(0.20f, Freine).Pos(BrasD, 52, -16, 36).Sq(Corps, -0.03f)
					.Rest(0.42f).C,
				FMaker().Legs().At(0.06f, Freine).Face(Attaque).Rot(Corps, 22, -26, 0).Sq(Corps, -0.24f).Pos(BrasD, -10, 6, -14).Rot(BrasD, 20, 0, 0).Pos(BrasG, 10, 4, 30)
					.At(0.12f, Accelere).Hit().Pos(Racine, 14, 0, 34).Rot(Corps, -22, 26, 0).Sq(Corps, 0.26f).Pos(BrasD, 40, -16, 104).Rot(BrasD, 130, 0, 0).Pos(BrasG, -20, -10, 4).Rot(Tete, 18, -14, 0).Pos(JambeD, 0, 0, 14).Rot(JambeD, 26, 0, 0)
					.At(0.26f, Freine).Pos(Racine, 10, 0, 20).Pos(BrasD, 30, -14, 96)
					.At(0.36f, Accelere).Pos(Racine, 6, 0, 0).Sq(Corps, -0.16f).Rot(Corps, 6, 0, 0).Pos(JambeD, 0, 0, 0).Rot(JambeD, 0, 0, 0).Pos(BrasD, 10, 0, 30).Rot(BrasD, 30, 0, 0)
					.Rest(0.56f, Depasse).C
			};
			// ----- Les armes fabriquées à la table (ArcForge) : les mêmes gestes pour toutes les classes, l'arme dans la main droite -----
			{
				static const FBank Sword = BuildGuerrier(), Mace = BuildClerc();
				B["forge_epee"] = Sword.at("taille");
				B["forge_truc"] = Sword.at("taille");
				B["forge_marteau"] = Mace.at("masse");
				B["forge_pioche"] = { Mace.at("masse")[0] }; // toujours de haut en bas
				B["forge_hache"] = { Sword.at("taille")[0], Sword.at("taille")[1] };
				// Les gros poings pointent déjà vers l'avant (UArcForge::Dress) : les bras ne basculent plus, sauf l'uppercut qui les lève.
				B["forge_poings"] = B["poings"];
				for (FClip& C : B["forge_poings"]) for (FKey& K : C.Keys) for (const EJoint Arm : { BrasG, BrasD })
				{
					float& P = K.Pose.J[Arm].P;
					P = P > 100.f ? -60.f : P > 60.f ? -8.f : P * -0.2f;
				}
			}
			// Lance : toute la longueur part droit devant, puis revient sous le bras.
			B["forge_lance"] = {
				FMaker().Legs().At(0.05f, Freine).Face(Attaque).Rot(Corps, -8, 40, 0).Sq(Corps, -0.06f).Pos(BrasD, -46, 4, 26).Rot(BrasD, 88, -36, 0).Pos(BrasG, 22, 8, 20).Rot(Tete, 0, -30, 0)
					.At(0.11f, Accelere).Hit().Pos(Racine, 24, 0, 0).Rot(Corps, 16, -30, 0).Sq(Corps, -0.12f).Pos(BrasD, 74, -44, 28).Rot(BrasD, 90, 28, 0).Pos(BrasG, -24, -8, 12).Rot(Tete, -10, 24, 0).Pos(JambeD, 30, 0, 0)
					.At(0.20f, Freine).Pos(BrasD, 66, -40, 28).Sq(Corps, -0.03f)
					.Rest(0.50f).C };
			// Bouclier : il se tasse derrière, puis pousse de tout son poids.
			B["forge_bouclier"] = {
				FMaker().Legs().At(0.06f, Freine).Face(Attaque).Rot(Corps, -14, 22, 0).Sq(Corps, -0.18f).Pos(BrasD, 4, -20, 6).Rot(Tete, 6, -16, 0)
					.At(0.13f, Accelere).Hit().Pos(Racine, 30, 0, 0).Rot(Corps, 24, -10, 0).Sq(Corps, 0.10f).Pos(BrasD, 62, -46, 30).Rot(BrasD, -8, 0, 0).Pos(BrasG, -26, -8, 10).Rot(Tete, -16, 6, 0).Pos(JambeD, 34, 0, 0).Pos(JambeG, -16, 0, 0)
					.At(0.30f, Freine).Pos(BrasD, 54, -44, 28).Sq(Corps, -0.05f)
					.Rest(0.62f, Depasse).C };
			// Arc et lance-pierre : l'arme debout devant lui, l'autre main tire puis lâche.
			for (const char* Bow : { "forge_arc", "forge_lancepierre" })
				B[Bow] = {
					FMaker().At(0.02f, Freine).Face(Attaque).Rot(Corps, 0, -40, 0).Rot(Tete, 0, 38, 0).Pos(BrasD, 44, -14, 34).Rot(BrasD, 0, 40, 0).Pos(BrasG, 50, 70, 38)
						.At(0.07f, Freine).Pos(BrasG, 10, 58, 40).Sq(Corps, 0.08f)
						.At(0.11f, Accelere).Hit().Pos(BrasG, -20, 20, 48).Sq(Corps, -0.10f).Pos(Racine, -6, 0, 0).Pos(BrasD, 50, -14, 36)
						.At(0.22f, Freine).Sq(Corps, 0)
						.Rest(0.52f).C };
			// Arbalète : couchée vers l'ennemi, elle recule à chaque tir.
			B["forge_arbalete"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, 6, 10, 0).Pos(BrasD, 34, -34, 34).Rot(BrasD, 88, -10, 0).Pos(BrasG, 52, 44, 28).Rot(Tete, -4, -8, 0)
					.At(0.11f, Accelere).Hit().Pos(Racine, -14, 0, 0).Rot(Corps, -12, 10, 0).Sq(Corps, -0.12f).Pos(BrasD, 12, -34, 42).Rot(BrasD, 94, -10, 0).Pos(BrasG, 34, 44, 34)
					.At(0.26f, Freine).Pos(Racine, 0, 0, 0).Rot(Corps, 4, 10, 0).Sq(Corps, 0).Pos(BrasD, 34, -34, 32).Rot(BrasD, 86, -10, 0)
					.Rest(0.62f).C };
			// Bâton : un petit cercle, puis la pointe vers l'ennemi.
			B["forge_baton"] = {
				FMaker().At(0.05f, Freine).Face(Attaque).Rot(Corps, -12, 26, 0).Pos(BrasD, -22, 6, 40).Rot(BrasD, -24, 0, 0).Pos(BrasG, 18, 0, 22).Rot(Tete, 0, -16, 0)
					.At(0.11f, Accelere).Hit().Pos(Racine, 6, 0, 0).Rot(Corps, 14, -22, 0).Sq(Corps, -0.09f).Pos(BrasD, 54, -28, 30).Rot(BrasD, 52, -8, 0).Pos(BrasG, -18, -8, 12).Rot(Tete, -12, 16, 0)
					.At(0.24f, Freine).Sq(Corps, 0).Pos(BrasD, 44, -24, 28).Rot(BrasD, 44, -6, 0)
					.Rest(0.52f).C };
			// Guitare : couchée devant le ventre, un grand coup de main et tout le corps saute.
			B["forge_guitare"] = {
				FMaker().At(0.06f, Freine).Face(Content).Rot(Corps, -12, 10, 6).Pos(BrasD, 40, -30, 6).Rot(BrasD, 0, 0, -62).Pos(BrasG, 40, 44, 44).Rot(Tete, 10, -8, -8)
					.At(0.13f, Accelere).Hit().Face(Attaque).Pos(Racine, 0, 0, 12).Rot(Corps, 14, -8, -6).Sq(Corps, -0.16f).Pos(BrasD, 44, -30, 10).Pos(BrasG, 44, 46, -4).Rot(Tete, -14, 8, 10)
					.At(0.26f, Freine).Pos(Racine, 0, 0, 0).Sq(Corps, 0.06f).Pos(BrasG, 40, 44, 8)
					.Rest(0.62f, Depasse).C };
			// Coup d'épaule : il baisse la tête et devient un bélier.
			B["epaule"] = { FMaker().Legs().At(0.05f, Freine).Face(Attaque).Rot(Corps, -18, -20, 0).Sq(Corps, -0.16f).Pos(BrasD, -16, 6, 10).Pos(BrasG, -10, -6, 10)
				.At(0.10f, Accelere).Hit().Rot(Corps, 40, 44, 0).Sq(Corps, 0.10f).Pos(BrasD, -34, 10, 14).Rot(BrasD, -50, 0, 0).Pos(BrasG, 8, 10, 20).Rot(Tete, -22, -34, 0).Pos(JambeG, 34, 0, 8).Pos(JambeD, -34, 0, 14)
				.At(0.17f, Lineaire).Pos(JambeG, -34, 0, 14).Pos(JambeD, 34, 0, 8)
				.At(0.24f, Lineaire).Pos(JambeG, 34, 0, 8).Pos(JambeD, -34, 0, 14)
				.At(0.31f, Lineaire).Pos(JambeG, 0, 0, 0).Pos(JambeD, 0, 0, 0).Rot(Corps, -12, 10, 0).Sq(Corps, -0.18f)
				.Rest(0.54f, Depasse).C };
			// Moulinet : deux tours, les bras à l'horizontale, puis la tête lui tourne.
			B["moulinet"] = { FMaker().Legs().At(0.07f, Freine).Face(Attaque).Rot(Corps, 8, -50, 0).Sq(Corps, -0.2f).Pos(BrasD, 0, 12, 20).Pos(BrasG, 0, -12, 20)
				.At(0.13f, Accelere).Hit().Rot(Racine, 0, 120, 0).Rot(Corps, 6, 0, 0).Sq(Corps, 0.1f).Pos(BrasD, 6, 36, 42).Rot(BrasD, 0, 0, 84).Pos(BrasG, 6, -36, 42).Rot(BrasG, 0, 0, -84)
				.At(0.42f, Lineaire).Rot(Racine, 0, 720, 0)
				.Unwind()
				.At(0.52f, Freine).Face(Peur).Pos(BrasD, 0, 6, 10).Rot(BrasD, 0, 0, 20).Pos(BrasG, 0, -6, 10).Rot(BrasG, 0, 0, -20).Rot(Corps, 0, 0, 12).Rot(Tete, 0, 0, -16)
				.At(0.66f).Rot(Corps, 0, 0, -8).Rot(Tete, 0, 0, 12)
				.Rest(0.84f, Depasse).C };
			// Bouteille, chope ou boule en main : le bras monte haut, puis s'abat.
			B["coup_bouteille"] = B["coup_verre"] = B["coup_boule"] = {
				FMaker().At(0.06f, Freine).Face(Attaque).Pos(Racine, 0, 0, 14).Rot(Corps, -16, 14, 0).Sq(Corps, 0.12f).Pos(BrasD, 0, -10, 70).Rot(BrasD, -40, 0, 0).Pos(BrasG, 12, 6, 14).Rot(Tete, 8, -8, 0)
					.At(0.12f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 24, -14, 0).Sq(Corps, -0.22f).Pos(BrasD, 56, -34, 50).Rot(BrasD, 50, -20, 0).Pos(BrasG, -18, -8, 18).Rot(Tete, -18, 10, 0).Pos(JambeG, 16, 0, 0)
					.At(0.22f, Freine).Rot(BrasD, 34, -20, 0).Sq(Corps, -0.04f)
					.Rest(0.46f).C };
			// Baguette de billard : un grand fauchage à droite, un autre à gauche.
			B["coup_baguette"] = {
				FMaker().At(0.07f, Freine).Face(Attaque).Rot(Corps, -2, 46, 6).Sq(Corps, -0.08f).Pos(BrasD, -18, 14, 26).Rot(BrasD, 62, 76, 0).Pos(BrasG, 6, -6, 10).Rot(Tete, 0, -28, 0)
					.At(0.14f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 12, -50, -8).Sq(Corps, -0.12f).Pos(BrasD, 54, -56, 32).Rot(BrasD, 82, -58, 0).Pos(BrasG, -22, -14, 8).Rot(Tete, -8, 34, 0).Pos(JambeD, 18, 0, 0)
					.At(0.30f, Freine).Rot(Corps, 10, -60, -10).Sq(Corps, -0.02f).Pos(BrasD, 38, -76, 28).Rot(BrasD, 82, -96, 0)
					.Rest(0.58f).C,
				FMaker().At(0.07f, Freine).Face(Attaque).Rot(Corps, 0, -54, -6).Pos(BrasD, 34, -74, 34).Rot(BrasD, 80, -96, 0).Rot(Tete, 0, 36, 0)
					.At(0.14f, Accelere).Hit().Pos(Racine, 14, 0, 0).Rot(Corps, 10, 44, 8).Sq(Corps, -0.12f).Pos(BrasD, 50, 22, 34).Rot(BrasD, 84, 56, 0).Pos(BrasG, -14, -10, 12).Rot(Tete, -8, -32, 0).Pos(JambeG, 18, 0, 0)
					.At(0.30f, Freine).Rot(Corps, 8, 54, 10).Sq(Corps, -0.02f).Pos(BrasD, 30, 40, 30).Rot(BrasD, 84, 90, 0)
					.Rest(0.58f).C };
			// Lancer ce qu'il tient : le bras passe loin derrière la tête.
			B["lancer"] = { FMaker().At(0.04f, Freine).Face(Attaque).Rot(Corps, -20, 28, 0).Sq(Corps, 0.08f).Pos(BrasD, -26, 8, 62).Rot(BrasD, -60, 0, 0).Pos(BrasG, 26, -4, 28).Rot(Tete, 6, -16, 0)
				.At(0.09f, Accelere).Hit().Pos(Racine, 16, 0, 0).Rot(Corps, 24, -30, 0).Sq(Corps, -0.14f).Pos(BrasD, 58, -20, 52).Rot(BrasD, 70, -10, 0).Pos(BrasG, -20, -12, 12).Rot(Tete, -16, 18, 0).Pos(JambeG, 20, 0, 0)
				.At(0.20f, Freine).Pos(BrasD, 40, -30, 22).Rot(BrasD, 90, -20, 0)
				.Rest(0.46f, Depasse).C };
			// Tirer une boule de billard : penché sur la table, la baguette à plat, un coup sec.
			B["tir_billard"] = { FMaker().At(0.04f, Freine).Face(Attaque).Rot(Corps, 26, 12, 0).Sq(Corps, -0.08f).Pos(BrasD, -30, 0, 26).Rot(BrasD, 62, 0, 0).Pos(BrasG, 44, 14, 22).Rot(Tete, -20, -8, 0)
				.At(0.09f, Accelere).Hit().Pos(Racine, 10, 0, 0).Rot(Corps, 32, -8, 0).Sq(Corps, -0.12f).Pos(BrasD, 34, 0, 26).Rot(BrasD, 64, 0, 0).Pos(BrasG, 44, 14, 22).Rot(Tete, -24, 6, 0)
				.At(0.24f, Freine).Pos(BrasD, 24, 0, 28).Rot(Corps, 24, -6, 0)
				.Rest(0.50f).C };
			// Dynamite renvoyée : un grand coup de pied, penché en arrière.
			B["renvoi"] = { FMaker().Legs().At(0.03f, Freine).Face(Attaque).Rot(Corps, 10, 16, 0).Pos(JambeD, -22, 0, 10).Rot(JambeD, 34, 0, 0).Pos(BrasG, 10, 0, 8)
				.At(0.09f, Accelere).Hit().Pos(Racine, 10, 0, 8).Rot(Corps, -20, -14, 0).Sq(Corps, 0.08f).Pos(JambeD, 44, 0, 34).Rot(JambeD, -62, 0, 0).Pos(BrasG, -8, -18, 22).Pos(BrasD, -10, 18, 18).Rot(Tete, 12, 0, 0)
				.At(0.22f, Freine).Pos(JambeD, 38, 0, 38).Rot(JambeD, -70, 0, 0)
				.At(0.34f, Accelere).Pos(Racine, 4, 0, 0).Rot(Corps, 6, 0, 0).Sq(Corps, -0.1f).Pos(JambeD, 8, 0, 0).Rot(JambeD, 0, 0, 0)
				.Rest(0.52f, Depasse).C };
			// Résurrection : un bouchon qui saute.
			B["releve"] = { FMaker().Face(Peur).Sq(Racine, -0.7f).At(0.16f, Freine).Sq(Racine, 0.35f).Pos(Racine, 0, 0, 40).Pos(BrasD, 0, 14, 50).Pos(BrasG, 0, -14, 50)
				.At(0.32f, Accelere).Sq(Racine, -0.26f).Pos(Racine, 0, 0, 0).Pos(BrasD, 0, 10, 6).Pos(BrasG, 0, -10, 6)
				.At(0.48f, Freine).Sq(Racine, 0.1f).Face(Content)
				.Rest(0.95f).C };
			// Cinématique d'ouverture : 0 = étendu, 1 = debout.
			B["reveil"] = { FMaker().Face(Mort).Rot(Racine, -84, 0, 0).Pos(Racine, 40, 0, 54).Pos(BrasD, 0, 26, 16).Rot(BrasD, 0, 0, 70).Pos(BrasG, 0, -24, 10).Rot(Tete, 0, 0, 20)
				.At(0.14f).Rot(Tete, 0, 0, 20)
				.At(0.26f).Face(Touche).Rot(Tete, 24, 0, -8).Rot(Racine, -80, 0, 0)
				.At(0.52f, Freine).Rot(Racine, -28, 0, 0).Pos(Racine, 16, 0, 12).Sq(Corps, -0.2f).Rot(Corps, 14, 0, 0).Pos(BrasD, 0, 12, 0).Rot(BrasD, 0, 0, 20)
				.At(0.68f).Face(Peur).Rot(Racine, 6, 0, 0).Pos(Racine, 0, 0, 0).Sq(Corps, 0.1f).Rot(Corps, 0, 0, 8).Rot(Tete, 0, -30, 0).Pos(BrasD, 0, 4, 10).Rot(BrasD, 0, 0, 0).Pos(BrasG, 0, -4, 10)
				.At(0.86f).Rot(Racine, 0, 0, 0).Sq(Corps, 0).Rot(Corps, 0, 0, -6).Rot(Tete, 0, 32, 0)
				.Rest(1.f).C };
		}

#include "ArcHeroStyle.inl"

		const FBank& Bank(EHero Hero)
		{
			static const std::vector<FBank> All = []
			{
				std::vector<FBank> V = { BuildGuerrier(), BuildMage(), BuildClerc(), BuildArcher(),
					BuildNecromancien(), BuildMusicien(), BuildPistolero() };
				for (int i = 0; i < NumHeros; ++i) { AddShared(V[size_t(i)], EHero(i)); AddJumps(V[size_t(i)], EHero(i)); }
				return V;
			}();
			return All[size_t(Hero)];
		}

		const FClip* Find(EHero Hero, const std::string& Id, int Variant)
		{
			const FBank& B = Bank(Hero);
			const auto It = B.find(Id);
			return It == B.end() ? nullptr : &It->second[size_t(Variant) % It->second.size()];
		}

		FPose Sample(const FClip& C, float T, EFace& Face)
		{
			Face = C.Keys.front().Face;
			for (size_t i = 1; i < C.Keys.size(); ++i)
			{
				const FKey& A = C.Keys[i - 1];
				const FKey& B = C.Keys[i];
				if (T < B.T)
				{
					Face = B.Face;
					return MixPose(A.Pose, B.Pose, EaseValue(B.Ease, (T - A.T) / (B.T - A.T)));
				}
			}
			Face = C.Keys.back().Face;
			return C.Keys.back().Pose;
		}

		/** Allure propre à chaque classe. */
		struct FGait
		{
			float Cycles;   // foulées par seconde à pleine vitesse
			float Stride;   // demi-pas (cm)
			float Lift;     // hauteur du pied
			float Bounce;   // rebond du corps
			float Lean;     // inclinaison vers l'avant
			float Waddle;   // dandinement
			float Swing;    // balancement des mains
			float Breath;   // respirations par seconde
			float FaceZ;    // hauteur du visage au-dessus du cou, pour cligner des yeux
		};

		const FGait& Gait(EHero H)
		{
			static const FGait G[NumHeros] = {
				{ 2.5f, 27.f, 17.f, 11.f, 14.f, 9.f, 16.f, 0.55f, -3.f },  // guerrier : lourd, tout le métal rebondit
				{ 3.2f, 19.f, 11.f, 7.f, 14.f, 6.f, 8.f, 0.45f, -6.f },    // mage : petits pas pressés sous la robe
				{ 2.7f, 21.f, 14.f, 9.f, 8.f, 15.f, 14.f, 0.35f, 0.f },    // clerc : dandine comme un canard
				{ 3.0f, 30.f, 20.f, 15.f, 24.f, 5.f, 12.f, 0.65f, 0.f },   // archer : bondit, bras en arrière
				{ 2.4f, 18.f, 9.f, 6.f, 10.f, 7.f, 8.f, 0.35f, -3.f },     // nécromancien : glisse, voûté sur son livre
				{ 2.9f, 25.f, 16.f, 13.f, 8.f, 13.f, 15.f, 0.5f, -3.f },   // musicien : marche en rythme
				{ 2.5f, 27.f, 13.f, 8.f, 6.f, 15.f, 14.f, 0.45f, -3.f },   // pistolero : roule des épaules, jambes arquées
			};
			return G[H];
		}

		FGait Gait(EHero H, EStyle S)
		{
			FGait G = Gait(H);
			if (S == Actuel) return G;
			const FStyle& Y = Style(S);
			G.Cycles *= Y.Cycles; G.Stride *= Y.Stride; G.Lift *= Y.Lift; G.Bounce *= Y.Bounce;
			G.Lean *= Y.Lean; G.Waddle *= Y.Waddle; G.Swing *= Y.Swing;
			return G;
		}
	}

	using namespace Detail;

	FVec RootPivot(EHero Hero, int Joint)
	{
		// Mêmes valeurs que ArcModelData.inl : x devant, y vers la droite pour la jambe droite.
		static const FVec Leg[NumHeros] = { { 4.05f, 20.26f, 0.f }, { 15.86f, 15.86f, 0.f }, { 10.80f, 18.91f, 0.f }, { 4.05f, 17.55f, 0.f },
			{ 16.20f, 16.20f, 0.f }, { 10.80f, 18.91f, 0.f }, { 0.f, 20.93f, 0.f } };
		if (Joint == JambeD) return Leg[Hero];
		if (Joint == JambeG) return { Leg[Hero].X, -Leg[Hero].Y, 0.f };
		return {};
	}

	void FAnimator::FSpring::Step(float Target, float Hz, float Damp, float Dt)
	{
		const float W = Tau * Hz;
		V += (W * W * (Target - X) - 2.f * Damp * W * V) * Dt;
		X += V * Dt;
	}

	void FAnimator::Reset(EHero InHero, EStyle InStyle)
	{
		*this = FAnimator();
		Hero = InHero;
		Look = InStyle;
	}

	void FAnimator::Start(const FClip* C, float Blend, bool bFidget)
	{
		// On repart de la pose affichée, angles ramenés à un demi-tour : on peut couper n'importe quel geste.
		From = Last;
		for (FJoint& A : From.J) { A.P = Wrap180(A.P); A.W = Wrap180(A.W); A.R = Wrap180(A.R); }
		Clip = C;
		ClipT = 0.f;
		ClipWindup = 0.f;
		BlendT = 0.f;
		BlendLen = Blend;
		bClipFidget = bFidget;
		bStruck = false;
		Idle = 0.f;
	}

	float FClip::ArmedTime() const
	{
		float T = 0.f;
		for (const FKey& K : Keys)
		{
			if (K.T < Strike) T = K.T;
		}
		return T;
	}

	/** Temps du jeu vers temps du geste : l'élan est étiré, la frappe garde sa vitesse. */
	float FAnimator::ClipTime(float At) const
	{
		if (ClipWindup <= 0.f || Clip->Strike < 0.f) return At;
		const float Armed = Clip->ArmedTime();
		const float Snap = std::min(Clip->Strike - Armed, ClipWindup * 0.5f);
		const float Wait = ClipWindup - Snap;
		if (At >= ClipWindup) return Clip->Strike + At - ClipWindup;
		if (At >= Wait) return Mix(Armed, Clip->Strike, (At - Wait) / Snap);
		return Armed * std::min(1.f, At / (Wait * 0.75f)); // arrive en position, puis retient son coup
	}

	void FAnimator::Stop()
	{
		if (Clip) Start(nullptr, 0.1f, false);
	}

	bool FAnimator::Play(const std::string& Id, float Windup)
	{
		const FClip* C = Find(Hero, Id, Combo);
		if (!C) return false;
		++Combo;
		Start(C, Windup > 0.f ? std::min(0.08f, Windup * 0.4f) : 0.045f, false);
		ClipWindup = Windup;
		StanceHold = 1.6f;
		bBigClip = Windup >= 0.28f;
		return true;
	}

	void FAnimator::Hurt(float Strength)
	{
		HurtT = 0.f;
		Clay.V -= 3.f + 5.f * Clamp(Strength, 0.f, 1.f);
		if (bClipFidget) Start(nullptr, 0.08f, false);
	}

	/** Respiration, regard qui se promène, garde de combat. */
	void FAnimator::AddIdle(FPose& O, float K) const
	{
		const FGait& G = Gait(Hero);
		const float Tired = StanceHold > 0.f ? 1.6f : 1.f;
		const float Br = std::sin(float(std::fmod(Time * G.Breath * Tired, 1.0)) * Tau);
		const float Late = std::sin(float(std::fmod(Time * G.Breath * Tired, 1.0)) * Tau - 0.9f);
		O.J[Corps].S += 0.022f * Br * K;
		O.J[Tete].Z += 1.2f * Late * K;
		O.J[Tete].P += 1.6f * Late * K;
		O.J[BrasG].Z += 2.2f * Late * K;
		O.J[BrasD].Z += 2.2f * Late * K;
		O.J[Tete].W += 13.f * Noise(Time * 0.55, 1) * K * (1.f - Stance);
		O.J[Tete].R += 5.f * Noise(Time * 0.4, 2) * K;
		O.J[Corps].R += 2.5f * Noise(Time * 0.35, 3) * K;
		if (Hero == Mage) O.J[BrasD].R += 4.f * Late * K;
		if (Hero == Necromancien)
		{
			// le livre respire : ses couvertures se soulèvent, jamais ensemble avec lui
			const float Lid = 5.f * std::sin(float(std::fmod(Time * 0.31, 1.0)) * Tau) * K;
			O.J[Arme].R -= Lid;
			O.J[Bouclier].R += Lid;
		}
		if (Hero == Archer) O.J[BrasG].Z += 14.f * K;   // l'arc est plus long que le bras n'est haut

		FPose S;
		switch (Hero)
		{
		case Guerrier:
			S.J[Corps] = { 0, 0, 0, 10, 14, 0, -0.05f };
			S.J[Tete] = { 0, 0, 0, -8, -12, 0, 0 };
			S.J[BrasG] = { 22, 18, 8, 0, -8, 0, 0 };
			S.J[BrasD] = { -8, 6, 22, 24, 0, 12, 0 };
			break;
		case Mage:
			S.J[Corps] = { 0, 0, 0, 8, 10, 0, -0.03f };
			S.J[Tete] = { 0, 0, 0, -6, -8, 0, 0 };
			S.J[BrasD] = { 18, -4, 12, 18, 0, 0, 0 };
			S.J[BrasG] = { 16, 8, 26, 0, 0, 0, 0 };
			break;
		case Clerc:
			S.J[Corps] = { 0, 0, 0, 6, 8, 0, -0.03f };
			S.J[Tete] = { 0, 0, 0, -5, -6, 0, 0 };
			S.J[BrasD] = { 6, 4, 20, -8, 0, 8, 0 };
			S.J[BrasG] = { 14, 10, 14, 0, 0, 0, 0 };
			break;
		case Necromancien:
			S.J[Corps] = { 0, 0, 0, 12, 0, 0, -0.04f };
			S.J[Tete] = { 0, 0, 0, -10, 0, 0, 0 };
			S.J[BrasG] = { 12, 0, 10, 16, 0, 0, 0 };
			S.J[BrasD] = { 14, 8, 30, -24, 0, 14, 0 };
			break;
		case Musicien:
			S.J[Corps] = { 0, 0, 0, 5, 8, 0, -0.04f };
			S.J[Tete] = { 0, 0, 0, -5, -7, 0, 0 };
			S.J[Arme] = { 4, 0, 3, 0, 8, 4, 0 };
			S.J[BrasG] = { 8, 0, 6, 0, 0, 0, 0 };
			S.J[BrasD] = { 4, 0, 4, 0, 0, 0, 0 };
			break;
		case Pistolero: // prêt à tirer, de profil ; la main gauche monte pour tenir le tromblon ou le second revolver
			S.J[Corps] = { 0, 0, 0, 6, -10, 0, -0.04f };
			S.J[Tete] = { 0, 0, 0, -5, 9, 0, 0 };
			S.J[BrasD] = { 20, -10, 24, 0, 0, 0, 0 };
			S.J[BrasG] = { 20, 6, 20, 0, 0, 0, 0 };
			break;
		default:
			S.J[Corps] = { 0, 0, 0, 8, 26, 0, -0.04f };
			S.J[Tete] = { 0, 0, 0, -6, -24, 0, 0 };
			S.J[BrasG] = { 22, 0, 16, 14, -30, 0, 0 };
			S.J[BrasD] = { 18, -50, 26, 0, 0, 0, 0 };
			break;
		}
		for (int i = 0; i < NumJoints; ++i) Add(O.J[i], S.J[i], Stance * K);
	}

	/** Course : jambes en opposition, rebond, mains qui suivent en retard. */
	void FAnimator::AddMove(FPose& O, const FInput& In, float K) const
	{
		const FGait G = Gait(Hero, Look);
		const float A = Phase * Tau;
		const float Run = Move * K;
		const float C = std::cos(A), S = std::sin(A);
		const float Fwd = G.Stride * DirF, Side = G.Stride * DirR;

		// Le pied avance en l'air (sin > 0) et recule au sol.
		O.J[JambeG].X += -C * Fwd * Run;
		O.J[JambeG].Y += -C * Side * Run;
		O.J[JambeG].Z += std::max(0.f, S) * G.Lift * Run;
		O.J[JambeG].P += S * 26.f * DirF * Run;
		O.J[JambeD].X += C * Fwd * Run;
		O.J[JambeD].Y += C * Side * Run;
		O.J[JambeD].Z += std::max(0.f, -S) * G.Lift * Run;
		O.J[JambeD].P += -S * 26.f * DirF * Run;

		const float Up = std::fabs(S);
		O.J[Corps].Z += G.Bounce * Up * Run;
		O.J[Corps].S += (0.07f * Up - 0.07f * (1.f - Up)) * Run;
		O.J[Corps].P += (G.Lean * DirF + 3.f * std::cos(2.f * A)) * Run;
		O.J[Corps].R += (G.Lean * 0.6f * DirR + G.Waddle * S) * Run;
		O.J[Corps].W += C * 8.f * Run;
		O.J[Tete].P -= G.Lean * 0.75f * DirF * Run;
		O.J[Tete].R -= G.Waddle * 0.7f * S * Run;
		O.J[Tete].Z += 3.f * std::sin(2.f * A - 1.1f) * Run;

		const float Hand = std::sin(A - 0.5f);
		O.J[BrasG].Z += 4.f * std::fabs(Hand) * Run;
		O.J[BrasD].Z += 4.f * std::fabs(Hand) * Run;
		switch (Hero)
		{
		case Guerrier:
			O.J[BrasG].X += (10.f + G.Swing * 0.5f * C) * Run;
			O.J[BrasD].X -= G.Swing * C * Run;
			O.J[BrasD].Z += 12.f * Run;
			O.J[BrasD].P -= (26.f + 8.f * Hand) * Run;   // l'épée sur l'épaule
			break;
		case Mage:
			O.J[BrasG].X += 14.f * Run;                   // tient son chapeau d'une main
			O.J[BrasG].Y -= 16.f * Run;
			O.J[BrasG].Z += 88.f * Run;
			O.J[BrasD].X -= (6.f + G.Swing * C) * Run;
			O.J[BrasD].P += (22.f + 6.f * Hand) * Run;
			break;
		case Clerc:
			O.J[BrasG].X += G.Swing * C * Run;
			O.J[BrasD].X -= G.Swing * C * Run;
			O.J[BrasD].Z += 10.f * Run;
			O.J[BrasD].P -= (30.f + 10.f * Hand) * Run;
			O.J[Tete].P += 4.f * std::sin(2.f * A) * Run;
			break;
		case Necromancien:                                // voûté sur le livre, l'autre main traîne derrière
			O.J[BrasG].X += 6.f * Run;
			O.J[BrasG].P += 8.f * Hand * Run;
			O.J[BrasD].X -= (22.f + 6.f * C) * Run;
			O.J[BrasD].Y += 8.f * Run;
			O.J[BrasD].Z += 18.f * Run;
			break;
		case Musicien:
			O.J[BrasD].Z += 13.f * std::sin(2.f * A) * Run; // il gratte en marchant, un coup par pas
			O.J[BrasD].X += 4.f * Run;
			O.J[Arme].R += 6.f * S * Run;
			O.J[Arme].Z += 3.f * std::fabs(Hand) * Run;
			O.J[Bouclier].Z += 5.f * std::max(0.f, std::sin(2.f * A - 0.6f)) * Run;
			break;
		case Pistolero:                                   // l'arme reste devant, l'autre main se balance ; les pieds écartés
			O.J[BrasD].X += (6.f + 0.35f * G.Swing * -C) * Run;
			O.J[BrasD].Z += 8.f * Run;
			O.J[BrasD].P += 7.f * Hand * Run;
			O.J[BrasG].X += G.Swing * C * Run;
			O.J[BrasG].Z += 4.f * Run;
			O.J[JambeG].Y -= 5.f * Run;
			O.J[JambeD].Y += 5.f * Run;
			O.J[Bouclier].Z += 4.f * std::max(0.f, std::sin(2.f * A - 0.6f)) * Run;
			break;
		default:
			O.J[BrasD].X -= (34.f + 5.f * C) * Run;       // bras tendus derrière
			O.J[BrasD].Y += 10.f * Run;
			O.J[BrasD].Z += 14.f * Run;
			O.J[BrasG].X -= (30.f - 5.f * C) * Run;
			O.J[BrasG].Z += 10.f * Run;
			O.J[BrasG].P += (34.f + 6.f * Hand) * Run;
			break;
		}
		O.J[Corps].R += Clamp(In.TurnRate * 0.03f, -14.f, 14.f) * Run;
	}

	/** Air, eau, étourdissement, peur, coup reçu. */
	void FAnimator::AddStates(FPose& O, const FInput& In) const
	{
		const float T = float(std::fmod(Time, 1000.0));
		if (Air > 0.01f)
		{
			const float Fall = Clamp(-In.VelUp / 600.f, -1.f, 1.f);
			O.J[Corps].S += 0.12f * Air;
			O.J[BrasG].Z += (22.f + 26.f * Fall) * Air;
			O.J[BrasD].Z += (22.f + 26.f * Fall) * Air;
			O.J[BrasG].Y -= 12.f * Air;
			O.J[BrasD].Y += 12.f * Air;
			O.J[JambeG].X += 12.f * Air;
			O.J[JambeD].X -= 14.f * Air;
			O.J[JambeG].P += 20.f * Air;
			O.J[JambeD].P += 30.f * Air;
			O.J[Tete].P -= 10.f * Fall * Air;
		}
		if (Swim > 0.01f)
		{
			const float Panic = In.bSinking ? 2.4f : 1.f;
			const float P = T * 6.5f * Panic;
			O.J[Racine].Z += 4.f * std::sin(T * 2.6f) * Swim;
			O.J[Corps].R += 7.f * std::sin(T * 2.1f) * Swim;
			O.J[Corps].P += (In.bSinking ? -14.f : 16.f) * Swim;
			O.J[Tete].P -= 18.f * Swim;
			O.J[BrasG].X += 16.f * std::sin(P) * Swim;
			O.J[BrasG].Z += (34.f * Panic + 12.f * std::cos(P)) * Swim;
			O.J[BrasD].X -= 16.f * std::sin(P) * Swim;
			O.J[BrasD].Z += (34.f * Panic - 12.f * std::cos(P)) * Swim;
			O.J[JambeG].X += 16.f * std::sin(P * 1.4f) * Swim;
			O.J[JambeD].X -= 16.f * std::sin(P * 1.4f) * Swim;
		}
		if (Drunk > 0.01f)
		{
			// Soûl : il tangue lentement, la tête en retard sur le corps.
			O.J[Corps].R += 6.f * std::sin(T * 2.3f) * Drunk;
			O.J[Corps].P += 3.f * std::sin(T * 1.6f) * Drunk;
			O.J[Tete].R += 11.f * std::sin(T * 2.3f - 1.1f) * Drunk;
			O.J[Tete].P += 4.f * std::sin(T * 1.6f - 0.9f) * Drunk;
		}
		if (Stun > 0.01f)
		{
			// Tête qui tourne, corps mou.
			const float A = T * 5.2f;
			O.J[Tete].P += 17.f * std::sin(A) * Stun;
			O.J[Tete].R += 17.f * std::cos(A) * Stun;
			O.J[Corps].P += 7.f * std::sin(A - 0.8f) * Stun;
			O.J[Corps].R += 7.f * std::cos(A - 0.8f) * Stun;
			O.J[Corps].S -= 0.07f * Stun;
			O.J[BrasG].Z -= 14.f * Stun;
			O.J[BrasD].Z -= 10.f * Stun;
			O.J[BrasD].P += 34.f * Stun;
		}
		if (Guard > 0.01f)
		{
			// Ramassé derrière le bouclier, juste sous les yeux, penché vers la caméra ; l'épée attend, haute.
			static const FPose Gd = []
			{
				FPose P;
				P.J[Corps] = { 0, 0, -8, 16, 24, 0, -0.18f };
				P.J[Tete] = { 0, 0, -2, -12, -22, 0, 0 };
				P.J[BrasG] = { 46, 36, 44, -44, -22, 0, 0 };
				P.J[BrasD] = { -26, 10, 50, -48, 0, 30, 0 };
				P.J[JambeG].X = 14.f;
				P.J[JambeD].X = -12.f;
				return P;
			}();
			for (int i = 0; i < NumJoints; ++i) Add(O.J[i], Gd.J[i], Guard * (i == JambeG || i == JambeD ? 1.f - Move : 1.f));
		}
		if (Ride > 0.01f)
		{
			// comme sur une planche : genoux pliés, de profil, bras écartés, penché dans le virage
			const float Sway = std::sin(T * 4.3f);
			const float Tilt = Clamp(In.TurnRate * 0.06f, -20.f, 20.f);
			O.J[Racine].W += 52.f * Ride;
			O.J[Racine].R += (Tilt + 3.f * Sway) * Ride;
			O.J[Corps].S -= 0.16f * Ride;
			O.J[Corps].P += (10.f + 3.f * Sway) * Ride;
			O.J[Tete].W -= 46.f * Ride;
			O.J[Tete].P -= 6.f * Ride;
			O.J[BrasG].X += -10.f * Ride;
			O.J[BrasG].Y -= 26.f * Ride;
			O.J[BrasG].Z += (34.f + 8.f * Sway) * Ride;
			O.J[BrasD].Y += 26.f * Ride;
			O.J[BrasD].Z += (34.f - 8.f * Sway) * Ride;
			O.J[JambeG].Y -= 12.f * Ride;
			O.J[JambeD].Y += 12.f * Ride;
		}
		if (In.bFrozen) O.Shake += 0.7f;
		if (In.Health < 0.3f)
		{
			O.Shake += 0.6f;
			O.J[Corps].P += 7.f * (1.f - Move);
			O.J[Corps].S -= 0.05f;
		}
		if (HurtT < 0.35f)
		{
			const float U = HurtT / 0.35f;
			const float H = std::exp(-4.f * U) * std::sin(std::min(1.f, U * 5.f) * Pi * 0.5f) * (1.f - U);
			O.J[Corps].P -= 30.f * H;
			O.J[Tete].P += 26.f * H;
			O.J[BrasG].Z += 26.f * H;
			O.J[BrasD].Z += 26.f * H;
			O.J[BrasG].Y -= 12.f * H;
			O.J[BrasD].Y += 12.f * H;
		}
	}

	/** Ce que chaque style ajoute à la course, et les réactions au monde. */
	void FAnimator::AddStyleMove(FPose& O, const FInput& /*In*/, float K) const
	{
		const FStyle& Y = Style(Look);
		const float A = Phase * Tau, Run = Move * K;
		const float S = std::sin(A), C = std::cos(A), Up = std::fabs(S);
		const float T = float(std::fmod(Time, 1000.0));
		if (Look == Moelleux)
		{
			// Une balle : aplati au sol, étiré en l'air, les bras flottent en retard.
			O.J[Corps].S += (0.17f * Up - 0.12f) * Run;
			O.J[Tete].Z += 5.f * std::sin(2.f * A - 1.7f) * Run;
			O.J[Tete].S += 0.05f * std::sin(2.f * A - 2.2f) * Run;
			O.J[BrasG].Z += (6.f + 12.f * std::sin(2.f * A - 1.4f)) * Run;
			O.J[BrasD].Z += (6.f + 12.f * std::sin(2.f * A - 1.4f)) * Run;
			O.J[BrasG].Y -= 6.f * Run;
			O.J[BrasD].Y += 6.f * Run;
			O.J[Corps].S += 0.025f * std::sin(T * 3.4f) * (1.f - Move) * K;
		}
		else if (Look == Nerveux)
		{
			// Bas et penché, la tête ne bouge pas, les bras traînent dans le vent.
			O.J[Corps].Z -= 5.f * Run;
			O.J[Corps].W += 7.f * C * Run;
			O.J[Tete].W -= 11.f * C * Run;
			O.J[Tete].P -= 4.f * Run;
			if (Hero != Musicien && Hero != Mage)
			{
				O.J[BrasD].X -= 16.f * Run;
				O.J[BrasD].Y += 8.f * Run;
				if (Hero != Necromancien) O.J[BrasG].X -= 10.f * Run;
			}
			O.J[BrasD].P += 3.f * std::sin(T * 31.f) * Run;
			O.J[Corps].P += 5.f * (1.f - Move) * K; // toujours prêt à partir
		}
		else
		{
			// Genoux hauts, bras qui pompent, tête qui dodeline.
			const float Pump = Hero == Musicien || Hero == Necromancien ? 0.35f : 1.f;
			O.J[Corps].Y += 5.f * S * Run;
			O.J[Tete].R += 10.f * std::sin(A - 0.9f) * Run;
			O.J[Tete].P += 6.f * std::sin(2.f * A - 0.8f) * Run;
			O.J[BrasD].X += -14.f * C * Run * Pump;
			O.J[BrasD].Z += 16.f * std::max(0.f, -C) * Run * Pump;
			if (Hero != Mage)
			{
				O.J[BrasG].X += 16.f * C * Run * Pump;
				O.J[BrasG].Z += 18.f * std::max(0.f, C) * Run * Pump;
			}
			O.J[Corps].R += 4.f * std::sin(T * 1.9f) * (1.f - Move) * K; // il se balance d'un pied sur l'autre
			O.J[JambeG].Z += 5.f * std::max(0.f, std::sin(T * 1.9f)) * (1.f - Move) * (1.f - Stance) * K;
		}
		if (Wade > 0.01f)
		{
			// Dans l'eau : sur la pointe des pieds, tout ce qui craint l'eau en l'air.
			const float W = Wade * K;
			O.J[Corps].P -= 14.f * W;
			O.J[Corps].S += 0.12f * W;
			O.J[BrasG].Z += 34.f * W;
			if (Hero != Musicien) O.J[BrasD].Z += 38.f * W;
			O.J[Arme].Z += Hero == Musicien ? 16.f * W : 0.f;
			O.J[JambeG].Z += 16.f * std::max(0.f, S) * W * Move;
			O.J[JambeD].Z += 16.f * std::max(0.f, -S) * W * Move;
			O.J[Tete].R += 5.f * std::sin(T * 7.f) * W;
		}
		if (Push > 0.01f)
		{
			const float P = Push * K;
			O.J[Corps].P += (22.f + 5.f * Up) * P;
			O.J[Corps].S -= 0.08f * P;
			O.J[Tete].P += 12.f * P;
			O.J[BrasG].X += 30.f * P;
			O.J[BrasD].X += 30.f * P;
			O.J[BrasG].Z += 14.f * P;
			O.J[BrasD].Z += 10.f * P;
			O.Shake += 0.7f * P;
		}
		if (Edge > 0.01f)
		{
			// Au bord : il mouline des bras pour ne pas tomber.
			const float E = Edge * (1.f - Move) * K, B = T * 15.f;
			O.J[Racine].P += (9.f + 8.f * std::sin(T * 6.f)) * E;
			O.J[Corps].P -= 12.f * std::sin(T * 6.f - 0.8f) * E;
			O.J[BrasG].X += 22.f * std::cos(B) * E;
			O.J[BrasG].Z += (34.f + 22.f * std::sin(B)) * E;
			O.J[BrasD].X -= 22.f * std::cos(B) * E;
			O.J[BrasD].Z += (34.f - 22.f * std::sin(B)) * E;
			O.J[JambeG].Z += 14.f * std::max(0.f, std::sin(T * 6.f)) * E;
		}
		const float L = LookW * LookAmount * Y.Look * K;
		O.J[Tete].W += 0.62f * L;
		O.J[Corps].W += 0.22f * L;
		O.J[Tete].R += 0.10f * L;
		O.J[Visage].Y += Clamp(0.05f * L, -3.5f, 3.5f);
		// Penché dans le virage.
		O.J[Racine].R += SideLean * Y.Tilt * K;
		if (Skid > 0.01f)
		{
			// Coup de frein : les talons devant, le buste derrière.
			const float Z = Skid * K;
			O.J[Racine].P -= 15.f * Z * Y.Tilt * 0.6f;
			O.J[JambeG].X += 24.f * Z;
			O.J[JambeD].X += 10.f * Z;
			O.J[BrasG].X += 22.f * Z;
			O.J[BrasD].X += 18.f * Z;
			O.J[BrasG].Z += 16.f * Z;
			O.J[BrasD].Z += 16.f * Z;
		}
	}

	/** Inertie : chaque morceau poursuit sa pose avec son propre poids, au lieu d'y être posé. */
	void FAnimator::Inertia(FPose& P, const FInput& In, float Dt)
	{
		const FStyle& Y = Style(Look);
		if (In.bAirborne) P.J[Racine].S += Clamp((std::fabs(In.VelUp) - 120.f) / 4500.f, 0.f, 0.08f) * Y.Squash;
		if (Dt <= 0.f)
		{
			for (int i = 0; i < NumJoints; ++i)
			{
				float* V[7] = { &P.J[i].X, &P.J[i].Y, &P.J[i].Z, &P.J[i].P, &P.J[i].W, &P.J[i].R, &P.J[i].S };
				for (int c = 0; c < 7; ++c) *V[c] = Chan[i][c].X;
			}
			return;
		}
		const int N = std::max(1, int(std::ceil(Dt / 0.004f)));
		const float H = Dt / float(N);
		for (int i = 0; i < NumJoints; ++i)
		{
			float* V[7] = { &P.J[i].X, &P.J[i].Y, &P.J[i].Z, &P.J[i].P, &P.J[i].W, &P.J[i].R, &P.J[i].S };
			for (int c = 0; c < 7; ++c)
			{
				FChannel& Q = Chan[i][c];
				const float Goal = *V[c];
				if (c >= 3 && c <= 5)
				{
					// Un tour complet qui se referme ne doit pas se dérouler à l'envers.
					const float Jump = 360.f * std::round((Goal - Q.Target) / 360.f);
					Q.Target += Jump;
					Q.X += Jump;
				}
				const float Hz = c == 6 ? Y.HzS : Y.Hz[i], Z = c == 6 ? Y.DampS : Y.Damp[i], W = Tau * Hz;
				const float Speed = (Goal - Q.Target) / Dt, Ahead = 0.5f * Z / W; // la vitesse de la cible évite le retard au démarrage
				const float From0 = Q.Target;
				for (int n = 1; n <= N; ++n)
				{
					const float G = Mix(From0, Goal, float(n) / float(N));
					Q.V += (W * W * (G + Ahead * Speed - Q.X) - 2.f * Z * W * Q.V) * H;
					Q.X += Q.V * H;
				}
				Q.Target = Goal;
				*V[c] = Q.X;
			}
		}
		// L'arme traîne derrière la main, et s'étire quand elle va vite.
		if (Hero == Guerrier || Hero == Mage || Hero == Clerc)
		{
			const float Vp = Chan[BrasD][3].V, Vw = Chan[BrasD][4].V;
			P.J[Arme].P -= Clamp(Vp * Y.Drag, -34.f, 34.f);
			P.J[Arme].W -= Clamp(Vw * Y.Drag, -34.f, 34.f);
			P.J[Arme].S += Clamp(std::sqrt(Vp * Vp + Vw * Vw) * Y.Smear, 0.f, 0.45f);
		}
	}

	EFace FAnimator::PickFace(const FInput& In, EFace ClipFace) const
	{
		if (In.bDead) return ClipFace == FaceAuto ? Mort : ClipFace;
		if (In.bBliss) return Content;
		if (HurtT < 0.32f) return Touche;
		if (In.bFrozen || In.bSinking) return Peur;
		if (In.bStunned) return Touche;
		if (ClipFace != FaceAuto) return ClipFace;
		if (In.bFrenzy || In.bGuard || Stance > 0.5f) return Attaque;
		if (In.Health < 0.3f || (Air > 0.7f && Look == Actuel) || Wade > 0.5f || Edge > 0.4f) return Peur;
		if (Push > 0.5f) return Attaque;
		return Neutre;
	}

	void FAnimator::Advance(float Dt, const FInput& In)
	{
		if (In.bFrozen && !In.bDead) { Dt = 0.f; }
		const bool bStyled = Look != Actuel;
		const FStyle& Y = Style(Look);
		if (Freeze > 0.f) { Freeze -= Dt; Dt *= 0.06f; } // arrêt à l'impact : tout se fige, sauf la secousse
		Time += Dt;
		HurtT += Dt;

		const float Speed = std::sqrt(In.VelForward * In.VelForward + In.VelRight * In.VelRight);
		const float Pace = Clamp(Speed / std::max(1.f, In.MaxSpeed), 0.f, 1.5f);
		const bool bCanRun = !In.bRide && !In.bAirborne && !In.bSwimming && !In.bDead && !In.bStunned;
		Move = Approach(Move, bCanRun ? Smooth(Pace * 1.6f) : 0.f, 13.f, Dt);
		if (Speed > 30.f)
		{
			DirF = Approach(DirF, In.VelForward / Speed, 14.f, Dt);
			DirR = Approach(DirR, In.VelRight / Speed, 14.f, Dt);
		}
		if (bCanRun && Speed > 30.f)
		{
			Phase += Gait(Hero, Look).Cycles * (0.35f + 0.65f * std::min(Pace, 1.2f)) * Dt;
			Phase -= std::floor(Phase);
			const int SideNow = Phase < 0.5f ? 0 : 1;
			if (SideNow != StepSide) { StepSide = SideNow; bStep = true; }
		}

		if (bStyled && Dt > 0.f)
		{
			const float Acc = (In.VelForward - OldForward) / Dt, AccR = (In.VelRight - OldRight) / Dt;
			OldForward = In.VelForward;
			OldRight = In.VelRight;
			const bool bBrake = bCanRun && Acc < -1400.f && Speed > 60.f;
			Skid = Approach(Skid, bBrake ? 1.f : 0.f, bBrake ? 30.f : 9.f, Dt);
			SideLean = Approach(SideLean, bCanRun ? Clamp(AccR * 0.002f + In.TurnRate * 0.012f, -11.f, 11.f) * Move : 0.f, 9.f, Dt);
			Wade = Approach(Wade, In.bWading && !In.bAirborne ? 1.f : 0.f, 12.f, Dt);
			Push = Approach(Push, In.bAirborne ? 0.f : In.Push, 12.f, Dt);
			Edge = Approach(Edge, In.bAirborne ? 0.f : In.Edge, 9.f, Dt);
			LookW = Approach(LookW, Clamp(In.LookYaw, -100.f, 100.f), 9.f, Dt);
			LookAmount = Approach(LookAmount, In.LookK * (Stance > 0.5f ? 0.4f : 1.f), 7.f, Dt);
		}

		// Atterrissage : la pâte s'écrase selon la vitesse de chute.
		if (In.bAirborne) LandSpeed = std::max(0.f, -In.VelUp);
		if (bWasAir && !In.bAirborne && !In.bSwimming) { Clay.V -= Clamp(LandSpeed / 90.f, 0.f, 8.f) * (bStyled ? 0.6f * Y.Squash : 1.f); LandSpeed = 0.f; }
		bWasAir = In.bAirborne;
		Air = Approach(Air, In.bAirborne && !In.bSwimming ? 1.f : 0.f, 16.f, Dt);
		Ride = Approach(Ride, In.bRide && !In.bDead ? 1.f : 0.f, 14.f, Dt);
		Swim = Approach(Swim, In.bSwimming ? 1.f : 0.f, 7.f, Dt);
		Stun = Approach(Stun, In.bStunned && !In.bDead ? 1.f : 0.f, 12.f, Dt);
		Drunk = Approach(Drunk, In.bDrunk && !In.bStunned && !In.bDead ? 1.f : 0.f, 4.f, Dt);
		if (In.bGuard) StanceHold = std::max(StanceHold, 0.6f);
		StanceHold = std::max(0.f, StanceHold - Dt);
		Guard = Approach(Guard, In.bGuard && !In.bDead ? 1.f : 0.f, In.bGuard ? 32.f : 18.f, Dt); // levé en moins d'un dixième de seconde
		Stance = Approach(Stance, StanceHold > 0.f ? 1.f : 0.f, StanceHold > 0.f ? 14.f : 5.f, Dt);

		// Mort et résurrection.
		if (In.bDead && !bWasDead) Start(Find(Hero, "mort", 0), 0.05f, false);
		if (!In.bDead && bWasDead) Start(Find(Hero, "releve", 0), 0.f, false);
		bWasDead = In.bDead;

		// Petites manies quand il ne se passe rien.
		const bool bQuiet = Speed < 20.f && !In.bRide && !In.bAirborne && !In.bSwimming && !In.bStunned && !In.bDead && StanceHold <= 0.f && In.Health >= 0.3f && In.Wake >= 1.f;
		if (!bQuiet)
		{
			Idle = 0.f;
			if (bClipFidget && Clip) Start(nullptr, 0.12f, false);
		}
		else if (!Clip)
		{
			Idle += Dt;
			if (Idle > (bStyled ? Y.Fidget : 5.f) + 1.5f * float(FidgetIndex % 3)) Start(Find(Hero, "attente", FidgetIndex++), 0.1f, true);
		}

		// Geste en cours.
		EFace ClipFace = FaceAuto;
		FPose Act;
		float LegK = 0.f;
		if (In.Wake < 1.f)
		{
			const FClip* W = Find(Hero, "reveil", 0);
			Act = Sample(*W, In.Wake, ClipFace);
			LegK = 1.f;
			Clip = nullptr;
		}
		else if (Clip)
		{
			ClipT += Dt;
			const float T = ClipTime(ClipT);
			Act = Sample(*Clip, bStyled && !Clip->bHold ? ClipTime(ClipT + Y.Lead) : T, ClipFace);
			LegK = Clip->bUsesLegs ? 1.f - Smooth((T - Clip->LegsEnd) / 0.12f) : 0.f;
			if (ClipWindup > 0.f && ClipT < ClipWindup)
			{
				// Il retient son coup : la pâte se tasse, l'arme gonfle, tout vibre de plus en plus.
				const float U = Smooth(ClipT / ClipWindup);
				const float Big = Clamp(ClipWindup / 0.4f, 0.4f, 1.f);
				Act.J[Corps].S -= 0.10f * U * Big;
				Act.J[Corps].P *= 1.f + 0.35f * U;
				Act.J[Corps].W *= 1.f + 0.25f * U;
				Act.J[Arme].S += 0.22f * U * Big;
				Act.Shake += 1.6f * U * U * Big;
			}
			if (!bStruck && Clip->Strike >= 0.f && T >= Clip->Strike) 
			{
				bStruck = true;
				Clay.V -= (ClipWindup > 0.f ? 2.4f : 1.6f) * (bStyled ? Y.Squash : 1.f);
				if (bStyled && StanceHold > 0.f) Freeze = Y.HitStop * (bBigClip ? 1.4f : 1.f);
			}
			if (T >= Clip->Duration() && !Clip->bHold) 
			{
				const bool bEncore = Look == Comedien && bBigClip && Speed < 20.f && !In.bAirborne && !bClipFidget;
				Clip = nullptr;
				bClipFidget = false;
				bBigClip = false;
				if (bEncore) Start(Find(Hero, "fier", 0), 0.1f, true);
			}
		}
		if (bStyled && Clip && !In.bDead && In.Wake >= 1.f)
		{
			// Plus d'ampleur, sauf pour les tours complets de la racine.
			const bool bSpins = std::fabs(Act.J[Racine].P) + std::fabs(Act.J[Racine].W) > 60.f;
			for (int i = 0; i < NumJoints; ++i)
			{
				FJoint& A = Act.J[i];
				const bool bBook = Hero == Necromancien && (i == Arme || i == Bouclier || i == BrasG); // le livre est articulé : on n'y touche pas
				A.S = Clamp(A.S * Y.Squash, -0.5f, i == Racine ? 0.8f : 0.22f);
				if (i == Racine || i == Visage || bBook) continue;
				A.P *= Y.Amp; A.W *= Y.Amp; A.R *= Y.Amp;
				A.X *= Y.AmpPos; A.Y *= Y.AmpPos;
				if (A.Z > 0.f) A.Z *= Y.AmpPos;
			}
			if (!bSpins && LegK < 0.5f)
			{
				const float W = Act.J[Corps].W * Y.Twist;
				Act.J[Racine].W += W;
				Act.J[Corps].W -= W;
				const float L = Y.Lunge * Clamp(Act.J[Corps].P / 20.f, -0.6f, 1.f) * Act.Weight; // il recule avant, se fend après
				Act.J[Racine].X += L * 0.6f;
				Act.J[JambeG].X += L * 0.8f;
				Act.J[JambeD].X -= L * 0.8f;
			}
		}

		// En courant, les jambes continuent de courir pendant une attaque.
		const float Run = Clamp(Move * 1.5f, 0.f, 1.f);
		for (int L : { int(JambeG), int(JambeD) }) Act.J[L] = MixJoint(Act.J[L], FJoint(), Run * (1.f - LegK));
		Act.J[Racine].X *= 1.f - Run * (1.f - LegK);

		FPose Base, Carry;
		const float Free = 1.f - Act.Weight;
		if (!In.bDead)
		{
			FPose Loco;
			AddIdle(Loco, 1.f - Move);
			AddMove(Loco, In, 1.f);
			if (bStyled) AddStyleMove(Loco, In, 1.f);
			for (int i = 0; i < NumJoints; ++i)
			{
				const bool bLeg = i == JambeG || i == JambeD;
				// Le corps garde un peu de rebond sous le geste, ce qui évite le haut du corps figé.
				const float K = bLeg ? Mix(1.f, Free, LegK) : (i == Corps ? std::max(Free, 0.4f) : Free);
				const bool bArm = i == BrasG || i == BrasD || i == Arme || i == Bouclier;
				Add(bStyled ? Carry.J[i] : Base.J[i], Loco.J[i], K * (1.f - Guard * (bLeg ? 0.f : bArm ? 0.85f : 0.5f))); // la garde tient les bras
			}
			AddStates(Base, In);
		}

		FPose P;
		for (int i = 0; i < NumJoints; ++i) { P.J[i] = Act.J[i]; Add(P.J[i], Base.J[i], 1.f); }
		P.Pivot = Act.Pivot;
		P.Shake = Act.Shake + Base.Shake;
		P.Weight = Act.Weight;

		if (bStyled)
		{
			Inertia(P, In, Dt);
			for (int i = 0; i < NumJoints; ++i) Add(P.J[i], Carry.J[i], 1.f); // la course garde son rythme, sans retard
		}

		BlendT += Dt;
		if (!bStyled && BlendT < BlendLen) P = MixPose(From, P, Smooth(BlendT / BlendLen));
		Last = P;

		// Mouvement secondaire : la grosse tête suit le corps en retard, puis dépasse.
		if (Dt > 0.f)
		{
			const int N = std::max(1, int(std::ceil(Dt / 0.008f)));
			const float H = Dt / float(N);
			const float LeanTarget = Clamp(In.VelForward * 0.012f, -12.f, 12.f);
			for (int i = 0; i < N; ++i)
			{
				HeadP.Step(P.J[Corps].P, 3.4f, 0.32f, H);
				HeadW.Step(P.J[Corps].W, 3.8f, 0.42f, H);
				HeadR.Step(P.J[Corps].R, 3.0f, 0.30f, H);
				Clay.Step(0.f, 4.6f, 0.20f, H);
				Turn.Step(Clamp(In.TurnRate * 0.04f, -22.f, 22.f), 3.f, 0.45f, H);
				Lean.Step(LeanTarget, 2.6f, 0.35f, H);
			}
		}
		const float Follow = In.bDead ? 0.25f : 0.55f;
		P.J[Tete].P += Clamp((HeadP.X - P.J[Corps].P) * Follow, -26.f, 26.f);
		P.J[Tete].W += Clamp((HeadW.X - P.J[Corps].W) * Follow * 0.6f, -26.f, 26.f) + Turn.X * 0.7f;
		P.J[Tete].R += Clamp((HeadR.X - P.J[Corps].R) * Follow, -22.f, 22.f);
		// Freinage et démarrage : le corps bascule puis revient.
		if (!In.bDead) P.J[Corps].P += Clamp((Clamp(In.VelForward * 0.012f, -12.f, 12.f) - Lean.X) * 1.8f, -18.f, 18.f) * (1.f - P.Weight) * (bStyled ? Y.Tilt : 1.f);
		P.J[Racine].S += bStyled ? Clamp(Clay.X * Y.Squash, -0.28f, 0.3f) : Clamp(Clay.X, -0.3f, 0.3f);
		P.J[Tete].S -= Clamp(Clay.V * 0.012f, -0.12f, 0.12f);

		// La caméra est haute : on garde le menton levé pour que le visage se lise.
		if (!In.bDead && In.Wake >= 1.f) P.J[Tete].P -= Hero == Mage || Hero == Musicien || Hero == Pistolero ? 22.f : 14.f; // le bord du chapeau cache les yeux

		if (bStyled && !In.bDead) P.J[Tete].P = std::min(P.J[Tete].P, std::max(-55.f, 16.f - P.J[Corps].P)); // même plié en deux, on voit son visage
		if (In.Float > 0.f || In.Raise > 0.f)
		{
			// rien ne le presse : chaque membre dérive à son rythme
			const auto Sway = [this](float Every, float Shift) { return std::sin(float(std::fmod(double(Time), double(Every))) / Every * 2.f * Pi + Shift); };
			const float K = In.Float, Left = 1.f - In.Raise;
			FJoint& G = P.J[BrasG]; G.Y -= K * (6.f + 3.f * Sway(4.8f, 0.f)); G.Z += K * (16.f + 7.f * Sway(4.4f, 1.f)); G.R -= K * 18.f;
			FJoint& R = P.J[BrasD]; R.Y += K * Left * (6.f + 3.f * Sway(5.2f, 2.f)); R.Z += K * Left * (14.f + 7.f * Sway(4.1f, 3.f)); R.R += K * Left * 18.f;
			P.J[JambeG].X += K * (5.f + 7.f * Sway(4.2f, 0.f)); P.J[JambeG].P += K * 14.f * Sway(4.2f, 0.4f); P.J[JambeG].Z -= K * 3.f;
			P.J[JambeD].X += K * (-3.f + 7.f * Sway(4.6f, 2.4f)); P.J[JambeD].P += K * 14.f * Sway(4.6f, 2.8f); P.J[JambeD].Z -= K * 3.f;
			P.J[Tete].R += K * 5.f * Sway(6.4f, 0.f); P.J[Tete].W += K * 7.f * Sway(7.6f, 1.f);
			const float H = In.Raise;
			R.X += (8.f - R.X) * H; R.Y += (4.f - R.Y) * H; R.Z += (74.f + 4.f * Sway(4.f, 0.f) - R.Z) * H; R.P += (-6.f - R.P) * H; R.W += (0.f - R.W) * H; R.R += (0.f - R.R) * H;
		}
		const EFace Face = PickFace(In, ClipFace);
		Out.Face = Face;

		// Regard et clignement.
		const FGait& G = Gait(Hero);
		if (!In.bDead && In.Wake >= 1.f)
		{
			P.J[Visage].Y += 2.2f * Noise(Time * 0.9, 7) * (1.f - Stance) + Clamp(In.TurnRate * 0.008f, -2.5f, 2.5f);
			P.J[Visage].Z += 1.2f * Noise(Time * 0.7, 8) * (1.f - Stance);
			if (Face == Neutre || Face == Attaque || Face == Peur)
			{
				const double Slot = std::floor(Time / 2.6);
				const float Since = float(Time - Slot * 2.6) - (0.5f + 0.8f * (Hash(int(Slot) % 9973 + 5) + 1.f));
				const float Close = Since > 0.f && Since < 0.16f ? std::sin(Since / 0.16f * Pi) : 0.f;
				P.J[Visage].S -= 0.85f * Close;
			}
		}
		if ((Hero == Musicien || Hero == Pistolero) && !In.bDead) P.J[Bouclier].P -= 9.f; // son bord est encore plus large : repoussé en arrière
		P.J[Visage].Z += G.FaceZ * (1.f - ClayScale(P.J[Visage].S).Z);
		Bake(P);
	}

	/** Angles en rotations, et la racine reportée sur les trois morceaux sans parent. */
	void FAnimator::Bake(const FPose& P)
	{
		for (int i = 0; i < NumJoints; ++i)
		{
			const FJoint& A = P.J[i];
			Out.Parts[i].Loc = { A.X, A.Y, A.Z };
			Out.Parts[i].Rot = FromAngles(A.P, A.W, A.R);
			Out.Parts[i].Scale = ClayScale(A.S);
		}
		// Le visage ne s'épaissit pas en clignant : il sortirait du casque.
		Out.Parts[Visage].Scale.X = 1.f;
		Out.Parts[Visage].Scale.Y = std::min(1.12f, Out.Parts[Visage].Scale.Y);

		if (P.Shake > 0.01f)
		{
			const int N = int(std::fmod(Time * 40.0, 9973.0));
			const float S = P.Shake;
			Out.Parts[Racine].Loc.X += S * Hash(N);
			Out.Parts[Racine].Loc.Y += S * Hash(N + 311);
			Out.Parts[Tete].Rot = Mul(FromAngles(S * 1.3f * Hash(N + 17), 0.f, S * 1.3f * Hash(N + 71)), Out.Parts[Tete].Rot);
		}
		if (P.Pivot != 0.f)
		{
			const FVec R = Rotate(Out.Parts[Racine].Rot, { 0.f, 0.f, P.Pivot });
			Out.Parts[Racine].Loc.X -= R.X;
			Out.Parts[Racine].Loc.Y -= R.Y;
			Out.Parts[Racine].Loc.Z += P.Pivot - R.Z;
		}
	}

	const FResult& FAnimator::Update(float Dt, const FInput& In)
	{
		Advance(Clamp(Dt, 0.f, 0.5f), In);
		return Out;
	}
}
