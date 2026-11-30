// Copyright Epic Games, Inc. All Rights Reserved.

#include "Announcement/FortClientAnnouncementManager.h"
#include "Announcement/FortClientAnnouncement.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FortAssetManager.h"
#include "FortGameData.h"
#include "FortGameState.h"
#include "FortKismetLibrary.h"
#include "Missions/FortMission.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Player/FortPlayerController.h"

AFortClientAnnouncementManager::AFortClientAnnouncementManager(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bReplicates = true;
	NetUpdateFrequency = 1.000000f;
	NetPriority = 3.000000f;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
}

void AFortClientAnnouncementManager::Reset()
{
	TArray<TWeakObjectPtr<AFortClientAnnouncement>> ClientAnnouncementsCopy = ClientAnnouncements;
	for (const TWeakObjectPtr<AFortClientAnnouncement>& WeakAnnouncement : ClientAnnouncementsCopy)
	{
		if (AFortClientAnnouncement* Announcement = WeakAnnouncement.Get())
		{
			CancelClientAnnouncement(Announcement);
		}
	}

	TArray<TWeakObjectPtr<AFortClientAnnouncement>> LocalClientAnnouncementsCopy = LocalClientAnnouncements;
	for (const TWeakObjectPtr<AFortClientAnnouncement>& WeakAnnouncement : LocalClientAnnouncementsCopy)
	{
		if (AFortClientAnnouncement* Announcement = WeakAnnouncement.Get())
		{
			CancelClientAnnouncement(Announcement);
		}
	}
}

void AFortClientAnnouncementManager::AddClientAnnouncement(AFortClientAnnouncement* Announcement)
{
	if (Announcement == nullptr)
	{
		UE_LOG(LogFortMission, Error, TEXT("AFortClientAnnouncementManager::AddClientAnnouncement() Attempting to add a null announcement! "));
		return;
	}

	const bool bIsAuthority = GetLocalRole() == ROLE_Authority;
	TArray<TWeakObjectPtr<AFortClientAnnouncement>>& Announcements = bIsAuthority ? ClientAnnouncements : LocalClientAnnouncements;
	if (Announcements.Find(Announcement) != INDEX_NONE)
	{
		return;
	}

	if (Announcement->bRetrigger)
	{
		for (int32 AnnouncementIndex = 0; AnnouncementIndex < Announcements.Num(); ++AnnouncementIndex)
		{
			AFortClientAnnouncement* ExistingAnnouncement = Announcements[AnnouncementIndex].Get();
			if (ExistingAnnouncement != nullptr && Announcement->IsEquivalentTo(ExistingAnnouncement))
			{
				CancelClientAnnouncement(ExistingAnnouncement);
				--AnnouncementIndex;
			}
		}
	}

	Announcements.Add(Announcement);

	if (IsNetMode(NM_DedicatedServer))
	{
		const float TimeToLive = Announcement->TimeToLive;
		if (TimeToLive > 0.000000f)
		{
			Announcement->StartTimeToLiveTimer(TimeToLive);
		}
	}

	if (bIsAuthority)
	{
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortClientAnnouncementManager, ClientAnnouncements, this);
		ForceNetUpdate();

		if (Announcement->bDestroyOnAllClientsStopped)
		{
			if (AFortClientAnnouncement* TrackedAnnouncement = FindClientAnnouncement(Announcement->AnnouncementID))
			{
				AnnouncementRecipients.Add(Announcement->AnnouncementID, TrackedAnnouncement->GetRecipients());
			}
		}

		if (IsNetMode(NM_Standalone))
		{
			OnRep_ClientAnnouncements(ClientAnnouncements);
		}
	}
	else
	{
		ReceiveClientAnnouncement(Announcement);
	}
}

void AFortClientAnnouncementManager::CancelClientAnnouncement(AFortClientAnnouncement* Announcement)
{
	if (Announcement != nullptr)
	{
		ForceNetUpdate();
		CancelledAnnouncements.AddUnique(Announcement->AnnouncementID);
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortClientAnnouncementManager, CancelledAnnouncements, this);
		Announcement->StopClientAnnouncement();
	}
}

