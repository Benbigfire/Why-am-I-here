#include "ArcReglagesEnJeu.h"
#include "ArcReglages.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

namespace ArcBossPage
{
	static const TCHAR* Section = TEXT("Arc.Boss");
	static TArray<int32> AGarder;    // lignes changées, pas encore enregistrées
	static TArray<float> Livrees;    // jeu empaqueté : les valeurs de cette version, avant celles du joueur
	static TArray<float> AMoi;       // chez un invité : les siennes, pendant qu'il joue avec celles de l'hôte

	const TArray<FLigne>& Lignes()
	{
		static const TArray<FLigne> Table = {
#include "ArcReglagesTable.inl"
		};
		return Table;
	}

	static UArcReglages* Page(int32 Which)
	{
		switch (Which)
		{
		case 1: return GetMutableDefault<UArcReglagesMatriarche>();
		case 2: return GetMutableDefault<UArcReglagesMicacael>();
		case 3: return GetMutableDefault<UArcReglagesForgeron>();
		case 4: return GetMutableDefault<UArcReglagesPeintre>();
		case 5: return GetMutableDefault<UArcReglagesVorgath>();
		default: return GetMutableDefault<UArcReglagesTousBoss>();
		}
	}

	const TCHAR* NomPage(int32 Which)
	{
		const TCHAR* Noms[NumPages] = { TEXT("Tous"), TEXT("Matriarche"), TEXT("Micacaël"), TEXT("Maître de forge"), TEXT("Le Peintre"), TEXT("Vorgath") };
		return Noms[FMath::Clamp(Which, 0, NumPages - 1)];
	}

	const TCHAR* Commande(int32 Which)
	{
		const TCHAR* Noms[NumPages] = { TEXT(""), TEXT("pieuvre"), TEXT("micacael"), TEXT("forge"), TEXT("peintre"), TEXT("dragon") };
		return Noms[FMath::Clamp(Which, 0, NumPages - 1)];
	}

	static const FProperty* Propriete(const FLigne& L)
	{
		return Page(L.Page)->GetClass()->FindPropertyByName(FName(L.Id));
	}

	float Lire(int32 i)
	{
		const FLigne& L = Lignes()[i];
		const FProperty* P = Propriete(L);
		if (const FFloatProperty* F = CastField<FFloatProperty>(P)) return F->GetPropertyValue_InContainer(Page(L.Page));
		if (const FIntProperty* N = CastField<FIntProperty>(P)) return float(N->GetPropertyValue_InContainer(Page(L.Page)));
		return L.Depart;
	}

	/** Sans appliquer ni retenir. */
	static void Poser(int32 i, float V)
	{
		const FLigne& L = Lignes()[i];
		const FProperty* P = Propriete(L);
		V = FMath::Clamp(V, L.Min, L.Max);
		if (const FFloatProperty* F = CastField<FFloatProperty>(P)) F->SetPropertyValue_InContainer(Page(L.Page), V);
		else if (const FIntProperty* N = CastField<FIntProperty>(P)) N->SetPropertyValue_InContainer(Page(L.Page), FMath::RoundToInt32(V));
	}

	void Ecrire(int32 i, float V)
	{
		if (!Lignes().IsValidIndex(i)) return;
		Poser(i, V);
		Page(Lignes()[i].Page)->Appliquer();
		AGarder.AddUnique(i);
	}

	/** Un cran : environ un vingtième de la valeur de départ, arrondi à un nombre rond. */
	static float Cran(const FLigne& L)
	{
		if (L.bEntier) return 1.f;
		const FString U = L.Unite;
		const float Least = U == TEXT("s") ? 0.05f : U == TEXT("cm") || U == TEXT("cm/s") || U == TEXT("deg") ? 5.f : 1.f;
		const float Ronds[] = { 0.05f, 0.1f, 0.25f, 0.5f, 1.f, 2.f, 5.f, 10.f, 25.f, 50.f, 100.f, 250.f, 500.f, 1000.f };
		float C = Least;
		for (float R : Ronds) if (R <= L.Depart * 0.06f) C = FMath::Max(Least, R);
		return C;
	}

	float Suivante(int32 i, int32 Crans)
	{
		const FLigne& L = Lignes()[i];
		const float C = Cran(L), K = Lire(i) / C;
		// d'abord le nombre rond le plus proche dans ce sens (0,96 donne 1, pas 1,01)
		const float From = Crans > 0 ? FMath::FloorToFloat(K + 0.001f) : FMath::CeilToFloat(K - 0.001f);
		return FMath::Clamp((From + Crans) * C, L.Min, L.Max);
	}

	bool EstChange(int32 i)
	{
		const float D = Lignes()[i].Depart;
		return FMath::Abs(Lire(i) - D) > 0.0005f * FMath::Max(1.f, FMath::Abs(D));
	}

