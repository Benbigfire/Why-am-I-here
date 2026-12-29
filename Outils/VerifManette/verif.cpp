// Vérifie la lecture du fichier de Steam et le choix des boutons, sans Unreal.
//   g++ -std=c++17 -Wall -Wshadow -ISource/Arcanes Outils/VerifManette/verif.cpp -o /tmp/verif_manette && /tmp/verif_manette
#include "ArcPadCore.h"
#include <cstdio>
using namespace ArcPadCore;

static int Bad = 0;
static void Check(bool bOk, const char* What)
{
	std::printf("%s %s\n", bOk ? "ok   " : "ECHEC", What);
	if (!bOk) ++Bad;
}

int main()
{
	const std::string Text =
		"[slot 0]\nname=DualSense Wireless Controller\nVID=0x054C\nPID=0x0CE6\ntype=ps5\nhandle=1\n\n"
		"[slot 1]\r\nname=Xbox Wireless Controller\r\nVID=0x045E\r\nPID=0x0B13\r\ntype=xboxone\r\n"
		"[slot 2]\nVID=0x054c\nPID=0x09cc\n"
		"[slot 3]\nname=Steam Deck\nVID=0x28DE\nPID=0x1205\ntype=steam\n"
		"[slot 4]\nname=PS4 Controller\nVID=0x0F0D\n"
		"[slot 5]\ntype=ps4\nVID=0x0F0D\n"
		"[slot 99]\ntype=ps5\n[slot -1]\ntype=ps5\nn'importe quoi";
	const FSteamInfo S = ParseSteam(Text.data(), Text.size());
	Check(S.Slots[0] == EPadKind::PlayStation, "DualSense");
	Check(S.Slots[1] == EPadKind::Xbox, "Xbox, lignes Windows");
	Check(S.Slots[2] == EPadKind::PlayStation, "sans type : le fabricant");
	Check(S.Slots[3] == EPadKind::Xbox, "Steam Deck : A B X Y");
	Check(S.Slots[5] == EPadKind::PlayStation, "le type passe avant le fabricant");
	Check(S.Slots[4] == EPadKind::PlayStation, "autre marque, nom PS4");
	Check(S.Slots[6] == EPadKind::Unknown, "place vide");
	const std::string Zero("[slot 0]\0type=ps5\0", 19);
	Check(ParseSteam(Zero.data(), Zero.size()).Slots[0] == EPadKind::PlayStation, "lignes séparées par des zéros");
	Check(ParseSteam(nullptr, 0).Slots[0] == EPadKind::Unknown, "fichier vide");

	Check(FromWindows(Valve, SteamPad, 0, S) == EPadKind::PlayStation, "manette de Steam, place 0");
	Check(FromWindows(Valve, SteamPad, 1, S) == EPadKind::Xbox, "manette de Steam, place 1 : chacun la sienne");
	Check(FromWindows(Valve, SteamPad, 4000000000u, S) == EPadKind::Unknown, "place impossible");
	Check(FromWindows(0x045E, 0x028E, 0, S) == EPadKind::Xbox, "vraie Xbox, sans Steam");
	Check(FromWindows(Sony, 0x0CE6, 0, {}) == EPadKind::PlayStation, "Sony en direct");
	Check(FromWindows(0, 0, 0, S) == EPadKind::Unknown, "fabricant inconnu");
	Check(FromName("XInputInterface XInputController") == EPadKind::Unknown, "nom générique d'Unreal");
	Check(FromName("WinDualShock DualSense") == EPadKind::PlayStation, "module PlayStation d'Unreal");
	std::printf(Bad ? "%d echec(s)\n" : "tout est bon\n", Bad);
	return Bad != 0;
}
