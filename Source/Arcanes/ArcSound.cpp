#include "ArcSound.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/ReverbEffect.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "UObject/Package.h"

namespace ArcSynth
{
	constexpr int32 SR = 22050;

	struct FSynth
	{
		TArray<float> S;
		FRandomStream R;
		explicit FSynth(float Seconds, int32 Seed = 7) : R(Seed) { S.SetNumZeroed(FMath::CeilToInt(Seconds * SR)); }
		int32 Num() const { return S.Num(); }
		float Noise() { return R.FRandRange(-1.f, 1.f); }
	};

	float Env(float T, float Attack, float Decay)
	{
		return T < Attack ? T / FMath::Max(Attack, 1e-4f) : FMath::Exp(-(T - Attack) / FMath::Max(Decay, 1e-4f));
	}

	float LPCoef(float Hz) { return 1.f - FMath::Exp(-2.f * PI * Hz / SR); }

	/** Ajoute un sinus à fréquence variable. */
	template <typename FFreq, typename FAmp>
	void AddTone(FSynth& B, float Start, float Len, FFreq Freq, FAmp Amp)
	{
		double Phase = 0.0;
		const int32 I0 = FMath::Clamp(int32(Start * SR), 0, B.Num());
		const int32 I1 = FMath::Clamp(int32((Start + Len) * SR), 0, B.Num());
		for (int32 i = I0; i < I1; ++i)
		{
			const float T = float(i - I0) / SR;
			Phase += 2.0 * PI * Freq(T) / SR;
			B.S[i] += FMath::Sin(float(Phase)) * Amp(T);
		}
	}

	/** Ajoute un bruit filtré (passe-bas puis passe-haut). */
	template <typename FAmp>
	void AddNoise(FSynth& B, float Start, float Len, float LowHz, float HighHz, FAmp Amp)
	{
		float Lp = 0.f, Lp2 = 0.f;
		const float A = LPCoef(HighHz), A2 = LPCoef(FMath::Max(LowHz, 1.f));
		const int32 I0 = FMath::Clamp(int32(Start * SR), 0, B.Num());
		const int32 I1 = FMath::Clamp(int32((Start + Len) * SR), 0, B.Num());
		for (int32 i = I0; i < I1; ++i)
		{
			const float T = float(i - I0) / SR;
			Lp += A * (B.Noise() - Lp);
			Lp2 += A2 * (Lp - Lp2);
			const float Band = LowHz > 1.f ? (Lp - Lp2) : Lp;
			B.S[i] += Band * Amp(T);
		}
	}

	/** Corde pincée : un bruit bref qui tourne en boucle et s'adoucit (Karplus et Strong). Bright : du pouce (Hz bas) au médiator. */
	void Pluck(FSynth& B, float Hz, float Decay, float Bright, float Gain)
	{
		TArray<float> Loop;
		Loop.SetNumZeroed(FMath::RoundToInt32(SR / Hz - 0.5f)); // la moyenne ajoute une demi-case
		float Lp = 0.f, Mean = 0.f;
		for (float& V : Loop) { Lp += LPCoef(Bright) * (B.Noise() - Lp); V = Lp; Mean += V / Loop.Num(); }
		float Peak = 0.01f;
		for (float& V : Loop) { V -= Mean; Peak = FMath::Max(Peak, FMath::Abs(V)); }
		for (int32 i = 0, k = 0; i < B.Num(); ++i, k = (k + 1) % Loop.Num())
		{
			B.S[i] += Loop[k] / Peak * Gain * FMath::Exp(-i / (Decay * SR));
			Loop[k] = 0.499f * (Loop[k] + Loop[(k + 1) % Loop.Num()]);
		}
	}

	/** Écho de donjon : retours successifs, de plus en plus sourds. */
	void Echo(FSynth& B, float Amount)
	{
		if (Amount <= 0.f) return;
		const float Delays[] = { 0.13f, 0.29f, 0.47f, 0.71f, 1.02f };
		const float Gains[] = { 0.38f, 0.27f, 0.18f, 0.11f, 0.06f };
		const TArray<float> Dry = B.S;
		B.S.AddZeroed(int32(1.3f * SR));
		for (int32 k = 0; k < UE_ARRAY_COUNT(Delays); ++k)
		{
			const int32 Off = int32(Delays[k] * SR);
			const float A = LPCoef(3200.f / (k + 1));
			float Lp = 0.f;
			for (int32 i = 0; i < Dry.Num(); ++i)
			{
				Lp += A * (Dry[i] - Lp);
				B.S[i + Off] += Lp * Gains[k] * Amount;
			}
		}
	}

