// Source-bound native integration gate. UE C++ compile, cook and playtest are separate.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';

const path = 'clients/unreal/KinnullGame/';
const source = (file) => readFileSync(path + file, 'utf8');
const h = source('Source/KinnullGame/Public/StrataCrawlSystems.h');
const cpp = source('Source/KinnullGame/Private/StrataCrawlSystems.cpp');
const ph = source('Source/KinnullGame/Public/KinnullNativePawn.h');
const pawn = source('Source/KinnullGame/Private/KinnullNativePawn.cpp');
const mode = source('Source/KinnullGame/Private/KinnullNativeGameMode.cpp');
const build = source('Source/KinnullGame/KinnullGame.Build.cs');
const project = JSON.parse(source('KinnullGame.uproject'));
assert.equal(project.EngineAssociation, '5.8');
assert.ok(project.Modules.some(m => m.Name === 'KinnullGame' && m.Type === 'Runtime'));
for (const module of ['CoreUObject', 'Engine', 'UMG', 'Slate', 'SlateCore', 'Json', 'JsonUtilities'])
  assert.ok(build.includes('"' + module + '"'), 'Missing module ' + module);
for (const symbol of ['UStrataCrawlSaveSubsystem', 'UStrataCrawlVisualComponent',
  'UStrataCrawlHUDWidget', 'FStrataCrawlMasterSave', 'FStrataCrawlGear',
  'EStrataCrawlAuthority', 'EStrataCrawlRarity'])
  assert.ok(h.includes(symbol), 'Missing native contract ' + symbol);
for (const key of ['RiderLevel', 'CurrentXP', 'ReclaimedKINNULLShards',
  'LiberatedSectors', 'UnlockedSkillNodes', 'UnlockedInventory', 'EquippedItemId',
  'DiscoveredLoreIds', 'LastSafeWorldLocation'])
  assert.ok(h.includes(key), 'Missing save payload field ' + key);
for (const fn of ['SaveMasterState', 'LoadMasterState', 'SetOverclock',
  'SetEntropyHeat', 'SetActiveRelic', 'UpdateCombo', 'UpdateAuthority',
  'ShowRelic', 'RarityColor'])
  assert.ok(cpp.includes('::' + fn + '('), 'Missing implementation ' + fn);
for (const ref of ['StrataCastMasterSave.json', '.tmp', '.bak',
  'JsonObjectStringToUStruct', 'UStructToJsonObjectString',
  'ForceUTF8WithoutBOM', 'Files.Move', 'FMath::IsFinite'])
  assert.ok(cpp.includes(ref), 'Missing validated recovery operation ' + ref);
for (const key of ['RiderRelicEmissiveColor', 'StrataSkyHorizonColor',
  'RelicAuraIntensity', 'DesperationVignetteIntensity', 'SpeedLinesOpacity',
  'EntropyFogDensity', 'OverclockNormalized'])
  assert.ok(cpp.includes(key), 'Missing MPC integration ' + key);
assert.match(cpp, /WidgetTree->ConstructWidget<UBorder>/);
assert.match(cpp, /FindComponentByClass<UPostProcessComponent>/);
assert.match(cpp, /CreateDynamicMaterialInstance/);
assert.match(cpp, /GenesisPrimePulse/);
assert.match(cpp, /CrimsonEmissiveIntensity/);
assert.match(cpp, /PrismaticShiftSpeed/);
for (const fn of ['SubmitAIMovement', 'SubmitAIAction', 'SetControlAuthority',
  'GrantStrataRelic', 'EquipStrataRelic', 'GetRelicDamageMultiplier',
  'GetRelicCooldownReduction', 'NotifyCombatDamage', 'TryInitializeStrataHUD'])
  assert.ok(pawn.includes('::' + fn + '('), 'Missing wired pawn function ' + fn);
assert.match(pawn, /InputAuthority == EStrataCrawlAuthority::AIAutonomous/);
assert.match(ph, /LastAIMovementUpdateTime/);
assert.match(pawn, /GetTimeSeconds\(\) - LastAIMovementUpdateTime > MaxAIMovementAge/);
assert.match(pawn, /CreateDefaultSubobject<UPostProcessComponent>/);
assert.match(pawn, /CreateWidget<UStrataCrawlHUDWidget>/);
assert.match(mode, /Target->IsBoss\(\) && Target->IsDefeated\(\)/);
assert.match(mode, /Player->NotifyCombatDamage\(Applied\)/);
assert.match(mode, /Player->GrantStrataRelic\(Prime\)/);
assert.match(mode, /Player->GetRelicDamageMultiplier\(\)/);
assert.match(mode, /Player->GetRelicCooldownReduction\(\)/);
for (const fragment of ['StrataProgressionAndLoot.h', 'StrataChronicleSubsystem.h',
  'StrataDualInputRouter.h', 'AICRAWL_API'])
  assert.ok(!h.includes(fragment) && !cpp.includes(fragment), 'Missing class dependency still referenced: ' + fragment);
const directorHeader = source('Source/KinnullGame/Public/StrataCrawlProgressionDirector.h');
const directorCpp = source('Source/KinnullGame/Private/StrataCrawlProgressionDirector.cpp');
const abilityHeader = source('Source/KinnullGame/Public/StrataProgressionComponent.h');
const abilityCpp = source('Source/KinnullGame/Private/StrataProgressionComponent.cpp');
const input = source('Config/DefaultInput.ini');
for (const id of ['SKILL_OVERCLOCK_CAP','SKILL_SYMBIOTE_SYNC','SKILL_DESPERATION_EDGE',
  'SKILL_SW08_SYNTHESIS','SKILL_ENTROPY_HARVEST','SKILL_GENESIS_AVATAR'])
  assert.ok(directorCpp.includes(id), 'Missing skill catalog node ' + id);
