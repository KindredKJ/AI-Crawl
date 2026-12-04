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


## Native five-sector gauntlet and skill controls

The original KINNULL Awakening map, puzzle/host mechanics, boss and campaign save remain intact. After completing Awakening, a second phase uses the real existing combat enemy actor in five progressively harder sector stages. Each stage requires genuine enemy eliminations (12, 18, 25, 32 and 40) to summon its guardian; only defeating that spawned guardian advances the saved stage. This is **a five-stage progression loop using the existing facility arena**, not five separately authored open-world maps.

Player controls after unlocking the available combat and earning scrap:

- **1–6:** buy six skill nodes when sufficient in-game scrap is saved.
- **P:** enable or disable capped offline patrol accrual.
- **O:** claim accrued in-game scrap after at least two minutes elapsed.
- Existing **WASD, E, F, Space, left mouse button and dodge** bindings remain active.

Actual skill effects: increased overclock cap; longer co-pilot input freshness window; additional damage at critical hull; AI-assisted strike damage; extra scrap on valid hits; and additional Genesis relic weapon damage. The skill tree is stored in the same versioned StrataCast JSON save; purchasing a skill deducts in-game scrap and commits atomically as one save operation.

The offline patrol timer is not a continuously running AI process. It performs a bounded (maximum 24-hour) elapsed-time calculation against a persisted UTC timestamp when the player returns, paying **game-only scrap**, never live currency or transferable tokens. It cannot be funded by supplying arbitrary hours, and repeated claims do not duplicate payouts. No virtual item is issued for an unverified simulated loot opportunity.

The persistent ability component trains the KINNULL_STRIKE ability only after actual successful enemy hits, supports mastery and deterministic sorted JSON ability export, and allows per-ability weather sensitivity with an environment resistance value. Import validates a versioned bounded snapshot before changing saved game state.

## Reproducible signed build

On a Windows host with Unreal Engine 5.8, Node/npm, Python and owner-held StrataCast signing keys:

    pwsh -File .\scripts\Release-AICrawlStrataCast.ps1 -StrataCastRoot C:\KindredLabs\StrataCast

This invokes the actual KinnullGame UE native builder in **Shipping** mode, produces a per-file SHA-256 manifest with the Git commit, and then invokes Sign-KinnullForStrataCast.ps1 for cryptographic signature creation and signature verification. File hashes alone do not constitute a signed package.

CI additionally runs Tools/VerifyEconomyAndProjection.py, which checks real source and dependency-lock contracts. It is not an alternative to Unreal Engine compilation, actual signature verification, npm audit or a playable native build.

## Outstanding ship gates

Unreal 5.8 compile/cook/package; actual physical controller playtest; in-game sector/boss and skill progression walkthrough; saverestore fault testing; signing keys on the authorized machine; verified StrataCast install/launch and video FPS; original five distinct art environments and production VFX/audio; and successful GitHub Actions jobs. GitHub runner startup remains blocked by the account billing restriction; SentinelX's enrolled hosts have remained offline.
