# AI Crawl / KINNULL — Grant Evidence and Zero-Match Funding Brief
**Prepared December 4, 2026 · Kindred Labs / StrataCast**

## Accurate pitch (provisional)

AI Crawl: KINNULL is an Unreal Engine 5.8 action-game project from Kindred Labs, designed as an independent native exclusive for the StrataCast digital game console. Its existing native C++ prototype contains an Awakening mission with movement, hostile encounters, real enemy damage, possession and progression mechanics. Ongoing native integration adds a StrataCast HUD, a Prismatic Crimson Genesis Prime gear system, a post-mission five-stage combat progression loop, human/AI/hybrid controls, and local persistent character mastery.

The project explores a player-directed progression system in which the original KINNULL campaign and a separate, persistent abilities/relic economy coexist with tactical autonomous assistance. Grant funding would support the first fully compiled and playtested native release, licensed audiovisual production, QA, accessibility, performance profiling, packaging and community-facing presentation.

## Evidence presently available

- Main repository: https://github.com/KindredKJ/AI-Crawl
- Native integration source: https://github.com/KindredKJ/AI-Crawl/pull/44
- Coordinated Capacitor 8 migration: https://github.com/KindredKJ/AI-Crawl/pull/40
- Native source contract checks and reproducible builder/signing scripts in the codebase.
- Distinct browser and native Unreal project implementations. Browser gameplay does **not** establish native Unreal performance.
- Unreal project EngineAssociation is 5.8. Source-level contract inspection has passed; a full Unreal toolchain compile has **not** yet been observed.
- Native performance footage, actual signed StrataCast package, 15-minute playthrough, five distinct authored environments and complete art/VFX are **not yet demonstrated**.

## Grant targets and eligibility verification

1. **.TECH No Excuses Fund**: official program information at https://noexcuses.get.tech/ . Its December 15, 2026 application deadline requires a functioning product whose *primary website* is hosted on a .tech domain; a generic .ai site or simple redirect is insufficient. Confirm the current intake and conditions before applying. Do not claim domain eligibility without an actual working .tech product site.
2. **Epic MegaGrants**: https://www.unrealengine.com/megagrants . Unreal-based native game development is relevant; **do not claim January 12, 2027 as a confirmed official opening date** without a newly announced 2027 schedule.
3. **NSF SBIR/STTR**: https://seedfund.nsf.gov/ . A separate high-risk R&D proposal around measurable on-device AI/game-agent infrastructure is stronger than requesting ordinary content-production funding. Federal registrations and solicitations must be checked before submitting.
4. **Colorado OEDIT Advanced Industries**: do not submit an unfunded application when its 2:1 cash contribution cannot be documented; seek verified zero-match routes first.

## Suggested funding use (planning assumptions, not awards)

For a **$50,000 proposed development grant**, model a budget of:
- $15,000 — outsourced licensed 3D environments, animation and VFX.
- $10,000 — native engine-compatible build hardware/toolchain, test devices and QA.
- $8,000 — original music, dialogue, sound editing and accessibility.
- $7,000 — gameplay/UI polish, input and system integration.
- $5,000 — reproducible packaging, signing, content distribution and deployment.
- $5,000 — tester recruitment, promotional video and community demo production.

These figures are proposed spending allocations, not existing revenue, cash reserves or grant commitments.

## Real gameplay demo acceptance

Capture an **unedited actual native Unreal build** showing: initial KINNULL mission interaction; live combat and enemy defeat; HUD overclock/combo; F8 switch between Human, Hybrid and AI; Genesis Prime relic on a genuine boss kill; saved gear/XP after process restart; and a second native gameplay session. Log the exact executable SHA-256, game commit, machine GPU/CPU, resolution, rendering FPS, build toolchain and native gameplay duration.

Create a separate optional narrated 3-minute application trailer from that verified footage. Never manufacture 4K, fixed 120 FPS, Lumen/Nanite or fully autonomous AI claims from source code alone.

## Current immediate blockers

- GitHub Actions runner startup is blocked by an account billing restriction; code tests cannot produce GitHub green checks until it is resolved.
- Both existing SentinelX hosts are enrolled but offline.
- A licensed Windows Unreal Engine 5.8 build environment, shipping cook, signing credentials and physical playtests remain necessary for an installable native product.

This brief is suitable as an accurate application preparation source, **not** proof that the game is already commercially released.
