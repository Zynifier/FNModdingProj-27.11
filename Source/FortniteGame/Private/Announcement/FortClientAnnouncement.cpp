// Copyright Epic Games, Inc. All Rights Reserved.

#include "Announcement/FortClientAnnouncement.h"
#include "Announcement/FortClientAnnouncementManager.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "Internationalization/Text.h"
#include "Net/UnrealNetwork.h"
#include "Player/FortPlayerController.h"
#include "Replay/FortReplaySpectator.h"
#include "TimerManager.h"

AFortClientAnnouncement::AFortClientAnnouncement(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, TimeToLive(-1.000000f)
	, bRetrigger(false)
	, bDestroyOnAllClientsStopped(false)
	, Channel(EFortAnnouncementChannel::Primary)
	, Priority(10)
	, bInterrupt(false)
	, bAutoSend(true)
	, ClientDeliveryStatus(EFortAnnouncementDelivery::Created)
	, ClientDeliveryTime(-1.000000f)
{
	bReplicates = true;
	bNetTemporary = true;
	SetRemoteRoleForBackwardsCompat(ROLE_SimulatedProxy);
	NetUpdateFrequency = 1.000000f;
	NetPriority = 3.000000f;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
}

void AFortClientAnnouncement::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetLocalRole() == ROLE_Authority)
	{
		AnnouncementID = FGuid::NewGuid();
		if (bAutoSend)
		{
			AddToAnnouncementManager();
		}
	}
}

void AFortClientAnnouncement::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ClientDeliveryStatus == EFortAnnouncementDelivery::Active && EndPlayReason == EEndPlayReason::Destroyed)
	{
		StopClientAnnouncement();
	}
	FTimerManager& TimerManager = GetWorldTimerManager();
	if (TimerManager.TimerExists(TimeToLiveTimerHandle))
	{
		TimerManager.ClearTimer(TimeToLiveTimerHandle);
	}
	TimeToLiveTimerHandle.Invalidate();
	Super::EndPlay(EndPlayReason);
}

void AFortClientAnnouncement::StartClientAnnouncement()
{
	ClientDeliveryStatus = EFortAnnouncementDelivery::Active;
	OnClientAnnouncementStart();
	if (GetLocalRole() == ROLE_Authority && TimeToLive > 0.000000f)
	{
		StartTimeToLiveTimer(TimeToLive);
	}
}

bool AFortClientAnnouncement::IsEquivalentTo(const AFortClientAnnouncement* Other) const
{
	if (bRetrigger != Other->bRetrigger)
	{
		return false;
	}
	if (Other->TimeToLive != TimeToLive)
	{
		return false;
	}
	if (bDestroyOnAllClientsStopped != Other->bDestroyOnAllClientsStopped)
	{
		return false;
	}
	if (Priority != Other->Priority)
	{
		return false;
	}
	if (RecipientControllers.Num() != Other->RecipientControllers.Num())
	{
		return false;
	}
	if (RecipientControllers.Num() != 0 && FMemory::Memcmp(RecipientControllers.GetData(), Other->RecipientControllers.GetData(), sizeof(TObjectPtr<AFortPlayerController>) * RecipientControllers.Num()) != 0)
	{
		return false;
	}
	if (GetClass() != Other->GetClass())
	{
		return false;
	}
	return DisplayWidget.Get() == Other->DisplayWidget.Get();
}

void AFortClientAnnouncement::RegisterWithAnnouncementManager()
{
	if (AFortClientAnnouncementManager* AnnouncementManager = AFortClientAnnouncementManager::GetClientAnnouncementManager(GetWorld()))
	{
		AnnouncementManager->AddClientAnnouncement(this);
	}
}

TArray<TWeakObjectPtr<AFortPlayerController>> AFortClientAnnouncement::GetRecipients() const
{
	TArray<TWeakObjectPtr<AFortPlayerController>> Recipients;
	if (RecipientControllers.Num() > 0)
	{
		for (const TObjectPtr<AFortPlayerController>& RecipientController : RecipientControllers)
		{
			if (RecipientController != nullptr && RecipientController->IsA(AFortReplaySpectator::StaticClass()))
			{
				continue;
			}
			Recipients.Add(TWeakObjectPtr<AFortPlayerController>(RecipientController.Get()));
		}
	}
	else
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			APlayerController* PlayerController = It->Get();
			if (PlayerController != nullptr && PlayerController->IsA(AFortPlayerController::StaticClass()) && !PlayerController->IsA(AFortReplaySpectator::StaticClass()))
			{
				Recipients.Add(TWeakObjectPtr<AFortPlayerController>(static_cast<AFortPlayerController*>(PlayerController)));
			}
		}
	}
	return Recipients;
}

