#include "KinnullCombatEnemy.h"
#include "KinnullProceduralRig.h"
#include "KinnullNativePawn.h"
#include "KinnullNativeGameMode.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

AKinnullCombatEnemy::AKinnullCombatEnemy()
{
    PrimaryActorTick.bCanEverTick = true;
    Collision = CreateDefaultSubobject<UCapsuleComponent>(TEXT("EnemyCollision"));
    Collision->InitCapsuleSize(44.f, 92.f);
    Collision->SetCollisionProfileName(TEXT("Pawn"));
    RootComponent = Collision;
    Rig = CreateDefaultSubobject<UKinnullProceduralRig>(TEXT("EnemyRig"));
    Rig->SetupAttachment(RootComponent);
}
void AKinnullCombatEnemy::Initialize(int32 Difficulty, bool bBoss)
{
    bIsBoss = bBoss;
    // The existing original Firewall Sentinel is sector 1.
    // Later sectors re-use the same native rig with distinct mechanical variants.
    BossSector = bBoss ? FMath::Clamp(Difficulty / 2, 1, 5) : 1;
    BossPhase = 1;
    BurstTimer = bBoss ? 3.f : 0.f;
    MaxHealth = bBoss ? (240.f + 80.f * BossSector)
                      : (45.f + FMath::Max(0, Difficulty) * 12.f);
    Health = MaxHealth;
    Speed = bBoss ? (115.f + 25.f * BossSector)
                  : (160.f + FMath::Max(0, Difficulty) * 11.f);
    Rig->SetRigRole(bBoss ? EKinnullRigRole::SecuritySentinel : EKinnullRigRole::DroneSoldier);
    if (bBoss) Rig->SetWorldScale3D(FVector(1.7f + 0.10f * BossSector));
}

FString AKinnullCombatEnemy::GetBossName() const
{
    if (!bIsBoss) return TEXT("Hostile Drone");
    switch (BossSector)
    {
        case 1: return TEXT("The Foundry Warden");
        case 2: return TEXT("The Cryo Custodian");
        case 3: return TEXT("The Neural Overseer");
        case 4: return TEXT("The Entropy Devourer");
        case 5: return TEXT("The KINNULL Core Sovereign");
        default: return TEXT("The Firewall Sentinel");
    }
}
void AKinnullCombatEnemy::BeginPlay()
{
    Super::BeginPlay();
    Target = Cast<AKinnullNativePawn>(UGameplayStatics::GetPlayerPawn(this,0));
}
void AKinnullCombatEnemy::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (IsDefeated() || !Target) return;
    AKinnullNativeGameMode* GM = GetWorld()->GetAuthGameMode<AKinnullNativeGameMode>();
    if (!GM || !GM->IsCombatActive()) return;
    const FVector Delta = Target->GetActorLocation() - GetActorLocation();
    const float Distance = Delta.Size2D();
    NextAttack = FMath::Max(0.f, NextAttack - DeltaSeconds);
    if (bIsBoss)
    {
        const int32 NewPhase = HealthFraction() <= 0.30f ? 3
                            : HealthFraction() <= 0.70f ? 2 : 1;
        if (NewPhase != BossPhase)
        {
            BossPhase = NewPhase;
            UE_LOG(LogTemp, Display, TEXT("KINNULL guardian %s entered phase %d"),
                *GetBossName(), BossPhase);
        }
        BurstTimer = FMath::Max(0.f, BurstTimer - DeltaSeconds);
        if (BossPhase >= 2 && BurstTimer <= 0.f && Distance <= 400.f)
        {
            // Sector-scaled enrage pulse: only impacts the player within actual range.
            GM->ApplyEnemyAttack(FMath::Clamp(BossSector / 2 + BossPhase - 1, 1, 4));
            BurstTimer = BossPhase == 3 ? 2.7f : 4.5f;
        }
    }
    const float ChaseDistance = bIsBoss ? 1450.f + 150.f * BossSector : 820.f;
    if (Distance > 145.f && Distance < ChaseDistance)
    {
        const FVector Direction = FVector(Delta.X,Delta.Y,0).GetSafeNormal();
        FHitResult Hit;
        AddActorWorldOffset(Direction * Speed * DeltaSeconds,true,&Hit);
        SetActorRotation(Direction.Rotation());
    }
    else if (Distance <= (bIsBoss ? 310.f : 210.f) && NextAttack <= 0.f)
    {
        NextAttack = bIsBoss
            ? FMath::Max(0.50f, 1.75f - 0.12f * BossSector - 0.20f * (BossPhase - 1))
            : 2.1f;
        Rig->TriggerAttack();
        GM->ApplyEnemyAttack(bIsBoss
            ? FMath::Clamp(1 + BossSector / 2 + BossPhase - 1, 1, 5) : 1);
    }
}
float AKinnullCombatEnemy::ReceiveKinnullDamage(float Amount)
{
    if (Health <= 0.f || Amount <= 0.f) return 0.f;
    const float Applied = FMath::Min(Amount, Health);
    Health -= Applied;
    Rig->TriggerHit();
    if (Health <= 0.f)
    {
        SetActorEnableCollision(false);
        SetActorTickEnabled(false);
        SetLifeSpan(2.0f);
    }
    return Applied;
}
