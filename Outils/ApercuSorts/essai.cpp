// Essaie toutes les améliorations sans Unreal, avec la vraie table du jeu (ArcAbilities.cpp, ArcUpgrades.cpp).
//   1. vérifie la table : textes assez courts, préalables, incompatibilités, cartes proposées niveau après niveau ;
//   2. joue des manches simplifiées (vue de dessus, sans murs) avec et sans chaque amélioration ;
//   3. « climb » : hill climb sur les réglages, garde la version la plus proche de la force voulue.
// Compilation et usage : LISEZMOI.md. La simulation compare des versions entre elles ; ce n'est pas le jeu.
#include "ArcUpgrades.h"
#include "ArcLisible.h"
#include <atomic>
#include <map>
#include <random>
#include <set>
#include <thread>

static int Fails = 0;
static void Check(bool Ok, const std::string& What) { if (!Ok) { ++Fails; std::printf("ECHEC  %s\n", What.c_str()); } }
static int Letters(const FString& S) { int N = 0; for (unsigned char C : S.S) if ((C & 0xC0) != 0x80) ++N; return N; }

// ------------------------------------------------------------------ combat simplifié
struct P2 { float X = 0, Y = 0; P2 operator+(P2 O) const { return { X + O.X, Y + O.Y }; } P2 operator-(P2 O) const { return { X - O.X, Y - O.Y }; } P2 operator*(float K) const { return { X * K, Y * K }; }
	float Len() const { return std::sqrt(X * X + Y * Y); } P2 Unit() const { float L = Len(); return L > 1e-3f ? P2{ X / L, Y / L } : P2{ 1, 0 }; } };
static P2 Turned(P2 D, float Deg) { float A = Deg * PI / 180, C = std::cos(A), S = std::sin(A); return { D.X * C - D.Y * S, D.X * S + D.Y * C }; }
static float Dot(P2 A, P2 B) { return A.X * B.X + A.Y * B.Y; }

struct FFoe
{
	P2 At; float Hp, Speed, Dmg, Cd, Range; bool bHeavy = false, bRanged = false; float Full = 0;
	float Next = 0, Stun = 0, Frozen = 0, Chill = 0, Burn = 0, Bleed = 0, Wet = 0, Oiled = 0, Poison = 0, Mark = 0, Sleep = 0, Blow = 1, Blast = 0, BlastR = 0;
	bool Alive() const { return Hp > 0; }
};
struct FShot { FArcAbility A; P2 At, Dir; float Life, Deg = 0, Turn = 0, Pulse = 0; int Bounces, Aimed = -1; std::set<int> Hit; bool bBack = false, bIgnite = false, bDone = false; };
struct FGround { EArcZoneKind Kind; FArcPerk Perk; P2 At; float R, Left, Dps, Dmg, Heal, Pulse = 0, Strike = 0; EArcElement El; std::vector<int> Held; size_t Want = 0; bool bHeld = false; };
struct FLater { float At; std::function<void()> Do; };
/** Serviteur du nécromancien (ArcMinion) : les coups de son espèce, dans notre camp. */
struct FServant { P2 At; float Hp, Speed, Dmg, Cd, Range, Left, Next = 0; bool Titan = false; float Area = 0; };
struct FResult { double Time = 0, Hurt = 0; };

struct FFight
{
	std::mt19937 Rng; FArcKit Kit; float Scale;
	std::vector<FServant> Servants; std::vector<FFoe> Dead; float Life = 0, Gone = 0, Fly = 0, FlyPulse = 0; FArcAbility FlyA; int Raised = 0; // Life : vie du nécromancien, 0 pour les autres ; Gone : ce qui lui en manque (un joueur évite deux coups sur trois, ce que « Hurt » ne voit pas)
	std::vector<FFoe> Foes; std::vector<FShot> Shots; std::vector<FGround> Ground; std::vector<FLater> Later;
	P2 Me; float T = 0, Hurt = 0, Frenzy = 0, Shield = 0, Res = 120, Busy = 0, Ready[5] = {}, Extra[5] = {}; int Miss[5] = {}, Oil = 0, Depth = 0;
	const FArcAbility* Cur = nullptr;
	float Drunk = 0; FArcAbility Wine; // AArcHero::Drink
	FArcAbility Stance; float StanceLeft = 0, Stored = 0; // ArcPerks::StartStance
	struct FAnge { FArcAbility A; float Left, Next; }; std::vector<FAnge> Anges; // AArcAnge

	float R(float A, float B) { return std::uniform_real_distribution<float>(A, B)(Rng); }
	void Heal(float X) { Hurt = std::max(0.f, Hurt - X); Gone = std::max(0.f, Gone - X); }

	void Element(FFoe& F, EArcElement E)
	{
		switch (E)
		{
		case EArcElement::Fire:
			if (F.Wet > 0) { F.Wet = 0; return; }
			if (F.Oiled > 0) { F.Oiled = 0; F.Burn = 8; OilBlast(F.At); return; }
			F.Burn = std::max(F.Burn, 4.f); break;
		case EArcElement::Cold: if (F.Burn > 0) { F.Burn = 0; return; } if (F.Wet > 0 || F.Chill > 0) { F.Chill = 0; F.Frozen = 2.5f; } else F.Chill = 4; break;
		case EArcElement::Lightning: if (F.Wet > 0) F.Stun = std::max(F.Stun, 1.2f); break;
		case EArcElement::Water: F.Burn = 0; F.Wet = 8; break;
		case EArcElement::Oil: F.Oiled = 10; if (F.Burn > 0) { F.Oiled = 0; OilBlast(F.At); } break;
		case EArcElement::Poison: F.Poison = 5; break;
		default: break;
		}
	}
	void OilBlast(P2 At) { if (Depth > 3) return; ++Depth; for (int i : Near(At, 400)) { Raw(i, 30, EArcElement::Fire); } for (auto& G : Ground) if (G.Kind == EArcZoneKind::Oil && (G.At - At).Len() < G.R + 420) { G.Kind = EArcZoneKind::Fire; G.El = EArcElement::Fire; G.Dps = 16; G.Left = 7; } --Depth; }
	std::vector<int> Near(P2 At, float Rad) { std::vector<int> O; for (int i = 0; i < int(Foes.size()); ++i) if (Foes[i].Alive() && (Foes[i].At - At).Len() <= Rad + 18) O.push_back(i); std::sort(O.begin(), O.end(), [&](int A, int B) { return (Foes[A].At - At).Len() < (Foes[B].At - At).Len(); }); return O; }

