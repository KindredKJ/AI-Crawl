#include "StrataCrawlProgressionDirector.h"

#include "StrataCrawlSystems.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Misc/DateTime.h"

AStrataCrawlProgressionDirector::AStrataCrawlProgressionDirector()
{
    PrimaryActorTick.bCanEverTick = false;
}

void AStrataCrawlProgressionDirector::BeginPlay()
{
    Super::BeginPlay();
    InitializeDefaults();
}

UStrataCrawlSaveSubsystem* AStrataCrawlProgressionDirector::Saved() const
{
    UGameInstance* GI = GetGameInstance();
    return GI ? GI->GetSubsystem<UStrataCrawlSaveSubsystem>() : nullptr;
}

void AStrataCrawlProgressionDirector::InitializeDefaults()
{
    if (CampaignSectors.IsEmpty())
    {
        auto Add = [this](int32 Index, const TCHAR* Name, int32 Eliminations, float Heat)
        {
            FStrataCrawlSectorDef Sector;
            Sector.SectorIndex = Index;
            Sector.SectorName = Name;
            Sector.EnemiesToClearForBoss = Eliminations;
            Sector.BaseEntropyFloor = Heat;
            CampaignSectors.Add(MoveTemp(Sector));
        };
        Add(1, TEXT("Outer Foundry"), 12, 0.f);
        Add(2, TEXT("Cryo Data Vault"), 18, .20f);
        Add(3, TEXT("Neural Relay Spire"), 25, .40f);
        Add(4, TEXT("Entropy Rift"), 32, .65f);
        Add(5, TEXT("KINNULL Core Throne"), 40, .85f);
    }
    if (SkillTreeCatalog.IsEmpty())
    {
        auto Add = [this](const TCHAR* Id, const TCHAR* Title, const TCHAR* Description,
                          int32 Cost, float Bonus)
        {
            FStrataCrawlSkillNodeDef Node;
            Node.NodeID = FName(Id);
            Node.Title = Title;
            Node.Description = Description;
            Node.ScrapCost = Cost;
            Node.StatBonusMultiplier = Bonus;
            SkillTreeCatalog.Add(MoveTemp(Node));
        };
        Add(TEXT("SKILL_OVERCLOCK_CAP"), TEXT("Unchained Overclock"),
            TEXT("Raises the maximum overclock multiplier"), 150, 1.25f);
        Add(TEXT("SKILL_SYMBIOTE_SYNC"), TEXT("Dual-Mind Resonance"),
            TEXT("Improves AI co-pilot synchronization"), 250, 1.30f);
        Add(TEXT("SKILL_DESPERATION_EDGE"), TEXT("Crimson Desperation"),
            TEXT("Boosts strikes at critical hull integrity"), 350, 1.40f);
        Add(TEXT("SKILL_SW08_SYNTHESIS"), TEXT("Algebraic Move Synthesis"),
            TEXT("Adds damage to synthesized combat actions"), 500, 1.35f);
        Add(TEXT("SKILL_ENTROPY_HARVEST"), TEXT("Entropy Matter Siphon"),
            TEXT("Rewards combat with additional repair material"), 700, 1.20f);
        Add(TEXT("SKILL_GENESIS_AVATAR"), TEXT("KINNULL Ascendant Form"),
            TEXT("Strengthens the Genesis Prime form"), 1000, 1.60f);
    }
}

int32 AStrataCrawlProgressionDirector::GetCurrentSector() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S ? S->CurrentState().CampaignSector : 1;
}

bool AStrataCrawlProgressionDirector::IsBossReady() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S && S->CurrentState().bSectorBossReady && !S->CurrentState().bCampaignComplete;
}

bool AStrataCrawlProgressionDirector::IsCampaignComplete() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S && S->CurrentState().bCampaignComplete;
}

FString AStrataCrawlProgressionDirector::GetSectorName() const
{
    const int32 Index = GetCurrentSector() - 1;
    return CampaignSectors.IsValidIndex(Index)
        ? CampaignSectors[Index].SectorName : TEXT("Uncharted Sector");
}

int32 AStrataCrawlProgressionDirector::GetSectorEliminations() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S ? S->CurrentState().SectorEliminations : 0;
}

int32 AStrataCrawlProgressionDirector::GetScrap() const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S ? S->CurrentState().Scrap : 0;
}

int32 AStrataCrawlProgressionDirector::GetSectorGoal() const
{
    const int32 Index = GetCurrentSector() - 1;
    return CampaignSectors.IsValidIndex(Index)
        ? FMath::Max(1, CampaignSectors[Index].EnemiesToClearForBoss) : 12;
}

