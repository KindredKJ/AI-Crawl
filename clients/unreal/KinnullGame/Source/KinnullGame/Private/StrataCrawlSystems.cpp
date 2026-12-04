#include "StrataCrawlSystems.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/PostProcessComponent.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/MeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

FString UStrataCrawlSaveSubsystem::SavePath() const
{
    return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("StrataCast"), TEXT("StrataCastMasterSave.json"));
}

bool UStrataCrawlSaveSubsystem::Validate(const FStrataCrawlMasterSave& Value)
{
    if (Value.FormatVersion != 1 || Value.RiderLevel < 1 || Value.RiderLevel > 100000 ||
        !FMath::IsFinite(Value.CurrentXP) || Value.CurrentXP < 0.0f ||
        Value.CurrentXP > 1000000000.0f || Value.ReclaimedKINNULLShards < 0 ||
        Value.ReclaimedKINNULLShards > 1000000 ||
        Value.LiberatedSectors.Num() > 10000 ||
        Value.UnlockedSkillNodes.Num() > 10000 ||
        Value.UnlockedInventory.Num() > 10000 ||
        Value.DiscoveredLoreIds.Num() > 10000 ||
        Value.PersistentAbilities.Num() > 128 ||
        !FMath::IsFinite(Value.EnvironmentResistance) ||
        Value.EnvironmentResistance < 0.f || Value.EnvironmentResistance > 1.f ||
        Value.CampaignSector < 1 || Value.CampaignSector > 5 ||
        Value.SectorEliminations < 0 || Value.SectorEliminations > 100000 ||
        Value.Scrap < 0 || Value.Scrap > 100000000 ||
        Value.LastPatrolSettlementUtc < 0 ||
        Value.LastPatrolSettlementUtc > 4102444800LL ||
        (Value.bCampaignComplete && Value.CampaignSector != 5))
        return false;

    const FVector& P = Value.LastSafeWorldLocation;
    if (!FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y) || !FMath::IsFinite(P.Z) ||
        P.GetAbsMax() > 10000000.0)
        return false;

    for (const FStrataCrawlGear& Gear : Value.UnlockedInventory)
    {
        if (Gear.ItemId.IsNone() || Gear.DisplayName.Len() > 256 ||
            Gear.RequiredRiderLevel < 1 || Gear.RequiredRiderLevel > 100000 ||
            static_cast<uint8>(Gear.Rarity) > 4 ||
            !FMath::IsFinite(Gear.DamageMultiplier) ||
            Gear.DamageMultiplier < 0.0f || Gear.DamageMultiplier > 1000.0f ||
            !FMath::IsFinite(Gear.CooldownReduction) ||
            Gear.CooldownReduction < 0.0f || Gear.CooldownReduction > 1.0f)
            return false;
    }
    TSet<FName> SeenAbilities;
    for (const FStrataCrawlAbilityRecord& Ability : Value.PersistentAbilities)
    {
        if (Ability.AbilityId.IsNone() || SeenAbilities.Contains(Ability.AbilityId) ||
            Ability.MasteryLevel < 1 || Ability.MasteryLevel > 100 ||
            !FMath::IsFinite(Ability.TrainingXP) ||
            Ability.TrainingXP < 0.f || Ability.TrainingXP > 10000000.f ||
            !FMath::IsFinite(Ability.BasePowerScalar) ||
            Ability.BasePowerScalar < 0.f || Ability.BasePowerScalar > 1000.f)
            return false;
        SeenAbilities.Add(Ability.AbilityId);
    }
    if (!Value.EquippedItemId.IsNone() &&
        !Value.UnlockedInventory.ContainsByPredicate(
            [&Value](const FStrataCrawlGear& Gear)
            {
                return Gear.ItemId == Value.EquippedItemId &&
                    Value.RiderLevel >= Gear.RequiredRiderLevel;
            }))
        return false;
    return true;
}

void UStrataCrawlSaveSubsystem::SetSavedState(const FStrataCrawlMasterSave& NewState)
{
    if (Validate(NewState))
        Payload = NewState;
}

bool UStrataCrawlSaveSubsystem::SaveMasterState()
{
    if (!Validate(Payload)) return false;

    FString Json;
    if (!FJsonObjectConverter::UStructToJsonObjectString(Payload, Json) ||
        Json.Len() > 4000000) return false;

    const FString Target = SavePath();
    const FString Temporary = Target + TEXT(".tmp");
    const FString Backup = Target + TEXT(".bak");
    IFileManager& Files = IFileManager::Get();

    if (!Files.MakeDirectory(*FPaths::GetPath(Target), true)) return false;

    // A copy of the previously complete save enables recovery if replacement
    // fails or the new JSON is corrupt; same-directory replacement is preferred.
    if (Files.FileExists(*Target) &&
        Files.Copy(*Backup, *Target, true, true) != COPY_OK)
        return false;

    if (!FFileHelper::SaveStringToFile(
        Json, *Temporary, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM))
        return false;

    if (!Files.Move(*Target, *Temporary, true, true, false, true))
    {
        Files.Delete(*Temporary);
        return false;
    }
    return true;
}