	void Raw(int I, float D, EArcElement E, bool bHeavy = false, float Stun = 0, float Bleed = 0, float Mark = 0)
	{
		FFoe& F = Foes[I]; if (!F.Alive()) return;
		float M = Kit.DamageMul * (Frenzy > 0 ? 1.35f : 1) * (Drunk > 0 ? ArcData::DrunkPower(Wine.Perk.Drunk) : 1);
		if (F.Mark > 0) M *= 1.3f;
		if (bHeavy && F.Frozen > 0) { M *= 1.8f; F.Frozen = 0; }
		if (E == EArcElement::Lightning && F.Wet > 0) M *= 1.5f;
		if (F.Sleep > 0 && D > 0) { M *= F.Blow; F.Sleep = 0; if (F.Blast > 0) { const P2 At = F.At; const float B = F.Blast, BR = F.BlastR; Later.push_back({ T, [this, At, B, BR] { for (int j : Near(At, BR)) Raw(j, B, EArcElement::None); } }); } } // AArcCharacterBase::FallAsleep
		if (Cur && Cur->Perk.Execute > 0 && F.Hp <= F.Full * Cur->Perk.ExecuteAt) M *= Cur->Perk.Execute;
		F.Hp -= D * M;
		if (Cur && Cur->Leech > 0) Heal(D * M * Cur->Leech);
		if (Frenzy > 0) Heal(D * M * 0.2f);
		Element(F, E);
		if (Stun > 0) F.Stun = std::max(F.Stun, Stun);
		if (Bleed > 0) F.Bleed = std::max(F.Bleed, Bleed);
		if (Mark > 0) F.Mark = std::max(F.Mark, Mark);
		if (E == EArcElement::Lightning && F.Wet > 0 && Depth < 1) { ++Depth; for (int j : Near(F.At, 480)) if (j != I && Foes[j].Wet > 0) Raw(j, D * 0.6f, E); --Depth; }
		if (F.Hp <= 0) Killed(I);
	}
	void Killed(int I)
	{
		if (Life > 0 && Dead.size() < 16) Dead.push_back(Foes[I]);
		if (Drunk > 0) Drunk = std::max(Drunk, std::min(Drunk + Wine.Perk.DrunkKill, ArcJeu::DrunkTime));
		if (Cur && Cur->Perk.bKillReady) { const int K = SlotOf(Cur->Id); if (K > 0) Ready[K] = T; }
		if (Cur && Cur->Perk.KillLife > 0) Heal(Cur->Perk.KillLife * Life);
		if (Frenzy > 0) for (auto& A : Kit.Abilities) if (A.Perk.FrenzyKill > 0) Frenzy = std::min(8.f, Frenzy + A.Perk.FrenzyKill);
		if (!Cur || Cur->Perk.KillBlast <= 0 || Depth >= 2) return;
		const FArcAbility* C = Cur; ++Depth;
		for (int j : Near(Foes[I].At, C->Perk.KillBlastRadius)) Raw(j, C->Perk.KillBlast * Scale, C->Element);
		--Depth; Heal(C->Perk.KillHeal);
	}
	void Push(int I, P2 From, float V) { Foes[I].At = Foes[I].At + (Foes[I].At - From).Unit() * (V * 0.4f * (Foes[I].bHeavy ? 0.7f : 1)); }
	void Pull(int I, P2 To, float Part) { P2 D = To - Foes[I].At; float L = D.Len(); if (L > 90) Foes[I].At = Foes[I].At + D.Unit() * std::min(L * Part, L - 80); }
	void Nova(const FArcAbility& A, P2 At) { const FArcAbility* Old = Cur; Cur = &A; for (int i : Near(At, A.Radius)) { Raw(i, A.Damage * Scale, A.Element, A.bHeavy, A.Stun, A.Bleed); if (A.Sleep > 0 && Foes[i].Alive()) { FFoe& F = Foes[i]; F.Sleep = A.Sleep; F.Blow = A.SleepBlow; F.Blast = A.Perk.EndBlast * Scale; F.BlastR = A.Perk.EndBlastRadius; } if (A.Push > 0) Push(i, At, A.Push); if (A.Perk.Pull > 0) Pull(i, At, A.Perk.Pull); } if (A.Heal > 0 && A.bHealPct) Heal(A.Heal * 1.8f); Cur = Old; }
	void Explode(P2 At, float Rad, float D, EArcElement E, float Stun = 0) { for (int i : Near(At, Rad)) Raw(i, D * Scale, E, false, Stun); if (E == EArcElement::Fire) { bool B = false; for (auto& G : Ground) if (G.Kind == EArcZoneKind::Oil && (G.At - At).Len() < G.R + Rad) B = true; if (B) OilBlast(At); } }
	void Put(EArcZoneKind K, P2 At, float Rad, float Dur, float Dps, EArcElement E) { FGround G; G.Kind = K; G.At = At; G.R = Rad; G.Left = Dur; G.Dps = Dps; G.Dmg = 0; G.Heal = 0; G.El = E; Ground.push_back(G); }
	void Leave(const FArcAbility& A, P2 At) { if (A.bLeaveZone) Put(A.LeaveKind, At, A.LeaveRadius, A.LeaveDuration, A.LeaveDps, A.LeaveKind == EArcZoneKind::Fire ? EArcElement::Fire : EArcElement::None); }
	void Launch(const FArcAbility& A, P2 At, P2 Dir, const std::set<int>& Skip = {}, bool bIgnite = false) { FShot S; S.A = A; S.At = At; S.Dir = Dir; S.Life = A.Life; S.Bounces = A.Bounces; S.Hit = Skip; S.bIgnite = bIgnite; S.Deg = std::atan2(Dir.Y, Dir.X) * 180 / PI; Shots.push_back(S); }
	void SplitAt(const FArcAbility& A, P2 At, const std::set<int>& Skip)
	{
		FArcAbility S = A; S.Perk = FArcPerk(); S.Damage = 0.55f * std::max(A.Damage, A.ExplodeDamage); S.Speed = 1500; S.Life = 0.6f; S.ExplodeRadius = 0; S.bLeaveZone = false; S.bPierce = false; S.Bounces = 0; S.Stun = 0; S.Size = 12;
		std::vector<int> N; for (int i : Near(At, 900)) if (!Skip.count(i)) N.push_back(i);
		for (int i = 0; i < A.Perk.Split; ++i) Launch(S, At, i < int(N.size()) ? (Foes[N[i]].At - At).Unit() : Turned({ 1, 0 }, R(0, 360)), Skip);
	}
	void End(FShot& S)
	{
		if (S.bDone) return; S.bDone = true; const FArcAbility A = S.A; Leave(A, S.At);
		if (A.Perk.bImplode)
		{
			for (int i : Near(S.At, A.ExplodeRadius * 1.6f)) Pull(i, S.At, A.Perk.Pull);
			P2 At = S.At; Later.push_back({ T + 0.45f, [this, A, At] { Cur = &A; Explode(At, A.ExplodeRadius, A.ExplodeDamage, A.Element, A.Stun); if (A.Perk.Split) SplitAt(A, At, {}); Cur = nullptr; } });
			return;
		}
		if (A.ExplodeRadius > 0) Explode(S.At, A.ExplodeRadius, A.ExplodeDamage, A.Element, A.Stun);
		if (S.bIgnite) Explode(S.At, 200, 1, EArcElement::Fire);
		if (A.Perk.Split) SplitAt(A, S.At, S.Hit);
	}
	bool Back(FShot& S) { if (!S.A.Perk.bReturn || S.bBack) return false; S.bBack = true; S.Hit.clear(); S.Life = 2.5f; return true; }
	int SlotOf(const FName& Id) { for (int i = 0; i < 5; ++i) if (Kit.Abilities[i].Id == Id) return i; return 0; }

	void Bolt(const FArcAbility& A, int First, float Dmg, std::set<int>& Hit)
	{
		int C = First; for (int b = 0; b <= A.Bounces && C >= 0; ++b) { Hit.insert(C); P2 At = Foes[C].At; Raw(C, Dmg, A.Element, false, A.Stun); Dmg *= 0.88f; C = -1; for (int i : Near(At, 950)) if (!Hit.count(i)) { C = i; break; } }
	}
	void Cone(const FArcAbility& A, P2 Dir, float Reach, float Mul, bool bPull)
	{
		float Cos = std::cos(A.AngleDeg * 0.5f * PI / 180);
		for (int i : Near(Me, Reach)) { if (A.AngleDeg < 359 && Dot((Foes[i].At - Me).Unit(), Dir) < Cos && (Foes[i].At - Me).Len() > 60) continue; Raw(i, A.Damage * Scale * Mul, A.Element, A.bHeavy, A.Stun, A.Bleed, A.Mark); if (bPull) Pull(i, Me, 0.65f); else if (A.Push > 0) Push(i, Me, A.Push); }
	}
	void Zone(const FArcAbility& A, P2 At) { FGround G; G.Kind = A.ZoneKind; G.Perk = A.Perk; G.At = At; G.R = A.Radius; G.Left = A.ZoneDuration; G.Dps = 0; G.Dmg = A.Damage * Scale; G.Heal = A.Heal + A.LifeGain * Life; G.El = A.Element; G.bHeld = A.ZoneKind != EArcZoneKind::Sanctuary && A.ZoneKind != EArcZoneKind::Fiesta && A.ZoneKind != EArcZoneKind::StormCloud && A.ZoneKind != EArcZoneKind::ArrowRain; if (G.bHeld) Catch(G); Ground.push_back(G); }
	/** Un sort posé s'accroche aux ennemis au lieu de couvrir le sol (AArcZone::Catch). */
	void Catch(FGround& G)
	{
		P2 Last = G.At; std::vector<int> Stay; for (int i : G.Held) if (Foes[i].Alive()) Stay.push_back(i); else Last = Foes[i].At; G.Held = Stay;
		auto Take = [&](P2 At, float Rad, size_t N) { for (int i : Near(At, Rad)) if (G.Held.size() < N && !std::count(G.Held.begin(), G.Held.end(), i)) G.Held.push_back(i); };
		if (G.Perk.bFollow || G.Want == 0) Take(G.At, G.R, 8);
		G.Want = std::max({ G.Want, G.Held.size(), size_t(1) });
		if (!G.Perk.bFollow) Take(Last, G.Perk.bSeek ? 1600.f : 700.f, G.Want);
	}

