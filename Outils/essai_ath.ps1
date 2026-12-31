# Essai automatique de l'ATH et des cartes de choix. Images : Saved\EssaiAth. Lignes ESSAI : regles verifiees.
#   .\Outils\essai_ath.ps1 -Classes archer,mage       un joueur, une classe apres l'autre
#   .\Outils\essai_ath.ps1 -Classes boss              les barres de vie des boss
#   .\Outils\essai_ath.ps1 -Classes interface         la page Interface des options, et un ecran regle autrement
#   .\Outils\essai_ath.ps1 -Classes parade           le bouclier du guerrier : bloquer, parer, renvoyer, garde brisee
#   .\Outils\essai_ath.ps1 -Classes parade -Fps 10   le meme, comme sur une machine qui saccade
#   .\Outils\essai_ath.ps1 -Classes choix1,choix2,choix4   cartes de capacite et compteur, seul, a deux, a quatre (canape)
#   .\Outils\essai_ath.ps1 -Classes heros2,heros4    chacun son heros : verrou, changement d'avis, choix au meme instant (canape)
#   .\Outils\essai_ath.ps1 -Classes icones           les 51 ameliorations sur leur carte, trois par trois
#   .\Outils\essai_ath.ps1 -Classes fiche1,fiche3,fiche4   la fiche du personnage et l'ecran en plein combat
#   .\Outils\essai_ath.ps1 -Classes sauvegarde       sauvegarder, tomber, reprendre l'etage, fichier abime (ne touche pas a la partie du joueur)
#   .\Outils\essai_ath.ps1 -Classes ouest            la grande carte : quartiers qui se chargent et partent, caisses, camps, sauvegarde, reprise
#   .\Outils\essai_ath.ps1 -Classes distillerie      la porte, les bandits, l'otage et le bonbon magique
#   .\Outils\essai_ath.ps1 -Classes paroles          parler aux habitants de la grande carte, reprise de la partie
#   .\Outils\essai_ath.ps1 -Classes entremonde       le passage entre la tour et le desert : scenes, sans armes ni sorts, premiere arme, reprise
#   .\Outils\essai_ath.ps1 -Classes pate             la pate : restes brises, sac, sac plein, tas qui devient un pont, sauvegarde, reprise
#   .\Outils\essai_ath.ps1 -Classes quetes           les quetes et le sac : ramasser, vagues, trop tard, journal, reprise de la partie
#   .\Outils\essai_ath.ps1 -Classes table            fabriquer et payer une arme, les treize formes en main, refondre, premiere arme, sauvegarde, reprise
#   .\Outils\essai_ath.ps1 -Classes telephone        le telephone du sage : ouvrir, defiler, aimer, ranger, suivre une piste et creuser au X, reprise de la partie
#   .\Outils\essai_ath.ps1 -Classes sage             la quete du sage cache : rencontre, moities, tapis, socles, tete qui s'ouvre, antre, reprise
#   -Ensemble 2 : deux parties a la fois
#   .\Outils\essai_ath.ps1 -Coop                      deux joueurs sur cette machine (pause partagee)
param([string[]]$Classes = @('archer'), [switch]$Coop, [int]$Ensemble = 1, [int]$L = 1920, [int]$H = 1080, [int]$Fps = 60)
$ErrorActionPreference = 'Stop'
$Racine = Split-Path $PSScriptRoot -Parent
$UE = if ($env:ARC_UE) { $env:ARC_UE } else { 'D:\unreal\UE_5.9' }
$Commun = @('-game', '-RenderOffscreen', "-ResX=$L", "-ResY=$H", '-ForceRes', '-unattended', '-nosplash', '-nosound', '"-LocalDataCachePath=D:\Unreal DDC"')
function Start-Jeu([string[]]$Avant, [string]$Nom, [string[]]$Plus) {
    Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -PassThru -WindowStyle Hidden -ArgumentList (@(@("`"$Racine\Arcanes.uproject`"") + $Avant + $Commun + "-ArcEssaiAth=$Nom" + $Plus + "`"-abslog=$Racine\Saved\Logs\essai_$Nom.log`"") | Where-Object { $_ })
}
function Show-Resultat([string]$Nom) {
    "--- $Nom"
    Select-String -Path "$Racine\Saved\Logs\essai_$Nom.log" -Pattern 'ESSAI |Fatal error|Assertion failed|Ensure condition' | ForEach-Object { $_.Line -replace '^.*?(ESSAI|Fatal|Assertion|Ensure)', '$1' }
}
$Verrou = New-Object System.Threading.Mutex($false, 'Global\ArcVitrine')
try { [void]$Verrou.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
try {
    if ($Coop) {
        $a = Start-Jeu @('"/Engine/Maps/Entry?listen"') 'hote' @('-ArcEssaiCoop', '-port=7787')
        Start-Sleep 8
        $b = Start-Jeu @('127.0.0.1:7787') 'invite' @('-ArcEssaiCoop')
        foreach ($p in $a, $b) { if (-not $p.WaitForExit(170000)) { $p.Kill(); "TROP LONG" } }
        Show-Resultat 'hote'; Show-Resultat 'invite'
    }
    else {
        $Liste = @($Classes -split ',')
        for ($i = 0; $i -lt $Liste.Count; $i += $Ensemble) {
            $Lot = @($Liste[$i..([Math]::Min($i + $Ensemble, $Liste.Count) - 1)])
            $Jeux = @(foreach ($c in $Lot) { Start-Jeu @() $c $(if ($c -eq 'parade') { @('-benchmark', "-fps=$Fps") } else { @() }) })
            foreach ($p in $Jeux) { if (-not $p.WaitForExit(170000)) { $p.Kill(); "TROP LONG" } }
            foreach ($c in $Lot) { Show-Resultat $c }
        }
    }
}
finally { $Verrou.ReleaseMutex() }