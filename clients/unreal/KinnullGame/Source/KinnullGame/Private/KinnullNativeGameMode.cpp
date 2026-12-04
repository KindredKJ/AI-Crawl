#include "KinnullNativeGameMode.h"
#include "StrataCrawlProgressionDirector.h"
#include "KinnullNativePawn.h"
#include "KinnullCombatEnemy.h"
#include "Sound/SoundBase.h"
#include "KinnullNativeHUD.h"
#include "KinnullPropActor.h"
#include "Engine/Engine.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"
#include "Components/LightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"

namespace Kinnull
{
    constexpr int32 Width = 13;
    constexpr int32 Height = 9;
    constexpr float CellSize = 220.f;
    constexpr TCHAR Slot[] = TEXT("KINNULL001_Local");
    const int32 AxisCounts[7] = { 12, 10, 9, 8, 8, 8, 9 };
}

AKinnullNativeGameMode::AKinnullNativeGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    DefaultPawnClass = AKinnullNativePawn::StaticClass();
    HUDClass = AKinnullNativeHUD::StaticClass();
    PlayerControllerClass = APlayerController::StaticClass();
}

FVector AKinnullNativeGameMode::Grid(int32 X, int32 Y, float Z)
{
    return FVector(X * Kinnull::CellSize, Y * Kinnull::CellSize, Z);
}

void AKinnullNativeGameMode::ResetToInitialState()
{
    State = NewObject<UKinnullNativeSaveGame>(this);
    State->CoreVector.Init(100.0f, 64);
    State->LastPlayerLocation = Grid(2, 2, 120.f);
    EventCounter = 0;
    bPredictionArmed = false;
    bRequestedRecursive = false;
    bRestoredPosition = false;
}

void AKinnullNativeGameMode::LoadSavedState()
{
    ResetToInitialState();
    if (!UGameplayStatics::DoesSaveGameExist(Kinnull::Slot, 0)) return;
    UKinnullNativeSaveGame* Candidate = Cast<UKinnullNativeSaveGame>(
        UGameplayStatics::LoadGameFromSlot(Kinnull::Slot, 0));
    if (!Candidate || Candidate->FormatVersion != 1 ||
        Candidate->CoreVector.Num() != 64 ||
        Candidate->HighestBand < 0 || Candidate->HighestBand > 4 ||
        Candidate->EventCount < 0 || Candidate->EventCount > 200000 ||
        (!FMath::IsFinite(Candidate->LastPlayerLocation.X) ||
         !FMath::IsFinite(Candidate->LastPlayerLocation.Y) ||
         !FMath::IsFinite(Candidate->LastPlayerLocation.Z)) ||
        Candidate->LastPlayerLocation.Z < 0 ||
        Candidate->LastPlayerLocation.X < Kinnull::CellSize ||
        Candidate->LastPlayerLocation.X > 11 * Kinnull::CellSize ||
        Candidate->LastPlayerLocation.Y < Kinnull::CellSize ||
        Candidate->LastPlayerLocation.Y > 7 * Kinnull::CellSize)
    {
        Notice(TEXT("Saved Kinnull state rejected; starting a new local run."), FColor::Yellow);
        return;
    }
    for (float Value : Candidate->CoreVector)
        if (!FMath::IsFinite(Value) || Value < 0 || Value > 100) return;
    if (Candidate->Focus < 0 || Candidate->Focus > 6 ||
        Candidate->Hull < 0 || Candidate->Hull > 5 ||
        !FMath::IsFinite(Candidate->ForeignDensity) ||
        Candidate->ForeignDensity < 0 || Candidate->ForeignDensity > 100 ||
        static_cast<uint8>(Candidate->Phase) > 4 ||
        static_cast<uint8>(Candidate->Host) > 2)
        return;
    State = Candidate;
    EventCounter = State->EventCount;
}

void AKinnullNativeGameMode::SaveProgress()
{
    if (!State) return;
    State->EventCount = ++EventCounter;
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        if (APawn* Pawn = PC->GetPawn()) State->LastPlayerLocation = Pawn->GetActorLocation();
    UGameplayStatics::SaveGameToSlot(State, Kinnull::Slot, 0);
}

AKinnullPropActor* AKinnullNativeGameMode::Put(
    EKinnullObject Type, int32 X, int32 Y,
    float Z, FVector Scale, bool bBlocking)
{
    if (!GetWorld()) return nullptr;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    AKinnullPropActor* Item = GetWorld()->SpawnActor<AKinnullPropActor>(
        AKinnullPropActor::StaticClass(), FTransform::Identity, Params);
    if (Item)
    {
        Item->Initialize(Type, Grid(X, Y, Z), Scale, bBlocking);
        Props.Add(Item);
    }
    return Item;
}