	bool Wants(const FArcAbility& A)
	{
		if (A.LifeCost > 0 && Gone > Life * (0.65f - A.LifeCost)) return false; // il garde de quoi survivre
		const int N = int(Servants.size());
		switch (A.Form)
		{
		case EArcForm::Raise: return N <= 8 - std::min(2, A.Count);
		case EArcForm::Sacrifice: return A.Perk.bDevour ? N >= 2 && Gone > Life * 0.45f : N >= 3;
		case EArcForm::Fly: return Near(Me, 420).size() >= 3;
		default: return true;
		}
	}
	void Raise(const FArcAbility& A)
	{
		while (int(Servants.size()) + A.Count > 8) Servants.erase(Servants.begin());
		for (int i = 0; i < A.Count; ++i)
		{
			const bool bBow = A.Servant == EArcServant::Archers || Raised % 2 == 1; ++Raised;
			FServant S = bBow ? FServant{ {}, 50, 380, 12, 2.2f, 1000, 0 } : FServant{ {}, 60, 470, 10, 1.1f, 170, 0 };
			S.At = Me + Turned({ 210, 0 }, 120.f * i); S.Left = A.ServantLife;
			if (i == 0 && A.Perk.bHeroes) { S = FServant{ S.At, 255, 380, 25, 1.6f, 220, S.Left }; }
			else if (A.Servant != EArcServant::Archers && !Dead.empty())
			{
				const FFoe D = Dead.back(); Dead.pop_back(); const float K = D.Dmg > 30 ? 0.6f : 1; // un ogre se relève diminué
				S = FServant{ D.At, D.Bleed * 0 + (D.Dmg > 30 ? 360.f : D.bHeavy ? 170.f : D.bRanged ? 50.f : 60.f) * K, D.Speed * 1.15f, D.Dmg * K, D.Cd, D.Range, S.Left };
			}
			S.Dmg *= Scale; S.Next = 0.6f; Servants.push_back(S);
		}
	}
	void TickServants(float Dt)
	{
		if (Fly > 0) { Fly -= Dt; FlyPulse -= Dt; if (FlyPulse <= 0) { FlyPulse = 0.3f; Cur = &FlyA; for (int i : Near(Me, FlyA.Radius)) if (FlyA.Damage > 0) Raw(i, FlyA.Damage * Scale, FlyA.Element); Cur = nullptr; if (FlyA.bLeaveZone) Put(FlyA.LeaveKind, Me, FlyA.LeaveRadius, FlyA.LeaveDuration, 0, FlyA.Element); }
			if (Fly <= 0 && FlyA.Perk.EndBlast > 0) { FArcAbility B = FlyA; B.Damage = B.Perk.EndBlast; B.Radius = B.Perk.EndBlastRadius; B.Push = 900; B.bHeavy = true; Nova(B, Me); } }
		for (FServant& S : Servants)
		{
			S.Left -= Dt; S.Next -= Dt; auto N = Near(S.At, 1500); if (N.empty()) continue;
			P2 D = Foes[N[0]].At - S.At; if (D.Len() > S.Range * 0.85f) S.At = S.At + D.Unit() * (S.Speed * Dt); else if (S.Next <= 0) { S.Next = S.Cd + 0.3f; if (S.Range < 900 || R(0, 1) < 0.75f) { if (S.Area > 0) for (int i : Near(Foes[N[0]].At, S.Area)) Raw(i, S.Dmg, EArcElement::None); else Raw(N[0], S.Dmg, EArcElement::None); } }
		}
		Servants.erase(std::remove_if(Servants.begin(), Servants.end(), [](const FServant& S) { return S.Left <= 0 || S.Hp <= 0; }), Servants.end());
	}

