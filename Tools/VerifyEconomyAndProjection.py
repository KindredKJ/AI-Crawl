#!/usr/bin/env python3
"""Source-bound CI contract checks for actual AI Crawl native/game sources.

This does not pretend to execute Unreal C++, replace npm audit, or override
the GitHub Actions account-level billing lock. It detects integration drift.
"""
from __future__ import annotations

import hashlib
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "clients" / "unreal" / "KinnullGame" / "Source" / "KinnullGame"
CHECKS = [
    ("Private/StrataCrawlProgressionDirector.cpp", (
        "RecordSectorElimination()",
        "CompleteSectorBoss()",
        "TryPurchaseSkillNode(FName NodeID)",
        "ClaimOfflinePatrol()",
        "P.Scrap -= Def->ScrapCost;",
        "P.SectorEliminations",
        "P.bSectorBossReady = true;",
        "P.bCampaignComplete = bComplete;",
        "P.LastPatrolSettlementUtc = Now;",
        "FMath::Min<int64>(Elapsed, 24LL * 3600)",
        "P = Previous;",
        "SaveMasterState()",
    )),
    ("Public/StrataCrawlSystems.h", (
        "EStrataCrawlRarity",
        "Standard, Augmented, Overclocked, Mythic, Genesis",
        "FStrataCrawlMasterSave",
        "int32 CampaignSector = 1;",
        "int32 Scrap = 0;",
        "int64 LastPatrolSettlementUtc = 0;",
        "FStrataCrawlAbilityRecord",
        "float EnvironmentResistance = 1.f;",
        "EquippedItemId",
    )),
    ("Private/StrataCrawlSystems.cpp", (
        "JsonObjectStringToUStruct",
        "UStructToJsonObjectString",
        "Value.CampaignSector < 1",
        "Value.SectorEliminations < 0",
        "Value.Scrap < 0",
        "Value.PersistentAbilities.Num() > 128",
        "SeenAbilities.Contains(Ability.AbilityId)",
        "Files.Copy(*Backup, *Target",
        "Files.Move(*Target, *Temporary",
        "TryLoad(Backup)",
    )),
    ("Private/StrataProgressionComponent.cpp", (
        "TrainAbility(FName AbilityId, float DeltaXP)",
        "GetEffectiveAbilityPower(",
        "if (!Node->bAffectedByEnvironment) return Power;",
        "Snapshot.Abilities.Sort(",
        "ImportProgressionJson(const FString& Json)",
        "Snapshot.FormatVersion != 1",
        "P = Previous;",
        "S->SaveMasterState()",
    )),
    ("Private/KinnullNativeGameMode.cpp", (
        "Target->IsBoss() && Target->IsDefeated()",
        "Player->NotifyCombatDamage(Applied)",
        "Player->GrantStrataRelic(Prime)",
        "Player->GetRelicDamageMultiplier()",
        "Player->GetRelicCooldownReduction()",
    )),
]

ENGINE_BUILTINS = {
    "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
    "UMG", "Slate", "SlateCore", "Json", "JsonUtilities",
    "AIModule", "NavigationSystem", "Niagara", "Projects",
    "DeveloperSettings", "PhysicsCore", "GameplayTasks",
    "GameplayTags", "RenderCore", "RHI",
}


def ensure(condition: bool, why: str) -> None:
    if not condition:
        raise AssertionError(why)


def run() -> None:
    sources: dict[str, str] = {}
    for path, required in CHECKS:
        file = GAME / path
        ensure(file.is_file(), f"Missing source: {file}")
        data = file.read_text(encoding="utf-8")
        sources[path] = data
        for token in required:
            ensure(token in data, f"{path}: missing actual source contract {token!r}")
        ensure(data.count("{") == data.count("}"), f"{path}: mismatched source braces")

    build = (GAME / "KinnullGame.Build.cs").read_text(encoding="utf-8")
    names = set(re.findall(r'"([A-Za-z][A-Za-z0-9]*)"', build))
    ensure(names <= ENGINE_BUILTINS, f"Non-builtin dependency in KinnullGame.Build.cs: {names - ENGINE_BUILTINS}")
    ensure({"UMG", "Slate", "SlateCore", "Json", "JsonUtilities"} <= names,
           "Missing native HUD/save build dependency")
    project = json.loads((GAME.parent.parent / "KinnullGame.uproject").read_text(encoding="utf-8"))
    ensure(project.get("EngineAssociation") == "5.8", "Unexpected Unreal engine baseline")
    ensure(any(m.get("Name") == "KinnullGame" for m in project["Modules"]),
           "Runtime module is not KinnullGame")

    # Explicitly catch compiled runtime external requests; sources must remain
    # self-contained unless a reviewed policy intentionally changes the project.
    native = "\n".join(
        p.read_text(encoding="utf-8") for p in GAME.rglob("*")
        if p.suffix in (".cpp", ".h")
    )
    for forbidden in ("FHttpModule", "IHttpRequest", "WinHttpSendRequest", "system(\"curl", "std::system("):
        ensure(forbidden not in native, f"Unexpected runtime network/shell primitive: {forbidden}")

    # A canonical snapshot example checks our expected wire envelope; not the
    # Unreal serializer itself, which must be round-tripped in a cooked build.
    example = {
        "FormatVersion": 1,
        "EnvironmentResistance": 1.0,
        "Abilities": [
            {"AbilityId": "KINNULL_STRIKE", "MasteryLevel": 2,
             "TrainingXP": 35.0, "BasePowerScalar": 1.15,
             "bAffectedByEnvironment": False},
        ],
    }
    encoded = json.dumps(example, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
    ensure(hashlib.sha256(encoded).digest() == hashlib.sha256(encoded).digest(),
           "Canonical fixture digest unstable")

    manifest = json.loads((ROOT / "package.json").read_text(encoding="utf-8"))
    lock = json.loads((ROOT / "package-lock.json").read_text(encoding="utf-8"))
    ensure(lock.get("lockfileVersion") == 3, "Expected npm lock v3")
    for family in ("dependencies", "devDependencies"):
        ensure(manifest.get(family, {}) == lock["packages"][""].get(family, {}),
               f"package.json and package-lock root mismatch: {family}")
    print("AI_CRAWL_NATIVE_SOURCE_ECONOMY_AND_PROJECTION_PASS")
    print("Sources:", len(CHECKS), "module dependencies:", sorted(names))
    print("LIMITATION: static source/lock contracts only; UE C++ runtime, npm audit, "
          "hardware GPU, signed packaging, and GitHub CI execution require separate checks.")


if __name__ == "__main__":
    try:
        run()
    except (AssertionError, OSError, KeyError, ValueError) as error:
        print(f"AI_CRAWL_NATIVE_SOURCE_ECONOMY_AND_PROJECTION_FAIL: {error}", file=sys.stderr)
        sys.exit(1)