	TArray<uint8> ToPCM(FSynth& B, float Peak)
	{
		float Max = 1e-4f;
		for (float V : B.S) Max = FMath::Max(Max, FMath::Abs(V));
		const float K = Peak / Max;
		// fondu de sortie pour éviter un clic
		const int32 Fade = FMath::Min(B.Num(), 400);
		for (int32 i = 0; i < Fade; ++i) B.S[B.Num() - 1 - i] *= float(i) / Fade;
		TArray<uint8> Out;
		Out.SetNumUninitialized(B.Num() * 2);
		for (int32 i = 0; i < B.Num(); ++i)
		{
			const int16 V = int16(FMath::Clamp(B.S[i] * K, -1.f, 1.f) * 32000.f);
			Out[i * 2] = uint8(V & 0xFF);
			Out[i * 2 + 1] = uint8((V >> 8) & 0xFF);
		}
		return Out;
	}

	TArray<uint8> Build(EArcSfx Sfx)
	{
		switch (Sfx)
		{
		case EArcSfx::Drip:
		{
			FSynth B(0.3f, 11);
			AddTone(B, 0.f, 0.12f, [](float T) { return 700.f + 1400.f * FMath::Exp(-T * 30.f); }, [](float T) { return Env(T, 0.002f, 0.03f); });
			AddTone(B, 0.07f, 0.06f, [](float T) { return 1900.f + 600.f * T; }, [](float T) { return 0.3f * Env(T, 0.001f, 0.015f); });
			Echo(B, 1.f);
			return ToPCM(B, 0.6f);
		}
		case EArcSfx::Step:
		{
			FSynth B(0.18f, 12);
			AddNoise(B, 0.f, 0.15f, 0.f, 900.f, [](float T) { return 0.9f * Env(T, 0.002f, 0.025f); });
			AddTone(B, 0.f, 0.15f, [](float T) { return 95.f - 30.f * T; }, [](float T) { return 0.6f * Env(T, 0.002f, 0.04f); });
			Echo(B, 0.8f);
			return ToPCM(B, 0.45f);
		}
		case EArcSfx::Zap:
		{
			FSynth B(0.55f, 13);
			const int32 Block = SR / 400;
			for (int32 i = 0; i < B.Num(); i += Block)
			{
				const bool bOn = B.R.FRand() < 0.45f;
				for (int32 j = i; j < FMath::Min(i + Block, B.Num()); ++j)
				{
					const float T = float(j) / SR;
					B.S[j] += (bOn ? B.Noise() : 0.f) * Env(T, 0.003f, 0.14f);
					B.S[j] += 0.25f * (FMath::Fmod(T * 120.f, 1.f) * 2.f - 1.f) * Env(T, 0.003f, 0.2f);
				}
			}
			Echo(B, 0.7f);
			return ToPCM(B, 0.8f);
		}
		case EArcSfx::Thunder:
		{
			FSynth B(2.2f, 14);
			AddNoise(B, 0.f, 0.3f, 800.f, 8000.f, [](float T) { return 1.2f * Env(T, 0.001f, 0.05f); });
			AddNoise(B, 0.02f, 2.1f, 0.f, 160.f, [](float T) { return 5.f * Env(T, 0.06f, 0.6f) * (0.6f + 0.4f * FMath::Sin(2.f * PI * 3.f * T)); });
			Echo(B, 0.6f);
			return ToPCM(B, 0.95f);
		}
		case EArcSfx::Boom:
		{
			FSynth B(1.3f, 15);
			AddNoise(B, 0.f, 1.2f, 0.f, 600.f, [](float T) { return 3.f * Env(T, 0.002f, 0.25f); });
			AddNoise(B, 0.f, 0.2f, 500.f, 5000.f, [](float T) { return 0.8f * Env(T, 0.001f, 0.04f); });
			AddTone(B, 0.f, 1.f, [](float T) { return 40.f + 55.f * FMath::Exp(-T * 6.f); }, [](float T) { return 0.9f * Env(T, 0.002f, 0.35f); });
			Echo(B, 0.7f);
			return ToPCM(B, 0.95f);
		}
		case EArcSfx::Whoosh:
		{
			FSynth B(0.5f, 16);
			AddNoise(B, 0.f, 0.5f, 300.f, 2200.f, [](float T) { const float S = FMath::Sin(PI * T / 0.5f); return 1.5f * S * S; });
			Echo(B, 0.5f);
			return ToPCM(B, 0.5f);
		}
		case EArcSfx::Arrow:
		{
			FSynth B(0.4f, 17);
			for (int32 h = 1; h <= 3; ++h)
			{
				AddTone(B, 0.f, 0.3f, [h](float T) { return 210.f * h * (1.f - 0.05f * T); }, [h](float T) { return Env(T, 0.001f, 0.08f) / h; });
			}
			AddNoise(B, 0.02f, 0.25f, 1200.f, 6000.f, [](float T) { return 0.5f * FMath::Sin(PI * T / 0.25f); });
			Echo(B, 0.6f);
			return ToPCM(B, 0.55f);
		}
		case EArcSfx::Splash:
		{
			FSynth B(0.7f, 18);
			AddNoise(B, 0.f, 0.6f, 1200.f, 7000.f, [](float T) { return 1.4f * Env(T, 0.004f, 0.12f); });
			for (int32 k = 0; k < 6; ++k)
			{
				const float At = 0.05f + B.R.FRand() * 0.35f;
				const float F0 = B.R.FRandRange(400.f, 700.f);
				AddTone(B, At, 0.04f, [F0](float T) { return F0 + 20000.f * T; }, [](float T) { return 0.25f * Env(T, 0.002f, 0.015f); });
			}
			Echo(B, 0.7f);
			return ToPCM(B, 0.6f);
		}
		case EArcSfx::Warn:
		{
			FSynth B(0.8f, 19);
			AddTone(B, 0.f, 0.75f, [](float) { return 105.f; }, [](float T) { return Env(T, 0.05f, 0.35f) * (0.6f + 0.4f * FMath::Sin(2.f * PI * 12.f * T)); });
			AddTone(B, 0.f, 0.75f, [](float) { return 211.f; }, [](float T) { return 0.4f * Env(T, 0.05f, 0.3f); });
			Echo(B, 0.5f);
			return ToPCM(B, 0.5f);
		}
		case EArcSfx::Summon:
		{
			FSynth B(0.9f, 20);
			AddNoise(B, 0.f, 0.85f, 200.f, 1500.f, [](float T) { return 1.2f * (T / 0.85f) * (T / 0.85f); });
			AddTone(B, 0.f, 0.85f, [](float T) { return 300.f + 360.f * T; }, [](float T) { return 0.4f * (T / 0.85f); });
			Echo(B, 0.5f);
			return ToPCM(B, 0.45f);
		}
		case EArcSfx::Gong:
		{
			FSynth B(3.5f, 21);
			const float Fr[] = { 110.f, 163.5f, 231.f, 297.f, 389.f };
			const float Am[] = { 1.f, 0.6f, 0.45f, 0.3f, 0.2f };
			const float De[] = { 1.8f, 1.2f, 1.f, 0.7f, 0.5f };
			for (int32 k = 0; k < 5; ++k)
			{
				const float F = Fr[k], A = Am[k], D = De[k];
				AddTone(B, 0.f, 3.4f, [F](float T) { return F * (1.f + 0.003f * FMath::Sin(2.f * PI * 1.5f * T)); }, [A, D](float T) { return A * Env(T, 0.005f, D); });
			}
			Echo(B, 0.6f);
			return ToPCM(B, 0.8f);
		}
		case EArcSfx::Thump:
		{
			FSynth B(0.35f, 22);
			AddTone(B, 0.f, 0.3f, [](float T) { return 45.f + 30.f * FMath::Exp(-T * 15.f); }, [](float T) { return Env(T, 0.002f, 0.09f); });
			AddNoise(B, 0.f, 0.1f, 0.f, 500.f, [](float T) { return 0.6f * Env(T, 0.001f, 0.03f); });
			Echo(B, 0.7f);
			return ToPCM(B, 0.7f);
		}
		case EArcSfx::Roar:
		{
			FSynth B(1.7f, 23);
			double Ph = 0.0;
			float Lp = 0.f;
			const float A = LPCoef(700.f);
			for (int32 i = 0; i < B.Num(); ++i)
			{
				const float T = float(i) / SR;
				const float F = 70.f + 12.f * FMath::Sin(2.f * PI * 5.f * T) - 15.f * T;
				Ph += F / SR;
				const float Saw = float(FMath::Fmod(Ph, 1.0)) * 2.f - 1.f;
				Lp += A * ((Saw + 0.5f * B.Noise()) - Lp);
				const float E = FMath::Sin(PI * FMath::Clamp(T / 1.5f, 0.f, 1.f));
				B.S[i] = Lp * E;
			}
			Echo(B, 1.f);
			return ToPCM(B, 0.8f);
		}
		case EArcSfx::Drone:
		{
			FSynth B(7.f, 24);
			auto Win = [](float T) { return FMath::Clamp(FMath::Min(T / 1.6f, (7.f - T) / 1.6f), 0.f, 1.f); };
			AddTone(B, 0.f, 7.f, [](float) { return 55.f; }, [Win](float T) { return 0.5f * Win(T); });
			AddTone(B, 0.f, 7.f, [](float) { return 55.35f; }, [Win](float T) { return 0.4f * Win(T); });
			AddTone(B, 0.f, 7.f, [](float) { return 82.5f; }, [Win](float T) { return 0.25f * Win(T) * (0.7f + 0.3f * FMath::Sin(2.f * PI * 0.2f * T)); });
			AddNoise(B, 0.f, 7.f, 60.f, 260.f, [Win](float T) { return 1.2f * Win(T); });
			return ToPCM(B, 0.5f);
		}
		case EArcSfx::Anvil:
		{
			FSynth B(1.2f, 25);
			const float Fr[] = { 520.f, 1310.f, 2160.f, 3150.f };
			const float De[] = { 0.5f, 0.35f, 0.25f, 0.15f };
			for (int32 k = 0; k < 4; ++k)
			{
				const float F = Fr[k], D = De[k];
				AddTone(B, 0.f, 1.1f, [F](float) { return F; }, [D, k](float T) { return Env(T, 0.001f, D) / (1 + k); });
			}
			AddNoise(B, 0.f, 0.05f, 1000.f, 8000.f, [](float T) { return Env(T, 0.0005f, 0.01f); });
			Echo(B, 1.f);
			return ToPCM(B, 0.55f);
		}
		case EArcSfx::Chest:
		{
			FSynth B(1.6f, 26);
			AddTone(B, 0.f, 0.35f, [](float T) { return 90.f + 25.f * FMath::Sin(2.f * PI * 9.f * T); }, [](float T) { return 0.5f * FMath::Sin(PI * T / 0.35f); });
			const float Notes[] = { 660.f, 880.f, 1320.f, 1760.f };
			for (int32 k = 0; k < 4; ++k)
			{
				const float F = Notes[k];
				AddTone(B, 0.32f + k * 0.12f, 1.f, [F](float) { return F; }, [](float T) { return 0.5f * Env(T, 0.003f, 0.4f); });
			}
			for (int32 k = 0; k < 8; ++k)
			{
				const float F = B.R.FRandRange(3000.f, 4800.f);
				AddTone(B, 0.4f + B.R.FRand() * 0.8f, 0.08f, [F](float) { return F; }, [](float T) { return 0.15f * Env(T, 0.001f, 0.02f); });
			}
			Echo(B, 0.6f);
			return ToPCM(B, 0.7f);
		}
		case EArcSfx::Descend:
		{
			FSynth B(2.2f, 27);
			for (int32 k = 0; k < 7; ++k)
			{
				const float At = k * 0.27f;
				const float G = 1.f - k * 0.11f;
				AddNoise(B, At, 0.15f, 0.f, 800.f - k * 70.f, [G](float T) { return G * Env(T, 0.002f, 0.03f); });
				AddTone(B, At, 0.15f, [k](float) { return 100.f - k * 6.f; }, [G](float T) { return 0.6f * G * Env(T, 0.002f, 0.04f); });
			}
			AddTone(B, 0.f, 2.1f, [](float T) { return 110.f - 26.f * T; }, [](float T) { return 0.35f * FMath::Sin(PI * T / 2.1f); });
			Echo(B, 0.9f);
			return ToPCM(B, 0.7f);
		}
		case EArcSfx::Wind:
		{
			FSynth B(4.f, 28);
			float Lp = 0.f, Lp2 = 0.f;
			for (int32 i = 0; i < B.Num(); ++i)
			{
				const float T = float(i) / SR;
				const float Center = 450.f + 300.f * FMath::Sin(2.f * PI * 0.4f * T);
				Lp += LPCoef(Center * 1.6f) * (B.Noise() - Lp);
				Lp2 += LPCoef(Center * 0.6f) * (Lp - Lp2);
				B.S[i] = (Lp - Lp2) * FMath::Sin(PI * T / 4.f);
			}
			return ToPCM(B, 0.4f);
		}
		// Coups : pas d'écho, sinon le combat devient brouillon. Un claquement net + un corps grave très court.
		case EArcSfx::Hit:
		{
			FSynth B(0.14f, 29);
			AddNoise(B, 0.f, 0.05f, 700.f, 4500.f, [](float T) { return 1.1f * Env(T, 0.0005f, 0.010f); });
			AddTone(B, 0.f, 0.13f, [](float T) { return 95.f + 160.f * FMath::Exp(-T * 55.f); }, [](float T) { return 0.9f * Env(T, 0.001f, 0.032f); });
			return ToPCM(B, 0.7f);
		}
		case EArcSfx::HitHeavy:
		{
			FSynth B(0.26f, 30);
			AddNoise(B, 0.f, 0.09f, 300.f, 3000.f, [](float T) { return 1.3f * Env(T, 0.0005f, 0.018f); });
			AddTone(B, 0.f, 0.25f, [](float T) { return 55.f + 130.f * FMath::Exp(-T * 32.f); }, [](float T) { return 1.2f * Env(T, 0.001f, 0.065f); });
			return ToPCM(B, 0.85f);
		}
		case EArcSfx::Kill:
		{
			FSynth B(0.4f, 31);
			AddNoise(B, 0.f, 0.12f, 250.f, 3500.f, [](float T) { return 1.3f * Env(T, 0.0005f, 0.022f); });
			AddTone(B, 0.f, 0.36f, [](float T) { return 48.f + 170.f * FMath::Exp(-T * 24.f); }, [](float T) { return 1.2f * Env(T, 0.001f, 0.09f); });
			AddNoise(B, 0.05f, 0.2f, 1500.f, 6000.f, [](float T) { return 0.35f * Env(T, 0.005f, 0.05f); });
			return ToPCM(B, 0.85f);
		}
		// Une seule note : « tchoum ». Le coup sur la caisse, puis la corde.
		case EArcSfx::Guitar:
		{
			FSynth B(0.6f, 32);
			Pluck(B, 261.6f, 0.17f, 2600.f, 1.f);
			AddTone(B, 0.f, 0.1f, [](float T) { return 95.f + 60.f * FMath::Exp(-T * 50.f); }, [](float T) { return 0.5f * Env(T, 0.001f, 0.025f); });
			return ToPCM(B, 0.6f);
		}
		// La même main, en colère : corde claquée, saturée, avec le frottement d'un demi-ton.
		case EArcSfx::GuitarBite:
		{
			FSynth B(0.5f, 33);
			Pluck(B, 220.f, 0.12f, 6500.f, 1.f);
			Pluck(B, 233.1f, 0.05f, 6500.f, 0.45f);
			for (float& V : B.S) V = FMath::Tanh(V * 3.5f) * 0.7f;
			AddNoise(B, 0.f, 0.05f, 900.f, 6000.f, [](float T) { return 0.9f * Env(T, 0.0005f, 0.009f); });
			AddTone(B, 0.f, 0.12f, [](float T) { return 70.f + 110.f * FMath::Exp(-T * 45.f); }, [](float T) { return 0.8f * Env(T, 0.001f, 0.03f); });
			return ToPCM(B, 0.6f);
		}
		// Calé sur ArcCoffre : il se retient, le couvercle saute à 0,24 s et bute vers 0,4 s, les pièces tintent.
		case EArcSfx::ChestOpen:
		{
			FSynth B(1.5f, 34);
			AddNoise(B, 0.f, 0.03f, 900.f, 5000.f, [](float T) { return 0.9f * Env(T, 0.0005f, 0.006f); });
			AddTone(B, 0.f, 0.06f, [](float T) { return 420.f - 1500.f * T; }, [](float T) { return 0.35f * Env(T, 0.001f, 0.014f); });
			// le bois : de petits à-coups de plus en plus serrés
			for (int32 k = 0; k < 9; ++k)
			{
				const float At = 0.05f + 0.3f * FMath::Sqrt(k / 9.f);
				const float F0 = 230.f + 22.f * k + B.R.FRandRange(-12.f, 12.f);
				AddTone(B, At, 0.05f, [F0](float T) { return F0 + 500.f * T; }, [](float T) { return 0.22f * Env(T, 0.002f, 0.012f); });
				AddNoise(B, At, 0.03f, 500.f, 1800.f, [](float T) { return 0.35f * Env(T, 0.001f, 0.007f); });
			}
			AddTone(B, 0.4f, 0.3f, [](float T) { return 78.f + 70.f * FMath::Exp(-T * 40.f); }, [](float T) { return 0.9f * Env(T, 0.001f, 0.055f); });
			AddNoise(B, 0.4f, 0.12f, 150.f, 1400.f, [](float T) { return 0.8f * Env(T, 0.001f, 0.022f); });
			// deux notes rondes, puis les pièces
			const float Notes[] = { 783.99f, 1174.66f };
			for (int32 k = 0; k < 2; ++k)
			{
				const float F = Notes[k];
				AddTone(B, 0.42f + k * 0.11f, 0.9f, [F](float) { return F; }, [](float T) { return 0.32f * Env(T, 0.004f, 0.22f); });
				AddTone(B, 0.42f + k * 0.11f, 0.5f, [F](float) { return F * 2.f; }, [](float T) { return 0.08f * Env(T, 0.004f, 0.1f); });
			}
			for (int32 k = 0; k < 7; ++k)
			{
				const float At = 0.5f + k * 0.085f + B.R.FRandRange(0.f, 0.05f);
				const float F = B.R.FRandRange(2300.f, 3300.f), G = 0.17f * (1.f - k * 0.09f);
				AddTone(B, At, 0.25f, [F](float) { return F; }, [G](float T) { return G * Env(T, 0.0008f, 0.045f); });
				AddTone(B, At, 0.2f, [F](float) { return F * 1.53f; }, [G](float T) { return 0.6f * G * Env(T, 0.0008f, 0.03f); });
			}
			Echo(B, 0.35f);
			return ToPCM(B, 0.6f);
		}
		default:
			break;
		}
		FSynth B(0.05f);
		return ToPCM(B, 0.1f);
	}