	void Charge(const FArcAbility& A, int Slot) { if (A.Perk.Charges > 1) { if (Extra[Slot] <= 0 || T - Extra[Slot] > A.Cooldown) { Extra[Slot] = T; Ready[Slot] = T + 0.25f; } else Extra[Slot] = 0; } }
	void Cast(int Slot, int Target)
	{
		FArcAbility A = Kit.Abilities[Slot]; if (Drunk > 0) { A.Heal *= ArcJeu::DrunkHeal; A.SelfHeal *= ArcJeu::DrunkHeal; } Cur = &A; const P2 At = Foes[Target].At, Dir = (At - Me).Unit(), From = Me;
		switch (A.Form)
		{
		case EArcForm::Melee: Cone(A, Dir, A.Range + 80, 1, false); Heal(A.SelfHeal); if (Slot == 0 && StanceLeft > 0 && Stance.Perk.bBless) { FArcAbility B = Stance; B.Heal = 0; Nova(B, Me + Dir * (A.Range * 0.6f)); Heal(Stance.Heal); Cur = &A; } for (int i = 1; i < A.Hits; ++i) Later.push_back({ T + 0.22f * i, [this, A, Dir] { Cur = &A; Cone(A, Dir, A.Range, 1, false); Cur = nullptr; } }); break;
		case EArcForm::Stance: if (A.Perk.Drunk > 0) { Drunk = ArcJeu::DrunkTime; Wine = A; if (A.Damage > 0) Cone(A, Dir, A.Range, 1, false); break; } Stance = A; StanceLeft = A.SelfStatusDur; Stored = 0; if (A.SelfStatus == EArcStatus::Shielded) Shield = std::max(Shield, A.SelfStatusDur); break;
		case EArcForm::Spirit: Anges.clear(); for (int i = 0; i < std::max(1, A.Count); ++i) Anges.push_back({ A, A.ZoneDuration, 0.5f + A.Perk.SpiritEvery * i / std::max(1, A.Count) }); break;
		case EArcForm::Leap: Me = Me + Dir * std::min(A.Range, (At - Me).Len()); Later.push_back({ T + 0.5f, [this, A] { Nova(A, Me); Leave(A, Me); } }); Charge(A, Slot); break;
		case EArcForm::Hook:
		{
			std::vector<int> Got{ Target }; for (int i : Near(Me, A.Range)) if (int(Got.size()) < std::max(1, A.Count) && i != Target && Dot((Foes[i].At - Me).Unit(), Dir) > 0.3f) Got.push_back(i);
			if (A.Perk.bZip) { const float L = std::max(0.f, (At - Me).Len() - 150); for (int i = 0; i < int(Foes.size()); ++i) { if (!Foes[i].Alive() || i == Target) continue; P2 D = Foes[i].At - Me; float S = std::clamp(Dot(D, Dir), 0.f, L); if ((D - Dir * S).Len() < 200) { Raw(i, A.Damage * Scale, A.Element, true, A.Stun, A.Bleed, A.Mark); Push(i, Me, 500); } } Me = Me + Dir * L; }
			for (int i : Got) { Raw(i, A.Damage * Scale, A.Element, true, A.Stun, A.Bleed, A.Mark); if (!A.Perk.bZip && Foes[i].Alive()) Pull(i, Me, 1); }
			break;
		}
		case EArcForm::Drain: Raw(Target, A.Damage * Scale, A.Element); break;
		case EArcForm::Raise: Raise(A); break;
		case EArcForm::Fly: Fly = A.ZoneDuration; FlyPulse = 0; FlyA = A; break;
		case EArcForm::Sacrifice:
		{
			std::vector<FServant> Stay; for (const FServant& S : std::vector<FServant>(Servants))
			{
				if (S.Titan) { Stay.push_back(S); continue; }
				if (A.Perk.bDevour) { Heal(A.LifeGain * Life); continue; }
				for (int i : Near(S.At, A.Radius)) Raw(i, A.Damage * Scale, A.Element, true);
				if (A.Perk.Split) SplitAt(A, S.At, {});
				if (R(0, 1) < A.Perk.RiseAgain) Stay.push_back(S);
			}
			Servants = Stay; break;
		}
		case EArcForm::Devour:
		{
			int Weak = -1; for (int i : Near(Me, A.Range)) if (Foes[i].Hp < 0.3f * 1.7f * (Foes[i].Dmg > 30 ? 360 : Foes[i].bHeavy ? 170 : Foes[i].bRanged ? 50 : 60)) { Weak = i; break; }
			if (Weak >= 0) { Heal(Life * 0.25f); Raw(Weak, 1e5f, EArcElement::None); } else Raw(Target, A.Damage * Scale, EArcElement::None, true);
			if (A.Titan != EArcTitan::Aucun) { FServant S{ Me + Dir * 420, 700, 300, 34 * 1.5f * Scale, 2.6f, 300, A.ServantLife }; S.Titan = true; S.Area = 300; Servants.push_back(S); }
			break;
		}
		case EArcForm::Cone: Cone(A, Dir, A.Range, 1, false); Leave(A, Me + Dir * (A.Range * 0.55f)); Heal(A.Heal); if (A.Perk.Backwash > 0) Later.push_back({ T + 0.6f, [this, A, Dir] { Cone(A, Dir, A.Range * 1.4f, A.Perk.Backwash, true); } }); break;
		case EArcForm::Projectile:
		{
			bool bIgn = A.IgniteEvery > 0 && ++Oil % A.IgniteEvery == 0;
			for (int i = 0; i < std::max(1, A.Count); ++i) Launch(A, Me, Turned(Dir, (i - (A.Count - 1) * 0.5f) * A.SpreadDeg + R(-1.5f, 1.5f)), {}, bIgn);
			if (A.Id.S == "bulles")
			{
				// une bulle par ennemi, celui qu'on vise d'abord
				std::vector<int> Who{ Target }; for (int i : Near(Me, A.Speed * A.Life * 0.8f)) if (i != Target && Dot((Foes[i].At - Me).Unit(), Dir) > 0.3f) Who.push_back(i);
				for (int i = 0; i < A.Count && i < int(Who.size()); ++i) Shots[Shots.size() - A.Count + i].Aimed = Who[i];
			}
			else if (!A.Perk.bOrbit) Shots[Shots.size() - 1 - A.Count / 2].Aimed = Target;
			if (A.Perk.bOrbit) for (int i = 0; i < A.Count; ++i) Shots[Shots.size() - 1 - i].Deg = 360.f * i / A.Count;
			break;
		}
		case EArcForm::Nova: if (A.Crescendo > 0) { for (int i = 0; i < A.Hits; ++i) Later.push_back({ T + A.BeatTime() * i, [this, B = A.Beat(i)] { Nova(B, Me); if (B.bLeaveZone) Leave(B, Me); } }); break; } Nova(A, Me); for (int i = 1; i < A.Hits; ++i) Later.push_back({ T + 0.35f * i, [this, A] { Nova(A, Me); } }); break;
		case EArcForm::Dash:
		{
			int N = 0; for (int i = 0; i < int(Foes.size()); ++i) { if (!Foes[i].Alive()) continue; P2 D = Foes[i].At - Me; float S = std::clamp(Dot(D, Dir), 0.f, A.Range); if ((D - Dir * S).Len() > A.Radius) continue; ++N; Raw(i, A.Damage * Scale, A.Element, true, A.Stun); Push(i, Me, A.Push > 0 ? A.Push : 500); }
			Heal(A.Heal); Charge(A, Slot);
			Me = Me + Dir * A.Range;
			if (A.Perk.bTrail) for (float S = 140; S < A.Range; S += 260) Put(EArcZoneKind::Fire, From + Dir * S, 170, 4, 14, EArcElement::Fire);
			if (A.Perk.EndBlast > 0) { FArcAbility B = A; B.Damage = A.Perk.EndBlast; B.Radius = A.Perk.EndBlastRadius; B.Stun = 0; B.Push = 1000; B.bHeavy = true; Nova(B, Me); }
			if (A.Perk.RechargeHits > 0 && N >= A.Perk.RechargeHits) Ready[Slot] = T;
			break;
		}
		case EArcForm::Chain:
		{
			std::set<int> Hit; Bolt(A, Target, A.Damage * Scale, Hit);
			if (A.Perk.Fork > 0) { int S = -1; for (int i : Near(Me, A.Range)) if (!Hit.count(i)) { S = i; break; } if (S < 0 && Foes[Target].Alive()) S = Target; if (S >= 0) Bolt(A, S, A.Damage * Scale * A.Perk.Fork, Hit); }
			break;
		}
		case EArcForm::Zone: Zone(A, A.Perk.bFollow ? Me : At); if (A.bLeaveZone) Leave(A, At); break;
		case EArcForm::Heal: Heal(A.Heal); if (A.Damage > 0) { FArcAbility L = A; L.Radius = std::min(A.Radius, 650.f); Nova(L, Me); } break;
		case EArcForm::Blink:
		{
			Explode(Me, A.Radius, A.Damage, A.Element, A.Stun); Leave(A, Me);
			P2 To = Me + Dir * std::min(A.Range, (At - Me).Len() + 500);
			if (A.Perk.bTrail) for (int i = 0; i < int(Foes.size()); ++i) { P2 D = Foes[i].At - Me; float S = std::clamp(Dot(D, Dir), 0.f, (To - Me).Len()); if ((D - Dir * S).Len() < 205) Raw(i, A.Damage * Scale, A.Element, false, A.Stun); }
			Me = To; Explode(Me, A.Radius, A.Damage, A.Element, A.Stun); Leave(A, Me);
			Charge(A, Slot);
			break;
		}
		default: break;
		}
		if (A.bHasSelfStatus && A.SelfStatus == EArcStatus::Frenzy) Frenzy = std::max(Frenzy, A.SelfStatusDur);
		Shield = std::max(Shield, A.Perk.Shield);
		if (A.Perk.Echo > 0 && (R(0, 1) < A.Perk.Echo || ++Miss[Slot] >= int(std::ceil(1.6f / A.Perk.Echo))))
		{
			Miss[Slot] = 0; P2 Avoid = A.Form == EArcForm::Nova ? Me : At; std::vector<int> Far, Any;
			for (int i : Near(Me, 6000)) { Any.push_back(i); if ((Foes[i].At - Avoid).Len() > 600) Far.push_back(i); }
			auto& L = Far.empty() ? Any : Far;
			if (!L.empty())
			{
				int C = L[size_t(R(0, float(L.size()) - 0.01f))]; FArcAbility E = A; E.Perk = FArcPerk(); E.Perk.bSeek = A.Perk.bSeek; E.Perk.Pull = A.Perk.Pull;
				Later.push_back({ T + 0.35f, [this, E, C] { Cur = &E; P2 X = Foes[C].At; if (E.Form == EArcForm::Nova) { for (int h = 0; h < E.Hits; ++h) Nova(E, X); } else if (E.Form == EArcForm::Zone) Zone(E, X); else { auto N = Near(X, 500); for (int i = 0; i < E.Count && !N.empty(); ++i) { int F = N[i % N.size()]; Raw(F, E.Damage * Scale, E.Element, E.bHeavy, E.Stun); } } Cur = nullptr; } });
			}
		}
		Cur = nullptr;
	}