bool UStrataCrawlSaveSubsystem::LoadMasterState()
{
    const auto TryLoad = [this](const FString& Path) -> bool
    {
        FString Json;
        if (!FFileHelper::LoadFileToString(Json, *Path) || Json.Len() > 4000000)
            return false;

        FStrataCrawlMasterSave Candidate;
        if (!FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Candidate, 0, 0) ||
            !Validate(Candidate))
            return false;
        Payload = MoveTemp(Candidate);
        return true;
    };

    const FString Target = SavePath();
    if (TryLoad(Target)) return true;

    const FString Backup = Target + TEXT(".bak");
    if (!TryLoad(Backup)) return false;

    // Restore the last valid snapshot so a later save cannot replace the
    // only good .bak with a corrupt primary. Keep the .bak intact if copy fails.
    if (IFileManager::Get().Copy(*Target, *Backup, true, true) != COPY_OK)
        UE_LOG(LogTemp, Warning, TEXT("STRATACAST: backup loaded but primary restore failed"));
    return true;
}

UStrataCrawlVisualComponent::UStrataCrawlVisualComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
}

void UStrataCrawlVisualComponent::BeginPlay()
{
    Super::BeginPlay();
    BuildMaterialBindings();
    UpdateVisuals();
}

void UStrataCrawlVisualComponent::BuildMaterialBindings()
{
    DynamicRelicMaterials.Reset();
    AActor* Owner = GetOwner();
    if (!Owner) return;

    TArray<UMeshComponent*> Meshes;
    Owner->GetComponents<UMeshComponent>(Meshes);
    for (UMeshComponent* Mesh : Meshes)
    {
        if (!IsValid(Mesh)) continue;
        for (int32 MaterialIndex = 0; MaterialIndex < Mesh->GetNumMaterials(); ++MaterialIndex)
        {
            if (!Mesh->GetMaterial(MaterialIndex)) continue;
            if (UMaterialInstanceDynamic* MID =
                Mesh->CreateDynamicMaterialInstance(MaterialIndex))
                DynamicRelicMaterials.AddUnique(MID);
        }
    }
}

FLinearColor UStrataCrawlVisualComponent::RarityColor(EStrataCrawlRarity Rarity, float Seconds)
{
    switch (Rarity)
    {
        case EStrataCrawlRarity::Standard: return FLinearColor(0.05f, 0.85f, 1.f, 1.f);
        case EStrataCrawlRarity::Augmented: return FLinearColor(0.10f, 1.f, 0.45f, 1.f);
        case EStrataCrawlRarity::Overclocked: return FLinearColor(0.15f, 0.35f, 1.f, 1.f);
        case EStrataCrawlRarity::Mythic: return FLinearColor(1.f, 0.78f, 0.12f, 1.f);
        case EStrataCrawlRarity::Genesis:
        {
            const float Magenta = 0.5f + 0.5f * FMath::Sin(Seconds * 6.5f);
            const float Gold = 0.5f + 0.5f * FMath::Cos(Seconds * 4.2f);
            return FLinearColor(1.f, FMath::Lerp(0.02f, 0.18f, Gold),
                               FMath::Lerp(0.12f, 0.48f, Magenta), 1.f);
        }
    }
    return FLinearColor::White;
}

void UStrataCrawlVisualComponent::SetOverclock(float Multiplier, bool bDesperation)
{
    Overclock = FMath::Clamp(FMath::IsFinite(Multiplier) ? Multiplier : 1.f, 1.f, 10.f);
    bDesperationWindow = bDesperation;
    UpdateVisuals();
}

void UStrataCrawlVisualComponent::SetEntropyHeat(int32 Level)
{
    EntropyHeat = FMath::Clamp(Level, 0, 5);
    UpdateVisuals();
}