	FString Affiche(int32 i, float V)
	{
		const FString U = Lignes()[i].Unite;
		FString S = FString::SanitizeFloat(FMath::RoundToDouble(double(V) * 100.0) / 100.0, 0).Replace(TEXT("."), TEXT(","));
		if (!S.Contains(TEXT(",")))
		{
			for (int32 At = S.Len() - 3; At > (V < 0.f ? 1 : 0); At -= 3) S.InsertAt(At, TEXT(' '));
		}
		if (U == TEXT("deg")) return S + TEXT("°");
		return U.IsEmpty() ? S : S + TEXT(" ") + U;
	}

	FString Texte()
	{
		FString Lisible, Ini;
		int32 Nombre = 0;
		for (int32 p = 0; p < NumPages; ++p)
		{
			FString Mots, Cles;
			for (int32 i = 0; i < Lignes().Num(); ++i)
			{
				const FLigne& L = Lignes()[i];
				if (L.Page != p || !EstChange(i)) continue;
				++Nombre;
				Mots += FString::Printf(TEXT("  %s > %s : %s (au départ : %s)\r\n"), L.Section, L.Nom, *Affiche(i, Lire(i)), *Affiche(i, L.Depart));
				Cles += L.bEntier ? FString::Printf(TEXT("%s=%d\r\n"), L.Id, FMath::RoundToInt32(Lire(i))) : FString::Printf(TEXT("%s=%f\r\n"), L.Id, Lire(i));
			}
			if (Mots.IsEmpty()) continue;
			Lisible += FString::Printf(TEXT("%s\r\n%s\r\n"), *Page(p)->Titre(), *Mots);
			Ini += FString::Printf(TEXT("[%s]\r\n%s\r\n"), *Page(p)->GetClass()->GetPathName(), *Cles);
		}
		FString Tout = FString::Printf(TEXT("WHY AM I HERE : MES RÉGLAGES DES BOSS\r\n%s, %d réglage(s) changé(s)\r\n\r\n%s"), *FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M")), Nombre, *Lisible);
		if (!Ini.IsEmpty()) Tout += TEXT("POUR CLAUDE (à recopier dans Config/DefaultGame.ini de la version suivante)\r\n\r\n") + Ini;
		return Tout;
	}

	void Garder()
	{
		if (AGarder.Num() == 0) return;
#if WITH_EDITOR
		for (int32 p = 0; p < NumPages; ++p)
		{
			TArray<FName> Noms;
			for (int32 i : AGarder) if (Lignes()[i].Page == p) Noms.Add(FName(Lignes()[i].Id));
			if (Noms.Num() > 0) Page(p)->Garder(Noms);
		}
#else
		if (GConfig && Livrees.Num() == Lignes().Num())
		{
			for (int32 i : AGarder)
			{
				const FString Cle = FString::Printf(TEXT("%d.%s"), Lignes()[i].Page, Lignes()[i].Id);
				// la valeur, puis celle de cette version : si une mise à jour la change, c'est la nouvelle qui compte
				if (FMath::IsNearlyEqual(Lire(i), Livrees[i], 0.0001f)) GConfig->RemoveKey(Section, *Cle, GGameUserSettingsIni);
				else GConfig->SetString(Section, *Cle, *FString::Printf(TEXT("%f %f"), Lire(i), Livrees[i]), GGameUserSettingsIni);
			}
			GConfig->Flush(false, GGameUserSettingsIni);
		}
		FFileHelper::SaveStringToFile(Texte(), *(FPaths::ProjectSavedDir() / TEXT("MesReglages/mes-reglages-boss.txt")), FFileHelper::EEncodingOptions::ForceUTF8);
#endif
		AGarder.Reset();
	}

	void Charger()
	{
#if !WITH_EDITOR
		if (Livrees.Num() > 0 || !GConfig) return;
		Livrees = Toutes();
		for (int32 i = 0; i < Lignes().Num(); ++i)
		{
			FString Mots;
			TArray<FString> Deux;
			if (!GConfig->GetString(Section, *FString::Printf(TEXT("%d.%s"), Lignes()[i].Page, Lignes()[i].Id), Mots, GGameUserSettingsIni)) continue;
			if (Mots.ParseIntoArrayWS(Deux) != 2 || !FMath::IsNearlyEqual(FCString::Atof(*Deux[1]), Livrees[i], 0.001f)) continue;
			Poser(i, FCString::Atof(*Deux[0]));
		}
#endif
	}

	TArray<float> Toutes()
	{
		TArray<float> R;
		R.Reserve(Lignes().Num());
		for (int32 i = 0; i < Lignes().Num(); ++i) R.Add(Lire(i));
		return R;
	}

	static void Prendre(const TArray<float>& Valeurs)
	{
		for (int32 i = 0; i < Valeurs.Num(); ++i) Poser(i, Valeurs[i]);
		for (int32 p = 0; p < NumPages; ++p) Page(p)->Appliquer();
	}

	void Recevoir(const TArray<float>& Valeurs)
	{
		if (Valeurs.Num() != Lignes().Num()) return; // pas la même version du jeu
		if (AMoi.Num() == 0) AMoi = Toutes();
		Prendre(Valeurs);
	}

	void Rendre()
	{
		if (AMoi.Num() == 0) return;
		Prendre(AMoi);
		AMoi.Reset();
	}
}