	const TArray<uint8>& Data(EArcSfx Sfx)
	{
		static TArray<TArray<uint8>> Cache;
		if (Cache.Num() == 0) Cache.SetNum(int32(EArcSfx::Count));
		TArray<uint8>& D = Cache[int32(Sfx)];
		if (D.Num() == 0) D = Build(Sfx);
		return D;
	}

	USoundAttenuation* Attenuation()
	{
		static USoundAttenuation* Att = nullptr;
		if (!Att)
		{
			Att = NewObject<USoundAttenuation>(GetTransientPackage(), TEXT("ArcAttenuation"));
			Att->AddToRoot();
			FSoundAttenuationSettings& A = Att->Attenuation;
			A.bAttenuate = true;
			A.bSpatialize = true;
			A.AttenuationShape = EAttenuationShape::Sphere;
			A.AttenuationShapeExtents = FVector(2600.f, 0.f, 0.f); // la caméra est à ~20 m du héros
			A.FalloffDistance = 4500.f;
		}
		return Att;
	}

	/** La musique baisse avec la distance, mais garde sa stéréo : elle ne vient pas d'un point. */
	USoundAttenuation* MusicAttenuation()
	{
		static USoundAttenuation* Att = nullptr;
		if (!Att)
		{
			Att = NewObject<USoundAttenuation>(GetTransientPackage(), TEXT("ArcMusicAttenuation"));
			Att->AddToRoot();
			Att->Attenuation = Attenuation()->Attenuation;
			Att->Attenuation.bSpatialize = false;
		}
		return Att;
	}