for (const method of ['RecordSectorElimination','CompleteSectorBoss','TryPurchaseSkillNode',
 'SetOfflinePatrolEnabled','ClaimOfflinePatrol','SpawnSectorEncounter'])
  assert.ok((directorCpp + mode).includes('::' + method + '('), 'Missing native gameplay method ' + method);
for (const method of ['TrainAbility','GetEffectiveAbilityPower','ExportProgressionJson',
  'ImportProgressionJson','SetAbilityEnvironmentSensitive'])
  assert.ok(abilityCpp.includes('::' + method + '('), 'Missing ability method ' + method);
assert.match(abilityHeader, /FStrataCrawlAbilitySnapshot/);
assert.match(directorHeader, /DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams/);
assert.match(mode, /CampaignDirector->RecordSectorElimination\(\)/);
assert.match(mode, /CampaignDirector->CompleteSectorBoss\(\)/);
assert.match(mode, /SpawnSectorEncounter\(\)/);
for (const key of ['PurchaseSkill1','PurchaseSkill2','PurchaseSkill3',
  'PurchaseSkill4','PurchaseSkill5','PurchaseSkill6','PatrolToggle','PatrolClaim'])
  assert.ok(input.includes('ActionName="' + key + '"') &&
    pawn.includes('TEXT("' + key + '")'), 'Missing game control ' + key);
assert.match(pawn, /PersistentAbilityProgression->ApplyTrainingInMemory/);
assert.match(abilityCpp, /bool UStrataProgressionComponent::ApplyTrainingInMemory/);
assert.match(pawn, /SKILL_ENTROPY_HARVEST/);
assert.match(pawn, /SKILL_SYMBIOTE_SYNC/);
assert.match(pawn, /SKILL_DESPERATION_EDGE/);
assert.match(pawn, /SKILL_GENESIS_AVATAR/);
assert.match(pawn, /SKILL_SW08_SYNTHESIS/);
assert.match(pawn, /SKILL_OVERCLOCK_CAP/);
assert.match(pawn, /NativeTacticalDecision\(\)/);
assert.match(pawn, /TActorIterator<AKinnullCombatEnemy>/);
assert.match(pawn, /NextNativeTacticalDecisionTime = Now \+ 0\.25f/);
assert.match(pawn, /CycleControlAuthority\(\)/);
assert.match(pawn, /LastExternalAIMovementTime/);
assert.ok(input.includes('ActionName="ToggleCoPilot"'));
assert.ok(input.includes('Key=F8'));
assert.ok(input.includes('Key=Gamepad_Special_Left'));
const enemy = source('Source/KinnullGame/Private/KinnullCombatEnemy.cpp');
const enemyH = source('Source/KinnullGame/Public/KinnullCombatEnemy.h');
for (const title of ['The Foundry Warden', 'The Cryo Custodian',
  'The Neural Overseer', 'The Entropy Devourer', 'The KINNULL Core Sovereign'])
  assert.ok(enemy.includes(title), 'Missing distinct native guardian: ' + title);
assert.match(enemy, /BossPhase = NewPhase/);
assert.match(enemy, /HealthFraction\(\) <= 0\.30f/);
assert.match(enemy, /BurstTimer = BossPhase == 3/);
assert.match(enemyH, /int32 GetBossPhase\(\) const/);
assert.match(mode, /StrataHUD->UpdateCampaign\(/);
assert.match(mode, /BossName = Enemy->GetBossName\(\)/);
assert.match(cpp, /void UStrataCrawlHUDWidget::UpdateCampaign\(/);
for (const text of ['Txt_CampaignSector', 'Txt_ScrapBalance', 'Txt_GuardianStatus'])
  assert.ok(cpp.includes(text), 'Missing native HUD element ' + text);
const streamScript = readFileSync('scripts/Start-AICrawlStrataCastLive.ps1','utf8');
for (const text of ['stratacast-native-game.mjs','youtube-live.mjs',
  'verify --root', 'Start-Process -FilePath', '--record', '--confirm-live',
  'AutoReconnect', 'SignedManifest', 'YOUTUBE_STREAM_KEY'])
  assert.ok(streamScript.includes(text), 'Missing verified native live path: '+text);
assert.ok(!streamScript.includes('live:arc:termux'),
  'Native game must never launch the ARC puzzle stream');
assert.match(streamScript, /while \(Get-Process -Id \$game.Id/);
const signingScript = readFileSync('scripts/Sign-KinnullForStrataCast.ps1','utf8');
assert.match(signingScript, /GameVersion/);
assert.match(signingScript, /Sort-Object/);
assert.match(mode, /void AKinnullNativeGameMode::ApplySectorAtmosphere\(/);
assert.match(mode, /ApplySectorAtmosphere\(Sector\)/);
const releaseScript = readFileSync('scripts/Release-AICrawlStrataCast.ps1', 'utf8');
for (const step of ['Build-KinnullNative.ps1','Sign-KinnullForStrataCast.ps1',
 'Configuration Shipping','Get-FileHash','signed = $false','signedManifest',
 'install --root', 'Start-AICrawlStrataCastLive.ps1', 'GameVersion = $version',
 'installed.packageRoot', 'installed.manifestPath'])
 assert.ok(releaseScript.includes(step), 'Missing signed UE shipping release step '+step);
console.log('STRATACRAWL_NATIVE_SOURCE_CONTRACT_PASS: KINNULL five-sector, five-phase guardian variants, gameplay HUD, signed-native YouTube archive and source contracts');
console.log('NOTE: this does not prove Unreal 5.8 compilation, gameplay FPS, or signed packaging.');
