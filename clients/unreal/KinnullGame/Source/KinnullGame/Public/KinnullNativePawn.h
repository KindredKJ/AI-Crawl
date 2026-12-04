#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "StrataCrawlSystems.h"
#include "KinnullNativePawn.generated.h"

class UCapsuleComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class UCameraComponent;
class UFloatingPawnMovement;
class UKinnullProceduralRig;
class UPostProcessComponent;
class UStrataProgressionComponent;

UCLASS()
class KINNULLGAME_API AKinnullNativePawn : public APawn
{
    GENERATED_BODY()
public:
    AKinnullNativePawn();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCapsuleComponent> Capsule;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UFloatingPawnMovement> Movement;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UKinnullProceduralRig> AnimatedRig;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStrataCrawlVisualComponent> StrataVisuals;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStrataProgressionComponent> PersistentAbilityProgression;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UPostProcessComponent> StrataPostProcess;
    UPROPERTY(BlueprintReadOnly, Category="AI Crawl|HUD") TObjectPtr<UStrataCrawlHUDWidget> StrataHUD;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Crawl|Control") EStrataCrawlAuthority InputAuthority = EStrataCrawlAuthority::HumanOnly;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Crawl|Control") bool bUseNativeTacticalFallback = true;

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Control")
    void SetControlAuthority(EStrataCrawlAuthority Mode);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Control")
    void SubmitAIMovement(FVector2D Movement);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Control")
    void SubmitAIAction(FName Action);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Progression")
    void GrantStrataRelic(const FStrataCrawlGear& Relic);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Progression")
    bool EquipStrataRelic(FName ItemId);

    UFUNCTION(BlueprintPure, Category="AI Crawl|Progression")
    float GetRelicDamageMultiplier() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Progression")
    float GetRelicCooldownReduction() const;

    /** Called only for authoritative successful enemy damage, never a fake combo. */
    void NotifyCombatDamage(float AppliedDamage);

    void PlayCinematicBeat(int32 Beat);
    void EndCinematicBeat();
    void TriggerCombatAttack();
    void TriggerCombatHit();
    void SetRigRoleForHost(bool bHasBody, bool bSecurity);

    void DisplayHost(bool bHasBody, bool bSecurity);
private:
    void TryInitializeStrataHUD();
    void Forward(float Axis);
    void Right(float Axis);
    void Interact();
    void Predict();
    void ToggleDepth();
    void NewRun();
    void Fire();
    void Dodge();
    void PurchaseSkill(int32 Index);
    void PurchaseSkill1();
    void PurchaseSkill2();
    void PurchaseSkill3();
    void PurchaseSkill4();
    void PurchaseSkill5();
    void PurchaseSkill6();
    void ToggleOfflinePatrol();
    void ClaimOfflinePatrol();
    void CycleControlAuthority();
    void NativeTacticalDecision();
    bool HasNativeSkill(FName Id) const;

    FVector2D AIDirectionalInput = FVector2D::ZeroVector;
    float LastAIMovementUpdateTime = -1000.f;
    float LastExternalAIMovementTime = -1000.f;
    float NextNativeTacticalDecisionTime = 0.f;
    bool bDispatchingAI = false;
    int32 ComboChain = 0;
    float PreviousHitTime = -1000.f;
    float CinematicTime = 0.f;
    int32 CinematicBeat = 0;
    virtual void Tick(float DeltaSeconds) override;
};
