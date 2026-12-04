#include "KinnullNativePawn.h"
#include "KinnullNativeGameMode.h"
#include "KinnullProceduralRig.h"
#include "StrataCrawlSystems.h"
#include "StrataProgressionComponent.h"
#include "StrataCrawlProgressionDirector.h"
#include "KinnullCombatEnemy.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "Blueprint/UserWidget.h"
#include "Components/PostProcessComponent.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/FloatingPawnMovement.h"
#include "GameFramework/SpringArmComponent.h"
#include "UObject/ConstructorHelpers.h"

AKinnullNativePawn::AKinnullNativePawn()
{
    PrimaryActorTick.bCanEverTick = true;
    AutoPossessPlayer = EAutoReceiveInput::Player0;
    Capsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("PlayerCollision"));
    Capsule->InitCapsuleSize(42.f, 82.f);
    Capsule->SetCollisionProfileName(TEXT("Pawn"));
    SetRootComponent(Capsule);

    Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisibleAvatar"));
    Body->SetupAttachment(Capsule);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (Sphere.Succeeded()) Body->SetStaticMesh(Sphere.Object);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeScale3D(FVector(0.6f));

    Boom = CreateDefaultSubobject<USpringArmComponent>(TEXT("TacticalCameraArm"));
    Boom->SetupAttachment(Capsule);
    Boom->TargetArmLength = 800.0f;
    Boom->bDoCollisionTest = false;
    Boom->SetRelativeRotation(FRotator(-63.0f, 0.f, 0.f));

    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("TacticalCamera"));
    Camera->SetupAttachment(Boom, USpringArmComponent::SocketName);
    Movement = CreateDefaultSubobject<UFloatingPawnMovement>(TEXT("Movement"));
    Movement->MaxSpeed = 470.0f;
    Movement->Acceleration = 2200.0f;
    Movement->Deceleration = 2700.0f;
    AnimatedRig = CreateDefaultSubobject<UKinnullProceduralRig>(TEXT("KinnullAnimatedCharacter"));
    AnimatedRig->SetupAttachment(Capsule);

    StrataVisuals = CreateDefaultSubobject<UStrataCrawlVisualComponent>(TEXT("StrataVisualPresentation"));
    PersistentAbilityProgression = CreateDefaultSubobject<UStrataProgressionComponent>(TEXT("PersistentAbilityProgression"));
    StrataPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("StrataPostProcess"));
    StrataPostProcess->SetupAttachment(Capsule);
    StrataPostProcess->bUnbound = true;
    StrataPostProcess->BlendWeight = 1.f;
    Body->SetVisibility(false);
}

void AKinnullNativePawn::BeginPlay()
{
    Super::BeginPlay();
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UStrataCrawlSaveSubsystem* Saves = GI->GetSubsystem<UStrataCrawlSaveSubsystem>())
        {
            Saves->LoadMasterState();
            const FStrataCrawlMasterSave& P = Saves->CurrentState();
            if (StrataVisuals && !P.EquippedItemId.IsNone())
            {
                const FStrataCrawlGear* Gear = P.UnlockedInventory.FindByPredicate(
                    [&P](const FStrataCrawlGear& Item)
                    {
                        return Item.ItemId == P.EquippedItemId;
                    });
                if (Gear) StrataVisuals->SetActiveRelic(*Gear);
            }
        }
    }
    if (StrataVisuals) StrataVisuals->SetOverclock(1.f, false);
    TryInitializeStrataHUD();
}

void AKinnullNativePawn::TryInitializeStrataHUD()
{
    if (StrataHUD) return;
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->IsLocalController()) return;

    StrataHUD = CreateWidget<UStrataCrawlHUDWidget>(
        PC, UStrataCrawlHUDWidget::StaticClass());
    if (!StrataHUD) return;
    StrataHUD->AddToViewport(12);
    StrataHUD->SetPositionInViewport(FVector2D(18.f, 228.f), false);
    StrataHUD->SetDesiredSizeInViewport(FVector2D(360.f, 215.f));
    StrataHUD->UpdateAuthority(InputAuthority);
    StrataHUD->UpdateEntropyHeat(0);

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UStrataCrawlSaveSubsystem* Saves = GI->GetSubsystem<UStrataCrawlSaveSubsystem>())
            StrataHUD->UpdateLevel(Saves->GetSavedState().RiderLevel, NAME_None);
    }
}

