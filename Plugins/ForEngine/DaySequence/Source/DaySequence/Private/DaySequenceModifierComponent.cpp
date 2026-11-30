// Copyright Epic Games, Inc. All Rights Reserved.

#include "DaySequenceModifierComponent.h"
#include "DaySequence.h"
#include "DaySequenceActor.h"
#include "DaySequenceTrack.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "MovieScene.h"
#include "MovieScenePossessable.h"
#include "MovieSceneBinding.h"
#include "Sections/MovieScene3DTransformSection.h"
#include "Sections/MovieSceneBoolSection.h"
#include "Sections/MovieSceneColorSection.h"
#include "Sections/MovieSceneDoubleSection.h"
#include "Sections/MovieSceneDoubleVectorSection.h"
#include "Sections/MovieSceneFloatSection.h"
#include "Sections/MovieSceneSubSection.h"
#include "Sections/MovieScenePrimitiveMaterialSection.h"
#include "Tracks/MovieScene3DTransformTrack.h"
#include "Tracks/MovieSceneBoolTrack.h"
#include "Tracks/MovieSceneColorTrack.h"
#include "Tracks/MovieSceneComponentMaterialTrack.h"
#include "Tracks/MovieSceneDoubleTrack.h"
#include "Tracks/MovieSceneDoubleVectorTrack.h"
#include "Tracks/MovieSceneFloatTrack.h"
#include "Tracks/MovieScenePrimitiveMaterialTrack.h"
#include "Tracks/MovieSceneSubTrack.h"
#include "Tracks/MovieSceneVisibilityTrack.h"
#include "TrackInstancePropertyBindings.h"
#include "DisplayDebugHelpers.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Kismet/KismetStringLibrary.h"
#include "Internationalization/Text.h"
#include "Stats/Stats.h"
#include "UObject/Stack.h"
#include "UObject/UnrealType.h"

static FVector EditorViewLocation;

static FString GetModifierOwnerLabel(const AActor* Owner)
{
#if WITH_EDITOR
	return Owner->GetActorLabel(true);
#else
	return Owner->GetActorNameOrLabel();
#endif
}

static float GetBoxSignedDistance(const UBoxComponent& Box, const FVector& Point)
{
	const FTransform& ComponentTransform = Box.GetComponentTransform();
	const FVector LocalPoint = ComponentTransform.InverseTransformPositionNoScale(Point);
	const FVector ScaledExtent = Box.GetScaledBoxExtent();

	const double QX = FMath::Abs(LocalPoint.X) - ScaledExtent.X;
	const double QY = FMath::Abs(LocalPoint.Y) - ScaledExtent.Y;
	const double QZ = FMath::Abs(LocalPoint.Z) - ScaledExtent.Z;

	const double OutsideX = FMath::Max(QX, 0.0);
	const double OutsideY = FMath::Max(QY, 0.0);
	const double OutsideZ = FMath::Max(QZ, 0.0);

	const double OutsideDistance = FMath::Sqrt(OutsideX * OutsideX + OutsideY * OutsideY + OutsideZ * OutsideZ);
	const double InsideDistance = FMath::Min(FMath::Max(FMath::Max(QX, QY), QZ), 0.0);
	return (float)(OutsideDistance + InsideDistance);
}

static float GetSphereSignedDistance(const USphereComponent& Sphere, const FVector& Point)
{
	const FTransform& ComponentTransform = Sphere.GetComponentTransform();
	const FVector LocalPoint = ComponentTransform.InverseTransformPositionNoScale(Point);
	return (float)(LocalPoint.Size() - Sphere.GetScaledSphereRadius());
}

static float GetCapsuleSignedDistance(const UCapsuleComponent& Capsule, const FVector& Point)
{
	const FTransform& ComponentTransform = Capsule.GetComponentTransform();
	const FVector LocalPoint = ComponentTransform.InverseTransformPositionNoScale(Point);
	const FVector Scale = ComponentTransform.GetScale3D();

	const float UnscaledRadius = Capsule.GetUnscaledCapsuleRadius();
	const float UnscaledHalfHeight = Capsule.GetUnscaledCapsuleHalfHeight();

	const float CylinderHalfHeight = (float)((float)Scale.Z * UnscaledHalfHeight) - (float)((float)FMath::Min(Scale.X, Scale.Y) * UnscaledRadius);
	const double VerticalDistance = FMath::Max(FMath::Abs(LocalPoint.Z) - CylinderHalfHeight, 0.0);

	return (float)(FMath::Sqrt(LocalPoint.X * LocalPoint.X + LocalPoint.Y * LocalPoint.Y + VerticalDistance * VerticalDistance) - FMath::Max(Scale.X, Scale.Y) * UnscaledRadius);
}

template<typename TrackType>
static TrackType* FindOrAddPropertyTrack(UMovieScene* MovieScene, const FGuid& ObjectGuid, const FName& TrackName)
{
	if (UMovieSceneTrack* ExistingTrack = MovieScene->FindTrack(TrackType::StaticClass(), ObjectGuid, TrackName))
	{
		if (TrackType* ExistingTypedTrack = Cast<TrackType>(ExistingTrack))
		{
			return ExistingTypedTrack;
		}
	}

	TrackType* NewTrack = NewObject<TrackType>(MovieScene, NAME_None, RF_Transient);
	NewTrack->ClearFlags(RF_Transactional);

	UMovieSceneSection* NewSection = NewTrack->CreateNewSection();
	NewSection->ClearFlags(RF_Transactional);
	NewSection->SetFlags(RF_Transient);
	NewSection->SetRange(TRange<FFrameNumber>::All());
	NewTrack->AddSection(*NewSection);

	MovieScene->AddGivenTrack(NewTrack, ObjectGuid);
	return NewTrack;
}

template<typename SectionType>
static SectionType* GetFirstSection(UMovieSceneTrack* Track)
{
	UMovieSceneSection* FirstSection = Track->GetAllSections()[0];
	return Cast<SectionType>(FirstSection);
}

static void SetDebugValue(FDaySequenceDebugData& DebugData, const TCHAR* Key, const FString& Value)
{
	DebugData.FindChecked(FString(Key)) = Value;
}

static void DrawDaySequenceDebugCategory(UCanvas* Canvas, const TArray<TSharedPtr<FDaySequenceDebugData>>& EntryData, const FString& CategoryName);

