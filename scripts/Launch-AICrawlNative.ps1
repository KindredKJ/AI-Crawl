# AI Crawl -> Unreal native Kinnull playable opening -> StrataCast-ready build.
# On Windows PowerShell 7: pwsh -File .\scripts\Launch-AICrawlNative.ps1
# Does not launch a browser preview or manufacture a success marker.
[CmdletBinding()]
param(
    [string]$EngineRoot = '',
    [string]$PackageRoot = '',
    [switch]$UseExistingPackage,
    [switch]$NoLaunch
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'

$Repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Repo 'clients\unreal\KinnullGame\KinnullGame.uproject'
$Builder = Join-Path $Repo 'scripts\Build-KinnullNative.ps1'
if (-not (Test-Path -LiteralPath $Project -PathType Leaf) -or
    -not (Test-Path -LiteralPath $Builder -PathType Leaf)) {
    throw 'AI Crawl native Unreal project or its build script is absent.'
}
if ([string]::IsNullOrWhiteSpace($PackageRoot)) {
    $PackageRoot = Join-Path $Repo 'build\kinnull-native'
}

if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
    $Manifest = 'C:\ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat'
    if (Test-Path -LiteralPath $Manifest -PathType Leaf) {
        try {
            $Data = Get-Content -LiteralPath $Manifest -Raw | ConvertFrom-Json
            foreach ($Install in @($Data.InstallationList)) {
                if ($Install.AppName -like 'UE_5.8*' -or $Install.AppVersion -like '5.8*') {
                    $Candidate = [string]$Install.InstallLocation
                    if (Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Build\BatchFiles\RunUAT.bat')) {
                        $EngineRoot = $Candidate
                        break
                    }
                }
            }
        } catch {
            Write-Warning "Could not read Epic Games Launcher installation manifest: $_"
        }
    }
    if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
        foreach ($Candidate in @(
            'C:\Program Files\Epic Games\UE_5.8',
            'D:\Program Files\Epic Games\UE_5.8',
            'D:\Epic Games\UE_5.8',
            'D:\Unreal Engine\UE_5.8'
        )) {
            if (Test-Path -LiteralPath (Join-Path $Candidate 'Engine\Build\BatchFiles\RunUAT.bat')) {
                $EngineRoot = $Candidate
                break
            }
        }
    }
}

if (-not $UseExistingPackage) {
    if ([string]::IsNullOrWhiteSpace($EngineRoot)) {
        throw 'UE 5.8 was not found. Install Unreal Engine 5.8 through Epic Games Launcher or supply -EngineRoot.'
    }
    $EngineRoot = (Resolve-Path -LiteralPath $EngineRoot).Path
    Write-Host '[AI CRAWL] Building the actual native Kinnull opening with Unreal Engine 5.8...' -ForegroundColor Cyan
    & $Builder -EngineRoot $EngineRoot -ArchiveDirectory $PackageRoot -Configuration Development
    if ($LASTEXITCODE -ne 0) {
        throw 'The native build did not complete; no executable may be advertised.'
    }
} else {
    Write-Host '[AI CRAWL] Reusing an existing native package only; no build performed.' -ForegroundColor Yellow
}

if (-not (Test-Path -LiteralPath $PackageRoot -PathType Container)) {
    throw "No packaged native game at $PackageRoot"
}
$Executables = @(Get-ChildItem -LiteralPath $PackageRoot -Filter 'KinnullGame.exe' -File -Recurse |
    Sort-Object FullName)
if ($Executables.Count -eq 0) {
    throw "No real KinnullGame.exe was produced under $PackageRoot"
}
# The UAT root executable is preferable to nested Binaries/Win64 helper binaries.
$Target = $Executables |
    Sort-Object @{Expression={ $_.FullName.Length }},FullName |
    Select-Object -First 1
$Hash = (Get-FileHash -LiteralPath $Target.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
Write-Host "[NATIVE EXECUTABLE] $($Target.FullName)" -ForegroundColor Green
Write-Host "[SHA256] $Hash"
if ($NoLaunch) {
    Write-Host '[RESULT] Native executable found. Launch deliberately omitted by -NoLaunch.'
    exit 0
}
Write-Host '[AI CRAWL] Starting the actual Kinnull Awakening native executable...' -ForegroundColor Cyan
$Process = Start-Process -FilePath $Target.FullName -WorkingDirectory $Target.DirectoryName -PassThru
if ($null -eq $Process) {
    throw 'Failed to start KinnullGame.exe'
}
Write-Host "[STARTED] KinnullGame.exe PID $($Process.Id)" -ForegroundColor Green
Write-Host 'Use WASD to move, E to scan/interact, Space to predict, F to choose possession depth.'
Write-Host 'A running process alone does not certify visuals, mission completion, input, or StrataCast installation.' -ForegroundColor Yellow
