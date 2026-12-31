#include "ArcForge.h"
#include "Arcanes.h"
#include "ArcAbilities.h"
#include "ArcGameMode.h"
#include "ArcGameState.h"
#include "ArcHero.h"
#include "ArcMapCore.h"
#include "ArcModel.h"
#include "ArcPateCore.h"
#include "ArcRelics.h"
#include "ArcSave.h"
#include "ArcTypes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include <algorithm>

static TAutoConsoleVariable<int32> CVarArcForgeCouleurs(TEXT("arc.ForgeCouleurs"), 1,
	TEXT("Armes fabriquées : 1 = compense la conversion sRGB faite en construisant le maillage, 0 = non. À changer si leurs couleurs sont trop pâles ou trop sombres, puis refaire l'arme."));

static_assert(int32(ArcTable::NumClay) == int32(ArcPate::Colors), "les mêmes couleurs que le sac");

namespace
{
	const TCHAR* ForgePrefix = TEXT("forge_");

	FString ForgeText(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	std::string ForgeClass(const AArcHero& H)
	{
		const FArcClassDef* C = H.GetClassDef();
		return C ? std::string(TCHAR_TO_UTF8(*C->Id.ToString().ToLower())) : std::string();
	}
	EArcElement ForgeElement(int32 Color)
	{
		return Color == ArcTable::Orange ? EArcElement::Fire : Color == ArcTable::Bleue ? EArcElement::Water : Color == ArcTable::Jaune ? EArcElement::Lightning : EArcElement::None;
	}

	/** Un fichier abîmé ou d'une autre version ne doit rien casser. */
	bool ForgeClean(ArcTable::FWeapon& W)
	{
		using namespace ArcTable;
		if (W.Form < 0 || W.Form >= NumForms || W.Ps.empty() || W.Ps.size() > MostPieces || (W.Ps[0].K != Manche && W.Ps[0].K != Paume)) return false;
		for (size_t i = 0; i < W.Ps.size(); ++i)
		{
			FPiece& P = W.Ps[i];
			if (i > 0 && P.K == Trait) { if (!Rebuild(P)) return false; }
			else if (i > 0 && (P.K < Boudin || P.K > Croissant)) return false;
			if (!FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y) || !FMath::IsFinite(P.R)) return false;
			P.T = FMath::Min<uint8>(P.T, 2);
			P.Thin = FMath::IsFinite(P.Thin) ? FMath::Clamp(P.Thin, ThinMost, 1.0) : 1.0;
			P.C = FMath::Min<uint8>(P.C, NumClay - 1);
			P.X = FMath::Clamp(P.X, -12.0, 12.0);
			P.Y = FMath::Clamp(P.Y, -12.0, 20.0);
		}
		return true;
	}
}

UArcForge::UArcForge()
{
	PrimaryComponentTick.bCanEverTick = false;
}

AArcHero* UArcForge::Hero() const
{
	return Cast<AArcHero>(GetOwner());
}

// ------------------------------------------------------------------------------------------------
// Ce qu'il a
// ------------------------------------------------------------------------------------------------

UArcForge::FItem UArcForge::Get(int32 Index) const
{
	FItem I;
	if (!Made.IsValidIndex(Index)) return I;
	const ArcTable::FWeapon& W = Made[Index];
	I.Form = FName(ANSI_TO_TCHAR(ArcTable::FormId(W.Form)));
	I.Name = ForgeText(ArcTable::NiceName(W.Form, W.Ps));
	I.Level = ArcTable::Level(W.Ps);
	return I;
}

int32 UArcForge::Find(FName Form) const
{
	return Made.IndexOfByPredicate([Form](const ArcTable::FWeapon& W) { return FName(ANSI_TO_TCHAR(ArcTable::FormId(W.Form))) == Form; });
}