void AKinnullNativePawn::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis(TEXT("MoveForward"), this, &AKinnullNativePawn::Forward);
    Input->BindAxis(TEXT("MoveRight"), this, &AKinnullNativePawn::Right);
    Input->BindAction(TEXT("Interact"), IE_Pressed, this, &AKinnullNativePawn::Interact);
    Input->BindAction(TEXT("Predict"), IE_Pressed, this, &AKinnullNativePawn::Predict);
    Input->BindAction(TEXT("ToggleDepth"), IE_Pressed, this, &AKinnullNativePawn::ToggleDepth);
    Input->BindAction(TEXT("NewRun"), IE_Pressed, this, &AKinnullNativePawn::NewRun);
    Input->BindAction(TEXT("Fire"), IE_Pressed, this, &AKinnullNativePawn::Fire);
    Input->BindAction(TEXT("Dodge"), IE_Pressed, this, &AKinnullNativePawn::Dodge);
    Input->BindAction(TEXT("PurchaseSkill1"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill1);
    Input->BindAction(TEXT("PurchaseSkill2"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill2);
    Input->BindAction(TEXT("PurchaseSkill3"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill3);
    Input->BindAction(TEXT("PurchaseSkill4"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill4);
    Input->BindAction(TEXT("PurchaseSkill5"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill5);
    Input->BindAction(TEXT("PurchaseSkill6"), IE_Pressed, this, &AKinnullNativePawn::PurchaseSkill6);
    Input->BindAction(TEXT("PatrolToggle"), IE_Pressed, this, &AKinnullNativePawn::ToggleOfflinePatrol);
    Input->BindAction(TEXT("PatrolClaim"), IE_Pressed, this, &AKinnullNativePawn::ClaimOfflinePatrol);
    Input->BindAction(TEXT("ToggleCoPilot"), IE_Pressed, this, &AKinnullNativePawn::CycleControlAuthority);
}

void AKinnullNativePawn::Forward(float Axis)
{
    if (InputAuthority != EStrataCrawlAuthority::AIAutonomous)
        AddMovementInput(FVector::ForwardVector, Axis);
}
void AKinnullNativePawn::Right(float Axis)
{
    if (InputAuthority != EStrataCrawlAuthority::AIAutonomous)
        AddMovementInput(FVector::RightVector, Axis);
}
void AKinnullNativePawn::Interact()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->Interact(this);
}
void AKinnullNativePawn::Predict()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->Predict();
}
void AKinnullNativePawn::ToggleDepth()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->ToggleDepth();
}
void AKinnullNativePawn::NewRun()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->StartNewRun();
}
void AKinnullNativePawn::DisplayHost(bool bHasBody, bool bSecurity)
{
    Body->SetRelativeScale3D(FVector(bHasBody ? (bSecurity ? 1.05f : 0.85f) : 0.40f));
    SetRigRoleForHost(bHasBody,bSecurity);
    Movement->MaxSpeed = bSecurity ? 580.f : (bHasBody ? 445.f : 470.f);
}