	USoundWaveProcedural* MakeWave(EArcSfx Sfx)
	{
		const TArray<uint8>& D = Data(Sfx);
		USoundWaveProcedural* W = NewObject<USoundWaveProcedural>(GetTransientPackage());
		W->SetSampleRate(SR);
		W->NumChannels = 1;
		W->Duration = float(D.Num() / 2) / SR;
		W->SoundGroup = SOUNDGROUP_Default;
		W->bLooping = false;
		W->QueueAudio(D.GetData(), D.Num());
		return W;
	}

	bool CanPlay(const UObject* Ctx, EArcSfx Sfx, UWorld*& OutWorld)
	{
		OutWorld = Ctx ? Ctx->GetWorld() : nullptr;
		if (!OutWorld || OutWorld->GetNetMode() == NM_DedicatedServer) return false;
		// pas plus d'un même son toutes les 50 ms (les éclairs en chaîne peuvent en déclencher dix)
		static TArray<double> Last;
		if (Last.Num() == 0) Last.Init(-10.0, int32(EArcSfx::Count));
		const double Now = FPlatformTime::Seconds();
		if (Now - Last[int32(Sfx)] < 0.05) return false;
		Last[int32(Sfx)] = Now;
		return true;
	}
}

namespace ArcSound
{
	static float Master = 1.f;

