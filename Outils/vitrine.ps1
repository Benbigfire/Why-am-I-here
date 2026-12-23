# Images des effets sans jouer : une planche par attaque dans Saved\Vitrine\<Dossier>\planche_<attaque>.png
#   .\Outils\vitrine.ps1 -Scenes mage3,archer0 -Dossier feu            (noms : voir Source\Arcanes\ArcVitrine.h)
#   -Compiler : compile avant      -Kit : reimporte Art\effets avant (-Pieces flamme_1,boule pour quelques pieces)
#   -Film : une video de toutes les scenes, Saved\Vitrine\<Dossier>\film.mp4
#   -Zoom 1 : distance de camera du vrai jeu (0.7 par defaut)      -StopMotion : par a-coups
# Un seul lancement a la fois : les autres attendent leur tour (memoire limitee).
param([string[]]$Scenes = @(), [string]$Dossier = 'essai', [switch]$Compiler, [switch]$Kit, [string[]]$Pieces = @(), [double]$Zoom = 0.7, [switch]$StopMotion, [switch]$Film)
$ErrorActionPreference = 'Stop'
$Racine = Split-Path $PSScriptRoot -Parent
$UE = if ($env:ARC_UE) { $env:ARC_UE } else { 'D:\unreal\UE_5.9' }
$Projet = "$Racine\Arcanes.uproject"
$Commun = @('-unattended', '-nosplash', '-nosound', '"-LocalDataCachePath=D:\Unreal DDC"')
$Scenes = @($Scenes | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
$Pieces = @($Pieces | ForEach-Object { $_ -split ',' } | Where-Object { $_ })

function Invoke-Unreal([string[]]$Arguments, [string]$Journal, [int]$Secondes) {
    $p = Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" -ArgumentList (@("`"$Projet`"") + $Arguments + $Commun + "`"-abslog=$Journal`"") -PassThru -WindowStyle Hidden
    if (-not $p.WaitForExit($Secondes * 1000)) { $p.Kill(); throw "Unreal trop long ($Secondes s) : $Journal" }
}

$Verrou = New-Object System.Threading.Mutex($false, 'Global\ArcVitrine')
try { [void]$Verrou.WaitOne() } catch [System.Threading.AbandonedMutexException] { }
try {
    $Horloge = [Diagnostics.Stopwatch]::StartNew()
    if ($Compiler) {
        # -NoHotReloadFromIDE : cette copie a ses propres binaires, l'Unreal ouvert sur l'autre dossier n'est pas touche
        $Sortie = & "$UE\Engine\Build\BatchFiles\Build.bat" ArcanesEditor Win64 Development "-Project=$Projet" -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=6
        if ($LASTEXITCODE -ne 0) { $Sortie | Select-String -Pattern 'error|fatal' | Select-Object -First 25 | ForEach-Object { $_.Line }; throw 'Compilation echouee' }
        "Compile en $([int]$Horloge.Elapsed.TotalSeconds) s"
    }
    if ($Kit) {
        $env:ARC_SEUL = $Pieces -join ','
        $J = "$Racine\Saved\Logs\import_effets.log"
        Invoke-Unreal @('-run=pythonscript', "`"-script=$Racine\Art\importer_effets.py`"", '-nullrhi') $J 120
        $env:ARC_SEUL = ''
        Select-String -Path $J -Pattern 'ARCFX|LogPython: Error' | ForEach-Object { $_.Line -replace '^.*?(ARCFX|LogPython)', '$1' }
    }
    if ($Scenes.Count) {
        $Sortie = "$Racine\Saved\Vitrine\$Dossier"
        New-Item -ItemType Directory -Force $Sortie | Out-Null
        foreach ($s in $Scenes) { Get-ChildItem $Sortie -Filter "$($s)_*.png" | Remove-Item -Confirm:$false }
        $J = "$Racine\Saved\Logs\vitrine_$Dossier.log"
        $A = @('-game', '-RenderOffscreen', '-ResX=800', '-ResY=500', '-ForceRes', '-benchmark', '-fps=60', "-ArcVitrine=$($Scenes -join ',')", "-ArcVitrineZoom=$($Zoom.ToString([Globalization.CultureInfo]::InvariantCulture))", "`"-ArcVitrineDossier=$($Sortie -replace '\\','/')`"")
        if ($Film) { $A += '-ArcVitrineFilm'; $A = $A -replace 'ResX=800', 'ResX=1280' -replace 'ResY=500', 'ResY=720'; Get-ChildItem $Sortie -Filter 'film_*.png' | Remove-Item -Confirm:$false }
        if ($StopMotion) { $A += '"-ExecCmds=arc.StopMotion 1"' }
        Invoke-Unreal $A $J 300
        Select-String -Path $J -Pattern 'Fatal error|Assertion failed|Ensure condition' | Select-Object -First 5 | ForEach-Object { $_.Line }
        if ($Film) {
            $FF = if ($env:ARC_FFMPEG) { $env:ARC_FFMPEG } else { 'D:\ffmpeg\ffmpeg.exe' }
            & $FF -y -loglevel error -framerate 30 -start_number ((Get-ChildItem $Sortie -Filter 'film_*.png' | Sort-Object Name | Select-Object -First 1).BaseName -replace '\D') -i "$Sortie\film_%05d.png" -c:v h264_mf -pix_fmt yuv420p -b:v 8M -movflags +faststart "$Sortie\film.mp4"
            Get-ChildItem $Sortie -Filter 'film_*.png' | Measure-Object | ForEach-Object { "$Sortie\film.mp4 ($($_.Count) images)" }
            $Scenes = @()
        }
        Add-Type -AssemblyName System.Drawing
        foreach ($s in $Scenes) {
            $Images = @(Get-ChildItem $Sortie -Filter "$($s)_*.png" | Sort-Object Name)
            if (-not $Images.Count) { "AUCUNE IMAGE : $s (voir $J)"; continue }
            $B = New-Object System.Drawing.Bitmap 1500, (313 * [Math]::Ceiling($Images.Count / 3))
            $G = [System.Drawing.Graphics]::FromImage($B); $G.InterpolationMode = 'HighQualityBicubic'
            for ($i = 0; $i -lt $Images.Count; $i++) {
                $Im = [System.Drawing.Image]::FromFile($Images[$i].FullName)
                $G.DrawImage($Im, 500 * ($i % 3), 313 * [Math]::Floor($i / 3), 498, 311); $Im.Dispose()
            }
            $G.Dispose(); $B.Save("$Sortie\planche_$s.png"); $B.Dispose()
            "$Sortie\planche_$s.png"
        }
    }
    "Total $([int]$Horloge.Elapsed.TotalSeconds) s"
}
finally { $Verrou.ReleaseMutex() }