UDaySequenceModifierComponent::UDaySequenceModifierComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, Bias(1000)
	, DayNightCycleTime(12.0f)
	, BlendAmount(100.0f)
	, CustomVolumeBlendWeight(1.0f)
	, DayNightCycle(EDayNightCycleMode::Default)
	, BlendMode(EDaySequenceModifierBlendMode::Distance)
	, bVolumeShapesDirty(true)
	, ModifierDebugCategory(TEXT("DaySequenceModifiers"))
	, SubSectionDebugCategory(TEXT("DaySequenceSubSections"))
	, DebugLevel(0)
{
	bIgnoreBias = false;
	bUseVolume = true;
	bIsComponentEnabled = true;
	bIsEnabled = false;
	bPreview = true;

	TSharedPtr<FDaySequenceDebugData> DebugData = MakeShared<FDaySequenceDebugData>();
	DebugData->Add(TEXT("Owner Name"), FString());
	DebugData->Add(TEXT("Component Enabled"), FString());
	DebugData->Add(TEXT("Modifier Enabled"), FString());
	DebugData->Add(TEXT("Blend Weight"), FString());
	DebugData->Add(TEXT("Blend Target"), FString());

	ModifierDebugEntry = MakeShared<FDaySequenceDebugEntry>(
		[this]() -> bool
		{
			if (GetOwner()->GetLocalRole() != ROLE_Authority)
			{
				switch (DebugLevel)
				{
				case 1:
					return bIsEnabled;
				case 2:
					return bIsComponentEnabled;
				case 3:
					return true;
				}
			}
			return false;
		},
		[this, DebugData]() -> TSharedPtr<FDaySequenceDebugData>
		{
			SetDebugValue(*DebugData, TEXT("Owner Name"), GetOwner()->GetFName().ToString());
			SetDebugValue(*DebugData, TEXT("Component Enabled"), bIsComponentEnabled ? TEXT("True") : TEXT("False"));
			SetDebugValue(*DebugData, TEXT("Modifier Enabled"), bIsEnabled ? TEXT("True") : TEXT("False"));
			SetDebugValue(*DebugData, TEXT("Blend Weight"), FString::Printf(TEXT("%.5f"), GetCurrentBlendWeight()));
			SetDebugValue(*DebugData, TEXT("Blend Target"), ExternalVolumeBlendTarget.IsValid() ? ExternalVolumeBlendTarget.Get()->GetFName().ToString() : FString(TEXT("None")));
			return DebugData;
		});

	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

#if WITH_EDITOR
void UDaySequenceModifierComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.Property ? PropertyChangedEvent.Property->GetFName() : NAME_None;
	if (PropertyName != GET_MEMBER_NAME_CHECKED(UDaySequenceModifierComponent, bPreview))
	{
		if (PropertyName != GET_MEMBER_NAME_CHECKED(UDaySequenceModifierComponent, bUseVolume) || bUseVolume)
		{
			return;
		}
	}

	if (bPreview && !bIsEnabled)
	{
		EnableModifier();
	}
	else if (!bPreview && bIsEnabled)
	{
		DisableModifier();
	}
}
#endif

void UDaySequenceModifierComponent::OnRegister()
{
	Super::OnRegister();

	bVolumeShapesDirty = true;

	if (!bUseVolume)
	{
		EnableModifier();
	}
}

void UDaySequenceModifierComponent::OnUnregister()
{
	Super::OnUnregister();

	bVolumeShapesDirty = true;

	DisableModifier();
	ClearSubSequences();
}

void UDaySequenceModifierComponent::BeginPlay()
{
	Super::BeginPlay();

	for (UShapeComponent* ShapeComponent : GetVolumeShapes())
	{
		ShapeComponent->OnComponentBeginOverlap.AddDynamic(this, &UDaySequenceModifierComponent::OnVolumeOverlapBegin);
		ShapeComponent->OnComponentEndOverlap.AddDynamic(this, &UDaySequenceModifierComponent::OnVolumeOverlapEnd);
	}
}

void UDaySequenceModifierComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	for (UShapeComponent* ShapeComponent : GetVolumeShapes())
	{
		ShapeComponent->OnComponentBeginOverlap.RemoveDynamic(this, &UDaySequenceModifierComponent::OnVolumeOverlapBegin);
		ShapeComponent->OnComponentEndOverlap.RemoveDynamic(this, &UDaySequenceModifierComponent::OnVolumeOverlapEnd);
	}

	ClearSubSequences();
}

void UDaySequenceModifierComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (ExternalVolumeBlendTarget.Get() && TargetActor && !TargetActor->IsPlaying())
	{
		USceneComponent* RootComp = TargetActor->GetRootComponent();
		const FVector Location = RootComp ? RootComp->GetComponentLocation() : FVector::ZeroVector;

		const float VolumeBlendWeight = ComputeVolumeBlendWeight(Location);
		const float NewBlendWeight = FMath::Min(CustomVolumeBlendWeight, VolumeBlendWeight);
		if (VolumeBlendWeight > 0.00000001f && NewBlendWeight != CurrentBlendWeight)
		{
			TargetActor->SetTimeOfDay(TargetActor->GetTimeOfDay());
		}

		CurrentBlendWeight = NewBlendWeight;
	}
	else
	{
		PrimaryComponentTick.SetTickFunctionEnable(false);
	}
}

bool UDaySequenceModifierComponent::ShouldEnableModifier() const
{
	AActor* Target = TargetActor.Get();
	if (!Target)
	{
		Target = GetOwner();
	}

	if (!bIsComponentEnabled)
	{
		return false;
	}

	if (!bUseVolume)
	{
		return true;
	}

	if (!IsRunningDedicatedServer() || (Target->NetDriverName != NAME_None && Target->NetDriverName != NAME_GameNetDriver))
	{
		const ENetMode NetMode = Target->GetNetMode();
		if (NetMode == NM_Standalone || NetMode == NM_Client)
		{
			return true;
		}
	}

	return false;
}

void UDaySequenceModifierComponent::TickModifier(float DeltaTime)
{
	if (bIsComponentEnabled && bPreview && bUseVolume && IsRegistered())
	{
		if (!GetWorld()->IsGameWorld())
		{
			const float VolumeBlendWeight = ComputeVolumeBlendWeight(EditorViewLocation);
			if (VolumeBlendWeight <= 0.00000001f)
			{
				DisableModifier();
			}
			else
			{
				if (!bIsEnabled)
				{
					EnableModifier();
				}

				UMovieSceneSubSection* Section = ModifierSection.Get();
				const float NewBlendWeight = FMath::Min(CustomVolumeBlendWeight, VolumeBlendWeight);
				if (Section && BlendMode != EDaySequenceModifierBlendMode::None && NewBlendWeight != CurrentBlendWeight)
				{
					Section->MarkAsChanged();
				}
				CurrentBlendWeight = NewBlendWeight;
			}
		}
	}
}

ETickableTickType UDaySequenceModifierComponent::GetTickableTickType() const
{
	if (UWorld* World = GetWorld())
	{
		return World->WorldType != EWorldType::Editor ? ETickableTickType::Never : ETickableTickType::Always;
	}
	return ETickableTickType::Never;
}

bool UDaySequenceModifierComponent::IsTickable() const
{
	return true;
}

TStatId UDaySequenceModifierComponent::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UDaySequenceModifierComponent, STATGROUP_Tickables);
}

bool UDaySequenceModifierComponent::IsTickableWhenPaused() const
{
	return true;
}

bool UDaySequenceModifierComponent::IsTickableInEditor() const
{
	return true;
}

