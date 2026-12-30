#include "ArcSkill.h"
#include "ArcGuard.h"
#include "ArcHero.h"
#include "ArcMusic.h"
#include "ArcNecro.h"
#include "ArcPistolero.h"

namespace ArcSkillTable
{
	struct FSkill
	{
		const TCHAR* Class;
		void (*Press)(AArcHero&);
		void (*Release)(AArcHero&); // nullptr : relâcher ne fait rien
	};

	const FSkill All[] =
	{
		{ TEXT("guerrier"), [](AArcHero& H) { H.GetGuard()->Press(); }, [](AArcHero& H) { H.GetGuard()->Release(); } },
		{ TEXT("necromancien"), [](AArcHero& H) { H.GetNecro()->PressCommand(); }, nullptr },
		{ TEXT("musicien"), [](AArcHero& H) { H.GetMusic()->Switch(); }, nullptr },
		{ TEXT("pistolero"), [](AArcHero& H) { H.GetPistolero()->Switch(); }, nullptr },
	};

	const FSkill* Of(const AArcHero& H)
	{
		const FArcClassDef* C = H.NeedsClassChoice() ? nullptr : H.GetClassDef();
		if (!C) return nullptr;
		for (const FSkill& S : All) if (C->Id == S.Class) return &S;
		return nullptr;
	}
}

namespace ArcSkill
{
	bool Has(const AArcHero& H) { return ArcSkillTable::Of(H) != nullptr; }

	void Press(AArcHero& H)
	{
		if (const ArcSkillTable::FSkill* S = ArcSkillTable::Of(H)) S->Press(H);
	}

	void Release(AArcHero& H)
	{
		const ArcSkillTable::FSkill* S = ArcSkillTable::Of(H);
		if (S && S->Release) S->Release(H);
	}
}