void AKinnullNativePawn::SetRigRoleForHost(bool bHasBody, bool bSecurity)
{
    if (AnimatedRig)
    {
        AnimatedRig->SetRigRole(!bHasBody ? EKinnullRigRole::PredictiveCore :
            bSecurity ? EKinnullRigRole::SecuritySentinel : EKinnullRigRole::MaintenanceCrawler);
        AnimatedRig->TriggerPossession();
    }
}
void AKinnullNativePawn::TriggerCombatAttack()
{
    if (AnimatedRig) AnimatedRig->TriggerAttack();
}
void AKinnullNativePawn::TriggerCombatHit()
{
    if (AnimatedRig) AnimatedRig->TriggerHit();
}
void AKinnullNativePawn::Fire()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->FireWeapon(this);
}
void AKinnullNativePawn::Dodge()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous && !bDispatchingAI) return;
    if (AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>())
        GM->Dodge(this);
}
void AKinnullNativePawn::PlayCinematicBeat(int32 Beat)
{
    CinematicBeat = Beat;
    CinematicTime = 2.8f;
    // A bounded, moving camera cut: follows actual game actors, not a fake prerender.
    Boom->TargetArmLength = Beat == 0 ? 1250.f : 700.f;
    Boom->SetRelativeRotation(FRotator(Beat == 0 ? -35.f : -68.f, 0.f, 0.f));
    Camera->SetFieldOfView(Beat == 2 ? 63.f : 82.f);
}
void AKinnullNativePawn::EndCinematicBeat()
{
    CinematicTime = 0.f;
    Boom->TargetArmLength = 800.f;
    Boom->SetRelativeRotation(FRotator(-63.f, 0.f, 0.f));
    Camera->SetFieldOfView(90.f);
}
void AKinnullNativePawn::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    TryInitializeStrataHUD();
    if (ComboChain > 0 && GetWorld() &&
        GetWorld()->GetTimeSeconds() - PreviousHitTime > 2.5f)
    {
        ComboChain = 0;
        if (StrataVisuals) StrataVisuals->SetOverclock(1.f, false);
        if (StrataHUD)
        {
            StrataHUD->UpdateCombo(FName(TEXT("READY")), 0, 0.f);
            StrataHUD->UpdateOverclock(1.f, false);
        }
    }
    if (InputAuthority != EStrataCrawlAuthority::HumanOnly)
    {
        if (bUseNativeTacticalFallback) NativeTacticalDecision();
        // Reject stale AI direction if its policy process stalls or disconnects.
        const float MaxAIMovementAge = HasNativeSkill(FName(TEXT("SKILL_SYMBIOTE_SYNC"))) ? 0.70f : 0.35f;
        if (!GetWorld() || GetWorld()->GetTimeSeconds() - LastAIMovementUpdateTime > MaxAIMovementAge)
            AIDirectionalInput = FVector2D::ZeroVector;
        const FVector2D Move = AIDirectionalInput.GetClampedToMaxSize(1.f);
        AddMovementInput(FVector::ForwardVector, Move.Y);
        AddMovementInput(FVector::RightVector, Move.X);
    }
    if (CinematicTime <= 0.f) return;
    CinematicTime -= DeltaSeconds;
    const float TargetLength = CinematicBeat == 0 ? 1100.f : 800.f;
    Boom->TargetArmLength = FMath::FInterpTo(Boom->TargetArmLength,TargetLength,DeltaSeconds,.9f);
    if (CinematicTime <= 0.f) EndCinematicBeat();
}


void AKinnullNativePawn::SetControlAuthority(EStrataCrawlAuthority Mode)
{
    InputAuthority = Mode;
    AIDirectionalInput = FVector2D::ZeroVector;
    LastAIMovementUpdateTime = -1000.f;
    LastExternalAIMovementTime = -1000.f;
    if (StrataHUD) StrataHUD->UpdateAuthority(Mode);
}

void AKinnullNativePawn::SubmitAIMovement(FVector2D Input)
{
    if (InputAuthority == EStrataCrawlAuthority::HumanOnly) return;
    if (!FMath::IsFinite(Input.X) || !FMath::IsFinite(Input.Y)) return;
    AIDirectionalInput = Input.GetClampedToMaxSize(1.f);
    LastAIMovementUpdateTime = GetWorld() ? GetWorld()->GetTimeSeconds() : -1000.f;
    LastExternalAIMovementTime = LastAIMovementUpdateTime;
}

void AKinnullNativePawn::SubmitAIAction(FName Action)
{
    if (InputAuthority == EStrataCrawlAuthority::HumanOnly) return;
    // Legal command vocabulary is explicit; no arbitrary function dispatch.
    bDispatchingAI = true;
    if (Action == FName(TEXT("Interact"))) Interact();
    else if (Action == FName(TEXT("Predict"))) Predict();
    else if (Action == FName(TEXT("ToggleDepth"))) ToggleDepth();
    else if (Action == FName(TEXT("Fire"))) Fire();
    else if (Action == FName(TEXT("Dodge"))) Dodge();
    else if (Action == FName(TEXT("NewRun"))) NewRun();
    bDispatchingAI = false;
}

