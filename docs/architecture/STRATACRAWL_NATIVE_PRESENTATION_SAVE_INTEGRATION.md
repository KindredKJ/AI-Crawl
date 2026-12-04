# StrataCast × AI Crawl: Native Visual, HUD, Relic, Control and Save Integration

Target: Unreal Engine 5.8, the existing KinnullGame runtime module. No second AICrawl C++ module.

## Native implementation

- StrataCrawlSystems.h/.cpp: five rarity tiers and Prismatic Crimson Genesis relic color, programmatic UMG HUD, overclock/desperation/entropy parameter output, native postprocess fallback and JSON progression serialization.
- KinnullNativePawn: real successful-hit combo/XP updates, persisted levels/gear/lore, AI/human/hybrid control, live HUD and postprocess.
- KinnullNativeGameMode: real existing firewall guardian defeat grants the uniquely identified Genesis Prime relic. Actual combat wave drives the entropy display. The equipped Genesis Prime relic is saved and contributes 1.25x weapon damage and 10% cooldown reduction for subsequent native attacks.
- KinnullGame.Build.cs: UMG, Slate, SlateCore, Json and JsonUtilities are built-in Unreal modules.
- Source-only test: npm run test:native-source, also integrated into Verify CI.

## Materials and authoring

Optional Material Parameter Collection asset: /Game/Materials/MPC_StrataVisuals.

Scalar fields: OverclockNormalized, SpeedLinesOpacity, DesperationVignetteIntensity, EntropyFogDensity, RelicAuraIntensity.

Vector fields: RiderRelicEmissiveColor and StrataSkyHorizonColor.

Assign the collection on the pawn StrataVisualPresentation component. Material graphs must consume these parameters to render emissive auras or environmental shifts. Without an authored collection, bloom/vignette updates and the programmatic native UMG presentation still work. The UMG HUD does not require creating a Widget Blueprint.

## Player and AI input

SetControlAuthority selects HumanOnly, AIAutonomous and HybridCoPilot.

SubmitAIMovement accepts a bounded XY movement frame. SubmitAIAction allows only the existing legal tokens: Interact, Predict, ToggleDepth, Fire, Dodge and NewRun. HumanOnly ignores external AI commands; AI-only ignores direct player controls; hybrid allows both. This interface requires a separate authorized AI policy to supply action commands and does not itself constitute a trained player.

## Persistence

Progression, equipped relic identity, gear (including all five rarity tiers), shards, skills, liberated sectors, discovered lore and position use Saved/StrataCast/StrataCastMasterSave.json, format v1. Invalid JSON or out-of-range values are rejected. Writes use a same-directory temporary file and preserve a previous complete .bak file for recovery.

The existing KINNULL001_Local native USaveGame continues to own the canonical mission phase/host/core-vector save. The progression serializer is not yet a single atomic transaction containing that campaign save. Filesystem replacement and backup recovery are not a universal power-loss durability guarantee.

## Release acceptance

On a compatible Windows machine with Unreal Engine 5.8 installed, from the repository root:

    npm ci
    npm run test:native-source
    pwsh -File .\scripts\Launch-AICrawlNative.ps1

Test real controller movement and AI/human authority changes; actual combat hits and XP; real boss defeat and single Genesis reward; UMG/postprocess presentation; three save/reload cycles and recovery from bad primary JSON; no regression of existing native campaign saves; successful native compile/cook/package; executable hash, playable capture, and measured frame times.

Source-level checks do not establish a successful Unreal compile, packaged build, playable full campaign or FPS. Both SentinelX enrolled hosts are currently offline, and GitHub Actions jobs are prevented from starting by a billing restriction.