	void TickShots(float Dt)
	{
		for (size_t s = 0; s < Shots.size(); ++s)
		{
			if (Shots[s].bDone) continue;
			FShot S = Shots[s]; const FArcAbility A = S.A; Cur = &A; S.Life -= Dt; float Rad = 35 + std::max(ArcLisible::MinHitRadius, A.Size * 0.8f);
			if (A.Perk.bOrbit) { S.Deg += 230 * Dt; S.Turn += 230 * Dt; if (S.Turn > 360) { S.Turn -= 360; S.Hit.clear(); } S.At = Me + Turned({ 1, 0 }, S.Deg) * 330; }
			else if (S.bBack) { P2 D = Me - S.At; if (D.Len() < 130) { S.bDone = true; int K = SlotOf(A.Id); if (Ready[K] > T) Ready[K] = T + (Ready[K] - T) * 0.5f; } else S.At = S.At + D.Unit() * (A.Speed * Dt); }
			else
			{
				if (S.Aimed >= 0 && S.Hit.empty() && Foes[S.Aimed].Alive()) // visée assistée : le tir se courbe un peu vers l'ennemi visé
				{
					const P2 To = (Foes[S.Aimed].At - S.At).Unit(); const float Side = S.Dir.X * To.Y - S.Dir.Y * To.X, Off = std::atan2(Side, Dot(S.Dir, To)) * 180 / PI, Most = 5 * Dt;
					S.Dir = Turned(S.Dir, std::clamp(Off, -Most, Most));
				}
				if (A.Homing > 0) for (int i : Near(S.At, 1200)) if (!S.Hit.count(i)) { const P2 To = (Foes[i].At - S.At).Unit(); const float Off = std::atan2(S.Dir.X * To.Y - S.Dir.Y * To.X, Dot(S.Dir, To)) * 180 / PI, Most = A.Homing * Dt; S.Dir = Turned(S.Dir, std::clamp(Off, -Most, Most)); break; }
				S.At = S.At + S.Dir * (A.Speed * Dt);
			}
			if (A.Perk.PulseRadius > 0 && (S.Pulse -= Dt) <= 0) { S.Pulse = 0.4f; for (int i : Near(S.At, A.Perk.PulseRadius)) Raw(i, A.Perk.PulseDamage * Scale, A.Element); }
			if (!S.bDone) for (int i : Near(S.At, Rad))
			{
				if (S.Hit.count(i)) continue; S.Hit.insert(i);
				Raw(i, A.Damage * Scale, A.ExplodeRadius > 0 ? EArcElement::None : A.Element, A.bHeavy, A.ExplodeRadius > 0 ? 0 : A.Stun, A.Bleed, A.Mark);
				if (A.ExplodeRadius > 0) { End(S); break; }
				if (A.Perk.StrikeDamage > 0) Explode(Foes[i].At, 230, A.Perk.StrikeDamage, A.Element);
				if (S.bBack || A.Perk.bOrbit) continue;
				if (S.Bounces > 0) { int N = -1; for (int j : Near(Foes[i].At, 1400)) if (!S.Hit.count(j)) { N = j; break; } if (N >= 0) { --S.Bounces; S.Dir = (Foes[N].At - S.At).Unit(); break; } }
				if (!A.bPierce) { if (!Back(S)) End(S); break; }
			}
			if (!S.bDone && S.Life <= 0) { if (A.Perk.bOrbit || S.bBack || !Back(S)) End(S); }
			Shots[s] = S; Cur = nullptr;
		}
		Shots.erase(std::remove_if(Shots.begin(), Shots.end(), [](const FShot& S) { return S.bDone; }), Shots.end());
	}
	void TickGround(float Dt)
	{
		for (size_t g = 0; g < Ground.size(); ++g)
		{
			FGround G = Ground[g]; G.Left -= Dt; G.Pulse += Dt; G.Strike += Dt;
			if (G.Perk.bFollow) G.At = Me; else if (G.Perk.bSeek || G.Kind == EArcZoneKind::StormCloud) { auto N = Near(G.At, 1600); if (!N.empty()) { P2 D = Foes[N[0]].At - G.At; G.At = G.At + D.Unit() * std::min(D.Len(), (G.Perk.bSeek ? 260 : 100) * Dt); } }
			if (G.Pulse >= 0.5f)
			{
				G.Pulse = 0; if (G.bHeld) Catch(G); auto In = G.bHeld ? G.Held : Near(G.At, G.R); bool bIn = (Me - G.At).Len() < G.R;
				for (int i : In) switch (G.Kind)
				{
				case EArcZoneKind::Oil: Element(Foes[i], EArcElement::Oil); break;
				case EArcZoneKind::Fire: Raw(i, G.Dps * 0.5f, EArcElement::Fire); break;
				case EArcZoneKind::Puddle: case EArcZoneKind::StormCloud: Element(Foes[i], EArcElement::Water); break;
				case EArcZoneKind::Toxic: Foes[i].Poison = 2; break;
				case EArcZoneKind::Blood: Raw(i, G.Dmg * 0.5f, G.El); break;
				case EArcZoneKind::ArrowRain: Raw(i, G.Dmg * 0.5f, G.El); break;
				case EArcZoneKind::Sanctuary: Raw(i, G.Dmg * 0.5f, EArcElement::None); break;
				default: break;
				}
				if (G.Kind == EArcZoneKind::Blood) Heal(G.Heal * 0.5f * std::min<int>(6, int(In.size())));
				if (G.Kind == EArcZoneKind::Sanctuary && bIn) { Heal(G.Heal * 0.5f); if (G.Perk.bBastion) Shield = std::max(Shield, 0.8f); }
			}
			if (G.Kind == EArcZoneKind::StormCloud && G.Strike >= 0.9f) { G.Strike = 0; auto In = G.bHeld ? G.Held : Near(G.At, G.R); In.erase(std::remove_if(In.begin(), In.end(), [&](int i) { return !Foes[i].Alive(); }), In.end()); if (!In.empty()) { P2 At = Foes[In[size_t(R(0, float(In.size()) - 0.01f))]].At; for (int i : Near(At, 130)) Raw(i, G.Dmg, EArcElement::Lightning); for (auto& W : Ground) if (W.Kind == EArcZoneKind::Puddle && (W.At - At).Len() < W.R + 170) for (int i : Near(W.At, W.R)) Raw(i, G.Dmg * 0.6f, EArcElement::None); } }
			if (G.Left <= 0 && G.Perk.EndBlast > 0) for (int i : Near(G.bHeld && !G.Held.empty() ? Foes[G.Held[0]].At : G.At, G.Perk.EndBlastRadius)) Raw(i, G.Perk.EndBlast * Scale, EArcElement::None, false, G.Perk.EndBlastStun);
			Ground[g].Held = G.Held; Ground[g].Want = G.Want; Ground[g].At = G.At; Ground[g].Left = G.Left; Ground[g].Pulse = G.Pulse; Ground[g].Strike = G.Strike;
		}
		Ground.erase(std::remove_if(Ground.begin(), Ground.end(), [](const FGround& G) { return G.Left <= 0; }), Ground.end());
	}

	/** Fin des représailles, et ce que font les anges. */
	void TickAllies(float Dt)
	{
		if (StanceLeft > 0 && (StanceLeft -= Dt) <= 0 && Stance.Perk.Riposte > 0) { if (Stance.Perk.bRiposteHeal) Heal(Stored); else { FArcAbility B = Stance; B.Damage += Stored * B.Perk.Riposte / Scale; Nova(B, Me); } }
		for (FAnge& G : Anges)
		{
			G.Left -= Dt; if ((G.Next -= Dt) > 0) continue; G.Next = G.A.Perk.SpiritEvery;
			if (G.A.Heal > 0 && Hurt > 60) { Heal(G.A.Heal); continue; } // un héros sous 80 % de vie
			auto N = Near(Me, G.A.Range); if (N.empty()) { G.Next = 0.2f; continue; } Cur = &G.A; Raw(N[0], G.A.Damage * Scale, G.A.Element); Cur = nullptr;
		}
		Anges.erase(std::remove_if(Anges.begin(), Anges.end(), [](const FAnge& G) { return G.Left <= 0; }), Anges.end());
	}

