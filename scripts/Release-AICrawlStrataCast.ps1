# One-command Windows UE 5.8 -> StrataCast signed release with source and file evidence.
# Requires Windows + UE 5.8 + Node/npm + Python + an existing StrataCast publisher key pair.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$StrataCastRoot,
    [string]$EngineRoot = 'C:\Program Files\Epic Games\UE_5.8',
    [string]$ArchiveDirectory = '',
    [string]$KeyId = 'kindred.publisher.local',
    [string]$PrivateKey = '',
    [string]$PublicKey = '',
    [switch]$UseExistingPackage,
    [switch]$Launch,
    [switch]$StartLive,
    [ValidateSet('720p30','1080p30')][string]$StreamQuality = '720p30'
)

Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if ($PSVersionTable.PSVersion.Major -lt 7) {
    throw 'PowerShell 7 or newer is required.'
}
if ($env:OS -ne 'Windows_NT') {
    throw 'UE 5.8 Win64 release packaging must run on an authorized Windows UE build host.'
}
if ($Launch -and $StartLive) {
    throw 'Use -StartLive (which launches the signed game), or -Launch, not both.'
}
$repo = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $repo 'clients\unreal\KinnullGame\KinnullGame.uproject'
$builder = Join-Path $repo 'scripts\Build-KinnullNative.ps1'
$signer = Join-Path $repo 'scripts\Sign-KinnullForStrataCast.ps1'
if ([string]::IsNullOrWhiteSpace($ArchiveDirectory)) {
    $ArchiveDirectory = Join-Path $repo 'build\kinnull-native-shipping'
}
$ArchiveDirectory = [System.IO.Path]::GetFullPath($ArchiveDirectory)
$StrataCastRoot = (Resolve-Path -LiteralPath $StrataCastRoot).Path
foreach ($required in @($project,$builder,$signer,(Join-Path $StrataCastRoot 'scripts\stratacast-native-game.mjs'))) {
    if (-not (Test-Path -LiteralPath $required -PathType Leaf)) {
        throw "Missing release prerequisite: $required"
    }
}
if (-not $UseExistingPackage) {
    Push-Location $repo
    try {
        & node scripts/verify-kinnull-native.mjs
        if ($LASTEXITCODE -ne 0) { throw 'Native opening source checks failed.' }
        & node scripts/verify-stratacrawl-native.mjs
        if ($LASTEXITCODE -ne 0) { throw 'StrataCrawl source checks failed.' }
        & python Tools/VerifyEconomyAndProjection.py
        if ($LASTEXITCODE -ne 0) { throw 'Native economy/projection source contracts failed.' }
        & npm ci --no-audit --no-fund
        if ($LASTEXITCODE -ne 0) { throw 'Exact npm installation failed.' }
        & npm run lint
        if ($LASTEXITCODE -ne 0) { throw 'TypeScript verification failed.' }
        & npm test
        if ($LASTEXITCODE -ne 0) { throw 'Game and contract tests failed.' }
        & npm run build
        if ($LASTEXITCODE -ne 0) { throw 'Browser/client compilation failed.' }
    } finally {
        Pop-Location
    }

    if (-not (Test-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Build\BatchFiles\RunUAT.bat') -PathType Leaf)) {
        throw "Unreal Engine 5.8 RunUAT not found at $EngineRoot"
    }
    & $builder -EngineRoot $EngineRoot -ArchiveDirectory $ArchiveDirectory -Configuration Shipping
    if (-not $?) { throw 'Native Unreal BuildCookRun failed.' }
}
if (-not (Test-Path -LiteralPath $ArchiveDirectory -PathType Container)) {
    throw 'Native Shipping archive does not exist.'
}
$exe = @(Get-ChildItem -LiteralPath $ArchiveDirectory -Filter KinnullGame.exe -Recurse -File)
if ($exe.Count -eq 0) { throw 'No native KinnullGame.exe exists in the release archive.' }

$manifestFolder = Join-Path $repo 'build\release-manifests'
New-Item -ItemType Directory -Force -Path $manifestFolder | Out-Null
$timestamp = (Get-Date).ToUniversalTime().ToString('yyyyMMddTHHmmssZ')
$files = @(Get-ChildItem -LiteralPath $ArchiveDirectory -Recurse -File |
    Sort-Object FullName | ForEach-Object {
        [PSCustomObject]@{
            relativePath = [System.IO.Path]::GetRelativePath(
                $ArchiveDirectory, $_.FullName).Replace('\','/')
            sizeBytes = $_.Length
            sha256 = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
        }
    })
$commit = (& git -C $repo rev-parse HEAD 2>$null | Select-Object -First 1)
if ($LASTEXITCODE -ne 0 -or [string]::IsNullOrWhiteSpace($commit)) {
    throw 'Git source commit is required for traceable release evidence.'
}
# Distinguish a just-compiled source build from a reused binary: a reused
# package cannot truthfully inherit the current Git commit's build provenance.
$sourceCommit = if ($UseExistingPackage) { $null } else { $commit }
$versionSeed = if ($UseExistingPackage) {
    (Get-FileHash -LiteralPath $exe[0].FullName -Algorithm SHA256).Hash.ToLowerInvariant()
} else { $commit }
$patch = [Convert]::ToUInt32($versionSeed.Substring(0,7),16)
$version = "0.1.$patch"
$buildProvenance = if ($UseExistingPackage) {
    'reused archive: source not independently verified'
} else { 'current Git commit: Unreal BuildCookRun invoked' }
$hashManifest = Join-Path $manifestFolder "ai-crawl-shipping-files-$timestamp.json"
[PSCustomObject]@{
    project = 'AI Crawl / KINNULL'
    runtime = 'Unreal Engine 5.8 Win64 Shipping'
    sourceCommit = $sourceCommit
    buildProvenance = $buildProvenance
    createdUtc = (Get-Date).ToUniversalTime().ToString('o')
    packageRoot = $ArchiveDirectory
    files = $files
    signed = $false
} | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $hashManifest -Encoding utf8
Write-Host "Compiled artifact hashes written: $hashManifest"

$signedManifest = Join-Path $manifestFolder "ai-crawl-stratacast-signed-$timestamp.json"
$signArgs = @{
    StrataCastRoot = $StrataCastRoot
    PackageRoot = $ArchiveDirectory
    KeyId = $KeyId
    GameVersion = $version
    OutputManifest = $signedManifest
}
if (-not [string]::IsNullOrWhiteSpace($PrivateKey)) { $signArgs.PrivateKey = $PrivateKey }
if (-not [string]::IsNullOrWhiteSpace($PublicKey)) { $signArgs.PublicKey = $PublicKey }
& $signer @signArgs
if (-not $? -or -not (Test-Path -LiteralPath $signedManifest -PathType Leaf)) {
    throw 'StrataCast signing or signature verification failed; unsigned package must not be published.'
}
Write-Host "SIGNED + VERIFIED StrataCast native bundle: $signedManifest" -ForegroundColor Green
Write-Host "Source commit: $commit; files: $($files.Count); Win64 executable(s): $($exe.Count)"

# Install verified files into the actual StrataCast native game library,
# not just leave an archive on the build workstation.
$consoleCli = Join-Path $StrataCastRoot 'scripts\stratacast-native-game.mjs'
$installLibrary = Join-Path $StrataCastRoot '.stratacast\native-installed'
$trustedKey = if ([string]::IsNullOrWhiteSpace($PublicKey)) {
    Join-Path $StrataCastRoot '.stratacast\owner-keys\publisher-public.pem'
} else { $PublicKey }
$installedJson = & node $consoleCli install --root $ArchiveDirectory --manifest $signedManifest --key-id $KeyId --public $trustedKey --library $installLibrary
if ($LASTEXITCODE -ne 0) {
    throw 'Signature-verified native console installation failed.'
}
$installed = $installedJson | ConvertFrom-Json
if (-not $installed.installed -or
    -not (Test-Path -LiteralPath $installed.packageRoot -PathType Container) -or
    -not (Test-Path -LiteralPath $installed.manifestPath -PathType Leaf)) {
    throw 'Console installer did not return a verified installed package.'
}
Write-Host "INSTALLED AI Crawl in StrataCast console library: $($installed.packageRoot)" -ForegroundColor Green

Write-Host 'Actual 15-minute playthrough, controller testing, FPS profiling and distribution acceptance remain independent release requirements.'
if ($Launch) {
    $result = & node $consoleCli launch --root $installed.packageRoot --manifest $installed.manifestPath --key-id $KeyId --public $trustedKey
    if ($LASTEXITCODE -ne 0) {
        throw 'Installed signed game process failed.'
    }
    Write-Host $result
}
if ($StartLive) {
    $liveLauncher = Join-Path $repo 'scripts\Start-AICrawlStrataCastLive.ps1'
    if (-not (Test-Path -LiteralPath $liveLauncher -PathType Leaf)) {
        throw "StrataCast native video launcher is missing: $liveLauncher"
    }
    $liveArgs = @{
        StrataCastRoot = $StrataCastRoot
        PackageRoot = $installed.packageRoot
        SignedManifest = $installed.manifestPath
        KeyId = $KeyId
        Quality = $StreamQuality
    }
    if (-not [string]::IsNullOrWhiteSpace($PublicKey)) {
        $liveArgs.PublicKey = $PublicKey
    }
    & $liveLauncher @liveArgs
}