void AFortClientAnnouncementManager::RemoveClientAnnouncement(AFortClientAnnouncement* Announcement)
{
	if (GetLocalRole() == ROLE_Authority)
	{
		ClientAnnouncements.Remove(Announcement);
		ClientAnnouncements.Remove(nullptr);
		MARK_PROPERTY_DIRTY_FROM_NAME(AFortClientAnnouncementManager, ClientAnnouncements, this);
	}

	if (!IsNetMode(NM_DedicatedServer))
	{
		LocalClientAnnouncements.Remove(Announcement);
		LocalClientAnnouncements.Remove(nullptr);

		const EFortAnnouncementChannel AnnouncementChannel = Announcement->Channel;
		if (AFortPlayerController* PlayerController = Cast<AFortPlayerController>(GEngine->GetFirstLocalPlayerController(GetWorld())))
		{
			PlayerController->ServerAnnouncementStoppedOnClient(Announcement->AnnouncementID);
		}

		RemoveFromChannelQueues(Announcement);
		UpdateChannel(AnnouncementChannel);
	}
}

AFortClientAnnouncement* AFortClientAnnouncementManager::FindClientAnnouncement(const FGuid& AnnouncementID) const
{
	for (int32 AnnouncementIndex = 0; AnnouncementIndex < ClientAnnouncements.Num(); ++AnnouncementIndex)
	{
		AFortClientAnnouncement* Announcement = ClientAnnouncements[AnnouncementIndex].Get();
		if (Announcement != nullptr && Announcement->AnnouncementID == AnnouncementID)
		{
			return Announcement;
		}
	}

	for (int32 AnnouncementIndex = 0; AnnouncementIndex < LocalClientAnnouncements.Num(); ++AnnouncementIndex)
	{
		AFortClientAnnouncement* Announcement = LocalClientAnnouncements[AnnouncementIndex].Get();
		if (Announcement != nullptr && Announcement->AnnouncementID == AnnouncementID)
		{
			return Announcement;
		}
	}

	return nullptr;
}

AFortClientAnnouncementManager* AFortClientAnnouncementManager::GetClientAnnouncementManager(const UObject* WorldContextObject)
{
	UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::LogAndReturnNull);
	if (World == nullptr)
	{
		return nullptr;
	}

	AFortGameState* FortGameState = Cast<AFortGameState>(World->GetGameState());
	return FortGameState != nullptr ? FortGameState->GetAnnouncementManager() : nullptr;
}

void AFortClientAnnouncementManager::OnRep_CancelledAnnouncements()
{
	for (TActorIterator<AFortClientAnnouncement> It(GetWorld()); It; ++It)
	{
		AFortClientAnnouncement* Announcement = *It;
		if (Announcement->ClientDeliveryStatus != EFortAnnouncementDelivery::Stopped && CancelledAnnouncements.Contains(Announcement->AnnouncementID))
		{
			Announcement->StopClientAnnouncement();
		}
	}
}

void AFortClientAnnouncementManager::OnRep_ClientAnnouncements(TArray<TWeakObjectPtr<AFortClientAnnouncement>>& PreviousClientAnnouncements)
{
	for (int32 AnnouncementIndex = 0; AnnouncementIndex < ClientAnnouncements.Num(); ++AnnouncementIndex)
	{
		AFortClientAnnouncement* Announcement = ClientAnnouncements[AnnouncementIndex].Get();
		if (Announcement != nullptr && Announcement->ClientDeliveryStatus == EFortAnnouncementDelivery::Created)
		{
			if (ensure(IsValid(Announcement)))
			{
				ReceiveClientAnnouncement(Announcement);
			}
		}
	}
}

void AFortClientAnnouncementManager::ReceiveClientAnnouncement(AFortClientAnnouncement* Announcement)
{
	if (IsNetMode(NM_DedicatedServer) || Announcement == nullptr)
	{
		return;
	}

	TArray<APlayerController*> LocalPlayerControllers;
	GEngine->GetAllLocalPlayerControllers(LocalPlayerControllers);

	bool bIsRecipient = LocalPlayerControllers.Num() == 0;
	for (APlayerController* LocalPlayerController : LocalPlayerControllers)
	{
		AFortPlayerController* FortPlayerController = Cast<AFortPlayerController>(LocalPlayerController);
		if (Announcement->RecipientControllers.Num() == 0 || (FortPlayerController != nullptr && Announcement->RecipientControllers.Contains(FortPlayerController)))
		{
			bIsRecipient = true;
			break;
		}
		bIsRecipient = false;
	}

	if (bIsRecipient)
	{
		Announcement->ClientDeliveryStatus = EFortAnnouncementDelivery::Received;
		Announcement->ClientDeliveryTime = static_cast<float>(GetWorld()->GetTimeSeconds());
		QueueClientAnnouncement(Announcement);
		UpdateChannel(Announcement->Channel);
	}
	else
	{
		Announcement->ClientDeliveryStatus = EFortAnnouncementDelivery::Ignored;
		Announcement->Destroy(false, true);
	}
}