	FResult Play(const FArcClassDef& C, float Regen, bool bMelee, int NumFoes, float HpMul)
	{
		for (int i = 0; i < NumFoes; ++i)
		{
			FFoe F; float D = R(1100, 2000), W = R(0, 1); F.At = Turned({ D, 0 }, R(0, 360));
			if (W < 0.5f) { F.Hp = 60; F.Speed = 470; F.Dmg = 10; F.Cd = 1.1f; F.Range = 170; }
			else if (W < 0.75f) { F.Hp = 50; F.Speed = 380; F.Dmg = 12; F.Cd = 2.2f; F.Range = 1100; F.bRanged = true; }
			else if (W < 0.95f) { F.Hp = 170; F.Speed = 340; F.Dmg = 18; F.Cd = 1.6f; F.Range = 220; F.bHeavy = true; }
			else { F.Hp = 360; F.Speed = 330; F.Dmg = 34; F.Cd = 2.6f; F.Range = 300; F.bHeavy = true; }
			F.Hp *= HpMul; F.Full = F.Hp; F.Next = R(0, 1); Foes.push_back(F);
		}
		if (C.Id.S == "necromancien") Life = C.Health * 1.3f;
		const float Dt = 1 / 30.f;
		for (; T < 180; T += Dt)
		{
			bool bAny = false; for (auto& F : Foes) bAny |= F.Alive(); if (!bAny) break;
			for (size_t i = 0; i < Later.size(); ++i) if (Later[i].At <= T) { auto Do = Later[i].Do; Later.erase(Later.begin() + i); --i; Do(); }
			Drunk -= Dt; Frenzy -= Dt; Shield -= Dt; Busy -= Dt; Res = std::min(120.f, Res + Regen * Dt);
			auto By = Near(Me, 1e6f); if (By.empty()) break; int Close = By[0]; P2 D = Foes[Close].At - Me; float L = D.Len();
			// le héros de mêlée va au contact, les autres gardent leurs distances en tournant
			if (bMelee ? L > 200 : L > 900) Me = Me + D.Unit() * ((Busy > 0 ? 0.4f : 1) * 580 * Dt); else if (!bMelee && L < 500) Me = Me + Turned(D.Unit() * -1, 50) * ((Busy > 0 ? 0.4f : 1) * 580 * Dt);
			if (Busy <= 0) for (int k : { 1, 2, 3, 0 })
			{
				const FArcAbility& A = Kit.Abilities[k]; if (!A.IsValid() || Ready[k] > T || (Life > 0 ? !Wants(A) : Res < A.Cost)) continue;
				float Reach = A.Form == EArcForm::Nova || (A.Form == EArcForm::Stance && !A.Perk.bBless && A.Perk.Drunk <= 0) ? A.Radius * 0.8f : A.Form == EArcForm::Stance ? Kit.Abilities[0].Range : A.Form == EArcForm::Projectile ? (A.Perk.bOrbit ? 420 : std::min(1400.f, A.Speed * A.Life)) : A.Form == EArcForm::Blink ? 350 : A.Form == EArcForm::Raise || A.Form == EArcForm::Sacrifice ? 1100 : A.Form == EArcForm::Fly ? 500 : A.Form == EArcForm::Heal ? (A.Damage > 0 ? 500 : 1e6f) : std::min(1400.f, A.Range);
				if (A.Perk.bFollow) Reach = A.Radius; if (L > Reach) continue; if (A.Form == EArcForm::Heal && A.Damage <= 0 && Hurt < 40) continue;
				if (Life > 0) { Hurt += A.LifeCost * Life; Gone += A.LifeCost * Life; } else Res -= A.Cost;
				Ready[k] = T + A.Cooldown; Busy = A.GetWindup() + 0.08f; int Target = Close;
				// les sorts visent là où il y a du monde
				if (k > 0 && A.Form != EArcForm::Nova && A.Form != EArcForm::Heal && Reach < 1e5f) { size_t Best = 0; for (int i : Near(Me, Reach)) { size_t N = Near(Foes[i].At, 350).size(); if (N > Best) { Best = N; Target = i; } } }
				Later.push_back({ T + A.GetWindup(), [this, k, Target] { int X = Target; if (!Foes[X].Alive()) { auto N = Near(Me, 1e6f); if (N.empty()) return; X = N[0]; } Cast(k, X); } }); break;
			}
			TickShots(Dt); TickGround(Dt); TickServants(Dt); TickAllies(Dt);
			for (int i = 0; i < int(Foes.size()); ++i)
			{
				FFoe& F = Foes[i]; if (!F.Alive()) continue; bool bCan = F.Stun <= 0 && F.Frozen <= 0 && F.Sleep <= 0;
				for (float* S : { &F.Stun, &F.Frozen, &F.Chill, &F.Burn, &F.Bleed, &F.Wet, &F.Oiled, &F.Poison, &F.Mark, &F.Sleep }) *S -= Dt;
				float Dot = (F.Burn > 0 ? 10 : 0) + (F.Bleed > 0 ? 6 : 0) + (F.Poison > 0 ? 6 : 0); F.Hp -= Dot * Dt; if (F.Hp <= 0) { Killed(i); continue; }
				if (!bCan) continue; P2 To = Me - F.At; F.Next -= Dt; FServant* Prey = nullptr; // un serviteur sur le chemin prend le coup (FPrey.Shy)
				for (FServant& S : Servants) if ((S.At - F.At).Len() + 180 < To.Len()) { To = S.At - F.At; Prey = &S; }
				if (To.Len() > F.Range * 0.85f) F.At = F.At + To.Unit() * (F.Speed * (F.Chill > 0 ? 0.6f : 1) * Dt);
				else if (F.Next <= 0) { F.Next = F.Cd; if (!F.bRanged || R(0, 1) < 0.45f) { if (Prey) Prey->Hp -= F.Dmg; else if ((Fly <= 0 || F.bRanged) && !(Drunk > 0 && R(0, 1) < Wine.Perk.DrunkDodge)) { const float D = F.Dmg * (Shield > 0 ? 0.5f : 1); Hurt += D; if (StanceLeft > 0) Stored += D * 0.5f; Gone = std::min(Gone + D * 0.33f, Life); } } }
			}
			// ils ne se marchent pas dessus
			for (size_t i = 0; i < Foes.size(); ++i) for (size_t j = i + 1; j < Foes.size(); ++j) if (Foes[i].Alive() && Foes[j].Alive()) { P2 X = Foes[i].At - Foes[j].At; float G = X.Len(); if (G < 75) { P2 U = X.Unit() * ((75 - G) * 0.3f); Foes[i].At = Foes[i].At + U; Foes[j].At = Foes[j].At - U; } }
		}
		return { T, Hurt };
	}
};

using FTweak = std::function<void(FArcKit&)>;
static FResult Average(const FArcClassDef& C, const TArray<FName>& Spells, const TArray<FName>& Ups, int Games, const FTweak& Tweak = nullptr, float Tough = 1.7f)
{
	FResult Sum;
	for (int g = 0; g < Games; ++g)
	{
		FFight F; F.Rng.seed(1000 + g); F.Kit = ArcData::BuildKit(C.Id, Spells, Ups, {}); if (Tweak) Tweak(F.Kit); F.Scale = 1.5f;
		FResult R = F.Play(C, C.Regen, C.Abilities[0].Form == EArcForm::Melee, 20, Tough); Sum.Time += R.Time / Games; Sum.Hurt += R.Hurt / Games;
	}
	return Sum;
}
static TArray<FName> SpellsFor(const FArcClassDef& C, FName Spell) { TArray<FName> S; S.Add(Spell); for (int i = 1; i < C.Abilities.Num() && S.Num() < 2; ++i) if (!(C.Abilities[i].Id == Spell)) S.Add(C.Abilities[i].Id); return S; }

