# THE GREEN AFTER — one-shot Windows setup script.
# Usage:
#   powershell -ExecutionPolicy Bypass -File setup\Setup-GreenAfter.ps1            # build only
#   ... -AutoSetup -Launch                                                         # + asset bootstrap + open editor
#   ... -UE5Path "D:\Epic Games\UE_5.4"                                            # custom engine location
param(
    [string]$UE5Path = "",
    [switch]$AutoSetup,
    [switch]$Launch,
    [switch]$SkipBuild
)
$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent (Split-Path -Parent $PSCommandPath)
$Uproject = Join-Path $RepoRoot "GreenAfter.uproject"

Write-Host "=== THE GREEN AFTER setup ===" -ForegroundColor Green
Write-Host "Project: $Uproject"

# ---------------------------------------------------------------- find UE 5.4
function Find-UE54 {
    if ($script:UE5Path) { if (Test-Path "$script:UE5Path\Engine\Build\BatchFiles\Build.bat") { return $script:UE5Path } }
    $candidates = @(
        "$env:ProgramFiles\Epic Games\UE_5.4",
        "D:\Epic Games\UE_5.4", "C:\Epic Games\UE_5.4",
        "$env:ProgramFiles\Epic Games\UE_5.5"
    )
    foreach ($c in $candidates) { if (Test-Path "$c\Engine\Build\BatchFiles\Build.bat") { return $c } }
    try {
        $reg = Get-ItemProperty "HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.4" -ErrorAction SilentlyContinue
        if ($reg -and $reg.InstalledDirectory) { return $reg.InstalledDirectory }
    } catch { }
    return $null
}

$UE = Find-UE54
if (-not $UE) {
    Write-Host "ERROR: Unreal Engine 5.4 not found." -ForegroundColor Red
    Write-Host "Install it from the Epic Games Launcher, or re-run with -UE5Path 'C:\Path\UE_5.4'"
    exit 1
}
Write-Host "Engine:  $UE" -ForegroundColor Cyan

# ------------------------------------------------------------ find VS 2022 ---
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$hasVS = $false
if (Test-Path $vswhere) {
    $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    $hasVS = [bool]$vs
}
if (-not $hasVS) {
    Write-Host "ERROR: Visual Studio 2022 with 'Game development with C++' workload not found." -ForegroundColor Red
    Write-Host "Install from https://visualstudio.microsoft.com/ (workload: Game development with C++)"
    exit 1
}
Write-Host "Compiler: VS 2022 at $vs" -ForegroundColor Cyan

# ------------------------------------------------------------------ build ----
if (-not $SkipBuild) {
    Write-Host "`n[1/3] Generating project files..." -ForegroundColor Yellow
    & "$UE\Engine\Build\BatchFiles\GenerateProjectFiles.bat" -project="$Uproject" -game
    if ($LASTEXITCODE -ne 0) { Write-Host "GenerateProjectFiles failed." -ForegroundColor Red; exit 1 }

    Write-Host "[2/3] Building GreenAfterEditor (first build: ~6-10 min)..." -ForegroundColor Yellow
    & "$UE\Engine\Build\BatchFiles\Build.bat" GreenAfterEditor Win64 Development -project="$Uproject"
    if ($LASTEXITCODE -ne 0) { Write-Host "Build failed — see output above." -ForegroundColor Red; exit 1 }
    Write-Host "Build OK." -ForegroundColor Green
} else {
    Write-Host "Skipping build (-SkipBuild)."
}

# ------------------------------------------------- game mode -> BP character --
$ini = Join-Path $RepoRoot "Config\DefaultGame.ini"
if ((Test-Path $ini) -and (-not (Select-String -Path $ini -Pattern "DefaultPawnClass=" -Quiet))) {
    Add-Content $ini "`n[/Script/GreenAfter.GAGameMode]`nDefaultPawnClass=""/Game/Characters/Juno/BP_GACharacter.BP_GACharacter_C"""
    Write-Host "DefaultGame.ini: DefaultPawnClass -> BP_GACharacter (auto-setup creates it)."
}

# ------------------------------------------------------------- auto-setup ----
if ($AutoSetup) {
    Write-Host "[3/3] Running in-editor asset bootstrap (pythonscript commandlet)..." -ForegroundColor Yellow
    & "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$Uproject" -run=pythonscript -script="$RepoRoot\setup\GA_AutoSetup.py"
    if ($LASTEXITCODE -ne 0) {
        Write-Host "Commandlet bootstrap failed — launch the editor and run setup\GA_AutoSetup.py via Tools -> Execute Python Script instead." -ForegroundColor Yellow
    }
}

# ---------------------------------------------------------------- launch -----
if ($Launch) {
    Write-Host "Launching the editor..." -ForegroundColor Yellow
    Start-Process "$UE\Engine\Binaries\Win64\UnrealEditor.exe" "`"$Uproject`""
}

Write-Host @"

=== NEXT STEPS (PLAY-QUICKSTART.md has the full walkthrough) ===
 1. In the editor: create a New Level -> Open World, save to /Game/Maps/Slice/L_Ch1_Valley
 2. Landscape mode -> Import from file: Content/Heightmaps/HM_Ch1_Valley.png (Z Scale 1.0)
 3. Place: BP_GAVehicle_Ro, ALALandmark, AGATimeOfDayManager, AGAWeatherManager, some crates
 4. PIE: WASD move, Shift sprint, Space vault, E drive/interact, F flashlight, hold RMB survey
 5. Console 'DamagePawn 50' to see the active ragdoll + get-up
"@ -ForegroundColor Green