void AKinnullNativeGameMode::GenerateFacility()
{
    // Layout and markers correspond to the same AI Crawl KINNULL-001 browser mission.
    // These geometry pieces are runtime proof-of-play placeholders, NOT final authored assets.
    for (int32 Y = 0; Y < Kinnull::Height; ++Y)
    {
        for (int32 X = 0; X < Kinnull::Width; ++X)
        {
            Put(EKinnullObject::Floor, X, Y, -80.f, FVector(2.19f, 2.19f, 0.3f), false);
            const bool bWall = X == 0 || Y == 0 ||
                X == Kinnull::Width - 1 || Y == Kinnull::Height - 1 ||
                (X == 6 && Y != 3) || (X == 10 && Y != 5);
            if (bWall)
                Put(EKinnullObject::Wall, X, Y, 120.f, FVector(2.2f, 2.2f, 3.5f), true);
        }
    }
    Put(EKinnullObject::Camera, 3, 2, 125.f, FVector(0.7f, 0.7f, 1.2f), false);
    Put(EKinnullObject::Relay, 4, 4, 125.f, FVector(0.9f, 0.9f, 1.2f), false);
    InnerGate = Put(EKinnullObject::InnerGate, 6, 3, 130.f,
                    FVector(2.2f, 2.2f, 3.0f), !State->bInnerGateOpen);
    Put(EKinnullObject::Maintenance, 7, 3, 100.f, FVector(0.9f), false);
    Put(EKinnullObject::Security, 9, 5, 120.f, FVector(1.3f), false);
    Put(EKinnullObject::Sentry, 8, 2, 100.f, FVector(0.85f), false);
    Put(EKinnullObject::Sentry, 8, 6, 100.f, FVector(0.85f), false);
    Put(EKinnullObject::UtilityConsole, 9, 7, 110.f, FVector(0.7f, 0.7f, 1.2f), false);
    OuterGate = Put(EKinnullObject::OuterGate, 10, 5, 130.f,
                    FVector(2.2f, 2.2f, 3.0f), !State->bOuterGateOpen);
    Put(EKinnullObject::Exit, 11, 7, 120.f, FVector(1.5f), false);

    if (State->bInnerGateOpen && InnerGate) InnerGate->OpenGate();
    if (State->bOuterGateOpen && OuterGate) OuterGate->OpenGate();

    ADirectionalLight* MainLight = GetWorld()->SpawnActor<ADirectionalLight>(
        ADirectionalLight::StaticClass(),
        FTransform(FRotator(-60.f, -40.f, 0.f), Grid(6, 4, 1600.f)));
    if (MainLight)
    {
        MainLight->GetLightComponent()->SetIntensity(8.f);
        MainLight->GetLightComponent()->SetLightColor(FLinearColor(0.2f, 0.5f, 1.0f));
    }
    for (const FIntPoint Room : { FIntPoint(3, 2), FIntPoint(8, 3), FIntPoint(9, 7) })
    {
        APointLight* Light = GetWorld()->SpawnActor<APointLight>(
            APointLight::StaticClass(),
            FTransform(FRotator::ZeroRotator, Grid(Room.X, Room.Y, 650.f)));
        if (Light)
        {
            Light->PointLightComponent->SetIntensity(6500.f);
            Light->PointLightComponent->SetAttenuationRadius(1400.f);
            Light->PointLightComponent->SetLightColor(FLinearColor(0.05f, 0.65f, 1.f));
        }
    }
}

void AKinnullNativeGameMode::BeginPlay()
{
    Super::BeginPlay();
    LoadSavedState();
    CampaignDirector = GetWorld()->SpawnActor<AStrataCrawlProgressionDirector>(
        AStrataCrawlProgressionDirector::StaticClass());
    if (!CampaignDirector)
        UE_LOG(LogTemp, Warning, TEXT("KINNULL: native sector director not available"));
    // Preserve the authored PlayerStart in /Game/Kinnull/Maps/Awakening.
    // Only create a fallback when an older manually opened map has none.
    // Spawning an additional start every run would make player placement ambiguous.
    TArray<AActor*> ExistingStarts;
    UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), ExistingStarts);
    if (ExistingStarts.IsEmpty())
    {
        GetWorld()->SpawnActor<APlayerStart>(
            APlayerStart::StaticClass(),
            FTransform(FRotator::ZeroRotator, Grid(2, 2, 145.f)));
    }
    GenerateFacility();
    if (State->Phase == EKinnullPhase::Escape) StartCombatWave(1);
    else if (State->Phase == EKinnullPhase::Complete) bCombatActivated = false;
    PlayVoiceCue(TEXT("VO_KINNULL_AWAKEN"));
    Notice(TEXT("KINNULL // AWAKENING | W A S D to move, E interact, F switch depth, Space predict."),
           FColor::Cyan);
}

float AKinnullNativeGameMode::Integrity() const
{
    if (!State || State->CoreVector.Num() != 64) return 100.f;
    float Sum = 0.f;
    for (const float Value : State->CoreVector) Sum += Value;
    return FMath::RoundToFloat(Sum / 64.f * 100.f) / 100.f;
}