float UDaySequenceModifierComponent::Evaluate(float Interp) const
{
	UWorld* World = GetWorld();

	FVector Location;
	if (World->IsGameWorld())
	{
		AActor* BlendTarget = ExternalVolumeBlendTarget.Get();
		if (!BlendTarget)
		{
			return 1.0f - FMath::Min(CustomVolumeBlendWeight, 1.0f);
		}

		USceneComponent* RootComp = BlendTarget->GetRootComponent();
		Location = RootComp ? RootComp->GetComponentLocation() : FVector::ZeroVector;
	}
	else
	{
		Location = EditorViewLocation;
	}

	return 1.0f - FMath::Min(ComputeVolumeBlendWeight(Location), CustomVolumeBlendWeight);
}

void UDaySequenceModifierComponent::SetEditorViewLocation(const FVector& Location)
{
	EditorViewLocation = Location;
}

void UDaySequenceModifierComponent::AddBoolOverride(UObject* Object, FName PropertyName, bool bValue)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		FTrackInstancePropertyBindings PropertyBindings(PropertyName, PropertyName.ToString());
		FProperty* Property = PropertyBindings.GetProperty(*Object);
		if (Property)
		{
			if (Property->IsA<FBoolProperty>())
			{
				UMovieSceneBoolTrack* Track = FindOrAddPropertyTrack<UMovieSceneBoolTrack>(MovieScene, ObjectBinding, PropertyName);
				Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

				UMovieSceneBoolSection* Section = GetFirstSection<UMovieSceneBoolSection>(Track);
				Section->GetChannel().SetDefault(bValue);
			}
		}
		else
		{
			FFrame::KismetExecutionMessage(*FString::Printf(TEXT("Invalid property specified: %s for class %s."), *Object->GetName(), *Object->GetClass()->GetName()), ELogVerbosity::Error);
		}
	}
}

void UDaySequenceModifierComponent::AddColorMaterialParameterOverride(UObject* Object, int32 MaterialIndex, FName ParameterName, FLinearColor Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		const FName MaterialTrackName(*FString::FromInt(MaterialIndex));
		UMovieSceneComponentMaterialTrack* Track = FindOrAddPropertyTrack<UMovieSceneComponentMaterialTrack>(MovieScene, ObjectBinding, MaterialTrackName);

		FComponentMaterialInfo MaterialInfo;
		MaterialInfo.MaterialSlotName = NAME_None;
		MaterialInfo.MaterialSlotIndex = MaterialIndex;
		MaterialInfo.MaterialType = EComponentMaterialType::IndexedMaterial;
		Track->SetMaterialInfo(MaterialInfo);

		Track->AddColorParameterKey(ParameterName, FFrameNumber(0), Value);
	}
}

void UDaySequenceModifierComponent::AddColorOverride(UObject* Object, FName PropertyName, FLinearColor Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		FTrackInstancePropertyBindings PropertyBindings(PropertyName, PropertyName.ToString());
		FProperty* Property = PropertyBindings.GetProperty(*Object);
		if (Property)
		{
			FStructProperty* StructProperty = CastField<FStructProperty>(Property);
			if (StructProperty)
			{
				if (StructProperty->Struct == TBaseStructure<FLinearColor>::Get() || StructProperty->Struct == TBaseStructure<FColor>::Get())
				{
					UMovieSceneColorTrack* Track = FindOrAddPropertyTrack<UMovieSceneColorTrack>(MovieScene, ObjectBinding, PropertyName);
					Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

					UMovieSceneColorSection* Section = GetFirstSection<UMovieSceneColorSection>(Track);
					Section->GetRedChannel().SetDefault(Value.R);
					Section->GetGreenChannel().SetDefault(Value.G);
					Section->GetBlueChannel().SetDefault(Value.B);
					Section->GetAlphaChannel().SetDefault(Value.A);
				}
			}
		}
		else
		{
			FFrame::KismetExecutionMessage(*FString::Printf(TEXT("Invalid property specified: %s for class %s."), *Object->GetName(), *Object->GetClass()->GetName()), ELogVerbosity::Error);
		}
	}
}

void UDaySequenceModifierComponent::AddMaterialOverride(UObject* Object, int32 MaterialIndex, UMaterialInterface* Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		UMovieScenePrimitiveMaterialTrack* Track = FindOrAddPropertyTrack<UMovieScenePrimitiveMaterialTrack>(MovieScene, ObjectBinding, FName());

		FComponentMaterialInfo MaterialInfo;
		MaterialInfo.MaterialSlotName = NAME_None;
		MaterialInfo.MaterialSlotIndex = MaterialIndex;
		MaterialInfo.MaterialType = EComponentMaterialType::IndexedMaterial;
		Track->SetMaterialInfo(MaterialInfo);

		UMovieScenePrimitiveMaterialSection* Section = GetFirstSection<UMovieScenePrimitiveMaterialSection>(Track);
		Section->MaterialChannel.DefaultValue.Set(Value);
	}
}

void UDaySequenceModifierComponent::AddScalarMaterialParameterOverride(UObject* Object, int32 MaterialIndex, FName ParameterName, float Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		const FName MaterialTrackName(*FString::FromInt(MaterialIndex));
		UMovieSceneComponentMaterialTrack* Track = FindOrAddPropertyTrack<UMovieSceneComponentMaterialTrack>(MovieScene, ObjectBinding, MaterialTrackName);

		FComponentMaterialInfo MaterialInfo;
		MaterialInfo.MaterialSlotName = NAME_None;
		MaterialInfo.MaterialSlotIndex = MaterialIndex;
		MaterialInfo.MaterialType = EComponentMaterialType::IndexedMaterial;
		Track->SetMaterialInfo(MaterialInfo);

		Track->AddScalarParameterKey(ParameterName, FFrameNumber(0), Value);
	}
}

void UDaySequenceModifierComponent::AddScalarOverride(UObject* Object, FName PropertyName, double Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (!ObjectBinding.IsValid())
	{
		return;
	}

	UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

	FTrackInstancePropertyBindings PropertyBindings(PropertyName, PropertyName.ToString());
	FProperty* Property = PropertyBindings.GetProperty(*Object);
	if (Property)
	{
		if (Property->IsA<FFloatProperty>())
		{
			UMovieSceneFloatTrack* Track = FindOrAddPropertyTrack<UMovieSceneFloatTrack>(MovieScene, ObjectBinding, PropertyName);
			Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

			UMovieSceneFloatSection* Section = GetFirstSection<UMovieSceneFloatSection>(Track);
			Section->GetChannel().SetDefault((float)Value);
		}
		else if (Property->IsA<FDoubleProperty>())
		{
			UMovieSceneDoubleTrack* Track = FindOrAddPropertyTrack<UMovieSceneDoubleTrack>(MovieScene, ObjectBinding, PropertyName);
			Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

			UMovieSceneDoubleSection* Section = GetFirstSection<UMovieSceneDoubleSection>(Track);
			Section->GetChannel().SetDefault(Value);
		}
		else
		{
			FFrame::KismetExecutionMessage(*FString::Printf(TEXT("Unable to animate a %s property as a scalar."), *Property->GetClass()->GetName()), ELogVerbosity::Error);
		}
	}
	else
	{
		FFrame::KismetExecutionMessage(*FString::Printf(TEXT("Invalid property specified: %s for class %s."), *Object->GetName(), *Object->GetClass()->GetName()), ELogVerbosity::Error);
	}
}