void UArcForge::Changed()
{
	++Serial; // le héros refait son kit et son corps à la prochaine image
	if (AArcGameMode* GM = GetWorld() ? GetWorld()->GetAuthGameMode<AArcGameMode>() : nullptr) GM->KeepWest();
}

void UArcForge::Equip(int32 Index)
{
	const int32 New = Made.IsValidIndex(Index) ? Index : INDEX_NONE;
	if (New == Held) return;
	Held = New;
	Changed();
}

void UArcForge::Remove(int32 Index)
{
	if (!Made.IsValidIndex(Index)) return;
	Made.RemoveAt(Index);
	if (Held == Index) Held = Made.Num() > 0 ? FMath::Min(Index, Made.Num() - 1) : INDEX_NONE; // il prend la suivante : jamais les mains vides par surprise
	else if (Held > Index) --Held;
	Changed();
}

int32 UArcForge::Put(int32 Index, const ArcTable::FWeapon& W)
{
	if (!Made.IsValidIndex(Index))
	{
		if (Made.Num() >= Most) return INDEX_NONE;
		Index = Made.Add(W);
	}
	else Made[Index] = W;
	Held = Index;
	Changed();
	OnMade.Broadcast(Get(Index).Form);
	return Index;
}

void UArcForge::Refill(const std::vector<ArcTable::FTable::FKept>& All, int32 Hand)
{
	const bool bSame = Hand == Held && int32(All.size()) == Made.Num() && std::none_of(All.begin(), All.end(), [](const ArcTable::FTable::FKept& K) { return K.bNew; });
	if (bSame) return;
	const auto Reals = [this]
	{
		TArray<FName> Out;
		for (int32 i = 0; i < Made.Num(); ++i) if (ArcTable::IsReal(Made[i].Ps)) Out.Add(Get(i).Form);
		return Out;
	};
	const TArray<FName> Had = Reals();
	Made.Reset();
	for (const ArcTable::FTable::FKept& K : All) if (Made.Num() < Most) Made.Add(K.W);
	Held = Made.IsValidIndex(Hand) ? Hand : INDEX_NONE;
	const TArray<FName> Still = Reals();
	for (const FName& Form : Had) if (!Still.Contains(Form)) Picked.Remove(Form); // tirée hors du tapis : elle retourne à sa place
	Changed();
	for (const ArcTable::FTable::FKept& K : All) if (K.bNew) OnMade.Broadcast(FName(ANSI_TO_TCHAR(ArcTable::FormId(K.W.Form))));
}

bool UArcForge::PickUp(FName Form)
{
	ArcTable::FWeapon W;
	W.Form = ArcTable::FindForm(std::string(TCHAR_TO_UTF8(*Form.ToString().ToLower())));
	W.Ps = ArcTable::Real(W.Form);
	if (W.Ps.empty() || Made.Num() >= Most) return false;
	Picked.AddUnique(Form); // avant Put, qui sauvegarde
	return Put(INDEX_NONE, W) != INDEX_NONE;
}

bool UArcForge::PutExample(FName Form)
{
	ArcTable::FWeapon W;
	W.Form = ArcTable::FindForm(std::string(TCHAR_TO_UTF8(*Form.ToString().ToLower())));
	if (W.Form == ArcTable::Rien) return false;
	uint32_t Seed = 7;
	W.Ps = W.Form < ArcTable::Truc ? ArcTable::Pulled(ArcTable::PullOf(W.Form), ArcTable::Orange) : ArcTable::Example(W.Form, Seed);
	return ForgeClean(W) && Put(Made.Num() < Most ? INDEX_NONE : Made.Num() - 1, W) != INDEX_NONE;
}