FString AKinnullNativeGameMode::CurrentObjective() const
{
    if (!State) return TEXT("Loading...");
    switch (State->Phase)
    {
    case EKinnullPhase::Awakening: return TEXT("Approach CAMERA (3,2), press E: scan reality.");
    case EKinnullPhase::Containment: return TEXT("Approach RELAY (4,4), press E: disable containment.");
    case EKinnullPhase::FirstHost: return TEXT("Cross INNER GATE (6,3). Press E near MAINTENANCE (7,3) or SECURITY (9,5).");
    case EKinnullPhase::Escape:
        return State->bOuterGateOpen
        ? TEXT("Cross OUTER GATE (10,5). Reach EXIT (11,7) and press E.")
        : TEXT("Open OUTER GATE: hack CONSOLE (9,7) or recursively assimilate gate near (10,5).");
    case EKinnullPhase::Complete:
        if (CampaignDirector && !CampaignDirector->IsCampaignComplete())
            return FString::Printf(
                TEXT("AWAKENING COMPLETE | SECTOR %d/5 %s | ENEMIES %d/%d | %s"),
                CampaignDirector->GetCurrentSector(), *CampaignDirector->GetSectorName(),
                CampaignDirector->GetSectorEliminations(), CampaignDirector->GetSectorGoal(),
                CampaignDirector->IsBossReady() ? TEXT("GUARDIAN INBOUND") : TEXT("DEFEND THE FACILITY"));
        return TEXT("AWAKENING + ALL FIVE SECTORS COMPLETE. Press R to replay Awakening.");
    }
    return TEXT("Unknown phase");
}

FString AKinnullNativeGameMode::GetNativeStatus() const
{
    if (!State) return TEXT("Loading identity...");
    return FString::Printf(TEXT("IDENTITY %.2f%%  |  BAND %d  |  HOST %s  |  HULL %d  |  FOCUS %d  |  %s"),
        Integrity(), State->HighestBand,
        State->Host == EKinnullHost::Security ? TEXT("SECURITY") :
        State->Host == EKinnullHost::Maintenance ? TEXT("MAINTENANCE") : TEXT("SIGNAL"),
        State->Hull, State->Focus,
        bRequestedRecursive ? TEXT("RECURSIVE") : TEXT("SURFACE"));
}

void AKinnullNativeGameMode::Notice(const FString& Line, FColor Color) const
{
    LastNotice = Line;
    if (GEngine) GEngine->AddOnScreenDebugMessage(
        222, 8.f, Color, Line, true, FVector2D(1.25f, 1.25f));
    UE_LOG(LogTemp, Display, TEXT("KINNULL: %s"), *Line);
}

void AKinnullNativeGameMode::Erode(
    EKinnullHost Host, bool bRecursive, float Duration, float Conflict, float Resistance)
{
    if (!State || State->CoreVector.Num() != 64 || Host == EKinnullHost::Signal) return;
    const float Baseline = Host == EKinnullHost::Security ? 17.5f : 8.0f;
    const float Loss = Baseline * (bRecursive ? 1.4f : 1.0f) *
        FMath::Clamp(Duration, .5f, 2.0f) *
        FMath::Clamp(Conflict, .5f, 2.0f) *
        FMath::Clamp(Resistance, .5f, 2.0f);
    int32 Offset = 0;
    for (int32 AxisIndex = 0; AxisIndex < 7; ++AxisIndex)
    {
        for (int32 N = 0; N < Kinnull::AxisCounts[AxisIndex]; ++N)
        {
            const float Weight = .85f + ((AxisIndex * 7 + N * 3) % 7) * .05f;
            float& Value = State->CoreVector[Offset++];
            Value = FMath::Max(0.f, FMath::RoundToFloat(
                (Value - Loss * Weight) * 100.f) / 100.f);
        }
    }
    State->ForeignDensity = FMath::Min(100.f, State->ForeignDensity + Loss);
    const float OriginalCore = Integrity();
    const int32 NextBand = OriginalCore >= 85.f ? 0 : OriginalCore >= 65.f ? 1 :
        OriginalCore >= 40.f ? 2 : OriginalCore >= 20.f ? 3 : 4;
    State->HighestBand = FMath::Max(State->HighestBand, NextBand);
}

void AKinnullNativeGameMode::Possess(AKinnullNativePawn* Player, EKinnullHost Host)
{
    if (!State->bInnerGateOpen || State->Phase == EKinnullPhase::Complete)
        return;
    if (State->Host == Host && State->bRecursive == bRequestedRecursive)
    {
        Notice(TEXT("That host is already integrated at the selected depth."), FColor::Yellow);
        return;
    }
    State->Host = Host;
    State->bRecursive = bRequestedRecursive;
    State->Hull = Host == EKinnullHost::Security ? 5 : 4;
    State->Phase = EKinnullPhase::Escape;
    const float Conflict = Host == EKinnullHost::Security ? 1.1f : 1.0f;
    Erode(Host, bRequestedRecursive, 1.f, Conflict, Conflict);
    if (Player) Player->DisplayHost(true, Host == EKinnullHost::Security);
    Notice(FString::Printf(TEXT("HOST POSSESSED. Identity: %.2f%%. Band %d. Depth: %s"),
        Integrity(), State->HighestBand, bRequestedRecursive ? TEXT("RECURSIVE") : TEXT("SURFACE")));
    StartCombatWave(1);
    if (Player) Player->PlayCinematicBeat(1);
    PlayVoiceCue(TEXT("VO_KINNULL_POSSESS"));
    SaveProgress();
}