	void SetMaster(float Volume)
	{
		Master = FMath::Clamp(Volume, 0.f, 1.f);
	}

	void Play(const UObject* WorldContext, EArcSfx Sfx, const FVector& At, float Volume, float Pitch)
	{
		if (Master <= 0.f) return;
		Volume *= Master;
		UWorld* W = nullptr;
		if (!ArcSynth::CanPlay(WorldContext, Sfx, W)) return;
		USoundWaveProcedural* Wave = ArcSynth::MakeWave(Sfx);
		UAudioComponent* AC = UGameplayStatics::SpawnSoundAtLocation(W, Wave, At, FRotator::ZeroRotator, Volume, Pitch, 0.f, ArcSynth::Attenuation());
		// un son procédural ne s'arrête pas toujours seul à la fin des données : on le coupe après sa durée
		if (AC) AC->StopDelayed(Wave->Duration + 0.1f);
	}

	void Play2D(const UObject* WorldContext, EArcSfx Sfx, float Volume, float Pitch)
	{
		if (Master <= 0.f) return;
		Volume *= Master;
		UWorld* W = nullptr;
		if (!ArcSynth::CanPlay(WorldContext, Sfx, W)) return;
		USoundWaveProcedural* Wave = ArcSynth::MakeWave(Sfx);
		UAudioComponent* AC = UGameplayStatics::SpawnSound2D(W, Wave, Volume, Pitch);
		if (AC) AC->StopDelayed(Wave->Duration + 0.1f);
	}