void UDaySequenceModifierComponent::AddStaticTimeOfDayOverride(ADaySequenceActor* Actor, float Hours)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Actor);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		const FName PropertyName("StaticTimeOfDay");
		UMovieSceneFloatTrack* Track = FindOrAddPropertyTrack<UMovieSceneFloatTrack>(MovieScene, ObjectBinding, PropertyName);
		Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

		UMovieSceneFloatSection* Section = GetFirstSection<UMovieSceneFloatSection>(Track);
		Section->GetChannel().SetDefault(Hours);
	}
}

void UDaySequenceModifierComponent::AddTransformOverride(UObject* Object, FTransform Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		const FName PropertyName("Transform");
		UMovieScene3DTransformTrack* Track = FindOrAddPropertyTrack<UMovieScene3DTransformTrack>(MovieScene, ObjectBinding, PropertyName);
		Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

		UMovieScene3DTransformSection* Section = GetFirstSection<UMovieScene3DTransformSection>(Track);

		const FVector Translation = Value.GetTranslation();
		const FVector Scale = Value.GetScale3D();

		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(0)->SetDefault(Translation.X);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(1)->SetDefault(Translation.Y);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(2)->SetDefault(Translation.Z);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(3)->SetDefault(Value.GetRotation().Rotator().Roll);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(4)->SetDefault(Value.GetRotation().Rotator().Pitch);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(5)->SetDefault(Value.GetRotation().Rotator().Yaw);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(6)->SetDefault(Scale.X);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(7)->SetDefault(Scale.Y);
		Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(8)->SetDefault(Scale.Z);
	}
}

void UDaySequenceModifierComponent::AddVectorOverride(UObject* Object, FName PropertyName, FVector Value)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		FTrackInstancePropertyBindings PropertyBindings(PropertyName, PropertyName.ToString());
		FProperty* Property = PropertyBindings.GetProperty(*Object);
		if (Property)
		{
			FStructProperty* StructProperty = CastField<FStructProperty>(Property);
			if (StructProperty)
			{
				if (StructProperty->Struct == TBaseStructure<FVector>::Get())
				{
					UMovieSceneDoubleVectorTrack* Track = FindOrAddPropertyTrack<UMovieSceneDoubleVectorTrack>(MovieScene, ObjectBinding, PropertyName);
					Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());

					UMovieSceneDoubleVectorSection* Section = GetFirstSection<UMovieSceneDoubleVectorSection>(Track);
					Section->SetChannelsUsed(3);
					Section->RecreateChannelProxy();

					Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(0)->SetDefault(Value.X);
					Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(1)->SetDefault(Value.Y);
					Section->GetChannelProxy().GetChannel<FMovieSceneDoubleChannel>(2)->SetDefault(Value.Z);
				}
			}
		}
		else
		{
			FFrame::KismetExecutionMessage(*FString::Printf(TEXT("Invalid property specified: %s for class %s."), *Object->GetName(), *Object->GetClass()->GetName()), ELogVerbosity::Error);
		}
	}
}

void UDaySequenceModifierComponent::AddVisibilityOverride(UObject* Object, bool bValue)
{
	const FGuid ObjectBinding = GetOrCreateBinding(Object);
	if (ObjectBinding.IsValid())
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		const bool bIsSceneComponent = Object->IsA<USceneComponent>();
		const bool bIsActor = Object->IsA<AActor>();

		UMovieSceneVisibilityTrack* Track;
		if (bIsSceneComponent)
		{
			const FName PropertyName("bHiddenInGame");
			Track = FindOrAddPropertyTrack<UMovieSceneVisibilityTrack>(MovieScene, ObjectBinding, PropertyName);
			Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());
		}
		else
		{
			if (!bIsActor)
			{
				return;
			}

			const FName PropertyName("bHidden");
			Track = FindOrAddPropertyTrack<UMovieSceneVisibilityTrack>(MovieScene, ObjectBinding, PropertyName);
			Track->SetPropertyNameAndPath(PropertyName, PropertyName.ToString());
		}

		UMovieSceneBoolSection* Section = GetFirstSection<UMovieSceneBoolSection>(Track);
		Section->GetChannel().SetDefault(bValue);
	}
}

void UDaySequenceModifierComponent::BindToDaySequenceActor(ADaySequenceActor* DaySequenceActor)
{
	if (TargetActor != DaySequenceActor)
	{
		const bool bWasEnabled = bIsEnabled;

		UnbindFromDaySequenceActor();

		TargetActor = DaySequenceActor;

		if (bWasEnabled)
		{
			EnableModifier();
		}

		if (ensure(DaySequenceActor))
		{
			DaySequenceActor->OnPostInitializeRootSequence.AddUObject(this, &UDaySequenceModifierComponent::ReinitializeSubSequences);

			if (!DaySequenceActor->HasDebugCategory(ModifierDebugCategory))
			{
				DaySequenceActor->AddDebugCategory(ModifierDebugCategory, &DrawDaySequenceDebugCategory);
			}

			DaySequenceActor->OnDebugLevelChanged.AddUObject(this, &UDaySequenceModifierComponent::OnDebugLevelChanged);

			DaySequenceActor->AddDebugEntry(ModifierDebugEntry, ModifierDebugCategory);
		}
	}
}

void UDaySequenceModifierComponent::DisableComponent()
{
	if (bIsComponentEnabled || bIsEnabled)
	{
		bIsComponentEnabled = false;
		DisableModifier();
		ClearSubSequences();
	}
}

void UDaySequenceModifierComponent::DisableModifier()
{
	if (bIsEnabled)
	{
		if (!bPreview && GetWorld()->WorldType == EWorldType::Editor)
		{
			return;
		}

		bIsEnabled = false;
		PrimaryComponentTick.SetTickFunctionEnable(false);

		if (TargetActor && !TargetActor->HasAnyFlags(RF_BeginDestroyed))
		{
			if (UMovieSceneSubSection* Section = ModifierSection.Get())
			{
				Section->MarkAsChanged();
				Section->SetIsActive(false);
			}

			for (TPair<FName, TWeakObjectPtr<UMovieSceneSubSection>>& NamedSubSection : NamedSubSections)
			{
				if (UMovieSceneSubSection* NamedSection = NamedSubSection.Value.Get())
				{
					NamedSection->MarkAsChanged();
					NamedSection->SetIsActive(false);
				}
			}

			if (bResumePlayback)
			{
				TargetActor->Play();
				bResumePlayback = false;
			}
			else if (!TargetActor->IsPlaying())
			{
				TargetActor->SetTimeOfDay(TargetActor->GetTimeOfDay());
			}
		}

		CurrentBlendWeight = -1.0f;
	}
}