FArcForged UArcForge::Pack(const ArcTable::FWeapon& W)
{
	FArcForged F;
	F.Form = FName(ANSI_TO_TCHAR(ArcTable::FormId(W.Form)));
	F.bFound = ArcTable::IsReal(W.Ps);
	const bool bShaped = !W.Ps.empty() && W.Ps[0].Shape;
	if (bShaped)
	{
		F.Color = W.Ps.size() > 1 ? W.Ps[1].C : 0;
		if (ArcTable::IsMolded(W.Ps)) F.Mold = FName(ANSI_TO_TCHAR(ArcTable::MoldId(W.Ps[0].Mold)));
		else for (const double V : W.Ps[0].Pull) F.Pull.Add(float(V));
	}
	if (!F.bFound && !bShaped) for (const ArcTable::FPiece& P : W.Ps)
	{
		FArcForgedPiece& S = F.Pieces.AddDefaulted_GetRef();
		S.Kind = P.K; S.Size = P.T; S.Color = P.C;
		S.X = float(P.X); S.Y = float(P.Y); S.R = float(P.R);
		S.bFull = P.bFull; S.Thin = float(P.Thin);
		for (const std::array<double, 2>& V : P.Pts) S.Points.Add(FVector2f(float(V[0]), float(V[1])));
	}
	return F;
}

bool UArcForge::Unpack(const FArcForged& F, ArcTable::FWeapon& W)
{
	W = ArcTable::FWeapon();
	W.Form = ArcTable::FindForm(std::string(TCHAR_TO_UTF8(*F.Form.ToString().ToLower())));
	for (const FArcForgedPiece& S : F.Pieces)
	{
		ArcTable::FPiece P;
		P.K = S.Kind; P.T = S.Size; P.C = S.Color;
		P.X = S.X; P.Y = S.Y; P.R = S.R;
		P.bFull = S.bFull; P.Thin = S.Thin;
		for (const FVector2f& V : S.Points) P.Pts.push_back({ double(V.X), double(V.Y) });
		W.Ps.push_back(P);
	}
	if (F.bFound) W.Ps = ArcTable::Real(W.Form);
	// étirées et moulées : refaites d'après quelques nombres, déjà sûrs
	const int32 Color = FMath::Min<int32>(F.Color, ArcTable::NumClay - 1), Mold = F.Mold.IsNone() ? 0 : ArcTable::FindMold(std::string(TCHAR_TO_UTF8(*F.Mold.ToString().ToLower())));
	if (Mold != ArcTable::NoMold) { W.Form = ArcTable::MoldForm(Mold); W.Ps = ArcTable::Molded(Mold, Color); }
	else if (F.Pull.Num() == 7)
	{
		std::array<double, 7> V{};
		for (int32 k = 0; k < 7; ++k) V[size_t(k)] = F.Pull[k];
		const ArcTable::FPull P = ArcTable::PullFrom(V);
		W.Form = ArcTable::PullForm(P);
		if (W.Form == ArcTable::Rien) return false;
		W.Ps = ArcTable::Pulled(P, Color);
	}
	const bool bShaped = !W.Ps.empty() && W.Ps[0].Shape;
	if (!bShaped && !ForgeClean(W)) return false;
	if (!F.bFound && !bShaped) W.Ps[0] = W.Ps[0].K == ArcTable::Paume ? ArcTable::Hand() : ArcTable::Handle(W.Ps[0].T);
	return true;
}

void UArcForge::StoreTo(FArcSavedRun& Run) const
{
	Run.Forged.Reset();
	for (const ArcTable::FWeapon& W : Made) Run.Forged.Add(Pack(W));
	Run.ForgedInHand = Held;
	Run.FoundArms = Picked;
}

void UArcForge::RestoreFrom(const FArcSavedRun& Run)
{
	Made.Reset();
	Held = INDEX_NONE;
	Picked = Run.FoundArms;
	for (int32 i = 0; i < Run.Forged.Num() && Made.Num() < Most; ++i)
	{
		ArcTable::FWeapon W;
		if (!Unpack(Run.Forged[i], W)) continue;
		if (i == Run.ForgedInHand) Held = Made.Num();
		Made.Add(W);
	}
	++Serial;
}

