#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/ActorComponent.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "StrataCrawlSystems.generated.h"

class UMaterialParameterCollection;
class UMaterialInstanceDynamic;
class UPostProcessComponent;
class UBorder;
class UProgressBar;
class UTextBlock;

// KINNULL/AI Crawl owns these gameplay contracts; StrataCast owns the console.
UENUM(BlueprintType)
enum class EStrataCrawlRarity : uint8
{
    Standard, Augmented, Overclocked, Mythic, Genesis
};

UENUM(BlueprintType)
enum class EStrataCrawlAuthority : uint8
{
    HumanOnly, AIAutonomous, HybridCoPilot
};

USTRUCT(BlueprintType)
struct KINNULLGAME_API FStrataCrawlGear
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName ItemId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FString DisplayName;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) EStrataCrawlRarity Rarity = EStrataCrawlRarity::Standard;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RequiredRiderLevel = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float DamageMultiplier = 1.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CooldownReduction = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName GrantedComboModifier = NAME_None;
};

USTRUCT(BlueprintType)
struct KINNULLGAME_API FStrataCrawlAbilityRecord
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName AbilityId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 MasteryLevel = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float TrainingXP = 0.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float BasePowerScalar = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bAffectedByEnvironment = false;
};

USTRUCT(BlueprintType)
struct KINNULLGAME_API FStrataCrawlMasterSave
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 FormatVersion = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 RiderLevel = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float CurrentXP = 0.0f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 ReclaimedKINNULLShards = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> LiberatedSectors;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> UnlockedSkillNodes;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FStrataCrawlGear> UnlockedInventory;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FName EquippedItemId = NAME_None;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 CampaignSector = 1;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 SectorEliminations = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bSectorBossReady = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bCampaignComplete = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int32 Scrap = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bPatrolEnabled = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) int64 LastPatrolSettlementUtc = 0;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FStrataCrawlAbilityRecord> PersistentAbilities;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float EnvironmentResistance = 1.f;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) TArray<FName> DiscoveredLoreIds;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) bool bHasSavedWorldLocation = false;
    UPROPERTY(EditAnywhere, BlueprintReadWrite) FVector LastSafeWorldLocation = FVector::ZeroVector;
};

/** Versioned player progression/relic JSON with backup recovery.
 * Existing KINNULL-001 campaign state remains in its established USaveGame slot.
 */
UCLASS()
class KINNULLGAME_API UStrataCrawlSaveSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Save") bool SaveMasterState();
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Save") bool LoadMasterState();
    UFUNCTION(BlueprintPure, Category="AI Crawl|Save") FStrataCrawlMasterSave GetSavedState() const { return Payload; }
    UFUNCTION(BlueprintCallable, Category="AI Crawl|Save") void SetSavedState(const FStrataCrawlMasterSave& NewState);
    FStrataCrawlMasterSave& MutableState() { return Payload; }
    const FStrataCrawlMasterSave& CurrentState() const { return Payload; }

private:
    FString SavePath() const;
    static bool Validate(const FStrataCrawlMasterSave& Candidate);
    UPROPERTY(Transient) FStrataCrawlMasterSave Payload;
};

UCLASS(ClassGroup=(StrataCast), meta=(BlueprintSpawnableComponent))
class KINNULLGAME_API UStrataCrawlVisualComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UStrataCrawlVisualComponent();
    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function) override;

    // Optional artist-owned MPC; a native postprocess fallback works without it.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="AI Crawl|Visuals")
    TObjectPtr<UMaterialParameterCollection> VisualParameters;

    UFUNCTION(BlueprintPure, Category="AI Crawl|Visuals")
    static FLinearColor RarityColor(EStrataCrawlRarity Rarity, float TimeSeconds);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Visuals")
    void SetOverclock(float Multiplier, bool bDesperation);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Visuals")
    void SetEntropyHeat(int32 Level);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|Visuals")
    void SetActiveRelic(const FStrataCrawlGear& Relic);

private:
    float Overclock = 1.0f;
    int32 EntropyHeat = 0;
    bool bDesperationWindow = false;
    bool bGenesisAura = false;
    UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicRelicMaterials;
    void BuildMaterialBindings();
    void UpdateVisuals();
};

/** Programmatic UMG fallback: the HUD works without requiring a Widget Blueprint asset. */
UCLASS(BlueprintType, Blueprintable)
class KINNULLGAME_API UStrataCrawlHUDWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateCombo(FName ComboId, int32 ChainCount, float Damage);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateOverclock(float Multiplier, bool bDesperation);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void ShowRelic(const FStrataCrawlGear& Gear);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateLevel(int32 Level, FName SkillNode);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateAuthority(EStrataCrawlAuthority Mode);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateEntropyHeat(int32 HeatLevel);

    UFUNCTION(BlueprintCallable, Category="AI Crawl|HUD")
    void UpdateCampaign(int32 Sector, int32 Eliminations, int32 Goal,
        int32 ScrapBalance, const FString& GuardianName, int32 GuardianPhase,
        float GuardianHealthFraction, bool bComplete);

private:
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ComboCounter;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ComboName;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> OverclockLabel;
    UPROPERTY(Transient) TObjectPtr<UProgressBar> OverclockCharge;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LevelLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> AuthorityLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> EntropyLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CampaignLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ScrapLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> GuardianLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> LootLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SkillLabel;
    bool bGenesisBanner = false;
    float BannerRemaining = 0.0f;
    float SkillRemaining = 0.0f;
};