void AKinnullNativePawn::NotifyCombatDamage(float AppliedDamage)
{
    if (!FMath::IsFinite(AppliedDamage) || AppliedDamage <= 0.f || !GetWorld())
        return;

    const float Now = GetWorld()->GetTimeSeconds();
    ComboChain = Now - PreviousHitTime <= 2.5f ? FMath::Min(100, ComboChain + 1) : 1;
    PreviousHitTime = Now;
    const float Cap = HasNativeSkill(FName(TEXT("SKILL_OVERCLOCK_CAP"))) ? 7.5f : 5.0f;
    const float Multiplier = FMath::Min(Cap, 1.f + 0.15f * ComboChain);

    if (StrataVisuals) StrataVisuals->SetOverclock(Multiplier, false);
    if (StrataHUD)
    {
        StrataHUD->UpdateCombo(TEXT("KINNULL_STRIKE"), ComboChain, AppliedDamage);
        StrataHUD->UpdateOverclock(Multiplier, false);
    }

    if (UGameInstance* GI = GetGameInstance())
    {
        if (UStrataCrawlSaveSubsystem* Saves = GI->GetSubsystem<UStrataCrawlSaveSubsystem>())
        {
            FStrataCrawlMasterSave& P = Saves->MutableState();
            const FStrataCrawlMasterSave Previous = P;
            if (PersistentAbilityProgression)
                PersistentAbilityProgression->ApplyTrainingInMemory(
                    FName(TEXT("KINNULL_STRIKE")), AppliedDamage * 0.4f);
            const int32 PriorLevel = P.RiderLevel;
            P.CurrentXP = FMath::Min(1000000000.f, P.CurrentXP + AppliedDamage * 0.4f * Multiplier);
            while (P.RiderLevel < 100000 &&
                   P.CurrentXP >= static_cast<float>(P.RiderLevel) * 100.f)
            {
                P.CurrentXP -= static_cast<float>(P.RiderLevel) * 100.f;
                ++P.RiderLevel;
            }
            if (P.UnlockedSkillNodes.Contains(FName(TEXT("SKILL_ENTROPY_HARVEST"))))
                P.Scrap = FMath::Min(100000000, P.Scrap + 2);
            P.LastSafeWorldLocation = GetActorLocation();
            P.bHasSavedWorldLocation = true;
            if (!Saves->SaveMasterState())
            {
                P = Previous;
                UE_LOG(LogTemp, Warning, TEXT("STRATACAST: combined combat XP/training save failed"));
                return;
            }
            if (StrataHUD && P.RiderLevel != PriorLevel)
                StrataHUD->UpdateLevel(P.RiderLevel, NAME_None);
        }
    }
}

void AKinnullNativePawn::GrantStrataRelic(const FStrataCrawlGear& Relic)
{
    if (Relic.ItemId.IsNone() || !GetGameInstance()) return;
    UStrataCrawlSaveSubsystem* Saves =
        GetGameInstance()->GetSubsystem<UStrataCrawlSaveSubsystem>();
    if (!Saves) return;
    FStrataCrawlMasterSave& P = Saves->MutableState();
    if (P.UnlockedInventory.ContainsByPredicate(
        [&Relic](const FStrataCrawlGear& Item) { return Item.ItemId == Relic.ItemId; }))
        return;

    const FStrataCrawlMasterSave Previous = P;
    P.UnlockedInventory.Add(Relic);
    if (P.EquippedItemId.IsNone() || Relic.Rarity == EStrataCrawlRarity::Genesis)
        P.EquippedItemId = Relic.ItemId;
    if (Relic.Rarity == EStrataCrawlRarity::Genesis)
    {
        ++P.ReclaimedKINNULLShards;
        P.LiberatedSectors.AddUnique(FName(TEXT("KINNULL_FIREWALL_SECTOR")));
        P.DiscoveredLoreIds.AddUnique(FName(TEXT("KINNULL_FIREWALL_GUARDIAN")));
    }
    P.LastSafeWorldLocation = GetActorLocation();
    P.bHasSavedWorldLocation = true;
    if (!Saves->SaveMasterState())
    {
        P = Previous;
        UE_LOG(LogTemp, Warning, TEXT("STRATACAST: relic unlock save failed"));
        return;
    }
    if (StrataVisuals && P.EquippedItemId == Relic.ItemId)
        StrataVisuals->SetActiveRelic(Relic);
    if (StrataHUD) StrataHUD->ShowRelic(Relic);
}


bool AKinnullNativePawn::EquipStrataRelic(FName ItemId)
{
    if (ItemId.IsNone() || !GetGameInstance()) return false;
    UStrataCrawlSaveSubsystem* Saves =
        GetGameInstance()->GetSubsystem<UStrataCrawlSaveSubsystem>();
    if (!Saves) return false;
    FStrataCrawlMasterSave& P = Saves->MutableState();
    const FStrataCrawlGear* Gear = P.UnlockedInventory.FindByPredicate(
        [&ItemId](const FStrataCrawlGear& G) { return G.ItemId == ItemId; });
    if (!Gear || P.RiderLevel < Gear->RequiredRiderLevel) return false;
    if (P.EquippedItemId == ItemId) return true;

    const FName Previous = P.EquippedItemId;
    P.EquippedItemId = ItemId;
    if (!Saves->SaveMasterState())
    {
        P.EquippedItemId = Previous;
        return false;
    }
    if (StrataVisuals) StrataVisuals->SetActiveRelic(*Gear);
    return true;
}

