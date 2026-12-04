#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StrataCrawlProgressionDirector.generated.h"

class UStrataCrawlSaveSubsystem;

USTRUCT(BlueprintType)
struct KINNULLGAME_API FStrataCrawlSectorDef
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SectorIndex = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString SectorName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 EnemiesToClearForBoss = 12;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BaseEntropyFloor = 0.f;
};

USTRUCT(BlueprintType)
struct KINNULLGAME_API FStrataCrawlSkillNodeDef
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName NodeID = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Title;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString Description;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ScrapCost = 100;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float StatBonusMultiplier = 1.15f;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnStrataSectorBossReady, int32, Sector, const FString&, SectorName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnStrataPatrolClaimed, int32, ScrapEarned, int32, ItemsFound);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
    FOnStrataSectorCleared, int32, ClearedSector, bool, bCampaignComplete);

/** Five-sector repeatable combat campaign inside KINNULL's existing native runtime.
 * A new environment/map for every sector is a separate art/gameplay deliverable.
 * All earned currency is in-game-only scrap, never crypto or real-world payment.
 */
UCLASS(Blueprintable)
class KINNULLGAME_API AStrataCrawlProgressionDirector : public AActor
{
    GENERATED_BODY()
public:
    AStrataCrawlProgressionDirector();
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI Crawl|Campaign")
    TArray<FStrataCrawlSectorDef> CampaignSectors;
    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI Crawl|Skills")
    TArray<FStrataCrawlSkillNodeDef> SkillTreeCatalog;
    UPROPERTY(BlueprintAssignable, Category="AI Crawl|Campaign")
    FOnStrataSectorBossReady OnSectorBossReady;
    UPROPERTY(BlueprintAssignable, Category="AI Crawl|Campaign")
    FOnStrataSectorCleared OnSectorCleared;
    UPROPERTY(BlueprintAssignable, Category="AI Crawl|Patrol")
    FOnStrataPatrolClaimed OnPatrolClaimed;

    // Only call for authoritative zero-health enemy transitions.
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Campaign")
    bool RecordSectorElimination();

    // Only call for a real boss defeat AFTER the current kill threshold.
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Campaign")
    bool CompleteSectorBoss();

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Skills")
    bool TryPurchaseSkillNode(FName NodeID);

    UFUNCTION(BlueprintPure, Category="AI Crawl|Skills")
    bool HasSkill(FName NodeID) const;

    // Deterministically settle capped in-game rewards when the player returns.
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Patrol")
    bool SetOfflinePatrolEnabled(bool bEnabled);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Patrol")
    bool ClaimOfflinePatrol();

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    int32 GetCurrentSector() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    bool IsBossReady() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    bool IsCampaignComplete() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    FString GetSectorName() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    int32 GetSectorEliminations() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    int32 GetSectorGoal() const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Campaign")
    int32 GetScrap() const;

private:
    UStrataCrawlSaveSubsystem* Saved() const;
    void InitializeDefaults();
};
