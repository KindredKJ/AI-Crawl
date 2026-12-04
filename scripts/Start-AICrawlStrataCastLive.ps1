# AI Crawl native StrataCast session: verify signed game, launch Win64 executable,
# capture ONLY its window, broadcast YouTube RTMPS, and archive encoded gameplay.
# Runs on a Windows x64 game station; never on Android/Termux.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$StrataCastRoot,
    [Parameter(Mandatory=$true)][string]$PackageRoot,
    [Parameter(Mandatory=$true)][string]$SignedManifest,
    [string]$PublicKey = '',
    [string]$KeyId = 'kindred.publisher.local',
    [string]$AudioDevice = '',
    [ValidateSet('720p30','1080p30')][string]$Quality = '720p30',
    [bool]$RecordLocal = $true,
    [bool]$AutoReconnect = $true
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
if ($env:OS -ne 'Windows_NT') {
    throw 'Native KINNULL window capture requires a Windows x64 game station.'
}
$StrataCastRoot = (Resolve-Path -LiteralPath $StrataCastRoot -ErrorAction Stop).Path
$PackageRoot = (Resolve-Path -LiteralPath $PackageRoot -ErrorAction Stop).Path
$SignedManifest = (Resolve-Path -LiteralPath $SignedManifest -ErrorAction Stop).Path
if ([string]::IsNullOrWhiteSpace($PublicKey)) {
    $PublicKey = Join-Path $StrataCastRoot '.stratacast\owner-keys\publisher-public.pem'
}
$PublicKey = (Resolve-Path -LiteralPath $PublicKey -ErrorAction Stop).Path
$console = Join-Path $StrataCastRoot 'scripts\stratacast-native-game.mjs'
$encoder = Join-Path $StrataCastRoot 'scripts\youtube-live.mjs'
foreach ($file in @($console,$encoder)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "Missing StrataCast console/streaming integration: $file"
    }
}
$node = (Get-Command node -ErrorAction Stop).Source
$ffmpeg = if ($env:STRATACAST_FFMPEG_PATH) {
    (Resolve-Path -LiteralPath $env:STRATACAST_FFMPEG_PATH -ErrorAction Stop).Path
} else {
    (Get-Command ffmpeg -ErrorAction Stop).Source
}
$encoders = & $ffmpeg -hide_banner -encoders 2>$null
if ($LASTEXITCODE -ne 0 -or -not ($encoders | Select-String -SimpleMatch 'libx264')) {
    throw 'FFmpeg with libx264 H.264 support is required.'
}