float AKinnullNativePawn::GetRelicDamageMultiplier() const
{
    UGameInstance* GI = GetGameInstance();
    if (!GI) return 1.f;
    const UStrataCrawlSaveSubsystem* Saves = GI->GetSubsystem<UStrataCrawlSaveSubsystem>();
    if (!Saves) return 1.f;
    const FStrataCrawlMasterSave& P = Saves->CurrentState();
    const FStrataCrawlGear* Gear = P.UnlockedInventory.FindByPredicate(
        [&P](const FStrataCrawlGear& G) { return G.ItemId == P.EquippedItemId; });
    float Multiplier = Gear && P.RiderLevel >= Gear->RequiredRiderLevel
        ? FMath::Clamp(Gear->DamageMultiplier, 0.f, 1000.f) : 1.f;
    if (P.UnlockedSkillNodes.Contains(FName(TEXT("SKILL_SW08_SYNTHESIS"))) &&
        InputAuthority != EStrataCrawlAuthority::HumanOnly)
        Multiplier *= 1.35f;
    if (P.UnlockedSkillNodes.Contains(FName(TEXT("SKILL_GENESIS_AVATAR"))) &&
        Gear && Gear->Rarity == EStrataCrawlRarity::Genesis)
        Multiplier *= 1.60f;
    if (P.UnlockedSkillNodes.Contains(FName(TEXT("SKILL_DESPERATION_EDGE"))))
    {
        const AKinnullNativeGameMode* GM = GetWorld() ?
            GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>() : nullptr;
        if (GM && GM->GetNativeHull() <= 1) Multiplier *= 1.40f;
    }
    return FMath::Clamp(Multiplier, 0.f, 1000.f);
}

float AKinnullNativePawn::GetRelicCooldownReduction() const
{
    UGameInstance* GI = GetGameInstance();
    if (!GI) return 0.f;
    const UStrataCrawlSaveSubsystem* Saves = GI->GetSubsystem<UStrataCrawlSaveSubsystem>();
    if (!Saves) return 0.f;
    const FStrataCrawlMasterSave& P = Saves->CurrentState();
    const FStrataCrawlGear* Gear = P.UnlockedInventory.FindByPredicate(
        [&P](const FStrataCrawlGear& G) { return G.ItemId == P.EquippedItemId; });
    return Gear && P.RiderLevel >= Gear->RequiredRiderLevel
        ? FMath::Clamp(Gear->CooldownReduction, 0.f, 0.9f) : 0.f;
}


bool AKinnullNativePawn::HasNativeSkill(FName Id) const
{
    UGameInstance* GI = GetGameInstance();
    if (!GI) return false;
    const UStrataCrawlSaveSubsystem* S = GI->GetSubsystem<UStrataCrawlSaveSubsystem>();
    return S && S->CurrentState().UnlockedSkillNodes.Contains(Id);
}

void AKinnullNativePawn::PurchaseSkill(int32 Index)
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous) return;
    AKinnullNativeGameMode* GM = GetWorld() ?
        GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>() : nullptr;
    AStrataCrawlProgressionDirector* Director = GM ? GM->GetCampaignDirector() : nullptr;
    if (!Director || !Director->SkillTreeCatalog.IsValidIndex(Index)) return;
    const FStrataCrawlSkillNodeDef& Node = Director->SkillTreeCatalog[Index];
    const bool bPurchased = Director->TryPurchaseSkillNode(Node.NodeID);
    if (GEngine)
        GEngine->AddOnScreenDebugMessage(443, 5.f,
            bPurchased ? FColor::Green : FColor::Yellow,
            FString::Printf(TEXT("%s: %s (%d SCRAP)"),
                bPurchased ? TEXT("SKILL UNLOCKED") : TEXT("SKILL UNAVAILABLE"),
                *Node.Title, Node.ScrapCost));
    if (bPurchased && StrataHUD)
    {
        UStrataCrawlSaveSubsystem* Saves =
            GetGameInstance()->GetSubsystem<UStrataCrawlSaveSubsystem>();
        if (Saves) StrataHUD->UpdateLevel(Saves->CurrentState().RiderLevel, Node.NodeID);
    }
}
void AKinnullNativePawn::PurchaseSkill1() { PurchaseSkill(0); }
void AKinnullNativePawn::PurchaseSkill2() { PurchaseSkill(1); }
void AKinnullNativePawn::PurchaseSkill3() { PurchaseSkill(2); }
void AKinnullNativePawn::PurchaseSkill4() { PurchaseSkill(3); }
void AKinnullNativePawn::PurchaseSkill5() { PurchaseSkill(4); }
void AKinnullNativePawn::PurchaseSkill6() { PurchaseSkill(5); }