// ------------------------------------------------------------------------------------------------
// L'attaque de base
// ------------------------------------------------------------------------------------------------

int32 UArcForge::Wanted() const
{
	const UWorld* W = GetWorld();
	if (!Made.IsValidIndex(Held) || !W || W->GetNetMode() != NM_Standalone) return 0;
	const AArcGameState* G = W->GetGameState<AArcGameState>();
	const AArcGameMode* GM = W->GetAuthGameMode<AArcGameMode>();
	return G && GM && G->Floor >= ArcMap::TrainFloor && GM->IsSolo() ? Serial : 0; // la tour garde les armes d'aujourd'hui
}

void UArcForge::ApplyTo(FArcKit& Kit)
{
	Applied = Wanted();
	const AArcHero* H = Hero();
	const FArcClassDef* C = H ? H->GetClassDef() : nullptr;
	if (Applied == 0 || !C || Kit.Abilities.Num() == 0) return;

	const ArcTable::FWeapon& W = Made[Held];
	const ArcTable::FStats S = ArcTable::Stats(W.Ps, W.Form, ForgeClass(*H));
	const FArcAbility Was = Kit.Abilities[0];
	// ce que les objets, les reliques et les cartes ont changé à l'attaque de la classe vaut autant pour l'arme
	float Harder = 1.f, Faster = 1.f;
	if (C->Abilities.Num() > 0 && Was.IsValid())
	{
		const FArcAbility& Base = C->Abilities[0];
		if (Base.Damage > 0.f && Was.Damage > 0.f) Harder = FMath::Clamp(Was.Damage / FMath::Max(0.01f, Was.Boost) / Base.Damage, 0.5f, 4.f);
		if (Base.Cooldown > 0.f && Was.Cooldown > 0.f) Faster = FMath::Clamp(Was.Cooldown / Base.Cooldown, 0.4f, 2.f);
	}

	FArcAbility A;
	A.Id = FName(*(FString(ForgePrefix) + ANSI_TO_TCHAR(ArcTable::FormId(W.Form))));
	A.Name = ForgeText(ArcTable::NiceName(W.Form, W.Ps));
	A.Desc = ForgeText(ArcTable::Says(W.Form, W.Ps));
	A.Damage = float(S.Damage) * Harder;
	A.Cooldown = FMath::Max(0.22f, float(S.Period) * Faster);
	A.Windup = 0.27f * A.Cooldown;
	A.Push = float(S.Push);
	A.Stun = float(S.Stun);
	A.Element = ForgeElement(S.Color);
	if (A.Element == EArcElement::None) A.Element = Was.Element;
	A.Color = A.Element != EArcElement::None ? Arc::ElementColor(A.Element) : FLinearColor(0.95f, 0.85f, 0.65f);
	A.IgniteEvery = S.bLiked ? Was.IgniteEvery : 0;

	const auto Shoot = [&A, &S](float Speed, float Size, bool bArrow)
	{
		A.Form = EArcForm::Projectile;
		A.Speed = Speed;
		A.Size = Size;
		A.Life = float(S.Range) / Speed;
		A.bArrow = bArrow;
		A.bPierce = S.bPierce;
	};
	switch (W.Form)
	{
	case ArcTable::Arc: Shoot(4200.f, 14.f, true); break;
	case ArcTable::Arbalete: Shoot(5200.f, 18.f, true); break;
	case ArcTable::Lancepierre: Shoot(3000.f, 18.f, false); break;
	case ArcTable::Baton: Shoot(2300.f, 20.f, false); A.Homing = 140.f; break;
	case ArcTable::Guitare: A.Form = EArcForm::Nova; A.Radius = float(S.Range); break; // tout autour de lui
	default:
		A.Form = EArcForm::Melee;
		A.Range = float(S.Range);
		A.AngleDeg = float(S.Angle);
		break;
	}
	// ce qu'une empreinte a de spécial, en plus de ses chiffres
	switch (ArcTable::IsMolded(W.Ps) ? int32(W.Ps[0].Mold) : 0)
	{
	case ArcTable::Cactus: A.Bleed = 4.f; break;
	case ArcTable::Roue: Shoot(1700.f, 34.f, false); A.bPierce = true; A.Perk.bReturn = true; break;
	default: break;
	}
	A.bHeavy = W.Form == ArcTable::Marteau || W.Form == ArcTable::Pioche || W.Form == ArcTable::Bouclier;
	// une touche de sa classe, quand c'est une arme de sa classe
	if (S.bLiked && C->Id == TEXT("clerc")) A.SelfHeal = W.Form == ArcTable::Marteau ? 5.f : W.Form == ArcTable::Poings ? 2.f : 0.f;
	if (S.bLiked && C->Id == TEXT("necromancien")) A.Leech = 0.1f;
	if (S.bLiked && C->Id == TEXT("musicien") && W.Form == ArcTable::Guitare) { A.bHasSelfStatus = true; A.SelfStatus = EArcStatus::Haste; A.SelfStatusDur = 3.f; }
	A.SetBoost(Was.Boost); // les cartes de dégâts déjà prises
	Kit.Abilities[0] = A;
}