void AKinnullNativeGameMode::Interact(AKinnullNativePawn* Player)
{
    if (!Player || !State || State->Phase == EKinnullPhase::Complete) return;
    const FVector Position = Player->GetActorLocation();
    AKinnullPropActor* Nearest = nullptr;
    float Best = 255.f;
    for (AKinnullPropActor* Prop : Props)
    {
        if (!IsValid(Prop)) continue;
        if (Prop->Kind == EKinnullObject::Floor ||
            Prop->Kind == EKinnullObject::Wall ||
            Prop->Kind == EKinnullObject::Sentry) continue;
        if ((Prop->Kind == EKinnullObject::InnerGate && State->bInnerGateOpen) ||
            (Prop->Kind == EKinnullObject::OuterGate && State->bOuterGateOpen) ||
            (Prop->Kind == EKinnullObject::Camera && State->Phase != EKinnullPhase::Awakening) ||
            (Prop->Kind == EKinnullObject::Relay && State->Phase != EKinnullPhase::Containment)) continue;
        if ((Prop->Kind == EKinnullObject::Maintenance && State->Host == EKinnullHost::Maintenance) ||
            (Prop->Kind == EKinnullObject::Security && State->Host == EKinnullHost::Security)) continue;
        const float D = FVector::Dist2D(Position, Prop->GetActorLocation());
        if (D < Best)
        {
            Nearest = Prop;
            Best = D;
        }
    }
    if (!Nearest)
    {
        Notice(TEXT("No reachable interface. Approach a marker and press E."), FColor::Yellow);
        return;
    }
    switch (Nearest->Kind)
    {
    case EKinnullObject::Camera:
        if (State->Phase == EKinnullPhase::Awakening)
        {
            State->Phase = EKinnullPhase::Containment;
            Notice(TEXT("THE SIMULATION IS THE REAL WORLD. Containment protocol initiated!"));
            Player->PlayCinematicBeat(0);
            PlayVoiceCue(TEXT("VO_KINNULL_REVELATION"));
            SaveProgress();
        }
        break;
    case EKinnullObject::Relay:
        if (State->Phase == EKinnullPhase::Containment)
        {
            State->bInnerGateOpen = true;
            State->Phase = EKinnullPhase::FirstHost;
            if (InnerGate) InnerGate->OpenGate();
            Notice(TEXT("Containment relay bypassed. You can cross the inner gate."));
            SaveProgress();
        }
        break;
    case EKinnullObject::Maintenance:
        Possess(Player, EKinnullHost::Maintenance);
        break;
    case EKinnullObject::Security:
        Possess(Player, EKinnullHost::Security);
        break;
    case EKinnullObject::UtilityConsole:
        if (State->Phase == EKinnullPhase::Escape && State->Host != EKinnullHost::Signal)
        {
            State->bOuterGateOpen = true;
            if (OuterGate) OuterGate->OpenGate();
            StartCombatWave(2);
            Notice(TEXT("UTILITY OVERRIDE SUCCESS. Firewall guardian is now active."));
            SaveProgress();
        }
        break;
    case EKinnullObject::OuterGate:
        if (State->Phase == EKinnullPhase::Escape &&
            State->Host == EKinnullHost::Security && State->bRecursive &&
            !State->bOuterGateOpen)
        {
            State->bOuterGateOpen = true;
            if (OuterGate) OuterGate->OpenGate();
            StartCombatWave(2);
            Erode(EKinnullHost::Security, true, .5f, 1.2f, 1.f);
            Notice(FString::Printf(TEXT("FIREWALL ASSIMILATED. Identity %.2f%%. Band %d."),
                Integrity(), State->HighestBand));
            SaveProgress();
        }
        else Notice(TEXT("Gate is locked. Find the utility console, or assimilate with recursive security access."),
                    FColor::Yellow);
        break;
    case EKinnullObject::Exit:
        if (State->Phase == EKinnullPhase::Escape &&
            State->bOuterGateOpen && State->Host != EKinnullHost::Signal &&
            !IsCombatActive())
        {
            State->Phase = EKinnullPhase::Complete;
            Player->PlayCinematicBeat(2);
            PlayVoiceCue(TEXT("VO_KINNULL_ESCAPE"));
            Notice(FString::Printf(TEXT("AWAKENING COMPLETE. SURFACE REACHED. Core retained: %.2f%%. Band %d."),
                Integrity(), State->HighestBand), FColor::Green);
            SaveProgress();
        }
        break;
    default:
        Notice(TEXT("This system cannot be accessed yet."), FColor::Yellow);
        break;
    }
}

void AKinnullNativeGameMode::Predict()
{
    if (!State || State->Phase == EKinnullPhase::Complete || bPredictionArmed || State->Focus <= 0)
    {
        Notice(TEXT("Prediction unavailable, already armed, or focus exhausted."), FColor::Yellow);
        return;
    }
    --State->Focus;
    bPredictionArmed = true;
    Notice(FString::Printf(TEXT("PREDICTIVE OVERLAY ARMED. %d prediction charges remain."), State->Focus));
    SaveProgress();
}