void UStrataCrawlVisualComponent::SetActiveRelic(const FStrataCrawlGear& Relic)
{
    bGenesisAura = Relic.Rarity == EStrataCrawlRarity::Genesis;
    if (VisualParameters && GetWorld())
    {
        UKismetMaterialLibrary::SetScalarParameterValue(
            GetWorld(), VisualParameters, FName(TEXT("RelicAuraIntensity")),
            bGenesisAura ? 4.5f : 1.8f);
        UKismetMaterialLibrary::SetVectorParameterValue(
            GetWorld(), VisualParameters, FName(TEXT("RiderRelicEmissiveColor")),
            RarityColor(Relic.Rarity, GetWorld()->GetTimeSeconds()));
    }
}

void UStrataCrawlVisualComponent::TickComponent(
    float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Function)
{
    Super::TickComponent(DeltaTime, TickType, Function);
    if (bGenesisAura || bDesperationWindow)
        UpdateVisuals();
}

void UStrataCrawlVisualComponent::UpdateVisuals()
{
    UWorld* World = GetWorld();
    if (!World) return;

    const float Heat = static_cast<float>(EntropyHeat) / 5.f;
    const float Normalized = (Overclock - 1.f) / 9.f;
    const float Pulse = bDesperationWindow
        ? (0.5f + 0.5f * FMath::Sin(World->GetTimeSeconds() * 18.f))
        : 0.f;

    // Functional fallback even when the optional Material Parameter Collection
    // has not yet been authored or attached to a postprocess material.
    if (AActor* Owner = GetOwner())
    {
        if (UPostProcessComponent* PP = Owner->FindComponentByClass<UPostProcessComponent>())
        {
            PP->Settings.bOverride_VignetteIntensity = true;
            PP->Settings.VignetteIntensity = 0.18f + 0.25f * Pulse + Heat * 0.15f;
            PP->Settings.bOverride_BloomIntensity = true;
            PP->Settings.BloomIntensity = 0.4f + 0.7f * Normalized;
        }
    }
    // Cache MIDs once; never rebuild every frame. These parameter values take
    // effect when the bound mesh materials actually declare them.
    const float PulsePhase = World->GetTimeSeconds() * (3.f + 5.f * Normalized);
    const float PulseValue = bGenesisAura
        ? (0.5f + 0.5f * FMath::Sin(PulsePhase)) : 0.f;
    for (UMaterialInstanceDynamic* MID : DynamicRelicMaterials)
    {
        if (!IsValid(MID)) continue;
        MID->SetScalarParameterValue(TEXT("PrismaticShiftSpeed"),
            bGenesisAura ? (1.5f + 4.f * Normalized) : 0.f);
        MID->SetScalarParameterValue(TEXT("CrimsonEmissiveIntensity"),
            bGenesisAura ? (2.f + 4.f * Heat + 2.f * Normalized) : 0.f);
        MID->SetScalarParameterValue(TEXT("GenesisPrimePulse"), PulseValue);
        MID->SetVectorParameterValue(TEXT("GenesisPrimeColor"),
            RarityColor(EStrataCrawlRarity::Genesis, World->GetTimeSeconds()));
    }

    if (!VisualParameters) return;

    const auto Scalar = [&](const FName Name, float Value)
    {
        UKismetMaterialLibrary::SetScalarParameterValue(World, VisualParameters, Name, Value);
    };
    Scalar(FName(TEXT("OverclockNormalized")), Normalized);
    Scalar(FName(TEXT("SpeedLinesOpacity")), Normalized * 0.85f);
    Scalar(FName(TEXT("DesperationVignetteIntensity")), Pulse);
    Scalar(FName(TEXT("EntropyFogDensity")), Heat * 0.75f);

    UKismetMaterialLibrary::SetVectorParameterValue(
        World, VisualParameters, FName(TEXT("StrataSkyHorizonColor")),
        FMath::Lerp(FLinearColor(0.04f, 0.22f, 0.45f),
                    FLinearColor(0.85f, 0.04f, 0.14f), Heat));

    if (bGenesisAura)
        UKismetMaterialLibrary::SetVectorParameterValue(
            World, VisualParameters, FName(TEXT("RiderRelicEmissiveColor")),
            RarityColor(EStrataCrawlRarity::Genesis, World->GetTimeSeconds()));
}