void UArcForge::Struck(const AActor& Victim)
{
	AArcHero* H = Hero();
	if (!H || Applied == 0 || !Made.IsValidIndex(Held) || !ArcTable::IsMolded(Made[Held].Ps) || Made[Held].Ps[0].Mold != ArcTable::Fer || ++Lucky % 5 != 0) return;
	H->GetRelics()->AddGold(1);
	if (AArcGameState* G = GetWorld()->GetGameState<AArcGameState>()) G->MulticastText(Victim.GetActorLocation() + FVector(0.f, 0.f, 130.f), TEXT("+1 $"), FLinearColor(1.f, 0.82f, 0.3f), false);
}

bool UArcForge::IsForged(FName Ability)
{
	return Ability.ToString().StartsWith(ForgePrefix);
}

FName UArcForge::IconOf(FName Ability)
{
	const FString Id = Ability.ToString();
	if (!Id.StartsWith(ForgePrefix)) return FName(*(TEXT("T_Sort_") + Id));
	static const TCHAR* const Icons[ArcTable::NumForms] = {
		TEXT("taille"), TEXT("marteau"), TEXT("harpon"), TEXT("tourbillon"), TEXT("tir"), TEXT("represailles"), TEXT("explosive"), TEXT("boule_feu"), TEXT("accord"), TEXT("trait"), TEXT("bond"), TEXT("masse"), TEXT("hasard") };
	const int32 F = ArcTable::FindForm(std::string(TCHAR_TO_UTF8(*Id.RightChop(6).ToLower())));
	return FName(*(FString(TEXT("T_Sort_")) + (F >= 0 && F < ArcTable::NumForms ? Icons[F] : TEXT("hasard"))));
}

// ------------------------------------------------------------------------------------------------
// Le modèle
// ------------------------------------------------------------------------------------------------