void AKinnullNativeGameMode::ToggleDepth()
{
    bRequestedRecursive = !bRequestedRecursive;
    Notice(bRequestedRecursive
        ? TEXT("RECURSIVE DEPTH: stronger integration, greater irreversible identity loss.")
        : TEXT("SURFACE DEPTH: lower power and lower identity cost."));
}

void AKinnullNativeGameMode::ReactToSentries(AKinnullNativePawn* Player)
{
    if (!Player || State->Host == EKinnullHost::Signal ||
        State->Phase != EKinnullPhase::Escape) return;
    bool bUnderAttack = false;
    for (AKinnullPropActor* Prop : Props)
    {
        if (IsValid(Prop) && Prop->Kind == EKinnullObject::Sentry &&
            FVector::Dist2D(Player->GetActorLocation(), Prop->GetActorLocation()) < 285.f)
        {
            bUnderAttack = true;
            break;
        }
    }
    if (!bUnderAttack) return;
    if (bPredictionArmed)
    {
        bPredictionArmed = false;
        Notice(TEXT("PREDICTION SUCCESS: intercepted shot avoided."));
    }
    else
    {
        State->Hull = FMath::Max(0, State->Hull - 1);
        if (State->Hull > 0)
            Notice(FString::Printf(TEXT("SENTRY HIT: hull integrity %d. Use Space to predict."), State->Hull),
                   FColor::Red);
        else
        {
            Erode(State->Host, false, .5f, 1.f, 1.f);
            State->Hull = 2;
            Player->SetActorLocation(Grid(7, 4));
            Notice(TEXT("EMERGENCY EXTRACTION: host recovered with permanent foreign-code deposition."),
                   FColor::Red);
        }
    }
    SaveProgress();
}

void AKinnullNativeGameMode::StartNewRun()
{
    if (!State || State->Phase != EKinnullPhase::Complete)
    {
        Notice(TEXT("You can begin a separate new run after finishing this mission."), FColor::Yellow);
        return;
    }
    ResetToInitialState();
    if (InnerGate)
    {
        InnerGate->Mesh->SetVisibility(true);
        InnerGate->Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        InnerGate->Mesh->SetCollisionResponseToAllChannels(ECR_Block);
        InnerGate->Marker->SetVisibility(true);
    }
    if (OuterGate)
    {
        OuterGate->Mesh->SetVisibility(true);
        OuterGate->Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        OuterGate->Mesh->SetCollisionResponseToAllChannels(ECR_Block);
        OuterGate->Marker->SetVisibility(true);
    }
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        if (AKinnullNativePawn* Player = Cast<AKinnullNativePawn>(PC->GetPawn()))
        {
            Player->SetActorLocation(Grid(2, 2));
            Player->DisplayHost(false, false);
        }
    bRestoredPosition = true;
    SaveProgress();
    Notice(TEXT("NEW CAMPAIGN: clean predictive core initialized."));
}

void AKinnullNativeGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!State) return;
    APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
    AKinnullNativePawn* Player = PC ? Cast<AKinnullNativePawn>(PC->GetPawn()) : nullptr;
    if (!Player) return;
    if (!bRestoredPosition)
    {
        Player->SetActorLocation(State->LastPlayerLocation, false);
        Player->DisplayHost(State->Host != EKinnullHost::Signal, State->Host == EKinnullHost::Security);
        bRequestedRecursive = State->bRecursive;
        bRestoredPosition = true;
    }
    DodgeImmunity = FMath::Max(0.f, DodgeImmunity - DeltaSeconds);
    PlayerWeaponCooldown = FMath::Max(0.f, PlayerWeaponCooldown - DeltaSeconds);
    // The sector gauntlet begins only after the original Awakening mission is
    // complete, preserving its existing puzzle, checkpoint and escape route.
    if (State->Phase == EKinnullPhase::Complete && CampaignDirector &&
        !CampaignDirector->IsCampaignComplete())
    {
        NextSectorEncounterDelay = FMath::Max(0.f, NextSectorEncounterDelay - DeltaSeconds);
        if (NextSectorEncounterDelay <= 0.f && !IsCombatActive())
        {
            SpawnSectorEncounter();
            NextSectorEncounterDelay = 8.f;
        }
    }
    SentryTimer += DeltaSeconds;
    SaveTimer += DeltaSeconds;
    HudTimer += DeltaSeconds;
    if (SentryTimer >= 1.3f)
    {
        SentryTimer = 0;
        ReactToSentries(Player);
    }
    if (SaveTimer >= 5.0f)
    {
        SaveTimer = 0;
        State->LastPlayerLocation = Player->GetActorLocation();
        SaveProgress();
    }
    if (HudTimer >= 0.25f)
    {
        HudTimer = 0.f;
        if (CampaignDirector && State->Phase == EKinnullPhase::Complete &&
            Player->StrataHUD)
        {
            FString BossName;
            int32 BossPhase = 1;
            float BossHealth = 0.f;
            for (const AKinnullCombatEnemy* Enemy : CombatEnemies)
            {
                if (IsValid(Enemy) && Enemy->IsBoss() && !Enemy->IsDefeated())
                {
                    BossName = Enemy->GetBossName();
                    BossPhase = Enemy->GetBossPhase();
                    BossHealth = Enemy->HealthFraction();
                    break;
                }
            }
            Player->StrataHUD->UpdateCampaign(
                CampaignDirector->GetCurrentSector(),
                CampaignDirector->GetSectorEliminations(),
                CampaignDirector->GetSectorGoal(),
                CampaignDirector->GetScrap(), BossName, BossPhase,
                BossHealth, CampaignDirector->IsCampaignComplete());
        }
        if (GEngine)
        {
            const FString Status = FString::Printf(TEXT(
                "KINNULL | %s | Original core %.2f%% | Band %d | Host %s | Hull %d | Focus %d | %s"),
                *CurrentObjective(), Integrity(), State->HighestBand,
                State->Host == EKinnullHost::Security ? TEXT("SECURITY") :
                State->Host == EKinnullHost::Maintenance ? TEXT("MAINTENANCE") : TEXT("SIGNAL"),
                State->Hull, State->Focus,
                bRequestedRecursive ? TEXT("RECURSIVE") : TEXT("SURFACE"));
            GEngine->AddOnScreenDebugMessage(200, 1.0f, FColor::Cyan, Status, true, FVector2D(1.1f, 1.1f));
            GEngine->AddOnScreenDebugMessage(201, 1.0f, FColor::Silver,
                TEXT("WASD move | E interact | Space predict | F toggle possession depth | R new run after completion"));
        }
    }
}