void UDaySequenceModifierComponent::EnableComponent()
{
	if (!bIsComponentEnabled)
	{
		bIsComponentEnabled = true;
	}
}

void UDaySequenceModifierComponent::EnableDistanceVolumeBlends(AActor* InActor)
{
	ExternalVolumeBlendTarget = InActor;
}

void UDaySequenceModifierComponent::EnableModifier()
{
	if (!bIsEnabled && ShouldEnableModifier())
	{
		if (!bPreview && GetWorld()->WorldType == EWorldType::Editor)
		{
			return;
		}

		bIsEnabled = true;

		UMovieSceneSubSection* Section = ModifierSection.Get();
		if (Section)
		{
			Section->MarkAsChanged();
			Section->SetIsActive(true);
		}
		else
		{
			ReinitializeSubSequences();
		}

		ApplyDayNightCycle();

		if (TargetActor && !TargetActor->IsPlaying())
		{
			TargetActor->SetTimeOfDay(TargetActor->GetTimeOfDay());

			if (ExternalVolumeBlendTarget.IsValid())
			{
				PrimaryComponentTick.SetTickFunctionEnable(true);
			}
		}

		OnPostEnableModifier.Broadcast();
	}
}

float UDaySequenceModifierComponent::GetCurrentBlendWeight() const
{
	return 1.0f - Evaluate(0.0f);
}

bool UDaySequenceModifierComponent::IsBlendTargetInAnyVolume()
{
	OverlappingVolumeCount = 0;

	for (UShapeComponent* ShapeComponent : GetVolumeShapes())
	{
		if (ExternalVolumeBlendTarget.IsValid())
		{
			if (ShapeComponent->IsOverlappingActor(ExternalVolumeBlendTarget.Get()))
			{
				++OverlappingVolumeCount;
			}
		}
	}

	return OverlappingVolumeCount > 0;
}

bool UDaySequenceModifierComponent::IsNamedSequenceMuted(FName SequenceKey) const
{
	if (const TWeakObjectPtr<UMovieSceneSubSection>* FoundSubSection = NamedSubSections.Find(SequenceKey))
	{
		if (UMovieSceneSubSection* Section = FoundSubSection->Get())
		{
			return !Section->IsActive();
		}
	}

	AActor* Owner = GetOwner();
	const FString OwnerClassName = (Owner && Owner->GetClass()) ? Owner->GetClass()->GetName() : FString(TEXT("No Class"));
	const FString OwnerName = Owner ? Owner->GetActorNameOrLabel() : FString(TEXT("No Name"));
	UE_LOG(LogDaySequence, Warning, TEXT("[%s] %s: No named sequences matching \"%s\" found."), *OwnerClassName, *OwnerName, *SequenceKey.ToString());
	return true;
}

void UDaySequenceModifierComponent::MuteNamedSequence(FName SequenceKey, bool bState)
{
	if (const TWeakObjectPtr<UMovieSceneSubSection>* FoundSubSection = NamedSubSections.Find(SequenceKey))
	{
		UMovieSceneSubSection* Section = FoundSubSection->Get();
		const bool bActive = !bState;
		if (Section && Section->IsActive() != bActive)
		{
			Section->MarkAsChanged();
			Section->SetIsActive(bActive);

			const FString Action = bActive ? TEXT("Unmuting") : TEXT("Muting");
			UE_LOG(LogDaySequence, Display, TEXT("%s named sequence: %s"), *Action, *SequenceKey.ToString());
		}
	}
	else
	{
		AActor* Owner = GetOwner();
		const FString OwnerClassName = (Owner && Owner->GetClass()) ? Owner->GetClass()->GetName() : FString(TEXT("No Class"));
		const FString OwnerName = Owner ? Owner->GetActorNameOrLabel() : FString(TEXT("No Name"));
		UE_LOG(LogDaySequence, Warning, TEXT("[%s] %s: No named sequences matching \"%s\" found."), *OwnerClassName, *OwnerName, *SequenceKey.ToString());
	}
}

void UDaySequenceModifierComponent::OnVolumeOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (ExternalVolumeBlendTarget.IsValid() && ExternalVolumeBlendTarget == TWeakObjectPtr<AActor>(OtherActor) && ++OverlappingVolumeCount == 1)
	{
		if (GetOwner())
		{
			if (GetOwner()->GetLocalRole() != ROLE_Authority)
			{
				OnVolumeBlendTargetOverlapBegin.Broadcast(ExternalVolumeBlendTarget.Get());
			}
		}
	}
}

void UDaySequenceModifierComponent::OnVolumeOverlapEnd(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (ExternalVolumeBlendTarget.IsValid() && ExternalVolumeBlendTarget == TWeakObjectPtr<AActor>(OtherActor) && OverlappingVolumeCount-- == 1)
	{
		if (GetOwner())
		{
			if (GetOwner()->GetLocalRole() != ROLE_Authority)
			{
				OnVolumeBlendTargetOverlapEnd.Broadcast(ExternalVolumeBlendTarget.Get());
			}
		}
	}
}

void UDaySequenceModifierComponent::ResetOverrides()
{
	if (ProceduralDaySequence)
	{
		UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

		TArray<FGuid> PossessableGuids;
		for (int32 PossessableIndex = 0; PossessableIndex < MovieScene->GetPossessableCount(); ++PossessableIndex)
		{
			PossessableGuids.Add(MovieScene->GetPossessable(PossessableIndex).GetGuid());
		}

		for (const FGuid& PossessableGuid : PossessableGuids)
		{
			ProceduralDaySequence->UnbindPossessableObjects(PossessableGuid);
			MovieScene->RemovePossessable(PossessableGuid);
		}
	}

	if (TargetActor && bResumePlayback)
	{
		TargetActor->Play();
		bResumePlayback = false;
	}
}

void UDaySequenceModifierComponent::SetCustomVolumeBlendWeight(float Weight)
{
	CustomVolumeBlendWeight = FMath::Clamp(Weight, 0.0f, 1.0f);
}

void UDaySequenceModifierComponent::SetUserDaySequence(UDaySequence* InDaySequence)
{
	UserDaySequence = InDaySequence;
	ReinitializeSubSequences();
}

void UDaySequenceModifierComponent::SetVolumeCollisionEnabled(const ECollisionEnabled::Type InCollisionType) const
{
	for (UShapeComponent* ShapeComponent : GetVolumeShapes())
	{
		ShapeComponent->SetCollisionEnabled(InCollisionType);
	}
}

void UDaySequenceModifierComponent::UnbindFromDaySequenceActor()
{
	DisableModifier();
	ClearSubSequences();

	if (TargetActor)
	{
		TargetActor->OnPostInitializeRootSequence.RemoveAll(this);
		TargetActor->OnDebugLevelChanged.RemoveAll(this);
		TargetActor->RemoveDebugEntry(ModifierDebugEntry, ModifierDebugCategory);
		TargetActor = nullptr;
	}
}