void UStrataCrawlHUDWidget::NativeConstruct()
{
    Super::NativeConstruct();
    if (!WidgetTree || WidgetTree->RootWidget) return;

    UBorder* Backdrop = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("StrataHUDPanel"));
    Backdrop->SetBrushColor(FLinearColor(0.012f, 0.018f, 0.045f, 0.88f));
    Backdrop->SetPadding(FMargin(12.f, 8.f));
    UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>(
        UVerticalBox::StaticClass(), TEXT("StrataHUDStack"));
    Backdrop->SetContent(Stack);
    WidgetTree->RootWidget = Backdrop;

    const auto AddLine = [this, Stack](FName WidgetName, const TCHAR* Initial) -> UTextBlock*
    {
        UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>(
            UTextBlock::StaticClass(), WidgetName);
        Line->SetText(FText::FromString(Initial));
        Line->SetColorAndOpacity(FSlateColor(FLinearColor(0.72f, 0.93f, 1.f)));
        Stack->AddChildToVerticalBox(Line);
        return Line;
    };

    AddLine(TEXT("Title"), TEXT("STRATACAST // KINNULL"));
    ComboCounter = AddLine(TEXT("Txt_ComboCounter"), TEXT("0 HIT CHAIN"));
    ComboName = AddLine(TEXT("Txt_ComboName"), TEXT("COMBO READY"));
    OverclockLabel = AddLine(TEXT("Txt_OverclockMultiplier"), TEXT("OVERCLOCK 1.00x"));
    OverclockCharge = WidgetTree->ConstructWidget<UProgressBar>(
        UProgressBar::StaticClass(), TEXT("Bar_OverclockCharge"));
    OverclockCharge->SetPercent(0.f);
    OverclockCharge->SetFillColorAndOpacity(FLinearColor(0.15f, 0.85f, 1.f));
    Stack->AddChildToVerticalBox(OverclockCharge);
    LevelLabel = AddLine(TEXT("Txt_RiderLevelAndXP"), TEXT("RIDER LEVEL 1"));
    AuthorityLabel = AddLine(TEXT("Txt_ControlAuthorityMode"), TEXT("INPUT: HUMAN"));
    EntropyLabel = AddLine(TEXT("Txt_EntropyHeatStars"), TEXT("ENTROPY HEAT: -----"));
    CampaignLabel = AddLine(TEXT("Txt_CampaignSector"), TEXT("SECTOR 1/5 - AWAKENING"));
    ScrapLabel = AddLine(TEXT("Txt_ScrapBalance"), TEXT("SCRAP: 0  |  1-6 SKILLS"));
    GuardianLabel = AddLine(TEXT("Txt_GuardianStatus"), TEXT("GUARDIAN: NOT ENGAGED"));
    LootLabel = AddLine(TEXT("Txt_LootBannerTitle"), TEXT(""));
    LootLabel->SetVisibility(ESlateVisibility::Collapsed);
    SkillLabel = AddLine(TEXT("Txt_SkillNodeAlert"), TEXT(""));
    SkillLabel->SetVisibility(ESlateVisibility::Collapsed);
}

void UStrataCrawlHUDWidget::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
    Super::NativeTick(Geometry, DeltaTime);
    if (BannerRemaining > 0.f)
    {
        BannerRemaining -= DeltaTime;
        if (bGenesisBanner && LootLabel)
            LootLabel->SetColorAndOpacity(FSlateColor(
                UStrataCrawlVisualComponent::RarityColor(
                    EStrataCrawlRarity::Genesis,
                    GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f)));
        if (BannerRemaining <= 0.f && LootLabel)
        {
            LootLabel->SetVisibility(ESlateVisibility::Collapsed);
            bGenesisBanner = false;
        }
    }
    if (SkillRemaining > 0.f)
    {
        SkillRemaining -= DeltaTime;
        if (SkillRemaining <= 0.f && SkillLabel)
            SkillLabel->SetVisibility(ESlateVisibility::Collapsed);
    }
}

void UStrataCrawlHUDWidget::UpdateCombo(FName Id, int32 ChainCount, float Damage)
{
    if (ComboCounter)
        ComboCounter->SetText(FText::FromString(
            FString::Printf(TEXT("%d HIT CHAIN"), FMath::Max(0, ChainCount))));
    if (ComboName)
    {
        const FString Clean = Id.ToString().Replace(TEXT("_"), TEXT(" ")).ToUpper();
        ComboName->SetText(FText::FromString(
            FString::Printf(TEXT("%s  [%.0f DMG]"), *Clean, Damage)));
    }
}

void UStrataCrawlHUDWidget::UpdateOverclock(float Multiplier, bool bDesperation)
{
    const float Safe = FMath::Clamp(FMath::IsFinite(Multiplier) ? Multiplier : 1.f, 1.f, 10.f);
    if (OverclockLabel)
    {
        OverclockLabel->SetText(FText::FromString(FString::Printf(
            bDesperation ? TEXT("SHATTERED - %.2fx") : TEXT("OVERCLOCK %.2fx"), Safe)));
        OverclockLabel->SetColorAndOpacity(FSlateColor(
            bDesperation ? FLinearColor(1.f, .08f, .22f) : FLinearColor(.05f, .92f, 1.f)));
    }
    if (OverclockCharge) OverclockCharge->SetPercent((Safe - 1.f) / 9.f);
}