static void Table()
{
	std::set<std::string> Ids;
	for (const FArcClassDef& C : ArcData::Classes()) for (const FArcUpgradeDef& U : C.Upgrades)
	{
		const std::string N = C.Id.S + "/" + U.Id.S;
		Check(Letters(U.Name) <= 22, N + " : nom trop long"); Check(Letters(U.Desc) <= 70, N + " : description de " + std::to_string(Letters(U.Desc)) + " lettres");
		Check(ArcData::FindSpell(C.Id, U.For) != nullptr, N + " : sort inconnu");
		if (!U.After.IsNone()) { auto* A = ArcData::FindUpgrade(C.Id, U.After); Check(A && A->For == U.For && A->After.IsNone(), N + " : préalable"); }
		if (!U.Without.IsNone()) { auto* A = ArcData::FindUpgrade(C.Id, U.Without); Check(A && A->Without == U.Id, N + " : incompatibilité à sens unique"); }
		if (!(U.For == "glas" || U.For == "tonnerre")) { Check(!U.bTrophy || U.bVariant, N + " : trophée"); Check(U.bTrophy || Ids.insert(U.Id.S).second, N + " : nom de code en double"); } // un trophée se gagne sur un boss, il n'est jamais sur une carte
		// l'ordre où on les prend ne change rien
		for (const FArcUpgradeDef& V : C.Upgrades) if (V.For == U.For && !(V.Id == U.Id))
		{
			TArray<FName> S{ U.For }, X{ U.Id, V.Id }, Y{ V.Id, U.Id }; FArcAbility A = ArcData::BuildKit(C.Id, S, X, {}).Abilities[1], B = ArcData::BuildKit(C.Id, S, Y, {}).Abilities[1];
			if (!(U.bVariant && V.bVariant)) Check(A.Damage == B.Damage && A.Count == B.Count && A.Element == B.Element && A.Bounces == B.Bounces && A.Hits == B.Hits && A.Radius == B.Radius, N + " : l'ordre compte avec " + V.Id.S);
		}
	}
	// des parties entières de cartes : trois cartes différentes, jamais deux variantes d'un sort, tout finit par sortir
	std::set<std::string> Seen, Begin; int Levels = 0, Bonus = 0, Same = 0, Variant = 0, Damage = 0;
	for (int g = 0; g < 4000; ++g)
	{
		const FArcClassDef& C = ArcData::Classes()[g % ArcData::Classes().Num()]; TArray<FName> Spells = ArcData::StartSpells(C.Id, false), Owned;
		Check(Spells.Num() == 2 && Spells[0] == C.Start[0] && !(Spells[1] == Spells[0]) && !ArcData::FindSpell(C.Id, Spells[1])->bCoop, "sorts de départ"); Begin.insert(C.Id.S + Spells[1].S);
		for (int L = 2; L < 22; ++L)
		{
			const bool bCoop = g / ArcData::Classes().Num() % 2 == 0; // une partie sur deux se joue seul : jamais de sort ni de carte qui demande un allié
			TArray<FName> New = ArcData::LearnableSpells(C.Id, bCoop); New.RemoveAll([&](const FName& I) { return Spells.Contains(I); });
			for (auto& I : New) Check(bCoop || !ArcData::FindSpell(C.Id, I)->bCoop, "proposé seul : " + I.S);
			if (L == 5) { Spells.Add(New[FMath::RandRange(0, New.Num() - 1)]); continue; }
			TArray<FName> O = ArcUpgrades::Roll(C, Spells, Owned, EArcElement::None, New, bCoop);
			for (auto& I : O) { const FArcOffer P = FArcOffer::Unpack(I); if (!bCoop && P.Type == EArcOffer::Spell) Check(!ArcData::FindSpell(C.Id, P.Id)->bCoop, "carte proposée seul : " + I.S); if (!bCoop && P.Type == EArcOffer::Upgrade) { auto* U = ArcData::FindUpgrade(C.Id, P.Id); Check(!U || !U->bCoop, "carte proposée seul : " + I.S); } }
			Check(O.Num() == 3 && !(O[0] == O[1]) && !(O[1] == O[2]) && !(O[0] == O[2]), "trois cartes différentes");
			// une carte qui change le jeu, puis des dégâts sur deux sorts différents (un bonus si rien d'autre à monter)
			const FArcKit K = ArcData::BuildKit(C.Id, Spells, Owned, {});
			for (int i = 0; i < 3; ++i)
			{
				auto* U = ArcData::FindUpgrade(C.Id, O[i]); Check((U && (U->bDamage || U->For.IsNone())) == (i > 0), "ordre des cartes : " + O[i].S);
				const FArcCard Card = ArcData::DescribeOffer(C.Id, K, O[i]); Check(!Card.Name.IsEmpty() && !Card.Icon.IsNone(), "carte vide : " + O[i].S);
				if (!U || !U->bDamage) continue;
				Check(Card.Type == EArcCardType::Damage && Card.Slot >= 0 && Card.Effects.Num() == 0, "carte de dégâts : " + O[i].S);
				// ce que la carte annonce est ce qu'on obtient
				TArray<FName> With = Owned; With.Add(O[i]); const FArcKit After = ArcData::BuildKit(C.Id, Spells, With, {}); const FArcAbility &X = K.Abilities[Card.Slot], &Y = After.Abilities[Card.Slot];
				Check(std::fabs(Y.Boost - X.Boost - ArcUpgrades::DamageStep) < 1e-4f && std::fabs(Y.Damage * X.Boost - X.Damage * Y.Boost) < 0.01f, "force : " + O[i].S);
				if (X.Form != EArcForm::Heal) Check(Card.Numbers.IsEmpty() || Card.Numbers == ArcData::Numbers(Y), "chiffres : " + O[i].S);
			}
			{ auto* U = ArcData::FindUpgrade(C.Id, O[0]); if (U && !U->bVariant) { TArray<FName> With = Owned; With.Add(O[0]); const FArcCard Card = ArcData::DescribeOffer(C.Id, K, O[0]); if (Card.Slot > 0 && !Card.Numbers.IsEmpty()) Check(Card.Numbers == ArcData::Numbers(ArcData::BuildKit(C.Id, Spells, With, {}).Abilities[Card.Slot]), "chiffres avec des cartes de dégâts : " + O[0].S); } }
			if (L < 12) for (auto& I : O) { ++Levels; auto* U = ArcData::FindUpgrade(C.Id, I); if (U) { if (U->bDamage) ++Damage; else if (U->For.IsNone()) ++Bonus; else if (U->bVariant) ++Variant; else ++Same; } }
			const FArcOffer P = FArcOffer::Unpack(O[FMath::RandRange(0, 2)]);
			if (P.Type == EArcOffer::Upgrade) { auto* U = ArcData::FindUpgrade(C.Id, P.Id); Check(U != nullptr, "amélioration inconnue " + P.Id.S); Owned.Add(P.Id); Seen.insert(P.Id.S); if (U && U->bVariant) { int N = 0; for (auto& I : Owned) { auto* V = ArcData::FindUpgrade(C.Id, I); if (V && V->bVariant && V->For == U->For) ++N; } Check(N == 1, "deux variantes du même sort : " + P.Id.S); } }
			else if (P.Type == EArcOffer::Spell) { for (auto& S : Spells) if (S == P.Replaces) S = P.Id; }
		}
	}
	int Openings = 0; for (auto& C : ArcData::Classes()) for (int i = 1; i < C.Abilities.Num(); ++i) if (auto& A = C.Abilities[i]; !A.bCoop && !A.bRare && !(A.Id == C.Start[0])) { ++Openings; Check(Begin.count(C.Id.S + A.Id.S), C.Id.S + " : jamais commencé avec " + A.Id.S); }
	for (auto& I : Ids) Check(Seen.count(I), I + " : jamais proposée");
	std::printf("table : %d améliorations et variantes ; cartes : %.0f %% améliorations, %.0f %% variantes, %.0f %% dégâts, %.0f %% bonus, le reste éléments et échanges\n", int(Ids.size()) + 2, 100.f * Same / Levels, 100.f * Variant / Levels, 100.f * Damage / Levels, 100.f * Bonus / Levels);
}

static void Compare(int Games, const char* Only = nullptr)
{
	for (const FArcClassDef& C : ArcData::Classes())
	{
		std::printf("\n%s                                    durée de la manche | dégâts subis\n", *C.Name);
		for (const FArcUpgradeDef& U : C.Upgrades)
		{
			if (U.bCoop || (Only && C.Id.S != Only)) continue; // rien à relever en solo
			TArray<FName> S = SpellsFor(C, U.For), Before, With; if (!U.After.IsNone()) Before.Add(U.After); With = Before; With.Add(U.Id);
			const FResult A = Average(C, S, Before, Games), B = Average(C, S, With, Games);
			std::printf("  %-10s %-18s %-14s %5.1f s %+5.0f %% | %5.0f %+5.0f %%\n", U.bVariant ? "variante" : "amélior.", *U.Id.ToString(), *U.For.ToString(), B.Time, 100 * (B.Time / A.Time - 1), B.Hurt, 100 * (B.Hurt / A.Hurt - 1));
		}
	}
}

/** Ce que vaut une amélioration : une manche plus courte, et moins de dégâts subis (qui comptent pour un tiers). */
static float Power(const FResult& Before, const FResult& With) { return float(100 * (1 - With.Time / Before.Time) + 33 * (1 - With.Hurt / std::max(1.0, Before.Hurt))); }

struct FKnob { const char* Upgrade; const char* What; float Step, Low, High; std::function<float&(FArcAbility&)> At; };
static std::vector<FKnob> Knobs()
{
	return {
		{ "belier", "dégâts de l'onde", 6, 20, 70, [](FArcAbility& A) -> float& { return A.Perk.EndBlast; } },
		{ "belier", "rayon de l'onde", 50, 350, 600, [](FArcAbility& A) -> float& { return A.Perk.EndBlastRadius; } },
		{ "charge_ardente", "dégâts", 4, 20, 40, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "cyclone", "dégâts", 4, 30, 54, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "cyclone", "aspiration", 0.1f, 0.4f, 0.9f, [](FArcAbility& A) -> float& { return A.Perk.Pull; } },
		{ "marteau_foudre", "foudre", 4, 12, 36, [](FArcAbility& A) -> float& { return A.Perk.StrikeDamage; } },
		{ "soif_sang", "secondes par ennemi tué", 0.25f, 0.5f, 2, [](FArcAbility& A) -> float& { return A.Perk.FrenzyKill; } },
		{ "cri_givre", "dégâts", 3, 9, 36, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "arc_fourchu", "force du 2e éclair", 0.1f, 0.4f, 1, [](FArcAbility& A) -> float& { return A.Perk.Fork; } },
		{ "arc_givre", "dégâts", 3, 25, 40, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "nuage_fidele", "dégâts", 2, 10, 24, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "nuage_fidele", "rayon", 50, 350, 550, [](FArcAbility& A) -> float& { return A.Radius; } },
		{ "ressac", "force de la 2e vague", 0.2f, 0.2f, 1, [](FArcAbility& A) -> float& { return A.Perk.Backwash; } },
		{ "vague_lumiere", "dégâts", 4, 16, 36, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "jugement", "explosion", 3, 9, 30, [](FArcAbility& A) -> float& { return A.Perk.KillBlast; } },
		{ "jugement", "soin", 2, 4, 12, [](FArcAbility& A) -> float& { return A.Perk.KillHeal; } },
		{ "echo_givre", "chance", 0.05f, 0.25f, 0.6f, [](FArcAbility& A) -> float& { return A.Perk.Echo; } },
		{ "trait_orage", "dégâts", 3, 18, 40, [](FArcAbility& A) -> float& { return A.Damage; } },
		{ "averse_errante", "chance", 0.05f, 0.3f, 0.7f, [](FArcAbility& A) -> float& { return A.Perk.Echo; } },
		{ "pluie_feu", "dégâts", 2, 14, 26, [](FArcAbility& A) -> float& { return A.Damage; } },
	};
}

