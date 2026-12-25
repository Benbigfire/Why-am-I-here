# Fabrique le jeu Windows autonome, pour PC et Steam Deck (Proton), puis un zip a copier.
#   .\Outils\empaqueter.ps1                            sortie dans D:\unreal\WhyAmIHere-sortie
#   .\Outils\empaqueter.ps1 -Sortie D:\autre\dossier
# Fermer d'abord l'Unreal ouvert sur cette copie du projet. Content\Arc doit deja etre importe.
#   .\Outils\empaqueter.ps1 -Final                     version finale d'Unreal (Shipping) : plus rapide, sans journal ni console
param([string]$Sortie = 'D:\unreal\WhyAmIHere-sortie', [switch]$Final)
$ErrorActionPreference = 'Stop'
$Config = if ($Final) { 'Shipping' } else { 'Development' }
$Racine = Split-Path $PSScriptRoot -Parent
$UE = if ($env:ARC_UE) { $env:ARC_UE } else { 'D:\unreal\UE_5.9' }
$Dll = "$UE\Engine\Binaries\ThirdParty\AppLocalDependencies"

foreach ($d in 'ATH', 'Effets', 'Icones', 'Modeles', 'Menu') {
    if (-not (Get-ChildItem "$Racine\Content\Arc\$d" -Filter *.uasset -Recurse -ErrorAction SilentlyContinue)) { throw "Content\Arc\$d est vide : importer les images et modeles d'abord" }
}
New-Item -ItemType Directory -Force "$Sortie\journaux" | Out-Null
$env:uebp_LogFolder = "$Sortie\journaux"   # le disque C est presque plein

& "$UE\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$Racine\Arcanes.uproject" -noP4 -utf8output -unattended `
    -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -iostore -compressed -nodebuginfo `
    "-applocaldirectory=$Dll" -archive "-archivedirectory=$Sortie"
if ($LASTEXITCODE -ne 0) { throw "Empaquetage rate : voir $Sortie\journaux" }

# Les fichiers Visual C++ doivent etre a cote du vrai jeu : la Deck ne les a pas
$Bin = "$Sortie\Windows\Arcanes\Binaries\Win64"
# La version finale s'appelle autrement : on garde le nom que le raccourci Steam de la Deck connait
if ($Final) { Copy-Item "$Bin\Arcanes-Win64-Shipping.exe" "$Bin\Arcanes.exe" -Force }
if (-not (Test-Path "$Bin\Arcanes.exe")) { throw "Jeu introuvable : $Bin\Arcanes.exe" }
foreach ($f in Get-ChildItem "$Dll\Win64\x64\Microsoft.VC.CRT" -Filter *.dll) {
    if (-not (Test-Path "$Bin\$($f.Name)")) { Copy-Item $f.FullName $Bin }
}

# La licence de certains sons demande de la joindre au jeu
Copy-Item "$Racine\Art\sons\LICENCES.md" "$Sortie\Windows\LICENCES-SONS.md" -Force

# Saved contient les reglages de ce PC (taille d'ecran, qualite) : jamais dans le zip
$Zip = "$Sortie\WhyAmIHere.zip"
if (Test-Path $Zip) { Remove-Item $Zip }
& "$env:SystemRoot\System32\tar.exe" -a -c -f $Zip --exclude 'Windows/Arcanes/Saved' --exclude '*.pdb' -C $Sortie Windows
if ($LASTEXITCODE -ne 0) { throw 'Le zip a echoue' }
"Jeu : $Bin\Arcanes.exe"
"Zip : $Zip ($([math]::Round((Get-Item $Zip).Length / 1MB)) Mo)"