bool AStrataCrawlProgressionDirector::RecordSectorElimination()
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S || S->CurrentState().bCampaignComplete ||
        S->CurrentState().bSectorBossReady) return false;

    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    P.SectorEliminations = FMath::Min(GetSectorGoal(), P.SectorEliminations + 1);
    P.Scrap = FMath::Min(100000000, P.Scrap + 10);
    const bool bNewBoss = P.SectorEliminations >= GetSectorGoal();
    if (bNewBoss) P.bSectorBossReady = true;
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    if (bNewBoss) OnSectorBossReady.Broadcast(P.CampaignSector, GetSectorName());
    return true;
}

bool AStrataCrawlProgressionDirector::CompleteSectorBoss()
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S || !S->CurrentState().bSectorBossReady ||
        S->CurrentState().bCampaignComplete) return false;

    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    const int32 Cleared = P.CampaignSector;
    const bool bComplete = Cleared >= CampaignSectors.Num();
    P.LiberatedSectors.AddUnique(FName(*FString::Printf(TEXT("KINNULL_SECTOR_%02d"), Cleared)));
    P.Scrap = FMath::Min(100000000, P.Scrap + 100 * Cleared);
    P.bCampaignComplete = bComplete;
    if (!bComplete) P.CampaignSector = FMath::Min(CampaignSectors.Num(), Cleared + 1);
    P.SectorEliminations = 0;
    P.bSectorBossReady = false;
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    OnSectorCleared.Broadcast(Cleared, bComplete);
    return true;
}

bool AStrataCrawlProgressionDirector::TryPurchaseSkillNode(FName NodeID)
{
    if (NodeID.IsNone()) return false;
    const FStrataCrawlSkillNodeDef* Def = SkillTreeCatalog.FindByPredicate(
        [NodeID](const FStrataCrawlSkillNodeDef& Item){ return Item.NodeID == NodeID; });
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!Def || !S || Def->ScrapCost <= 0 ||
        S->CurrentState().UnlockedSkillNodes.Contains(NodeID) ||
        S->CurrentState().Scrap < Def->ScrapCost) return false;

    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    P.Scrap -= Def->ScrapCost;
    P.UnlockedSkillNodes.AddUnique(NodeID);
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    return true;
}

bool AStrataCrawlProgressionDirector::HasSkill(FName NodeID) const
{
    const UStrataCrawlSaveSubsystem* S = Saved();
    return S && S->CurrentState().UnlockedSkillNodes.Contains(NodeID);
}

bool AStrataCrawlProgressionDirector::SetOfflinePatrolEnabled(bool bEnabled)
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S) return false;
    if (S->CurrentState().bPatrolEnabled == bEnabled) return true;
    // Settle only when there is sufficient elapsed time. A recent enable
    // must never prevent disable; the player can stop patrol immediately.
    if (S->CurrentState().bPatrolEnabled && !bEnabled)
    {
        const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();
        const int64 Elapsed = Now - S->CurrentState().LastPatrolSettlementUtc;
        if (Elapsed >= 120 && !ClaimOfflinePatrol()) return false;
    }
    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    P.bPatrolEnabled = bEnabled;
    P.LastPatrolSettlementUtc = bEnabled ? FDateTime::UtcNow().ToUnixTimestamp() : 0;
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    return true;
}

bool AStrataCrawlProgressionDirector::ClaimOfflinePatrol()
{
    UStrataCrawlSaveSubsystem* S = Saved();
    if (!S || !S->CurrentState().bPatrolEnabled ||
        S->CurrentState().LastPatrolSettlementUtc <= 0) return false;

    const int64 Now = FDateTime::UtcNow().ToUnixTimestamp();
    const int64 Elapsed = Now - S->CurrentState().LastPatrolSettlementUtc;
    if (Elapsed < 120) return false;
    // Rewards represent time-based game simulation, NOT background execution
    // of an actual AI game client or networked agent.
    const int64 CappedSeconds = FMath::Min<int64>(Elapsed, 24LL * 3600);
    const int32 Drops = FMath::Min(72, static_cast<int32>(CappedSeconds / 1200));
    const int32 Scrap = FMath::Min(3600, static_cast<int32>(CappedSeconds / 120));
    if (Scrap <= 0) return false;

    const FStrataCrawlMasterSave Previous = S->CurrentState();
    FStrataCrawlMasterSave& P = S->MutableState();
    P.LastPatrolSettlementUtc = Now;
    P.Scrap = FMath::Min(100000000, P.Scrap + Scrap);
    // ItemsFound is a count of loot opportunities, not silently minted inventory.
    if (!S->SaveMasterState())
    {
        P = Previous;
        return false;
    }
    OnPatrolClaimed.Broadcast(Scrap, Drops);
    return true;
}
