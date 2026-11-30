// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Misc/Guid.h"
#include "Announcement/FortClientAnnouncement.h"
#include "FortClientAnnouncementManager.generated.h"

class AFortClientAnnouncement;
class AFortPlayerController;

USTRUCT()
struct FFortClientAnnouncementQueue
{
	GENERATED_BODY()

public:
	UPROPERTY()
	TArray<TObjectPtr<AFortClientAnnouncement>> Announcements;

};

UCLASS(MinimalAPI)
class AFortClientAnnouncementManager : public AActor
{
	GENERATED_BODY()

public:
	AFortClientAnnouncementManager(const FObjectInitializer& ObjectInitializer);

	virtual void Reset() override;

	virtual void AddClientAnnouncement(AFortClientAnnouncement* Announcement);

	void CancelClientAnnouncement(AFortClientAnnouncement* Announcement);

	void RemoveClientAnnouncement(AFortClientAnnouncement* Announcement);

	AFortClientAnnouncement* FindClientAnnouncement(const FGuid& AnnouncementID) const;

	static AFortClientAnnouncementManager* GetClientAnnouncementManager(const UObject* WorldContextObject);

	FOnNewClientAnnouncementOnClientDelegate OnNewClientAnnouncementOnClient;

protected:
	UFUNCTION()
	void OnRep_CancelledAnnouncements();

	UFUNCTION()
	void OnRep_ClientAnnouncements(TArray<TWeakObjectPtr<AFortClientAnnouncement>>& PreviousClientAnnouncements);

	void ReceiveClientAnnouncement(AFortClientAnnouncement* Announcement);

	void QueueClientAnnouncement(AFortClientAnnouncement* Announcement);

	void RemoveFromChannelQueues(AFortClientAnnouncement* Announcement);

	void UpdateChannel(EFortAnnouncementChannel Channel);

	UPROPERTY(ReplicatedUsing=OnRep_ClientAnnouncements)
	TArray<TWeakObjectPtr<AFortClientAnnouncement>> ClientAnnouncements;

	UPROPERTY()
	TArray<TWeakObjectPtr<AFortClientAnnouncement>> LocalClientAnnouncements;

	UPROPERTY(ReplicatedUsing=OnRep_CancelledAnnouncements)
	TArray<FGuid> CancelledAnnouncements;

	UPROPERTY(meta=(ArraySizeEnum="/Script/FortniteGame.EFortAnnouncementChannel"))
	FFortClientAnnouncementQueue Channels[3];

	TMap<FGuid, TArray<TWeakObjectPtr<AFortPlayerController>>> AnnouncementRecipients;

};
