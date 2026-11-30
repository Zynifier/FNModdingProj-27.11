// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Math/MathFwd.h"
#include "Misc/Guid.h"
#include "FortEventName.h"
#include "Missions/EarnedBadgeEntry.h"
#include "FortMissionManager.generated.h"

class AActor;
class AFortAIPawn;
class AFortBluGloManager;
class AFortMission;
class UFortMissionEventDelegateHolder;
class UFortMissionInfoIndicator;
class UGameplayEffect;
class UObject;
class UWorld;
struct FFortMissionEvent;

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnMissionsUpdated);

UDELEGATE()
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnShowSecondaryMissionHeadersChanged);

DECLARE_MULTICAST_DELEGATE_OneParam(FOnFortMissionEventExecuted, const FFortMissionEvent&);

USTRUCT()
struct FFortMissionEventReceiverByGameplayTagQuery
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FGameplayTagQuery TagQueryEventDiscriminator;

	UPROPERTY()
	TObjectPtr<UFortMissionEventDelegateHolder> DelegateHolder;

};

USTRUCT()
struct FFortMissionUIActorHandle
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TWeakObjectPtr<AActor> AttachedActor;

	UPROPERTY()
	FVector AttachmentOffset;

	UPROPERTY()
	float MaxVisibleDistance;

	UPROPERTY()
	FGuid MissionGuid;

	UPROPERTY(Transient, NotReplicated)
	TWeakObjectPtr<UFortMissionInfoIndicator> MissionUIIndicator;

};

UCLASS(Config=Game, MinimalAPI, BlueprintType, Blueprintable)
class AFortMissionManager : public AActor
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Missions", meta=(UnsafeDuringActorConstruction="true", WorldContext="WorldContextObject"))
	static bool GetSpawnLocationActorsMatchingEntryItemQuery(UObject* WorldContextObject, const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnLocationActors);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Missions", meta=(UnsafeDuringActorConstruction="true", WorldContext="WorldContextObject"))
	static bool GetSpawnLocationActorsThatHaveAddedTagsMatchingQuery(UObject* WorldContextObject, const FGameplayTagQuery& TagQuery, TArray<AActor*>& SpawnLocationActors);

	UFUNCTION()
	virtual void OnRep_CurrentUIFocusedMission();

	virtual void ExecuteMissionEvent(const FFortMissionEvent& MissionEvent);

	virtual void UpdateMissionParticipants(const FFortMissionEvent& MissionEvent);

	void DispatchToReceivers(const FFortMissionEvent& MissionEvent, TArray<TWeakObjectPtr<UObject>>& Receivers) const;

	static AFortMissionManager* GetFortMissionManager(const UWorld* World);

	AFortMission* GetPrimaryMission() const;

	void GetMissionEventReceivers(TArray<TWeakObjectPtr<UObject>>& OutReceivers, const FGuid& ReceiversMissionGuid) const;

	UFUNCTION(BlueprintPure, Category="HUD")
	bool ShouldShowSecondaryMissionHeaders() const;

	UPROPERTY()
	TArray<FFortMissionEventName> MissionEventNames;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Gameplay Effects")
	TSoftClassPtr<UGameplayEffect> PrimaryMissionGE;

	UPROPERTY(BlueprintAssignable, Category="HUD")
	FOnShowSecondaryMissionHeadersChanged OnShouldShowSecondaryMissionHeadersChanged;

	UPROPERTY(Transient)
	bool bDisplaySecondaryMissionHeaders;

	FOnFortMissionEventExecuted OnMissionEventExecuted;

protected:
	UFUNCTION()
	virtual void MissionsUpdated();

	UFUNCTION()
	virtual void OnRep_AllMissionEnemyClasses();

	UFUNCTION()
	void OnRep_EarnedBadgesArray();

	UFUNCTION()
	virtual void OnRep_MissionUIActors();

	UPROPERTY(Replicated)
	TObjectPtr<AFortBluGloManager> BluGloManager;

	UPROPERTY()
	TArray<TObjectPtr<AFortMission>> Missions;

	UPROPERTY(ReplicatedUsing=OnRep_AllMissionEnemyClasses)
	TArray<TSubclassOf<AFortAIPawn>> AllMissionEnemyClasses;

	UPROPERTY(Transient)
	TArray<FFortMissionEventReceiverByGameplayTagQuery> ContainerSearchedMissionReceivers;

	UPROPERTY(Transient)
	TArray<FFortMissionEventReceiverByGameplayTagQuery> HarvestedMissionReceivers;

	TMap<FGuid, TArray<TWeakObjectPtr<UObject>>> MissionEventReceivers;

	UPROPERTY(ReplicatedUsing=OnRep_MissionUIActors)
	TArray<FFortMissionUIActorHandle> MissionUIActors;

	UPROPERTY(ReplicatedUsing=OnRep_CurrentUIFocusedMission)
	TObjectPtr<AFortMission> CurrentUIFocusedMission;

	UPROPERTY(Replicated)
	TObjectPtr<AFortMission> MissionClosestToPar;

	UPROPERTY(BlueprintAssignable, Category="Mission")
	FOnMissionsUpdated OnMissionsUpdated;

	UPROPERTY(Transient, ReplicatedUsing=OnRep_EarnedBadgesArray)
	FEarnedBadgeEntryArray EarnedBadgesArray;

};