UStaticMesh* UArcForge::BuildMesh(UObject* Outer, const ArcTable::FMesh& M, bool bMirror)
{
	const int32 Count = int32(M.Pos.size());
	if (Count < 4 || M.Tri.size() < 12) return nullptr;
	FMeshDescription D;
	FStaticMeshAttributes At(D);
	At.Register();
	TVertexAttributesRef<FVector3f> Pos = At.GetVertexPositions();
	TVertexInstanceAttributesRef<FVector3f> Nor = At.GetVertexInstanceNormals();
	TVertexInstanceAttributesRef<FVector3f> Tan = At.GetVertexInstanceTangents();
	TVertexInstanceAttributesRef<float> Sign = At.GetVertexInstanceBinormalSigns();
	TVertexInstanceAttributesRef<FVector4f> Col = At.GetVertexInstanceColors();
	TVertexInstanceAttributesRef<FVector2f> Uv = At.GetVertexInstanceUVs();
	Uv.SetNumChannels(1);
	const FPolygonGroupID Group = D.CreatePolygonGroup();
	At.GetPolygonGroupMaterialSlotNames()[Group] = TEXT("Argile");
	const int32 NumTri = int32(M.Tri.size() / 3);
	D.ReserveNewVertices(Count);
	D.ReserveNewVertexInstances(Count);
	D.ReserveNewTriangles(NumTri);
	D.ReserveNewEdges(NumTri * 3 / 2);

	// Le calcul est à main droite (x à droite, y en haut, z vers l'avant) ; Unreal est à main gauche. Échanger y et z suffit : l'ordre des sommets reste bon.
	const float Side = bMirror ? -1.f : 1.f, Cm = float(ArcTable::UnitCm);
	// La matière lit les octets tels quels, mais construire le maillage les passe en sRGB : on fait l'inverse d'avance.
	const bool bUndo = CVarArcForgeCouleurs.GetValueOnGameThread() != 0;
	const auto Shade = [bUndo](float V)
	{
		V = FMath::Clamp(V, 0.f, 1.f);
		if (!bUndo) return V;
		return V <= 0.04045f ? V / 12.92f : FMath::Pow((V + 0.055f) / 1.055f, 2.4f);
	};
	TArray<FVertexInstanceID> Ids;
	Ids.Reserve(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		const std::array<float, 3>& P = M.Pos[size_t(i)];
		const std::array<float, 3>& N = M.Nor[size_t(i)];
		const std::array<float, 3>& C = M.Col[size_t(i)];
		const FVertexID V = D.CreateVertex();
		Pos[V] = FVector3f(P[0] * Side, P[2], P[1]) * Cm;
		const FVertexInstanceID I = D.CreateVertexInstance(V);
		const FVector3f Up = FVector3f(N[0] * Side, N[2], N[1]).GetSafeNormal(UE_SMALL_NUMBER, FVector3f::UpVector);
		Nor[I] = Up;
		Tan[I] = FVector3f::CrossProduct(FMath::Abs(Up.Z) > 0.9f ? FVector3f::ForwardVector : FVector3f::UpVector, Up).GetSafeNormal();
		Sign[I] = 1.f;
		Col[I] = FVector4f(Shade(C[0]), Shade(C[1]), Shade(C[2]), 0.f); // alpha nul : ni empreinte ni lueur
		Uv.Set(I, 0, FVector2f::ZeroVector);
		Ids.Add(I);
	}
	for (int32 t = 0; t < NumTri; ++t)
	{
		const uint32 A = M.Tri[size_t(t) * 3], B = M.Tri[size_t(t) * 3 + 1], C = M.Tri[size_t(t) * 3 + 2];
		if (A == B || B == C || A == C || A >= uint32(Count) || B >= uint32(Count) || C >= uint32(Count)) continue;
		const TArray<FVertexInstanceID, TInlineAllocator<3>> Corners = { Ids[A], Ids[bMirror ? C : B], Ids[bMirror ? B : C] };
		D.CreateTriangle(Group, Corners);
	}

	UStaticMesh* Mesh = NewObject<UStaticMesh>(Outer, NAME_None, RF_Transient);
	Mesh->NeverStream = true;
	FStaticMaterial Slot(UArcModel::Clay(), TEXT("Argile"));
#if WITH_EDITORONLY_DATA
	Slot.ImportedMaterialSlotName = TEXT("Argile"); // n'existe pas dans le jeu empaquete
#endif
	Mesh->GetStaticMaterials().Add(Slot);
	UStaticMesh::FBuildMeshDescriptionsParams Params;
	Params.bFastBuild = true;
	Params.bBuildSimpleCollision = false;
	Params.bMarkPackageDirty = false;
	Params.bCommitMeshDescription = false;
	if (!Mesh->BuildFromMeshDescriptions({ &D }, Params))
	{
		UE_LOG(LogArcanes, Warning, TEXT("Forge : le maillage n'a pas pu etre construit"));
		return nullptr;
	}
	return Mesh;
}

