#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StrataCrawlSystems.h"
#include "StrataProgressionComponent.generated.h"

USTRUCT()
struct FStrataCrawlAbilitySnapshot
{
    GENERATED_BODY()
    UPROPERTY() int32 FormatVersion = 1;
    UPROPERTY() float EnvironmentResistance = 1.f;
    UPROPERTY() TArray<FStrataCrawlAbilityRecord> Abilities;
};

/** Training is saved at the GameInstance level, not tied to a map or weather. */
UCLASS(ClassGroup=(StrataCast), meta=(BlueprintSpawnableComponent))
class KINNULLGAME_API UStrataProgressionComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UStrataProgressionComponent();
    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Abilities")
    bool TrainAbility(FName AbilityId, float DeltaXP);
    /** Native-only batched training: caller must commit the shared master save. */
    bool ApplyTrainingInMemory(FName AbilityId, float DeltaXP);

    UFUNCTION(BlueprintPure, Category="AI Crawl|Abilities")
    float GetEffectiveAbilityPower(FName AbilityId, float WeatherPenaltyMultiplier) const;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Abilities")
    TArray<FStrataCrawlAbilityRecord> GetAbilities() const;

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Abilities")
    bool SetAbilityEnvironmentSensitive(FName AbilityId, bool bSensitive);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Abilities")
    bool SetEnvironmentResistance(float Resistance);

    UFUNCTION(BlueprintPure, Category="AI Crawl|Abilities")
    FString ExportProgressionJson() const;

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Abilities")
    bool ImportProgressionJson(const FString& JsonPayload);

private:
    UStrataCrawlSaveSubsystem* Saved() const;
};