void AFortClientAnnouncement::AddToAnnouncementManager()
{
	if (AFortClientAnnouncementManager::GetClientAnnouncementManager(GetWorld()) != nullptr)
	{
		RegisterWithAnnouncementManager();
	}
	else
	{
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AFortClientAnnouncement::AddToAnnouncementManager));
	}
}

void AFortClientAnnouncement::StartTimeToLiveTimer(float Duration)
{
	GetWorldTimerManager().SetTimer(TimeToLiveTimerHandle, this, &AFortClientAnnouncement::StopClientAnnouncement, Duration, false, -1.000000f);
}

void AFortClientAnnouncement::CancelClientAnnouncement()
{
	if (AFortClientAnnouncementManager* AnnouncementManager = AFortClientAnnouncementManager::GetClientAnnouncementManager(GetWorld()))
	{
		AnnouncementManager->CancelClientAnnouncement(this);
	}
}

int32 AFortClientAnnouncement::GetPriority()
{
	return Priority;
}

void AFortClientAnnouncement::StopClientAnnouncement()
{
	if (ClientDeliveryStatus != EFortAnnouncementDelivery::Stopped)
	{
		if (ClientDeliveryStatus == EFortAnnouncementDelivery::Active)
		{
			OnClientAnnouncementStop();
			if (OnAnnouncementStopped.IsBound())
			{
				OnAnnouncementStopped.Broadcast(this);
			}
		}
		ClientDeliveryStatus = EFortAnnouncementDelivery::Stopped;
		if (AFortClientAnnouncementManager* AnnouncementManager = AFortClientAnnouncementManager::GetClientAnnouncementManager(GetWorld()))
		{
			AnnouncementManager->RemoveClientAnnouncement(this);
		}
		if (!IsPendingKillPending())
		{
			Destroy(false, true);
		}
	}
}

void AFortClientAnnouncement::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortClientAnnouncement, AnnouncementID);
	DOREPLIFETIME(AFortClientAnnouncement, Priority);
	DOREPLIFETIME(AFortClientAnnouncement, bInterrupt);
	DOREPLIFETIME(AFortClientAnnouncement, RecipientControllers);
}

AFortClientAnnouncement_Basic::AFortClientAnnouncement_Basic(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AFortClientAnnouncement_Basic::StartClientAnnouncement()
{
	if (BasicData.DisplayTime == 0.000000f)
	{
		BasicData.DisplayTime = 6.000000f;
	}
	Super::StartClientAnnouncement();
}

bool AFortClientAnnouncement_Basic::IsEquivalentTo(const AFortClientAnnouncement* Other) const
{
	if (Other == nullptr || !Other->IsA(AFortClientAnnouncement_Basic::StaticClass()))
	{
		return false;
	}
	const AFortClientAnnouncement_Basic* OtherBasic = static_cast<const AFortClientAnnouncement_Basic*>(Other);
	return OtherBasic->BasicData.DetailText.EqualTo(BasicData.DetailText)
		&& OtherBasic->BasicData.GamepadDetailText.EqualTo(BasicData.GamepadDetailText)
		&& OtherBasic->BasicData.TitleText.EqualTo(BasicData.TitleText)
		&& Super::IsEquivalentTo(Other);
}

void AFortClientAnnouncement_Basic::OnRep_BasicData(const FFortClientAnnouncementData_Basic& PreviousBasicData)
{
	if (OnUpdateAnnouncementData.IsBound())
	{
		OnUpdateAnnouncementData.Broadcast(this);
	}
}

void AFortClientAnnouncement_Basic::SetDetailText(FText DetailText)
{
	if (!DetailText.IsEmpty() && !DetailText.EqualTo(BasicData.DetailText))
	{
		BasicData.DetailText = DetailText;
		if (OnUpdateAnnouncementData.IsBound())
		{
			OnUpdateAnnouncementData.Broadcast(this);
		}
	}
}

void AFortClientAnnouncement_Basic::SetDisplayTime(float DisplayTime)
{
	BasicData.DisplayTime = DisplayTime;
	if (OnUpdateAnnouncementData.IsBound())
	{
		OnUpdateAnnouncementData.Broadcast(this);
	}
}

void AFortClientAnnouncement_Basic::SetIcon(FSlateBrush& Icon)
{
	if (!(Icon == BasicData.Icon))
	{
		BasicData.Icon = Icon;
		if (OnUpdateAnnouncementData.IsBound())
		{
			OnUpdateAnnouncementData.Broadcast(this);
		}
	}
}

void AFortClientAnnouncement_Basic::SetTitleText(FText TitleText)
{
	if (!TitleText.IsEmpty() && !TitleText.EqualTo(BasicData.TitleText))
	{
		BasicData.TitleText = TitleText;
		if (OnUpdateAnnouncementData.IsBound())
		{
			OnUpdateAnnouncementData.Broadcast(this);
		}
	}
}

void AFortClientAnnouncement_Basic::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AFortClientAnnouncement_Basic, BasicData);
}
