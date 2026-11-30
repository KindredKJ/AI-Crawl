/** Source-bound opening-stage guard. This does not compile or play Unreal. */
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';

function source(path) { return readFileSync(new URL('../'+path, import.meta.url), 'utf8'); }

const config=source('clients/unreal/KinnullGame/Config/DefaultEngine.ini');
const map=source('clients/unreal/KinnullGame/Content/Python/create_kinnull_map.py');
const mode=source('clients/unreal/KinnullGame/Source/KinnullGame/Private/KinnullNativeGameMode.cpp');
const pawn=source('clients/unreal/KinnullGame/Source/KinnullGame/Private/KinnullNativePawn.cpp');
const input=source('clients/unreal/KinnullGame/Config/DefaultInput.ini');
const build=source('scripts/Build-KinnullNative.ps1');
const launch=source('scripts/Launch-AICrawlNative.ps1');
const signing=source('scripts/Sign-KinnullForStrataCast.ps1');
const mission=source('src/game/kinnullMission.ts');

assert.match(config,/GameDefaultMap=\/Game\/Kinnull\/Maps\/Awakening/);
assert.match(config,/EditorStartupMap=\/Game\/Kinnull\/Maps\/Awakening/);
assert.match(config,/GlobalDefaultGameMode=\/Script\/KinnullGame\.KinnullNativeGameMode/);
assert.match(map,/LevelEditorSubsystem/);
assert.match(map,/EditorActorSubsystem/);
assert.match(map,/PlayerStart/);
assert.match(map,/SPAWN_POSITION\s*=\s*unreal\.Vector\(440\.0,\s*440\.0,\s*145\.0\)/);
assert.match(map,/save_current_level\(\)/);
assert.match(map,/KINNULL_NATIVE_ENTRY_OK/);
assert.match(mode,/void AKinnullNativeGameMode::BeginPlay\(\)/);
assert.match(mode,/GetAllActorsOfClass\(this, APlayerStart::StaticClass\(\), ExistingStarts\)/);
assert.match(mode,/if \(ExistingStarts.IsEmpty\(\)\)/);
assert.match(mode,/GenerateFacility\(\);/);
assert.match(mode,/PlayVoiceCue\(TEXT\("VO_KINNULL_AWAKEN"\)\)/);
assert.match(mode,/void AKinnullNativeGameMode::Interact\(/);
assert.match(mode,/EKinnullObject::Camera/);
assert.match(mode,/Player->PlayCinematicBeat\(0\)/);
assert.match(mode,/State->Phase\s*=\s*EKinnullPhase::Containment/);
assert.match(pawn,/AutoPossessPlayer\s*=\s*EAutoReceiveInput::Player0/);
assert.match(pawn,/UFloatingPawnMovement/);
assert.match(pawn,/SetupPlayerInputComponent/);
assert.match(pawn,/PlayCinematicBeat\(int32 Beat\)/);
for(const control of ['MoveForward','MoveRight','Interact','Predict','ToggleDepth']) {
  assert.ok(input.includes('Name="'+control+'"'), 'Missing opening control '+control);
}
for(const command of ['-ExecutePythonScript=$mapScript','BuildCookRun','Kinnull']) {
  assert.ok(build.includes(command), 'Missing guarded native package step '+command);
}
for(const command of ['Build-KinnullNative.ps1','KinnullGame.exe','Start-Process','Get-FileHash','UseExistingPackage']) {
  assert.ok(launch.includes(command), 'Missing launch evidence '+command);
}
assert.match(signing,/--game-id","game\.kindred\.aicrawl"/);
assert.match(mission,/KINNULL_MISSION_VERSION\s*=\s*'kinnull\.awakening\/v1'/);
assert.match(mission,/function createKinnullMission\(/);
console.log('KINNULL OPENING SOURCE PASS: map/player start, runtime mission, inputs, camera beat, UAT builder, signed StrataCast handoff.');
console.log('LIMITATION: UE 5.8 Editor/Win64 cook, controller playthrough, packaged app and console installation are NOT verified.');
