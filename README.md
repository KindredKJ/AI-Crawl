# AI Crawl — Kindred Labs

**AI Crawl is a first-party game and AI-inhabited world product for the StrataCast console.** StrataCast owns the console, rendering/runtime contracts, content loading, and shared world infrastructure; this repository owns the AI Crawl game's campaigns, player experience, content, and native game project. Genesis is a separate StrataCast-native title/world, not an alternative console.

This repository currently contains both a browser-playable prototype and a **source-authored Unreal Engine 5.8 native game**. They are not the same level of release readiness.

## Release reality

| Capability | Evidence-based current status |
| --- | --- |
| Browser KINNULL // AWAKENING | Playable local 13×9 tactical/turn-based opening mission with WASD/touch, CCTV scan, gate hack, host possession, prediction and escape, with unit tests and local saves |
| Browser Kinnull Acts II–V | Authored choice-driven tactical narrative; not real-time Unreal levels |
| Native Kinnull Awakening | UE 5.8 C++ pawn, GameMode, runtime facility, HUD, combat, save and camera-beat source present; **no verified packaged UE run or completed playthrough** |
| Native scene startup | `clients/unreal/KinnullGame/Content/Python/create_kinnull_map.py` creates/preserves the actual Awakening .umap and its first PlayerStart; native compilation required |
| Native package from Windows | `scripts/Launch-AICrawlNative.ps1` runs guarded BuildCookRun, locates the real executable, records SHA-256 and launches it; must be executed on a Windows UE 5.8 machine |
| StrataCast install/launch handoff | `scripts/Sign-KinnullForStrataCast.ps1` signs/verifies a **real built package** using the external console's `stratacast-native-game.mjs`; full downloadable paid store, distribution and installation not yet verified |
| Public commercial release | Not certified. Requires authored assets, Unreal cook/playtest, performance/accessibility/device checks and distribution/entitlement integration |

Do not confuse a browser demo, procedural native source, a signed manifest or passing source checks with a playable shipping Unreal build.

## Browser development and tests

Prerequisites: Node.js 22+ and npm; configure any optional integration credentials in local environment files rather than committing secrets.

```sh
npm ci
npm run lint
npm test
npm run test:native-source
node scripts/check-native-opening.mjs
npm run build
npm run dev
```

Open the Vite address printed by `npm run dev` and select **Kinnull** for the browser-playable opening. Source verification checks Unreal files and gameplay boundaries but **does not** invoke the Unreal compiler.

## Native Unreal opening — Windows

Prerequisites: Unreal Engine 5.8 via Epic Games Launcher, Windows C++/MSVC build tools supported by UE 5.8, and PowerShell 7. Run these commands from the **AI-Crawl** repository root in PowerShell:

```powershell
pwsh -File .\scripts\Launch-AICrawlNative.ps1
```

If Unreal 5.8 was installed in a nonstandard location:

```powershell
pwsh -File .\scripts\Launch-AICrawlNative.ps1 -EngineRoot 'D:\Epic Games\UE_5.8'
```

The launcher invokes `scripts/Build-KinnullNative.ps1`, which compiles the native C++ module, creates the `/Game/Kinnull/Maps/Awakening` level with the Unreal Python editor plugin, attempts a cook/package, and fails with an actual error if the engine, toolchain, level, assets or executable are missing. On success, the launcher starts `KinnullGame.exe` and prints the executable hash. This command is **not** for Termux/Android Bash.

Native controls: **WASD** or left gamepad stick to move, **E** to interact/scan/hack/possess, **Space** for prediction, **F** to choose possession depth, left mouse button to fire where available, Shift to dodge, and **R** for a new run after completion.

To inspect the source-built scene in the Unreal Editor, open:
`clients/unreal/KinnullGame/KinnullGame.uproject`

## StrataCast console game handoff

A game gets its own signed identity and executable package; StrataCast remains the independent console/installer/launcher. The current signing script uses the game ID `game.kindred.aicrawl`, verifies the package hash and signature, and optionally invokes the console launcher. It does **not** charge customers, deliver a store purchase, or mint assets.

After an actual native package exists, inspect:
`scripts/Sign-KinnullForStrataCast.ps1` and the console's
`scripts/stratacast-native-game.mjs`.
They require a StrataCast checkout, publisher keys, and a compiled package.
The source of truth for paid downloads, licenses, entitlement and trusted package installation is the StrataCast console and its distribution backend—not a web-only AI Crawl page.

## Project map

- `src/game/`, `src/components/`: browser campaign state and UI.
- `clients/unreal/KinnullGame/`: Unreal Engine 5.8 game source.
- `content/kinnull/`: voice/cinematic source manifests.
- `scripts/Build-KinnullNative.ps1`: guarded native compile/cook/package.
- `scripts/Launch-AICrawlNative.ps1`: guarded native build and launch.
- `scripts/Sign-KinnullForStrataCast.ps1`: external signed console handoff.
- `docs/architecture/KINNULL_ONE_SHOT_GAME_DELIVERY.md`: native/gameplay acceptance and missing production content.
- `MASTER_BUILD_DIRECTIVE.md`, `AGENTS.md`: project architecture and ownership boundaries.

The original Google AI Studio app entry is preserved as historical context: https://ai.studio/apps/03717392-a10d-44f4-80f2-0d50ced36495. It is not the native game launcher or StrataCast storefront.