void UDaySequenceModifierComponent::SetUseVolume(bool bInUseVolume)
{
	bUseVolume = bInUseVolume;
}

void UDaySequenceModifierComponent::OnDebugLevelChanged(int32 NewDebugLevel)
{
	DebugLevel = NewDebugLevel;
}

void UDaySequenceModifierComponent::ReinitializeSubSequences()
{
	ClearSubSequences();

	UDaySequence* Sequence = UserDaySequence ? UserDaySequence : ProceduralDaySequence;

	if (TargetActor && TargetActor->RootSequence)
	{
		UMovieScene* MovieScene = TargetActor->RootSequence->GetMovieScene();
		if (MovieScene)
		{
			UMovieSceneSubSection* Section = CreateModifierSection(MovieScene, Sequence, 0, bIsEnabled, true);
			ModifierSection = Section;

			TSharedPtr<FDaySequenceDebugData> SectionDebugData = MakeShared<FDaySequenceDebugData>();
			SectionDebugData->Add(TEXT("Owner Name"), FString());
			SectionDebugData->Add(TEXT("Sequence Name"), FString());
			SectionDebugData->Add(TEXT("Mute State"), FString());
			SectionDebugData->Add(TEXT("Hierarchical Bias"), FString());

			SubSectionDebugEntries.Add(MakeShared<FDaySequenceDebugEntry>(
				[]() -> bool
				{
					return true;
				},
				[this, SectionDebugData]() -> TSharedPtr<FDaySequenceDebugData>
				{
					if (UMovieSceneSubSection* DebugSection = ModifierSection.Get())
					{
						SetDebugValue(*SectionDebugData, TEXT("Owner Name"), GetOwner()->GetFName().ToString());
						SetDebugValue(*SectionDebugData, TEXT("Sequence Name"), DebugSection->GetSequence() ? DebugSection->GetSequence()->GetFName().ToString() : FString(TEXT("None")));
						SetDebugValue(*SectionDebugData, TEXT("Mute State"), DebugSection->IsActive() ? TEXT("Active") : TEXT("Muted"));
						SetDebugValue(*SectionDebugData, TEXT("Hierarchical Bias"), FString::Printf(TEXT("%d"), DebugSection->Parameters.HierarchicalBias));
					}
					return SectionDebugData;
				}));

			for (const TPair<FName, FDaySequenceModifierNamedSequence>& NamedSequence : AdditionalNamedDaySequences)
			{
				UMovieSceneSubSection* NamedSection = CreateModifierSection(MovieScene, NamedSequence.Value.Sequence, NamedSequence.Value.BiasOffset, false, true);
				NamedSubSections.Add(NamedSequence.Key, NamedSection);

				TSharedPtr<FDaySequenceDebugData> NamedDebugData = MakeShared<FDaySequenceDebugData>();
				NamedDebugData->Add(TEXT("Owner Name"), FString());
				NamedDebugData->Add(TEXT("Sequence Name"), FString());
				NamedDebugData->Add(TEXT("Mute State"), FString());
				NamedDebugData->Add(TEXT("Hierarchical Bias"), FString());

				TWeakObjectPtr<UMovieSceneSubSection> WeakNamedSection(NamedSection);
				SubSectionDebugEntries.Add(MakeShared<FDaySequenceDebugEntry>(
					[]() -> bool
					{
						return true;
					},
					[this, NamedDebugData, WeakNamedSection]() -> TSharedPtr<FDaySequenceDebugData>
					{
						if (UMovieSceneSubSection* DebugSection = WeakNamedSection.Get())
						{
							SetDebugValue(*NamedDebugData, TEXT("Owner Name"), GetOwner()->GetFName().ToString());
							SetDebugValue(*NamedDebugData, TEXT("Sequence Name"), DebugSection->GetSequence() ? DebugSection->GetSequence()->GetFName().ToString() : FString(TEXT("None")));
							SetDebugValue(*NamedDebugData, TEXT("Mute State"), DebugSection->IsActive() ? TEXT("Active") : TEXT("Muted"));
							SetDebugValue(*NamedDebugData, TEXT("Hierarchical Bias"), FString::Printf(TEXT("%d"), DebugSection->Parameters.HierarchicalBias));
						}
						return NamedDebugData;
					}));
			}

			if (TargetActor)
			{
				if (!TargetActor->HasDebugCategory(SubSectionDebugCategory))
				{
					TargetActor->AddDebugCategory(SubSectionDebugCategory, &DrawDaySequenceDebugCategory);
				}

				for (const TSharedPtr<FDaySequenceDebugEntry>& DebugEntry : SubSectionDebugEntries)
				{
					TargetActor->AddDebugEntry(DebugEntry, SubSectionDebugCategory);
				}
			}

			OnPostReinitializeSubSequences.Broadcast();
		}
	}
}

void UDaySequenceModifierComponent::ClearSubSequences()
{
	if (UMovieSceneSubSection* Section = ModifierSection.Get())
	{
		UMovieSceneTrack* Track = Section->GetTypedOuter<UMovieSceneTrack>();
		UMovieScene* MovieScene = Track->GetTypedOuter<UMovieScene>();
		MovieScene->RemoveTrack(*Track);
	}
	ModifierSection = nullptr;

	for (TPair<FName, TWeakObjectPtr<UMovieSceneSubSection>>& NamedSubSection : NamedSubSections)
	{
		if (UMovieSceneSubSection* NamedSection = NamedSubSection.Value.Get())
		{
			UMovieSceneTrack* Track = NamedSection->GetTypedOuter<UMovieSceneTrack>();
			UMovieScene* MovieScene = Track->GetTypedOuter<UMovieScene>();
			MovieScene->RemoveTrack(*Track);
		}
	}
	NamedSubSections.Empty();

	if (TargetActor)
	{
		for (const TSharedPtr<FDaySequenceDebugEntry>& DebugEntry : SubSectionDebugEntries)
		{
			TargetActor->RemoveDebugEntry(DebugEntry, SubSectionDebugCategory);
		}
	}

	SubSectionDebugEntries.Empty();
}