void UStrataCrawlHUDWidget::ShowRelic(const FStrataCrawlGear& Gear)
{
    bGenesisBanner = Gear.Rarity == EStrataCrawlRarity::Genesis;
    BannerRemaining = bGenesisBanner ? 6.5f : 4.f;
    if (!LootLabel) return;

    LootLabel->SetText(FText::FromString(FString::Printf(
        TEXT("%s: %s (x%.2f DMG / -%.0f%% CD)"),
        bGenesisBanner ? TEXT("GENESIS PRIME RELIC") : TEXT("GEAR UNLOCKED"),
        *Gear.DisplayName, Gear.DamageMultiplier, Gear.CooldownReduction * 100.f)));
    LootLabel->SetColorAndOpacity(FSlateColor(
        UStrataCrawlVisualComponent::RarityColor(Gear.Rarity, 0.f)));
    LootLabel->SetVisibility(ESlateVisibility::Visible);
}

void UStrataCrawlHUDWidget::UpdateLevel(int32 Level, FName SkillNode)
{
    if (LevelLabel)
        LevelLabel->SetText(FText::FromString(
            FString::Printf(TEXT("RIDER LEVEL %d"), FMath::Max(1, Level))));
    if (!SkillNode.IsNone() && SkillLabel)
    {
        SkillRemaining = 5.f;
        SkillLabel->SetText(FText::FromString(
            FString::Printf(TEXT("SKILL UNLOCKED: %s"), *SkillNode.ToString())));
        SkillLabel->SetVisibility(ESlateVisibility::Visible);
    }
}

void UStrataCrawlHUDWidget::UpdateAuthority(EStrataCrawlAuthority Mode)
{
    if (!AuthorityLabel) return;
    const TCHAR* Name = Mode == EStrataCrawlAuthority::AIAutonomous
        ? TEXT("INPUT: AI AUTONOMOUS")
        : Mode == EStrataCrawlAuthority::HybridCoPilot
        ? TEXT("INPUT: HUMAN + AI COPILOT") : TEXT("INPUT: HUMAN");
    AuthorityLabel->SetText(FText::FromString(Name));
}

void UStrataCrawlHUDWidget::UpdateCampaign(
    int32 Sector, int32 Eliminations, int32 Goal, int32 ScrapBalance,
    const FString& GuardianName, int32 GuardianPhase,
    float GuardianHealthFraction, bool bComplete)
{
    if (CampaignLabel)
    {
        const FString Line = bComplete
            ? TEXT("KINNULL CAMPAIGN: ALL FIVE SECTORS CLEARED")
            : FString::Printf(TEXT("SECTOR %d/5  |  ELIMINATIONS %d/%d"),
                FMath::Clamp(Sector, 1, 5),
                FMath::Max(0, Eliminations), FMath::Max(1, Goal));
        CampaignLabel->SetText(FText::FromString(Line));
    }
    if (ScrapLabel)
        ScrapLabel->SetText(FText::FromString(FString::Printf(
            TEXT("SCRAP %d  |  SKILLS: KEYS 1-6  |  PATROL: P / O"),
            FMath::Max(0, ScrapBalance))));
    if (GuardianLabel)
    {
        const FString Line = GuardianName.IsEmpty()
            ? TEXT("GUARDIAN: CLEAR HOSTILES TO SUMMON")
            : FString::Printf(TEXT("%s - PHASE %d - HEALTH %.0f%%"),
                *GuardianName, FMath::Clamp(GuardianPhase, 1, 3),
                FMath::Clamp(GuardianHealthFraction, 0.f, 1.f) * 100.f);
        GuardianLabel->SetText(FText::FromString(Line));
        GuardianLabel->SetColorAndOpacity(FSlateColor(
            GuardianName.IsEmpty() ? FLinearColor(.5f, .8f, 1.f)
                : UStrataCrawlVisualComponent::RarityColor(
                    EStrataCrawlRarity::Genesis,
                    GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f)));
    }
}

void UStrataCrawlHUDWidget::UpdateEntropyHeat(int32 HeatLevel)
{
    if (!EntropyLabel) return;
    const int32 Count = FMath::Clamp(HeatLevel, 0, 5);
    FString Stars;
    for (int32 I = 0; I < 5; ++I) Stars += I < Count ? TEXT("* ") : TEXT("- ");
    EntropyLabel->SetText(FText::FromString(TEXT("ENTROPY HEAT: ") + Stars));
}