void AFortClientAnnouncementManager::QueueClientAnnouncement(AFortClientAnnouncement* Announcement)
{
	if (!ensure(Announcement != nullptr))
	{
		return;
	}

	if (!ensure(static_cast<uint8>(Announcement->Channel) < static_cast<uint8>(EFortAnnouncementChannel::Max_None)))
	{
		return;
	}

	TArray<TObjectPtr<AFortClientAnnouncement>>& ChannelAnnouncements = Channels[static_cast<uint8>(Announcement->Channel)].Announcements;
	int32 InsertIndex = 0;
	for (; InsertIndex < ChannelAnnouncements.Num(); ++InsertIndex)
	{
		AFortClientAnnouncement* QueuedAnnouncement = ChannelAnnouncements[InsertIndex];
		if (QueuedAnnouncement == nullptr)
		{
			break;
		}

		if (Announcement->bInterrupt)
		{
			if (QueuedAnnouncement->Priority >= Announcement->Priority)
			{
				if (QueuedAnnouncement->ClientDeliveryStatus == EFortAnnouncementDelivery::Active)
				{
					QueuedAnnouncement->StopClientAnnouncement();
				}
				break;
			}
		}
		else if (QueuedAnnouncement->ClientDeliveryStatus != EFortAnnouncementDelivery::Active && QueuedAnnouncement->Priority > Announcement->Priority)
		{
			break;
		}
	}

	if (InsertIndex > 0)
	{
		const float PauseTime = UFortAssetManager::Get().GetGameData()->GetQueuedAnnouncementPauseTime(Announcement->Channel);
		if (PauseTime > 0.000000f)
		{
			FFortClientAnnouncementData_Basic PauseAnnouncementData;
			PauseAnnouncementData.DisplayTime = PauseTime;
			PauseAnnouncementData.Priority = Announcement->Priority;
			PauseAnnouncementData.bAutoSend = false;
			if (AFortClientAnnouncement_Basic* PauseAnnouncement = UFortKismetLibrary::BroadcastMessage(this, PauseAnnouncementData, nullptr, true))
			{
				PauseAnnouncement->Channel = Announcement->Channel;
				ChannelAnnouncements.Insert(PauseAnnouncement, InsertIndex++);
			}
		}
	}

	ChannelAnnouncements.Insert(Announcement, InsertIndex);
}

void AFortClientAnnouncementManager::RemoveFromChannelQueues(AFortClientAnnouncement* Announcement)
{
	for (FFortClientAnnouncementQueue& Queue : Channels)
	{
		for (int32 AnnouncementIndex = Queue.Announcements.Num() - 1; AnnouncementIndex >= 0; --AnnouncementIndex)
		{
			AFortClientAnnouncement* QueuedAnnouncement = Queue.Announcements[AnnouncementIndex];
			if (!IsValid(QueuedAnnouncement) || QueuedAnnouncement == Announcement)
			{
				Queue.Announcements.RemoveAt(AnnouncementIndex);
			}
		}
	}
}

void AFortClientAnnouncementManager::UpdateChannel(EFortAnnouncementChannel Channel)
{
	FFortClientAnnouncementQueue& Queue = Channels[static_cast<uint8>(Channel)];
	if (Queue.Announcements.Num() <= 0)
	{
		return;
	}

	AFortClientAnnouncement* Announcement = Queue.Announcements[0];
	if (!IsValid(Announcement))
	{
		RemoveFromChannelQueues(nullptr);
		if (Queue.Announcements.Num() == 0)
		{
			return;
		}
		Announcement = Queue.Announcements[0];
	}

	if (Announcement->ClientDeliveryStatus != EFortAnnouncementDelivery::Active)
	{
		Announcement->StartClientAnnouncement();
		OnNewClientAnnouncementOnClient.Broadcast(Announcement);
	}
}

void AFortClientAnnouncementManager::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(AFortClientAnnouncementManager, ClientAnnouncements, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(AFortClientAnnouncementManager, CancelledAnnouncements, Params);
}