void AKinnullNativePawn::ToggleOfflinePatrol()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous) return;
    AKinnullNativeGameMode* GM = GetWorld() ?
        GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>() : nullptr;
    AStrataCrawlProgressionDirector* Director = GM ? GM->GetCampaignDirector() : nullptr;
    UGameInstance* GI = GetGameInstance();
    const UStrataCrawlSaveSubsystem* Saves = GI ? GI->GetSubsystem<UStrataCrawlSaveSubsystem>() : nullptr;
    if (!Director || !Saves) return;
    const bool bActivate = !Saves->CurrentState().bPatrolEnabled;
    if (Director->SetOfflinePatrolEnabled(bActivate) && GEngine)
        GEngine->AddOnScreenDebugMessage(444, 5.f, FColor::Cyan,
            bActivate ? TEXT("OFFLINE PATROL ENABLED") : TEXT("OFFLINE PATROL DISABLED"));
}

void AKinnullNativePawn::ClaimOfflinePatrol()
{
    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous) return;
    AKinnullNativeGameMode* GM = GetWorld() ?
        GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>() : nullptr;
    AStrataCrawlProgressionDirector* Director = GM ? GM->GetCampaignDirector() : nullptr;
    if (Director && GEngine)
        GEngine->AddOnScreenDebugMessage(445, 5.f, FColor::Cyan,
            Director->ClaimOfflinePatrol()
                ? TEXT("OFFLINE PATROL REWARDS CLAIMED")
                : TEXT("NO OFFLINE PATROL REWARDS AVAILABLE"));
}


void AKinnullNativePawn::CycleControlAuthority()
{
    const EStrataCrawlAuthority Next =
        InputAuthority == EStrataCrawlAuthority::HumanOnly
        ? EStrataCrawlAuthority::HybridCoPilot :
        InputAuthority == EStrataCrawlAuthority::HybridCoPilot
        ? EStrataCrawlAuthority::AIAutonomous : EStrataCrawlAuthority::HumanOnly;
    SetControlAuthority(Next);
    if (GEngine)
    {
        const TCHAR* Label = Next == EStrataCrawlAuthority::HumanOnly
            ? TEXT("CONTROL: HUMAN")
            : Next == EStrataCrawlAuthority::HybridCoPilot
            ? TEXT("CONTROL: HUMAN + NATIVE TACTICAL AI")
            : TEXT("CONTROL: NATIVE TACTICAL AI");
        GEngine->AddOnScreenDebugMessage(446, 5.f, FColor::Cyan, Label);
    }
}

void AKinnullNativePawn::NativeTacticalDecision()
{
    UWorld* World = GetWorld();
    if (!World) return;
    const float Now = World->GetTimeSeconds();
    if (Now < NextNativeTacticalDecisionTime) return;
    NextNativeTacticalDecisionTime = Now + 0.25f;

    // A live external policy wins. The built-in policy is a bounded
    // reactive combat fallback, not trained general-purpose cognition.
    if (Now - LastExternalAIMovementTime <= 0.35f) return;

    AKinnullCombatEnemy* Chosen = nullptr;
    float NearestSq = FMath::Square(1700.f);
    for (TActorIterator<AKinnullCombatEnemy> It(World); It; ++It)
    {
        AKinnullCombatEnemy* Enemy = *It;
        if (!IsValid(Enemy) || Enemy->IsDefeated()) continue;
        const float DistSq = FVector::DistSquared2D(
            Enemy->GetActorLocation(), GetActorLocation());
        if (DistSq < NearestSq)
        {
            NearestSq = DistSq;
            Chosen = Enemy;
        }
    }

    if (InputAuthority == EStrataCrawlAuthority::AIAutonomous)
    {
        // No arbitrary wandering into walls when there is no actual target.
        AIDirectionalInput = FVector2D::ZeroVector;
        if (Chosen && NearestSq > FMath::Square(330.f))
        {
            const FVector Towards = (Chosen->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
            AIDirectionalInput = FVector2D(Towards.Y, Towards.X);
        }
        LastAIMovementUpdateTime = Now;
    }
    if (Chosen && NearestSq < FMath::Square(1050.f))
        SubmitAIAction(FName(TEXT("Fire")));
}