void UDaySequenceModifierComponent::ApplyDayNightCycle()
{
	if (!TargetActor)
	{
		return;
	}

	const ENetRole TargetRole = TargetActor->GetLocalRole();

	float TimeOfDay;
	if (DayNightCycle == EDayNightCycleMode::RandomFixedTime || DayNightCycle == EDayNightCycleMode::RandomStartTime)
	{
		TimeOfDay = TargetActor->GetDayLength() * FMath::FRand();
	}
	else
	{
		TimeOfDay = DayNightCycleTime;
	}

	if (TargetRole == ROLE_Authority || bUseVolume)
	{
		if (DayNightCycle != EDayNightCycleMode::FixedTime)
		{
			if (DayNightCycle == EDayNightCycleMode::StartAtSpecifiedTime)
			{
				TargetActor->SetTimeOfDay(TimeOfDay);
#if WITH_EDITORONLY_DATA
				TargetActor->UpdateTimeOfDayPreview(TimeOfDay);
#endif
				return;
			}

			if (DayNightCycle != EDayNightCycleMode::RandomFixedTime)
			{
				if (DayNightCycle != EDayNightCycleMode::RandomStartTime)
				{
#if WITH_EDITOR
					TargetActor->SetTimeOfDayPreview(TargetActor->GetTimeOfDayPreview());
#endif
					return;
				}

				TargetActor->SetTimeOfDay(TimeOfDay);
#if WITH_EDITORONLY_DATA
				TargetActor->UpdateTimeOfDayPreview(TimeOfDay);
#endif
				return;
			}
		}

		if (TargetRole != ROLE_Authority && bUseVolume)
		{
			TargetActor->SetStaticTimeOfDay(TimeOfDay);
			return;
		}

		bResumePlayback = TargetActor->IsPlaying();
		TargetActor->Pause();

		TargetActor->SetTimeOfDay(TimeOfDay);
#if WITH_EDITORONLY_DATA
		TargetActor->UpdateTimeOfDayPreview(TimeOfDay);
#endif
	}
}

TArray<UShapeComponent*> UDaySequenceModifierComponent::GetVolumeShapes() const
{
	TArray<UShapeComponent*> Shapes;
	Shapes.Reserve(VolumeShapeComponents.Num());

	if (bVolumeShapesDirty)
	{
		RefreshVolumeShapes();
	}

	for (const TWeakObjectPtr<UShapeComponent>& CachedShape : CachedVolumeShapes)
	{
		UShapeComponent* Shape = CachedShape.Get();
		if (!Shape)
		{
			RefreshVolumeShapes();
			return GetVolumeShapes();
		}

		Shapes.Add(Shape);
	}

	return Shapes;
}

void UDaySequenceModifierComponent::RefreshVolumeShapes() const
{
	CachedVolumeShapes.Reset();

	for (const FComponentReference& VolumeShapeReference : VolumeShapeComponents)
	{
		if (!VolumeShapeReference.IsNull())
		{
			UActorComponent* Component = VolumeShapeReference.GetComponent(GetOwner());
			if (Component && Component->IsA<UShapeComponent>() && IsValid(Component))
			{
				CachedVolumeShapes.Add(Cast<UShapeComponent>(Component));
			}
		}
	}

	bVolumeShapesDirty = false;
}

float UDaySequenceModifierComponent::ComputeVolumeBlendWeight(const FVector& Location) const
{
	float MaxBlendWeight = 0.0f;

	for (UShapeComponent* Shape : GetVolumeShapes())
	{
		float BlendWeight = 0.0f;

		if (Shape)
		{
			float SignedDistance;
			if (const UBoxComponent* Box = Cast<UBoxComponent>(Shape))
			{
				SignedDistance = GetBoxSignedDistance(*Box, Location);
			}
			else if (const USphereComponent* Sphere = Cast<USphereComponent>(Shape))
			{
				SignedDistance = GetSphereSignedDistance(*Sphere, Location);
			}
			else if (const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(Shape))
			{
				SignedDistance = GetCapsuleSignedDistance(*Capsule, Location);
			}
			else
			{
				SignedDistance = (float)FVector::Dist(Location, Shape->GetComponentLocation());
			}

			if (SignedDistance < 0.0f)
			{
				BlendWeight = FMath::Clamp(-(SignedDistance / BlendAmount), 0.0f, 1.0f);
			}
		}

		if (BlendWeight >= MaxBlendWeight)
		{
			MaxBlendWeight = BlendWeight;
		}
	}

	return MaxBlendWeight;
}

FGuid UDaySequenceModifierComponent::GetOrCreateBinding(UObject* Object)
{
	if (!Object)
	{
		FFrame::KismetExecutionMessage(TEXT("Null Object parameter specified."), ELogVerbosity::Error);
		return FGuid();
	}

	USceneComponent* SceneComponent = Cast<USceneComponent>(Object);
	AActor* ObjectActor = Cast<AActor>(Object);

	if (!TargetActor)
	{
		ADaySequenceActor* NewTargetActor = nullptr;
		if (ObjectActor)
		{
			NewTargetActor = Cast<ADaySequenceActor>(ObjectActor);
		}
		else if (SceneComponent)
		{
			AActor* ComponentOwner = SceneComponent->GetOwner();
			NewTargetActor = Cast<ADaySequenceActor>(ComponentOwner);
		}

		TargetActor = NewTargetActor;
		if (!TargetActor)
		{
			FFrame::KismetExecutionMessage(TEXT("No valid ADaySequenceActor has been set up. Have you called BindToDaySequenceActor yet?"), ELogVerbosity::Error);
			return FGuid();
		}
	}

	if (SceneComponent && !SceneComponent->IsIn(TargetActor))
	{
		FFrame::KismetExecutionMessage(TEXT("Unable to bind to components that exist outside of the ADaySequenceActor we are tracking."), ELogVerbosity::Error);
		return FGuid();
	}

	if (ObjectActor && TargetActor != ObjectActor)
	{
		FFrame::KismetExecutionMessage(TEXT("Unable to bind to actors that are not the ADaySequenceActor we are tracking."), ELogVerbosity::Error);
		return FGuid();
	}

	if (!ProceduralDaySequence)
	{
		const FName SequenceName(*GetModifierOwnerLabel(GetOwner()));
		const FName UniqueSequenceName = MakeUniqueObjectName(this, UDaySequence::StaticClass(), SequenceName);
		ProceduralDaySequence = NewObject<UDaySequence>(this, UniqueSequenceName);
		ProceduralDaySequence->Initialize(RF_Transient);
	}

	UMovieSceneSubSection* Section = ModifierSection.Get();
	if (Section && !Section->GetSequence())
	{
		Section->MarkAsChanged();
		Section->SetSequence(ProceduralDaySequence);
	}

	UMovieScene* MovieScene = ProceduralDaySequence->GetMovieScene();

	FGuid ActorBinding = ProceduralDaySequence->FindPossessableObjectId(*TargetActor, TargetActor);
	if (!ActorBinding.IsValid())
	{
		FMovieScenePossessable ActorPossessable(TargetActor->GetName(), TargetActor->GetClass());
		const FGuid NewActorBinding = ActorPossessable.GetGuid();

		MovieScene->MarkAsChanged();
		MovieScene->AddPossessable(ActorPossessable, FMovieSceneBinding(NewActorBinding, TargetActor->GetName()));

		ActorBinding = NewActorBinding;
		ProceduralDaySequence->BindPossessableObject(ActorBinding, *TargetActor, TargetActor);
	}

	if (ObjectActor)
	{
		return ActorBinding;
	}

	FGuid ComponentBinding = ProceduralDaySequence->FindPossessableObjectId(*SceneComponent, TargetActor);
	if (!ComponentBinding.IsValid() && SceneComponent)
	{
		FMovieScenePossessable ComponentPossessable(SceneComponent->GetName(), SceneComponent->GetClass());
		ComponentPossessable.SetParent(ActorBinding, MovieScene);
		const FGuid NewComponentBinding = ComponentPossessable.GetGuid();

		MovieScene->MarkAsChanged();
		MovieScene->AddPossessable(ComponentPossessable, FMovieSceneBinding(NewComponentBinding, SceneComponent->GetName()));

		ComponentBinding = NewComponentBinding;
		ProceduralDaySequence->BindPossessableObject(ComponentBinding, *SceneComponent, TargetActor);
	}

	return ComponentBinding;
}