TArray<UStaticMeshComponent*> UArcForge::Dress(UArcModel& Model, UMaterialInstanceDynamic*& OutMID)
{
	TArray<UStaticMeshComponent*> Out;
	OutMID = nullptr;
	AArcHero* H = Hero();
	if (!H || Applied == 0 || !Made.IsValidIndex(Held)) return Out;
	const ArcTable::FWeapon& W = Made[Held];
	const bool bFists = W.Form == ArcTable::Poings;
	if (SkinOf != Serial || !Skin)
	{
		const ArcTable::FMesh Mesh = ArcTable::Finish(W, 0.085);
		Skin = BuildMesh(this, Mesh);
		SkinLeft = bFists ? BuildMesh(this, Mesh, true) : nullptr;
		SkinScale = float(ArcTable::Fit(Mesh, W.Form));
		SkinOf = Serial;
	}
	if (!Skin) return Out; // il garde l'arme de sa classe plutôt que rien

	// l'arme de sa classe disparaît ; le bouclier du guerrier et le chapeau du musicien restent
	const FArcClassDef* C = H->GetClassDef();
	if (UStaticMeshComponent* Old = Model.Piece(TEXT("arme"))) Old->SetVisibility(false, true);
	if (C && C->Id == TEXT("necromancien")) if (UStaticMeshComponent* Half = Model.Piece(TEXT("bouclier"))) Half->SetVisibility(false, true); // l'autre moitié du livre

	OutMID = UMaterialInstanceDynamic::Create(UArcModel::Clay(), H);
	if (OutMID) OutMID->SetScalarParameterValue(TEXT("Perso"), 1.f);

	// Ce qui frappe ou tire vers l'avant se tourne d'un quart de tour, du côté où est la pâte.
	float Turn = 0.f;
	if (W.Form == ArcTable::Marteau || W.Form == ArcTable::Pioche || W.Form == ArcTable::Arc)
	{
		double Lean = 0;
		const ArcTable::FPieces Ps = ArcTable::Grip(W.Ps, W.Form);
		for (size_t i = 1; i < Ps.size(); ++i) Lean += Ps[i].X * (0.5 + ArcTable::Balls(Ps[i]));
		Turn = Lean < -0.05 && !ArcTable::IsReal(W.Ps) ? -90.f : 90.f;
	}
	// Les gros poings, eux, se couchent vers l'avant, un peu écartés : debout, ils cachaient son visage. Sa droite est du côté de -X.
	const auto Add = [&](const TCHAR* Arm, UStaticMesh* Mesh, float Side)
	{
		UStaticMeshComponent* Under = Mesh ? Model.Piece(Arm) : nullptr;
		if (!Under) return;
		UStaticMeshComponent* P = NewObject<UStaticMeshComponent>(H);
		P->SetStaticMesh(Mesh);
		P->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		P->SetGenerateOverlapEvents(false);
		P->SetCanEverAffectNavigation(false);
		P->SetReceivesDecals(false);
		P->SetupAttachment(Under);
		P->SetRelativeRotation(bFists ? FRotator(0.f, 22.f * Side, 82.f) : FRotator(0.f, Turn, 0.f));
		P->SetRelativeScale3D(FVector(SkinScale));
		P->SetMaterial(0, OutMID);
		P->RegisterComponent();
		Out.Add(P);
	};
	Add(TEXT("bras_d"), Skin, 1.f); // l'articulation du bras est au milieu de la main
	if (bFists) Add(TEXT("bras_g"), SkinLeft, -1.f);
	return Out;
}