# The independent StrataCast console validates Ed25519 identity and SHA-256
# inventory before the operating system launches any game executable.
& $node $console verify --root $PackageRoot --manifest $SignedManifest --key-id $KeyId --public $PublicKey
if ($LASTEXITCODE -ne 0) {
    throw 'Native StrataCast signature or file inventory verification failed.'
}
$manifestData = Get-Content -LiteralPath $SignedManifest -Raw -Encoding UTF8 | ConvertFrom-Json
if ($manifestData.gameId -ne 'game.kindred.aicrawl' -or
    $manifestData.platform -ne 'win32-x64' -or
    [string]::IsNullOrWhiteSpace([string]$manifestData.executable)) {
    throw 'Signed manifest does not identify the expected Win64 AI Crawl game.'
}
$gameExe = Join-Path $PackageRoot ([string]$manifestData.executable).Replace('/', '\')
if (-not (Test-Path -LiteralPath $gameExe -PathType Leaf)) {
    throw "Verified game executable is missing: $gameExe"
}

Write-Host '[AI CRAWL] Starting verified KinnullGame.exe for StrataCast.' -ForegroundColor Cyan
$game = Start-Process -FilePath $gameExe -WorkingDirectory (Split-Path -Parent $gameExe) -PassThru
if (-not $game) { throw 'Native game process did not start.' }

$windowTitle = ''
$windowProcessId = 0
$verifiedRootPrefix = [System.IO.Path]::GetFullPath($PackageRoot).TrimEnd([char]'\') + '\'
for ($attempt = 0; $attempt -lt 120; $attempt++) {
    # Packaged UE launcher executables may spawn a second Win64 game process.
    # Resolve the real visible child, but only when its binary remains under
    # the SAME previously signature-verified package root.
    $windows = @(Get-Process -ErrorAction SilentlyContinue |
        Where-Object {
            try {
                $_.ProcessName -match '^KinnullGame' -and
                $_.MainWindowHandle -ne 0 -and
                -not [string]::IsNullOrWhiteSpace($_.MainWindowTitle) -and
                -not [string]::IsNullOrWhiteSpace($_.Path) -and
                [System.IO.Path]::GetFullPath($_.Path).StartsWith(
                    $verifiedRootPrefix, [System.StringComparison]::OrdinalIgnoreCase)
            } catch { $false }
        } | Sort-Object Id)
    if ($windows.Count -gt 0) {
        $windowTitle = $windows[0].MainWindowTitle
        $windowProcessId = $windows[0].Id
        break
    }
    Start-Sleep -Seconds 1
}
if (-not $windowTitle) {
    throw 'Native KINNULL game has no capturable window; stream not started.'
}
if ($windowTitle.Contains([char]10) -or $windowTitle.Contains([char]13) -or
    $windowTitle.Length -gt 180) {
    throw 'Native game window title is invalid for FFmpeg capture.'
}

$previousKey = [Environment]::GetEnvironmentVariable('YOUTUBE_STREAM_KEY', 'Process')
$previousFfmpeg = [Environment]::GetEnvironmentVariable('STRATACAST_FFMPEG_PATH', 'Process')
$key = Read-Host 'YouTube stream key (hidden; never paste into chat)' -AsSecureString
$ptr = [Runtime.InteropServices.Marshal]::SecureStringToBSTR($key)
try {
    $plaintext = [Runtime.InteropServices.Marshal]::PtrToStringBSTR($ptr)
} finally {
    [Runtime.InteropServices.Marshal]::ZeroFreeBSTR($ptr)
}
if ($plaintext -cnotmatch '^[A-Za-z0-9_-]{8,256}$') {
    throw 'Invalid YouTube stream key format.'
}
$scriptArgs = @('--scene','game','--game-title',$windowTitle,
    '--quality',$Quality,'--confirm-live')
if ($RecordLocal) { $scriptArgs += '--record' }
if (-not [string]::IsNullOrWhiteSpace($AudioDevice)) {
    $scriptArgs += @('--audio-device', $AudioDevice)
}
$failures = 0
try {
    [Environment]::SetEnvironmentVariable('YOUTUBE_STREAM_KEY', $plaintext, 'Process')
    [Environment]::SetEnvironmentVariable('STRATACAST_FFMPEG_PATH', $ffmpeg, 'Process')
    $plaintext = $null
    Push-Location -LiteralPath $StrataCastRoot
    try {
        Write-Host "[STRATACAST] Capturing game window: $windowTitle" -ForegroundColor Cyan
        Write-Host '[STRATACAST] Confirm actual viewer playback in YouTube Studio.' -ForegroundColor Yellow
        Write-Host '[STRATACAST] Local archive: .stratacast/live/recordings/' -ForegroundColor Cyan
        Write-Host '[STRATACAST] Ctrl+C ends this local stream session.' -ForegroundColor Yellow
        while (Get-Process -Id $windowProcessId -ErrorAction SilentlyContinue) {
            & $node $encoder @scriptArgs
            $code = $LASTEXITCODE
            if ($code -eq 0) {
                Write-Host '[STRATACAST] Encoder ended normally.'
                break
            }
            $failures++
            if (-not $AutoReconnect) {
                throw "StrataCast encoder stopped with code $code."
            }
            if (-not (Get-Process -Id $windowProcessId -ErrorAction SilentlyContinue)) { break }
            $delay = [Math]::Min(60, [Math]::Max(3, [Math]::Pow(2, [Math]::Min($failures, 5))))
            Write-Warning "Video session stopped. Reconnecting after $delay seconds; recording retained."
            Start-Sleep -Seconds ([int]$delay)
        }
    } finally {
        Pop-Location
    }
} finally {
    [Environment]::SetEnvironmentVariable('YOUTUBE_STREAM_KEY', $previousKey, 'Process')
    [Environment]::SetEnvironmentVariable('STRATACAST_FFMPEG_PATH', $previousFfmpeg, 'Process')
}
Write-Host '[STRATACAST] Native game session ended. Recorded files retained.'
