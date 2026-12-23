# Pieces de l'ATH en pate a modeler : photographie Art\source\ath.html dans Art\ath, puis importe dans Unreal.
#   .\Outils\ath.ps1 -Dessiner              refait les images (-Pieces carte,losange pour quelques-unes)
#   .\Outils\ath.ps1 -Importer              importe Art\ath et Art\icones dans /Game/Arc/ATH et /Game/Arc/Icones
param([switch]$Dessiner, [switch]$Importer, [string[]]$Pieces = @())
$ErrorActionPreference = 'Stop'
$Racine = Split-Path $PSScriptRoot -Parent
$UE = if ($env:ARC_UE) { $env:ARC_UE } else { 'D:\unreal\UE_5.9' }
if ($Dessiner) {
    $Edge = "${env:ProgramFiles(x86)}\Microsoft\Edge\Application\msedge.exe"
    $Html = "$Racine\Art\source\ath.html"
    $Tailles = [regex]::Matches([IO.File]::ReadAllText($Html), '(?m)^  (\w+):\[(\d+),(\d+),')
    $Profil = "$Racine\Saved\EdgeAth"
    foreach ($m in $Tailles) {
        $n = $m.Groups[1].Value
        if ($Pieces.Count -and $Pieces -notcontains $n) { continue }
        # Edge garde une largeur minimale de fenetre : on photographie large puis on recadre
        $l = [int]$m.Groups[2].Value + 48; $h = [int]$m.Groups[3].Value + 48
        $Brut = "$Racine\Saved\ath_brut.png"
        if (Test-Path $Brut) { Remove-Item $Brut }
        $a = @('--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=2', '--default-background-color=00000000', "`"--user-data-dir=$Profil`"",
            "--window-size=$([Math]::Max(600, $l)),$([Math]::Max(600, $h + 100))", "`"--screenshot=$Brut`"", "`"file:///$($Html -replace '\\','/')?p=$n`"")
        Start-Process $Edge -ArgumentList $a -Wait -WindowStyle Hidden
        Add-Type -AssemblyName System.Drawing
        $s = New-Object System.Drawing.Bitmap $Brut
        $d = $s.Clone((New-Object System.Drawing.Rectangle 0, 0, (2 * $l), (2 * $h)), $s.PixelFormat)
        $d.Save("$Racine\Art\ath\T_Ath_$n.png"); $d.Dispose(); $s.Dispose()
        "$n $(2*$l)x$(2*$h)"
    }
}
if ($Importer) {
    $J = "$Racine\Saved\Logs\import_ath.log"
    $p = Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -PassThru -WindowStyle Hidden -ArgumentList @("`"$Racine\Arcanes.uproject`"", '-run=pythonscript', "`"-script=$Racine\Art\importer_ath.py`"", '-nullrhi', '-unattended', '-nosplash', '-nosound', '"-LocalDataCachePath=D:\Unreal DDC"', "`"-abslog=$J`"")
    if (-not $p.WaitForExit(300000)) { $p.Kill(); throw "Import trop long : $J" }
    Select-String -Path $J -Pattern 'ARCATH|LogPython: Error' | ForEach-Object { $_.Line -replace '^.*?(ARCATH|LogPython)', '$1' }
}