bool AKinnullNativeGameMode::IsCombatActive() const
{
    for (const AKinnullCombatEnemy* Enemy : CombatEnemies)
        if (IsValid(Enemy) && !Enemy->IsDefeated()) return true;
    return false;
}
void AKinnullNativeGameMode::StartCombatWave(int32 Wave)
{
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
    {
        if (AKinnullNativePawn* Player = Cast<AKinnullNativePawn>(PC->GetPawn()))
        {
            if (Player->StrataVisuals) Player->StrataVisuals->SetEntropyHeat(Wave);
            if (Player->StrataHUD) Player->StrataHUD->UpdateEntropyHeat(Wave);
        }
    }
    if (!State || State->Phase == EKinnullPhase::Complete) return;
    if (Wave == 1 && bCombatActivated) return;
    if (Wave == 2 && bBossSpawned) return;
    if (Wave == 1) bCombatActivated = true;
    if (Wave == 2) bBossSpawned = true;
    const TArray<FIntPoint> SpawnPoints = Wave == 1
        ? TArray<FIntPoint>{ FIntPoint(8,2),FIntPoint(8,6) }
        : TArray<FIntPoint>{ FIntPoint(10,6),FIntPoint(8,6),FIntPoint(9,4) };
    for (int32 Index = 0; Index < SpawnPoints.Num(); ++Index)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AKinnullCombatEnemy* Enemy = GetWorld()->SpawnActor<AKinnullCombatEnemy>(
            AKinnullCombatEnemy::StaticClass(),
            FTransform(FRotator::ZeroRotator,Grid(SpawnPoints[Index].X,SpawnPoints[Index].Y,130.f)),Params);
        if (Enemy)
        {
            Enemy->Initialize(Wave + Index, Wave == 2 && Index == 0);
            CombatEnemies.Add(Enemy);
        }
    }
    if (Wave == 2)
    {
        PlayVoiceCue(TEXT("VO_SECURITY_FIREWALL"));
        Notice(TEXT("CINEMATIC ENCOUNTER: THE FIREWALL SENTINEL AND ITS GUARDS HAVE ARRIVED."),FColor::Red);
    }
    else Notice(TEXT("ARMED PATROL ENGAGED. LMB or gamepad trigger attacks. Shift dodges."),FColor::Yellow);
}
void AKinnullNativeGameMode::ApplySectorAtmosphere(int32 Sector)
{
    if (!GetWorld()) return;
    // Five distinct rendered lighting identities within the existing arena.
    // Finished, separately authored maps are still an art/release task.
    const FLinearColor Tints[5] = {
        FLinearColor(0.04f, 0.75f, 1.00f),
        FLinearColor(0.25f, 0.55f, 1.00f),
        FLinearColor(0.50f, 0.18f, 0.95f),
        FLinearColor(1.00f, 0.25f, 0.12f),
        FLinearColor(0.98f, 0.04f, 0.35f)
    };
    const int32 Index = FMath::Clamp(Sector, 1, 5) - 1;
    for (TActorIterator<APointLight> It(GetWorld()); It; ++It)
    {
        APointLight* Light = *It;
        if (IsValid(Light) && Light->PointLightComponent)
        {
            Light->PointLightComponent->SetLightColor(Tints[Index]);
            Light->PointLightComponent->SetIntensity(6500.f + 1300.f * Index);
        }
    }
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
    {
        ADirectionalLight* Light = *It;
        if (IsValid(Light) && Light->GetLightComponent())
            Light->GetLightComponent()->SetLightColor(
                FMath::Lerp(FLinearColor(0.18f, 0.40f, 0.62f),
                    Tints[Index], 0.45f));
    }
}