UMovieSceneSubSection* UDaySequenceModifierComponent::CreateModifierSection(UMovieScene* MovieScene, UDaySequence* Sequence, int32 BiasOffset, bool bActive, bool bBlendOut)
{
	UDaySequenceTrack* Track = MovieScene->AddTrack<UDaySequenceTrack>();
	Track->ClearFlags(RF_Transactional);
	Track->SetFlags(RF_Transient);

	UMovieSceneSubSection* Section = Cast<UMovieSceneSubSection>(Track->CreateNewSection());
	Section->ClearFlags(RF_Transactional);
	Section->Parameters.HierarchicalBias = BiasOffset + Bias;
	Section->Parameters.Flags = (bIgnoreBias ? EMovieSceneSubSectionFlags::IgnoreHierarchicalBias : EMovieSceneSubSectionFlags::None) | EMovieSceneSubSectionFlags::OverrideRestoreState;
	Section->SetSequence(Sequence);
	Section->SetRange(MovieScene->GetPlaybackRange());
	Section->SetIsActive(bActive);

	TargetActor->FitSubSectionToRootSequence(Section);

	Track->AddSection(*Section);

	if (bUseVolume && BlendMode != EDaySequenceModifierBlendMode::None && bBlendOut)
	{
		const TRange<FFrameNumber> PlaybackRange = MovieScene->GetPlaybackRange();
		Section->Easing.bManualEaseOut = true;
		Section->Easing.ManualEaseOutDuration = PlaybackRange.GetUpperBoundValue().Value - PlaybackRange.GetLowerBoundValue().Value;
		Section->Easing.EaseOut = TScriptInterface<IMovieSceneEasingFunction>(this);
		Section->Parameters.Flags |= EMovieSceneSubSectionFlags::BlendHierarchicalBias;
	}

#if WITH_EDITORONLY_DATA
	Track->SetDisplayName(FText::Format(NSLOCTEXT("DaySequenceModifierComponent", "ModifierTrackFormat", "Modifier ({0})"), FText::FromString(GetModifierOwnerLabel(GetOwner()))));
#endif

	Section->MarkAsChanged();

	return Section;
}

static int32 GetDebugStringWidth(const UFont* Font, const FString& String)
{
	int32 Height = 0;
	int32 Width = 0;
	Font->GetStringHeightAndWidth(String, Height, Width);
	return Width;
}

static FString CenterDebugString(const UFont* Font, const FString& String, int32 TargetWidth, float SpaceWidth)
{
	const int32 StringWidth = GetDebugStringWidth(Font, String);
	const int32 NumSpaces = FMath::CeilToInt((float)(TargetWidth - StringWidth) * (1.0f / SpaceWidth));
	const int32 HalfSpaces = NumSpaces / 2;
	const int32 RemainingSpaces = NumSpaces % 2;

	const FString LeftPadded = UKismetStringLibrary::LeftPad(String, String.Len() + HalfSpaces);
	return UKismetStringLibrary::RightPad(LeftPadded, String.Len() + RemainingSpaces + HalfSpaces + HalfSpaces);
}

static void DrawDaySequenceDebugCategory(UCanvas* Canvas, const TArray<TSharedPtr<FDaySequenceDebugData>>& EntryData, const FString& CategoryName)
{
	if (EntryData.Num() == 0)
	{
		return;
	}

	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;

	UFont* Font = GEngine->GetSmallFont();
	DisplayDebugManager.SetFont(Font);

	float SpaceWidth = 0.0f;
	float SpaceHeight = 0.0f;
	Font->GetCharSize(TEXT(' '), SpaceWidth, SpaceHeight);

	const FString Separator(TEXT("    |    "));
	const int32 SeparatorWidth = GetDebugStringWidth(Font, Separator);

	TMap<FString, int32> ColumnWidths;
	int32 TotalColumnWidth = 0;
	for (const TSharedPtr<FDaySequenceDebugData>& Data : EntryData)
	{
		for (const TPair<FString, FString>& Pair : *Data)
		{
			const int32 ValueWidth = GetDebugStringWidth(Font, Pair.Value);

			int32* ExistingWidth = ColumnWidths.Find(Pair.Key);
			if (!ExistingWidth)
			{
				const int32 NewWidth = FMath::Max(GetDebugStringWidth(Font, Pair.Key), ValueWidth);
				ColumnWidths.Add(Pair.Key, NewWidth);
				TotalColumnWidth += NewWidth;
			}
			else
			{
				const int32 Growth = FMath::Max(ValueWidth - *ExistingWidth, 0);
				*ExistingWidth += Growth;
				TotalColumnWidth += Growth;
			}

			int32& ColumnWidth = ColumnWidths.FindOrAdd(Pair.Key);
			ColumnWidth = FMath::Max(ValueWidth, ColumnWidth);
		}
	}

	const int32 TableWidth = SeparatorWidth * (ColumnWidths.Num() - 1) + TotalColumnWidth;

	for (int32 BlankLineIndex = 0; BlankLineIndex < 3; ++BlankLineIndex)
	{
		DisplayDebugManager.DrawString(FString(), 0.0f);
	}

	const FString Header = TEXT("Category: ") + CategoryName;
	const FString CenteredHeader = CenterDebugString(Font, Header, TableWidth, SpaceWidth);
	DisplayDebugManager.SetDrawColor(FColor::Yellow);
	DisplayDebugManager.DrawString(Separator + CenteredHeader + Separator, 0.0f);

	FString ColumnNamesLine = Separator;
	for (const TPair<FString, int32>& Column : ColumnWidths)
	{
		ColumnNamesLine += CenterDebugString(Font, Column.Key, Column.Value, SpaceWidth) + Separator;
	}
	DisplayDebugManager.DrawString(ColumnNamesLine, 0.0f);

	DisplayDebugManager.SetDrawColor(FColor::White);
	for (const TSharedPtr<FDaySequenceDebugData>& Data : EntryData)
	{
		FString EntryLine = Separator;
		for (const TPair<FString, int32>& Column : ColumnWidths)
		{
			const FString* Value = Data->Find(Column.Key);
			const FString CellText = Value ? *Value : FString(TEXT("None"));
			EntryLine += CenterDebugString(Font, CellText, Column.Value, SpaceWidth) + Separator;
		}
		DisplayDebugManager.DrawString(EntryLine, 0.0f);
	}
}
