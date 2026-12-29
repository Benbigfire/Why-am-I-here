// Reconnaître une manette PlayStation, sans dépendre d'Unreal (essai : Outils/VerifManette).
// Steam présente toutes les manettes au jeu comme des Xbox, mais écrit les vraies dans un petit fichier texte, une section par place :
//   [slot 0]
//   name=DualSense Wireless Controller
//   VID=0x054C
//   PID=0x0CE6
//   type=ps5
#pragma once

#include <cstdlib>
#include <string>

namespace ArcPadCore
{
	enum class EPadKind { Unknown, Xbox, PlayStation }; // Xbox : toute manette dont les boutons s'appellent A B X Y

	constexpr int MaxSlots = 16;
	constexpr unsigned Sony = 0x054C, Valve = 0x28DE, SteamPad = 0x11FF; // SteamPad : la manette que Steam fabrique pour le jeu

	inline std::string Lower(std::string S)
	{
		for (char& C : S) if (C >= 'A' && C <= 'Z') C = char(C - 'A' + 'a');
		return S;
	}

	/** D'après un nom : celui que donne la manette, Steam ou un module d'Unreal. */
	inline EPadKind FromName(const std::string& Name)
	{
		const std::string N = Lower(Name);
		for (const char* Word : { "dualsense", "dualshock", "playstation", "ps3", "ps4", "ps5", "sony" })
		{
			if (N.find(Word) != std::string::npos) return EPadKind::PlayStation;
		}
		return EPadKind::Unknown;
	}

	/** Le fichier de Steam : ce qu'il dit de chaque place. */
	struct FSteamInfo
	{
		EPadKind Slots[MaxSlots] = {};
	};

	inline FSteamInfo ParseSteam(const char* Text, size_t Length)
	{
		FSteamInfo Out;
		int Slot = -1;
		size_t At = 0;
		bool bTyped = false; // le type écrit par Steam compte plus que le fabricant et le nom
		while (At < Length)
		{
			size_t End = At;
			while (End < Length && Text[End] != '\n' && Text[End] != '\r' && Text[End] != '\0') ++End;
			const std::string Line(Text + At, End - At);
			At = End + 1;
			if (Line.compare(0, 6, "[slot ") == 0)
			{
				const int N = std::atoi(Line.c_str() + 6);
				Slot = N >= 0 && N < MaxSlots ? N : -1;
				bTyped = false;
				continue;
			}
			const size_t Eq = Line.find('=');
			if (Slot < 0 || Eq == std::string::npos) continue;
			const std::string Name = Lower(Line.substr(0, Eq)), Value = Line.substr(Eq + 1);
			EPadKind& Kind = Out.Slots[Slot];
			if (Name == "type")
			{
				const std::string Type = Lower(Value);
				if (Type.empty() || Type == "unknown" || Type == "standard") continue;
				Kind = Type.compare(0, 2, "ps") == 0 ? EPadKind::PlayStation : EPadKind::Xbox;
				bTyped = true;
			}
			else if (!bTyped && Kind != EPadKind::PlayStation)
			{
				if (Name == "vid") Kind = std::strtoul(Value.c_str(), nullptr, 0) == Sony ? EPadKind::PlayStation : EPadKind::Xbox;
				else if (Name == "name" && FromName(Value) == EPadKind::PlayStation) Kind = EPadKind::PlayStation;
			}
		}
		return Out;
	}

	/** Une manette vue par Windows : son fabricant et, si c'est celle de Steam, la place où lire la vraie. */
	inline EPadKind FromWindows(unsigned Vendor, unsigned Product, unsigned SteamSlot, const FSteamInfo& Steam)
	{
		if (Vendor == Valve && Product == SteamPad) return SteamSlot < unsigned(MaxSlots) ? Steam.Slots[SteamSlot] : EPadKind::Unknown;
		if (Vendor == Sony) return EPadKind::PlayStation;
		return Vendor != 0 ? EPadKind::Xbox : EPadKind::Unknown;
	}
}