	UAudioComponent* Music(const TCHAR* Name, USceneComponent* At, float Volume)
	{
		const UWorld* W = At ? At->GetWorld() : nullptr;
		if (!W || W->GetNetMode() == NM_DedicatedServer) return nullptr;
		USoundBase* S = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Arc/Musique/MUS_%s.MUS_%s"), Name, Name), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (!S) return nullptr;
		return UGameplayStatics::SpawnSoundAttached(S, At, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, true, Volume * Master, 1.f, 0.f, ArcSynth::MusicAttenuation());
	}
}

// ------------------------------------------------------------------------------------------------
// Ambiance
// ------------------------------------------------------------------------------------------------

AArcAmbience::AArcAmbience()
{
	// Volontairement aucun son qui revient tout seul (nappe, gouttes, grondements, vent, enclume) : c'était pénible en jeu.
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void AArcAmbience::BeginPlay()
{
	Super::BeginPlay();
	// Réverbération de grande salle de pierre : longue queue, aigus absorbés.
	Reverb = NewObject<UReverbEffect>(this);
	Reverb->Density = 1.f;
	Reverb->Diffusion = 1.f;
	Reverb->Gain = 0.5f;
	Reverb->GainHF = 0.5f;
	Reverb->DecayTime = 3.4f;
	Reverb->DecayHFRatio = 0.55f;
	Reverb->ReflectionsGain = 1.2f;
	Reverb->ReflectionsDelay = 0.04f;
	Reverb->LateGain = 1.6f;
	Reverb->LateDelay = 0.06f;
	Reverb->AirAbsorptionGainHF = 0.994f;
	UGameplayStatics::ActivateReverbEffect(this, Reverb, TEXT("ArcDonjon"), 10.f, 0.7f, 1.5f);
}

void AArcAmbience::EndPlay(const EEndPlayReason::Type Reason)
{
	UGameplayStatics::DeactivateReverbEffect(this, TEXT("ArcDonjon"));
	Super::EndPlay(Reason);
}