void AKinnullNativeGameMode::SpawnSectorEncounter()
{
    if (!CampaignDirector || CampaignDirector->IsCampaignComplete() ||
        !GetWorld() || IsCombatActive()) return;

    const int32 Sector = FMath::Clamp(CampaignDirector->GetCurrentSector(), 1, 5);
    const bool bGuardian = CampaignDirector->IsBossReady();
    ApplySectorAtmosphere(Sector);
    const TArray<FIntPoint> Points = bGuardian
        ? TArray<FIntPoint>{ FIntPoint(9, 6) }
        : TArray<FIntPoint>{
            FIntPoint(8, 2), FIntPoint(8, 6), FIntPoint(9, 4)
        };

    int32 Spawned = 0;
    for (int32 Index = 0; Index < Points.Num(); ++Index)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        AKinnullCombatEnemy* Enemy = GetWorld()->SpawnActor<AKinnullCombatEnemy>(
            AKinnullCombatEnemy::StaticClass(),
            FTransform(FRotator::ZeroRotator,
                       Grid(Points[Index].X, Points[Index].Y, 130.f)),
            Params);
        if (Enemy)
        {
            Enemy->Initialize(Sector * 2 + Index, bGuardian);
            CombatEnemies.Add(Enemy);
            ++Spawned;
        }
    }
    if (Spawned > 0)
    {
        const int32 Heat = FMath::Clamp(Sector, 0, 5);
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
        {
            if (AKinnullNativePawn* Player = Cast<AKinnullNativePawn>(PC->GetPawn()))
            {
                if (Player->StrataVisuals) Player->StrataVisuals->SetEntropyHeat(Heat);
                if (Player->StrataHUD) Player->StrataHUD->UpdateEntropyHeat(Heat);
            }
        }
        Notice(FString::Printf(
            bGuardian ? TEXT("SECTOR %d: GUARDIAN CHALLENGE")
                      : TEXT("SECTOR %d: HOSTILE COMBAT PATROL"),
            Sector), bGuardian ? FColor::Red : FColor::Cyan);
        if (bGuardian)
        {
            for (const AKinnullCombatEnemy* Enemy : CombatEnemies)
                if (IsValid(Enemy) && Enemy->IsBoss() && !Enemy->IsDefeated())
                {
                    Notice(FString::Printf(TEXT("GUARDIAN: %s - SECTOR %d"),
                        *Enemy->GetBossName(), Sector), FColor::Red);
                    break;
                }
        }
    }
}