/** Hill climb : on part de la valeur du jeu, on essaie les voisines, on garde celle qui rapproche le plus de la cible. */
static void Climb(int Games)
{
	constexpr float Target = 20.f;
	const std::vector<FKnob> All = Knobs();
	std::map<std::string, std::vector<FKnob>> By; for (auto& K : All) By[K.Upgrade].push_back(K);
	std::vector<std::string> Out(By.size()); std::vector<std::thread> Pool; std::vector<std::string> Names; for (auto& B : By) Names.push_back(B.first);
	std::atomic<int> Next{ 0 };
	for (int t = 0; t < 4; ++t) Pool.emplace_back([&]
	{
		for (int n; (n = Next++) < int(Names.size());)
		{
			const FArcClassDef* C = nullptr; const FArcUpgradeDef* U = nullptr; for (auto& X : ArcData::Classes()) for (auto& V : X.Upgrades) if (!U && V.Id.S == Names[n]) { C = &X; U = &V; }
			const auto& Ks = By[Names[n]]; TArray<FName> S = SpellsFor(*C, U->For), Before, With; if (!U->After.IsNone()) Before.Add(U->After); With = Before; With.Add(U->Id);
			const FResult Base = Average(*C, S, Before, Games); FArcAbility Now = ArcData::BuildKit(C->Id, S, With, {}).Abilities[1];
			auto Try = [&](FArcAbility A) { return Power(Base, Average(*C, S, With, Games, [&](FArcKit& K) { K.Abilities[1] = A; })); };
			float P = Try(Now); char L[300]; std::snprintf(L, sizeof L, "%-16s %+4.0f", *U->Id.ToString(), P); Out[n] = L; int Tried = 1;
			for (int Round = 0; Round < 12 && std::fabs(P - Target) > 2.5f; ++Round)
			{
				FArcAbility Best = Now; float BestP = P;
				for (auto& K : Ks) for (float Sign : { -1.f, 1.f }) { FArcAbility A = Now; float& V = K.At(A); V += Sign * K.Step; if (V < K.Low - 1e-3f || V > K.High + 1e-3f) continue; ++Tried; float Q = Try(A); if (std::fabs(Q - Target) < std::fabs(BestP - Target)) { BestP = Q; Best = A; } }
				if (BestP == P) break; Now = Best; P = BestP;
			}
			std::snprintf(L, sizeof L, " -> %+4.0f  (%d versions)", P, Tried); Out[n] += L; for (auto& K : Ks) { std::snprintf(L, sizeof L, "  %s = %.2f", K.What, K.At(Now)); Out[n] += L; }
		}
	});
	for (auto& T : Pool) T.join(); std::printf("\nvaleur au départ -> valeur gardée (cible %.0f)\n", Target); for (auto& O : Out) std::printf("%s\n", O.c_str());
}

/** Des parties entières de cartes, puis une manche : la force gagnée par carte, selon ce qu'on choisit. */
static void Tours(int Games)
{
	const int Levels = 19; const char* Names[] = { "toujours les dégâts", "au hasard", "toujours ce qui change le jeu" };
	std::printf("\n%d cartes : de combien les ennemis peuvent être plus solides pour un combat aussi long, et par carte\n", Levels - 1);
	double All[3] = {};
	for (const FArcClassDef& C : ArcData::Classes()) for (int Way = 0; Way < 3; ++Way)
	{
		double Sum = 0; const int Runs = std::max(1, Games / 5);
		for (int g = 0; g < Runs; ++g)
		{
			TArray<FName> Spells = C.Start, Owned; EArcElement Base = EArcElement::None;
			for (int L = 2; L < 2 + Levels; ++L)
			{
				TArray<FName> New = ArcData::LearnableSpells(C.Id); New.RemoveAll([&](const FName& I) { return Spells.Contains(I); });
				if (L == 5) { Spells.Add(New[FMath::RandRange(0, C.Abilities.Num() - 4)]); continue; }
				const TArray<FName> O = ArcUpgrades::Roll(C, Spells, Owned, Base, New, false);
				const FArcOffer P = FArcOffer::Unpack(O[Way == 0 ? FMath::RandRange(1, 2) : Way == 1 ? FMath::RandRange(0, 2) : 0]);
				if (P.Type == EArcOffer::Upgrade) Owned.Add(P.Id); else if (P.Type == EArcOffer::Element) Base = P.Element; else for (auto& S : Spells) if (S == P.Replaces) S = P.Id;
			}
			// la même main, sans les cartes : on ne mesure pas la valeur d'un 3e sort
			const double T0 = Average(C, Spells, {}, 6).Time; float Low = 0.7f, High = 8;
			for (int i = 0; i < 6; ++i) { const float Mid = std::sqrt(Low * High); (Average(C, Spells, Owned, 6, nullptr, 1.7f * Mid).Time < T0 ? Low : High) = Mid; }
			Sum += std::log(std::sqrt(Low * High)) / Runs;
		}
		All[Way] += Sum / ArcData::Classes().Num();
		std::printf("  %-14s %-30s x %4.2f  %+5.1f %%\n", *C.Id.ToString(), Names[Way], std::exp(Sum), 100 * (std::exp(Sum / (Levels - 1)) - 1));
	}
	for (int Way = 0; Way < 3; ++Way) std::printf("  moyenne : %-30s %+5.1f %% par carte\n", Names[Way], 100 * (std::exp(All[Way] / (Levels - 1)) - 1));
}

/** Ce que rapporte une carte de dégâts selon sa taille, sur chaque sort de départ et l'attaque de base. */
static void Steps(int Games)
{
	std::printf("\nmanche raccourcie par une carte de dégâts de 5, 8, 10 et 15 %%, puis par quatre cartes de 10 %%\n");
	for (const FArcClassDef& C : ArcData::Classes())
	{
		const double T0 = Average(C, C.Start, {}, Games).Time;
		for (int Slot = 0; Slot < 3; ++Slot)
		{
			std::printf("  %-14s %-14s", *C.Id.ToString(), *ArcData::BuildKit(C.Id, C.Start, {}, {}).Abilities[Slot].Id.ToString());
			for (float X : { 0.05f, 0.08f, 0.10f, 0.15f, 0.40f }) std::printf(" %+5.1f", 100 * (Average(C, C.Start, {}, Games, [&](FArcKit& K) { K.Abilities[Slot].SetBoost(1 + X); }).Time / T0 - 1));
			std::printf("\n");
		}
	}
}

/** Ce que vaut chaque sort d'une classe : la même manche avec lui seul, puis avec l'attaque de base seule. */
static void SpellPower(int Games, const char* Only)
{
	for (const FArcClassDef& C : ArcData::Classes())
	{
		if (Only && C.Id.S != Only) continue;
		const FResult None = Average(C, {}, {}, Games);
		std::printf("\n%s sans sort : %.1f s, %.0f dégâts subis\n", *C.Name, None.Time, None.Hurt);
		for (int i = 1; i < C.Abilities.Num(); ++i)
		{
			TArray<FName> S; S.Add(C.Abilities[i].Id); const FResult R = Average(C, S, {}, Games);
			std::printf("  %-16s %5.1f s %+5.0f %% | %5.0f %+5.0f %% | force %+4.0f\n", *C.Abilities[i].Id.ToString(), R.Time, 100 * (R.Time / None.Time - 1), R.Hurt, 100 * (R.Hurt / None.Hurt - 1), Power(None, R));
		}
	}
}

int main(int Argc, char** Argv)
{
	const std::string Mode = Argc > 1 ? Argv[1] : "table"; const int Games = Argc > 2 ? std::atoi(Argv[2]) : 150;
	Table();
	if (Mode == "compare") Compare(Games, Argc > 3 ? Argv[3] : nullptr);
	if (Mode == "classes") for (const FArcClassDef& C : ArcData::Classes()) { const FResult R = Average(C, C.Start, {}, Games); std::printf("%-14s manche %5.1f s | dégâts subis, soins déduits %5.0f\n", *C.Id.ToString(), R.Time, R.Hurt); }
	if (Mode == "sorts") SpellPower(Games, Argc > 3 ? Argv[3] : nullptr);
	if (Mode == "climb") Climb(Games);
	if (Mode == "degats") Steps(Games);
	if (Mode == "tours") Tours(Games);
	std::printf(Fails ? "%d échec(s)\n" : "tout est bon\n", Fails);
	return Fails ? 1 : 0;
}
