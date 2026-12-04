#include "StrataProgressionComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "JsonObjectConverter.h"

UStrataProgressionComponent::UStrataProgressionComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void UStrataProgressionComponent::BeginPlay()
{
    Super::BeginPlay();
    // Canonical state is already restored by KINNULL pawn BeginPlay.
    // The component never resets abilities when traveling between maps.
}

UStrataCrawlSaveSubsystem* UStrataProgressionComponent::Saved() const
{
    UWorld* World = GetWorld();
    UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
    return GI ? GI->GetSubsystem<UStrataCrawlSaveSubsystem>() : nullptr;
}

bool UStrataProgressionComponent::TrainAbility(FName AbilityId, float DeltaXP)
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return false;
    const FStrataCrawlMasterSave Previous = S->CurrentState();
    if (!ApplyTrainingInMemory(AbilityId, DeltaXP)) return false;
    if (S->SaveMasterState()) return true;
    S->MutableState() = Previous;
    return false;
}

bool UStrataProgressionComponent::ApplyTrainingInMemory(FName AbilityId, float DeltaXP)
{
    if (AbilityId.IsNone() || !FMath::IsFinite(DeltaXP) ||
        DeltaXP <= 0.f || DeltaXP > 1000000.f) return false;

    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return false;
    FStrataCrawlMasterSave& State = S->MutableState();
    FStrataCrawlAbilityRecord* Node = State.PersistentAbilities.FindByPredicate(
        [AbilityId](const FStrataCrawlAbilityRecord& N)
        {
            return N.AbilityId == AbilityId;
        });
    if (!Node)
    {
        if (State.PersistentAbilities.Num() >= 128) return false;
        FStrataCrawlAbilityRecord NewNode;
        NewNode.AbilityId = AbilityId;
        State.PersistentAbilities.Add(NewNode);
        Node = &State.PersistentAbilities.Last();
    }
    Node->TrainingXP = FMath::Min(10000000.f, Node->TrainingXP + DeltaXP);
    while (Node->MasteryLevel < 100)
    {
        const float Threshold = 100.f * FMath::Pow(1.25f, Node->MasteryLevel - 1);
        if (Node->TrainingXP < Threshold) break;
        Node->TrainingXP -= Threshold;
        ++Node->MasteryLevel;
        Node->BasePowerScalar = FMath::Min(1000.f, Node->BasePowerScalar + 0.15f);
    }
    return true;
}

float UStrataProgressionComponent::GetEffectiveAbilityPower(
    FName AbilityId, float WeatherPenaltyMultiplier) const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    if (!S || !FMath::IsFinite(WeatherPenaltyMultiplier)) return 0.f;
    const FStrataCrawlMasterSave& P = S->CurrentState();
    const FStrataCrawlAbilityRecord* Node = P.PersistentAbilities.FindByPredicate(
        [AbilityId](const FStrataCrawlAbilityRecord& N){ return N.AbilityId == AbilityId; });
    if (!Node) return 0.f;
    const float Power = Node->BasePowerScalar *
        (1.f + (Node->MasteryLevel - 1) * .1f);
    if (!Node->bAffectedByEnvironment) return Power;

    const float Penalty = FMath::Clamp(WeatherPenaltyMultiplier, 0.1f, 2.f);
    const float Protected = FMath::Lerp(1.f, Penalty, 1.f - P.EnvironmentResistance);
    return Power * Protected;
}

TArray<FStrataCrawlAbilityRecord> UStrataProgressionComponent::GetAbilities() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S ? S->CurrentState().PersistentAbilities
        : TArray<FStrataCrawlAbilityRecord>{};
}

bool UStrataProgressionComponent::SetAbilityEnvironmentSensitive(
    FName AbilityId, bool bSensitive)
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S || AbilityId.IsNone()) return false;
    FStrataCrawlMasterSave& P = S->MutableState();
    FStrataCrawlAbilityRecord* Node = P.PersistentAbilities.FindByPredicate(
        [AbilityId](const FStrataCrawlAbilityRecord& N){ return N.AbilityId == AbilityId; });
    if (!Node) return false;
    if (Node->bAffectedByEnvironment == bSensitive) return true;
    Node->bAffectedByEnvironment = bSensitive;
    if (S->SaveMasterState()) return true;
    Node->bAffectedByEnvironment = !bSensitive;
    return false;
}

bool UStrataProgressionComponent::SetEnvironmentResistance(float Resistance)
{
    if (!FMath::IsFinite(Resistance) || Resistance < 0.f || Resistance > 1.f) return false;
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return false;
    FStrataCrawlMasterSave& P = S->MutableState();
    const float Previous = P.EnvironmentResistance;
    P.EnvironmentResistance = Resistance;
    if (S->SaveMasterState()) return true;
    P.EnvironmentResistance = Previous;
    return false;
}

FString UStrataProgressionComponent::ExportProgressionJson() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return FString();
    const FStrataCrawlMasterSave& P = S->CurrentState();
    FStrataCrawlAbilitySnapshot Snapshot;
    Snapshot.EnvironmentResistance = P.EnvironmentResistance;
    Snapshot.Abilities = P.PersistentAbilities;
    Snapshot.Abilities.Sort([](const FStrataCrawlAbilityRecord& A,
                               const FStrataCrawlAbilityRecord& B)
    {
        return A.AbilityId.ToString() < B.AbilityId.ToString();
    });
    FString Json;
    return FJsonObjectConverter::UStructToJsonObjectString(Snapshot, Json)
        ? Json : FString();
}

bool UStrataProgressionComponent::ImportProgressionJson(const FString& Json)
{
    if (Json.IsEmpty() || Json.Len() > 4000000) return false;
    FStrataCrawlAbilitySnapshot Snapshot;
    if (!FJsonObjectConverter::JsonObjectStringToUStruct(Json, &Snapshot, 0, 0) ||
        Snapshot.FormatVersion != 1 ||
        !FMath::IsFinite(Snapshot.EnvironmentResistance) ||
        Snapshot.EnvironmentResistance < 0.f || Snapshot.EnvironmentResistance > 1.f ||
        Snapshot.Abilities.Num() > 128)
        return false;

    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return false;
    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    P.PersistentAbilities = MoveTemp(Snapshot.Abilities);
    P.EnvironmentResistance = Snapshot.EnvironmentResistance;
    // SaveMasterState validates all ability IDs, power, mastery and duplicates;
    // apply nothing permanently when invalid or the write fails.
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    return true;
}