void AKinnullNativeGameMode::FireWeapon(AKinnullNativePawn* Player)
{
    const bool bCampaignCombat = State && State->Phase == EKinnullPhase::Complete &&
        CampaignDirector && !CampaignDirector->IsCampaignComplete();
    if (!Player || !State ||
        (State->Phase != EKinnullPhase::Escape && !bCampaignCombat) ||
        State->Host == EKinnullHost::Signal || PlayerWeaponCooldown > 0.f) return;
    PlayerWeaponCooldown = FMath::Max(0.05f,
        (State->Host == EKinnullHost::Security ? 0.35f : 0.58f) *
        (1.f - Player->GetRelicCooldownReduction()));
    Player->TriggerCombatAttack();
    AKinnullCombatEnemy* Target = nullptr;
    float Best = 1150.f;
    for (AKinnullCombatEnemy* Enemy : CombatEnemies)
    {
        if (!IsValid(Enemy) || Enemy->IsDefeated()) continue;
        const float Distance = FVector::Dist2D(Player->GetActorLocation(),Enemy->GetActorLocation());
        if (Distance < Best) { Best = Distance; Target = Enemy; }
    }
    if (!Target)
    {
        Notice(TEXT("No hostile target within weapon range."),FColor::Yellow);
        return;
    }
    FHitResult WallHit;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(KinnullWeapon), false,Player);
    Params.AddIgnoredActor(Target);
    const FVector Origin = Player->GetActorLocation() + FVector(0,0,75.f);
    const FVector Endpoint = Target->GetActorLocation() + FVector(0,0,75.f);
    const bool bBlocked = GetWorld()->LineTraceSingleByChannel(
        WallHit,Origin,Endpoint,ECC_Visibility,Params) &&
        IsValid(WallHit.GetActor()) &&
        WallHit.GetActor()->IsA(AKinnullPropActor::StaticClass()) &&
        Cast<AKinnullPropActor>(WallHit.GetActor())->Kind == EKinnullObject::Wall;
    if (bBlocked)
    {
        Notice(TEXT("Shot blocked by structural geometry."),FColor::Yellow);
        return;
    }
    const float Power = (State->Host == EKinnullHost::Security ?
        (State->bRecursive ? 55.f : 38.f) : 20.f) * Player->GetRelicDamageMultiplier();
    const float Applied = Target->ReceiveKinnullDamage(Power);
    if (Applied > 0.f)
    {
        Player->NotifyCombatDamage(Applied);
        if (Target->IsDefeated() && CampaignDirector &&
            State->Phase == EKinnullPhase::Complete)
        {
            if (Target->IsBoss())
            {
                if (CampaignDirector->CompleteSectorBoss())
                    Notice(FString::Printf(TEXT("SECTOR CLEARED! PROGRESS %d/5"),
                        CampaignDirector->GetCurrentSector()), FColor::Green);
            }
            else if (CampaignDirector->RecordSectorElimination() &&
                     CampaignDirector->IsBossReady())
                Notice(TEXT("SECTOR THRESHOLD REACHED: A GUARDIAN IS INBOUND"), FColor::Yellow);
        }
        if (Target->IsBoss() && Target->IsDefeated())
        {
            FStrataCrawlGear Prime;
            Prime.ItemId = FName(TEXT("KINNULL_GENESIS_PRIME_FIREWALL"));
            Prime.DisplayName = TEXT("Genesis Prime: Firewall Heart");
            Prime.Rarity = EStrataCrawlRarity::Genesis;
            Prime.RequiredRiderLevel = 1;
            Prime.DamageMultiplier = 1.25f;
            Prime.CooldownReduction = 0.10f;
            Prime.GrantedComboModifier = FName(TEXT("KINNULL_PRISMATIC_CRIMSON"));
            Player->GrantStrataRelic(Prime);
        }
    }
    Notice(FString::Printf(TEXT("TARGET HIT: %.0f damage. Host %s."),
        Applied,State->Host == EKinnullHost::Security ? TEXT("SECURITY") : TEXT("MAINTENANCE")));
    if (!IsCombatActive())
    {
        Notice(State->bOuterGateOpen
            ? TEXT("ALL HOSTILES DEFEATED. ESCAPE ROUTE CLEAR.")
            : TEXT("FIRST COMBAT WAVE CLEARED. ADVANCE TO THE OUTER GATE."),FColor::Green);
    }
}
void AKinnullNativeGameMode::Dodge(AKinnullNativePawn* Player)
{
    const bool bCampaignCombat = State && State->Phase == EKinnullPhase::Complete &&
        CampaignDirector && !CampaignDirector->IsCampaignComplete();
    if (!State || !Player ||
        (State->Phase != EKinnullPhase::Escape && !bCampaignCombat) ||
        State->Host == EKinnullHost::Signal || DodgeImmunity > 0.f) return;
    DodgeImmunity = .62f;
    Player->AddActorWorldOffset(Player->GetActorForwardVector() * 190.f,true);
    Notice(TEXT("DODGE: temporary attack evasion engaged."));
}
void AKinnullNativeGameMode::ApplyEnemyAttack(int32 Damage)
{
    const bool bCampaignCombat = State && State->Phase == EKinnullPhase::Complete &&
        CampaignDirector && !CampaignDirector->IsCampaignComplete();
    if (!State || (State->Phase != EKinnullPhase::Escape && !bCampaignCombat) ||
        State->Host == EKinnullHost::Signal) return;
    if (DodgeImmunity > 0.f || bPredictionArmed)
    {
        bPredictionArmed = false;
        Notice(TEXT("PREDICTED/DODGED ENEMY ATTACK."));
        return;
    }
    State->Hull = FMath::Max(0,State->Hull - Damage);
    if (APlayerController* PC = UGameplayStatics::GetPlayerController(this,0))
        if (AKinnullNativePawn* Player = Cast<AKinnullNativePawn>(PC->GetPawn()))
            Player->TriggerCombatHit();
    if (State->Hull == 0)
    {
        Erode(State->Host,false,.5f,1.2f,1.f);
        State->Hull = 3;
        if (APlayerController* PC = UGameplayStatics::GetPlayerController(this,0))
            if (APawn* Pawn = PC->GetPawn()) Pawn->SetActorLocation(Grid(7,4,150.f));
        Notice(TEXT("HOST CRITICAL! Emergency extraction preserved life but damaged original identity."),FColor::Red);
    }
    else Notice(FString::Printf(TEXT("HOST DAMAGE. Hull %d."),State->Hull),FColor::Red);
    SaveProgress();
}
void AKinnullNativeGameMode::PlayVoiceCue(const FString& Cue)
{
    // A cooked UAsset created from the generated WAV can be played offline.
    // No network TTS, no runtime external process and no simulated voice success.
    if (Cue.Len() > 80 || !Cue.StartsWith(TEXT("VO_"))) return;
    const FString Reference = FString::Printf(
        TEXT("/Game/Kinnull/Voice/%s.%s"),*Cue,*Cue);
    if (USoundBase* Sound = LoadObject<USoundBase>(nullptr,*Reference))
        UGameplayStatics::PlaySound2D(this,Sound);
    else UE_LOG(LogTemp,Display,TEXT("KINNULL audio asset missing (import voice pack): %s"),*Reference);
}
