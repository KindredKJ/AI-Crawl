# AI Crawl KINNULL → StrataCast native executable → continuous game stream

**Source of truth:** `clients/unreal/KinnullGame/KinnullGame.uproject` (UE5.8,
`KinnullGame` runtime). The Vite browser prototype and the ARC-AGI-3 experiment
are *not* the StrataCast native game.

## Actual native features in this branch

- KINNULL Awakening: real Unreal pawn, facility arena, interaction, possession,
  opponent actors, weapon damage and the existing native campaign save.
- Five-sector combat gauntlet **within the same currently authored facility**;
  sectors use distinct real-time light colors and escalating elimination targets
  of 12, 18, 25, 32 and 40.
- Five distinct named guardian variants; each has three health-triggered phases,
  escalating attack timing, damage and sector-specific enrage pulses.
- Actual weapon damage and kill events drive player combo, XP, mastery and
  authoritative sector/boss progression.
- Six purchasable in-game skills and five rarity tiers including a persistent
  Genesis Prime relic with actual damage/cooldown changes.
- Native UMG campaign panel displays kills/goal, scrap balance, boss name,
  phase, boss HP and combat authority. Dynamic material parameters drive
  optional emissive materials; postprocessing offers a fallback.
- F8/gamepad Select: manual ↔ hybrid ↔ native tactical AI; the built-in AI is
  a local combat heuristic, not a trained general-purpose gameplay model.
- Versioned JSON progression file, backup recovery and bounded offline
  in-game scrap. Original KINNULL mission save remains separate.

## Building and signing: Windows x64 UE 5.8 machine

Prerequisites: compatible Windows C++ toolchain, Unreal Engine 5.8,
PowerShell 7+, Node.js/npm, Python 3, FFmpeg with libx264, the StrataCast
checkout and owner-controlled Ed25519 publisher keys. Keep private keys local.

From the AI-Crawl repository on that **Windows machine**:

```powershell
git switch feat/stratacrawl-native-hud-save-visual-20261204
git pull --ff-only
pwsh -File .\scripts\Release-AICrawlStrataCast.ps1 -StrataCastRoot 'C:\KindredLabs\StrataCast' -StartLive -StreamQuality 720p30
```

The release script verifies sources and package dependencies, compiles and cooks
the *actual* UE5.8 Win64 Shipping executable, writes per-file SHA-256 receipts,
and calls the StrataCast console's Ed25519 sign/verify implementation.
It then installs the checked files into the real, versioned console library
under `.stratacast/native-installed/game.kindred.aicrawl/<version>/`.
An exact second installation is reused; a conflicting build with the same
version is refused without deleting the previous install. Signed versions
use a source-commit-derived numeric version on new builds.
With `-StartLive`, it launches the **installed** game and starts the
native-window capture/recording supervisor.

The stream key is entered at a **local hidden prompt**. Do not paste it into
chat, scripts, Git, or command history.

For a previously signed archive that has already been compiled and verified,
the native live launcher can run without rebuilding. Supply the actual
installed `packageRoot` and `manifestPath` printed by the installer:

```powershell
pwsh -File .\scripts\Start-AICrawlStrataCastLive.ps1 -StrataCastRoot 'C:\KindredLabs\StrataCast' -PackageRoot '.\build\kinnull-native-shipping' -SignedManifest '.\build\release-manifests\ai-crawl-stratacast-signed-<actual-generated-timestamp>.json'
```

Replace the manifest argument with the actual generated file, which the
release script prints. The native console verifies the file inventory
and publisher signature **before** launching the OS process.

## Stream persistence and recordings

The native launcher captures only the window of the signed
`KinnullGame.exe`. The StrataCast YouTube encoder supports
`--scene game --record --confirm-live`:

- H.264/AAC is encoded once and multiplexed to YouTube RTMPS and to
  `.stratacast/live/recordings/ai-crawl-<session>.mkv`.
- Each restart makes a fresh archive file and retains earlier recordings.
- FFmpeg emits encoder progress; a 20-second progress stall is treated as
  a failed encoder and the native launcher retries with capped backoff.
- The encoder's receipt JSON is under `.stratacast/live/` and contains
  no stream key; these directories are ignored by Git.
- Default audio is silent until a workstation's approved loopback device is
  configured. Optional `-AudioDevice '<actual DirectShow device name>'`
  uses real system/game audio. Avoid capturing private mic/chat without consent.
- Local recording and reconnection **do not ensure uninterrupted YouTube
  ingest**. Confirm a playable stream in YouTube Studio, plus actual viewer
  motion and sound from a second device.
- User must configure their own YouTube live event and approve going live.

If the native game crashes, the current session ends; the game is not
automatically relaunched without verification. If stream ingestion alone
fails while the game remains alive, FFmpeg can be restarted and video
capture resumed.

## Verification boundaries

```bash
# Android Termux can verify source contracts only, not compile a Win64 UE game.
cd "$HOME/KindredLabs/AI-Crawl"
git pull --ff-only
python Tools/VerifyEconomyAndProjection.py
node scripts/verify-stratacrawl-native.mjs
```

Release acceptance requires a **real** UE5.8 Shipping BuildCookRun success,
valid package inventory and signature, an executable/installer verified on
the StrataCast station, input/combos/boss kill/sector advance and save reload
playthrough, and actual GPU FPS + network/YouTube receipts. Not accomplished
merely by these source checks.

If no Windows/Unreal-capable runner is online, neither SentinelX nor Termux
can supply a proven Win64 native game executable. GitHub Actions CI may also
be blocked by the GitHub account billing restriction. Never publish a source
validation receipt as a playable or signed native release.
