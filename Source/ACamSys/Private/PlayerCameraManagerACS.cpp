// // Copyright Pablo Rodrigo Sanchez, Inc. All Rights Reserved.

#include "PlayerCameraManagerACS.h"

#include "ACSLog.h"
#include "SpringArmComponentACS.h"
#include "Modes/OneTimeCameraMode.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraModifier.h"
#include "GameFramework/SpectatorPawn.h"
#include "Kismet/GameplayStatics.h"
#include "Structs/SettingsStructs.h"
#include "Modes/PermanentCameraMode.h"

#if !UE_BUILD_SHIPPING
namespace ACSCvars
{
	static bool ACSDebug = false;
	static FAutoConsoleVariableRef CVarACSDebug(
		TEXT("ACS.Debug.Enable"),
		ACSDebug,
		TEXT("Enable ACS Camera manager Debug"));
}
#endif

UPermanentCameraMode* APlayerCameraManagerACS::GetCurrentCameraModeSettings() const
{
#if !UE_BUILD_SHIPPING
	if (ACSCvars::ACSDebug)
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Orange,
			                                 FString::Printf(
				                                 TEXT("Current Camera mode : %s"),
				                                 *CurrentPermanentCameraMode->GetName()));
		}
	}
#endif
	return CurrentPermanentCameraMode;
}

void APlayerCameraManagerACS::ApplyCameraModeSettingsByClass(
	const TSubclassOf<UPermanentCameraMode>& PermanentCameraModeClass)
{
	if (!GetOwningPlayerController()->IsLocalController())
	{
		return;
	}
	UPermanentCameraMode* NewCameraSettings = NewObject<UPermanentCameraMode>(this, PermanentCameraModeClass);
	Internal_ApplyPermanentCameraMode(NewCameraSettings);
}

void APlayerCameraManagerACS::ApplyCameraModeSettings(UPermanentCameraMode* PermanentCameraMode)
{
	if (!GetOwningPlayerController()->IsLocalController() || !IsValid(PermanentCameraMode))
	{
		return;
	}
	Internal_ApplyPermanentCameraMode(PermanentCameraMode);
}

bool APlayerCameraManagerACS::IsOneTimeCameraModeApplied(const UOneTimeCameraMode* OneTimeCameraMode) const
{
	return OneTimeCameraModesApplied.Contains(OneTimeCameraMode->GetUniqueID());
}

void APlayerCameraManagerACS::ToggleOneTimeCameraModeByClass(
	const TSubclassOf<UOneTimeCameraMode>& OneTimeCameraModeClass)
{
	if (!GetOwningPlayerController()->IsLocalController())
	{
		return;
	}
	const UOneTimeCameraMode* CurrentOneTimeCM = NewObject<UOneTimeCameraMode>(this, OneTimeCameraModeClass);
	Internal_ToggleOneTimeCameraMode(CurrentOneTimeCM);
}

void APlayerCameraManagerACS::ToggleOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (!GetOwningPlayerController()->IsLocalController())
	{
		return;
	}
	Internal_ToggleOneTimeCameraMode(OneTimeCameraMode);
}

void APlayerCameraManagerACS::ApplyOneTimeCameraModeByClass(
	const TSubclassOf<UOneTimeCameraMode>& OneTimeCameraModeClass)
{
	if (!GetOwningPlayerController()->IsLocalController())
	{
		return;
	}
	UOneTimeCameraMode* CurrentOneTimeCM = NewObject<UOneTimeCameraMode>(this, OneTimeCameraModeClass);
	ApplyOneTimeCameraMode(CurrentOneTimeCM);
}

void APlayerCameraManagerACS::ApplyOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (!GetOwningPlayerController()->IsLocalController() || !IsValid(OneTimeCameraMode))
	{
		UE_LOG(LogACS, Warning, TEXT("Apply OTCM : Not Local Controller or OneTimeCameraMode invalid"));
		return;
	}
	if (IsOneTimeCameraModeApplied(OneTimeCameraMode))
	{
		UE_LOG(LogACS, Warning, TEXT("Apply OTCM %s : OneTimeCameraMode is already applied"),
		       *OneTimeCameraMode->GetName());
		return;
	}
	if (OneTimeCameraMode->Priority >= CurrentPriority)
	{
		if (OneTimeCameraMode->Priority > CurrentPriority)
		{
			// Need to add to the waiting list the one times modes that have been apply as current.
			OTCM_MoveAllAppliedToWaitingList();
		}
		CurrentPriority = OneTimeCameraMode->Priority;
#if !UE_BUILD_SHIPPING
		DebugCameraModeType(OneTimeCameraMode);
#endif
		Internal_ApplyOneTimeCameraMode(OneTimeCameraMode);
		return;
	}

	if (!OneTimeCameraModesApplied.IsEmpty())
	{
#if USE_SORTED_PRIORITY
			OTCM_InsertInWaitingListSorted(OneTimeCameraMode);
#else
			OTCM_InsertInWaitingList(OneTimeCameraMode);
#endif
	}
}

void APlayerCameraManagerACS::RemoveOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (!GetOwningPlayerController()->IsLocalController() || !IsValid(OneTimeCameraMode))
	{
		return;
	}
	if (OTCM_IsInTheWaitingList(OneTimeCameraMode))
	{
		if (OneTimeCameraMode->EffectDuration > 0.0f)
		{
			OneTimeRemoveHandlers.FindAndRemoveChecked(OneTimeCameraMode->GetUniqueID());
		}
		OneTimeWaitingList.RemoveSingleSwap(OneTimeCameraMode);
		return;
	}
	if (IsOneTimeCameraModeApplied(OneTimeCameraMode) && OneTimeCameraMode->Priority == CurrentPriority)
	{
#if !UE_BUILD_SHIPPING
		DebugCameraModeType(OneTimeCameraMode, true);
		UE_LOG(LogACS, Warning, TEXT("Remove OTCM : %s, %d"),
		       *OneTimeCameraMode->GetName(), OneTimeCameraMode->Priority);
#endif
		InternalRemoveOneTimeCameraMode(OneTimeCameraMode);
	}
}

USpringArmComponentACS* APlayerCameraManagerACS::GetSpringArmComponent() const
{
	return CurrentSpringArm;
}

UCameraComponent* APlayerCameraManagerACS::GetCameraComponent() const
{
	return CurrentCamera;
}

void APlayerCameraManagerACS::SetSpringArmLength(const float NewLength) const
{
	if (!IsValid(CurrentSpringArm))
	{
		return;
	}
	CurrentSpringArm->ChangeSpringArmLength(NewLength,
	                                        CurrentPermanentCameraMode->CameraConfig.SpringArmSettings.
	                                                                    LengthTransitionSpeed);
}

void APlayerCameraManagerACS::EnableSpringArmRotationLag(const float RotationLagSpeed) const
{
	CurrentSpringArm->bEnableCameraRotationLag = true;
	CurrentSpringArm->CameraRotationLagSpeed = RotationLagSpeed;
}

void APlayerCameraManagerACS::EnableSpringArmRotationLag(const TObjectPtr<UCurveFloat>& RotationLagCurve) const
{
	CurrentSpringArm->bEnableCameraRotationLag = true;
	CurrentSpringArm->RotationLagCurve = RotationLagCurve;
}

void APlayerCameraManagerACS::DisableSpringArmRotationLag() const
{
	CurrentSpringArm->bEnableCameraRotationLag = false;
}

void APlayerCameraManagerACS::EnableSpringArmLocationLag(const float LocationLagSpeed, const float LagMaxDistance) const
{
	CurrentSpringArm->bEnableCameraLag = true;
	CurrentSpringArm->CameraLagSpeed = LocationLagSpeed;
	CurrentSpringArm->CameraLagMaxDistance = LagMaxDistance;
}

void APlayerCameraManagerACS::EnableSpringArmLocationLag(const TObjectPtr<UCurveFloat>& LocationLagCurve,
                                                         const float LagMaxDistance) const
{
	CurrentSpringArm->bEnableCameraLag = true;
	CurrentSpringArm->LocationLagCurve = LocationLagCurve;
	CurrentSpringArm->CameraLagMaxDistance = LagMaxDistance;
}

void APlayerCameraManagerACS::DisableSpringArmLocationLag() const
{
	CurrentSpringArm->bEnableCameraLag = false;
}

float APlayerCameraManagerACS::GetMaxCameraFOV() const
{
	return MaxFOV;
}

float APlayerCameraManagerACS::GetMinCameraFOV() const
{
	return MinFOV;
}

void APlayerCameraManagerACS::EnableDitherFX()
{
	if (bEnabledDitherFX)
	{
		return;
	}
	bEnabledDitherFX = true;
	GetWorldTimerManager().SetTimer(DitherTimerHandler, this,
	                                &APlayerCameraManagerACS::CalculateDitherEffect,
	                                0.1f,
	                                true, 0.3f);
}

void APlayerCameraManagerACS::DisableDitherFX()
{
	GetWorldTimerManager().ClearTimer(DitherTimerHandler);
}

void APlayerCameraManagerACS::UpdateMinAndMaxYaw(const float NewYaw)
{
	ViewYawMin = NewYaw + YawLowerBound;
	ViewYawMax = NewYaw + YawUpperBound;
}

void APlayerCameraManagerACS::AssignViewTarget(AActor* NewTarget, FTViewTarget& VT,
                                               FViewTargetTransitionParams TransitionParams)
{
	Super::AssignViewTarget(NewTarget, VT, TransitionParams);
	if (NewTarget->IsA(ASpectatorPawn::StaticClass()))
	{
		return;
	}
	for (auto It = OneTimeCameraModesApplied.CreateConstIterator(); It; ++It)
	{
		if (const UOneTimeCameraMode* OneTimeCameraMode = It->Value)
		{
			RemoveOneTimeCameraMode(OneTimeCameraMode);
		}
	}
	OneTimeCameraModesApplied.Reset();
	OneTimeWaitingList.Empty();
	OneTimeRemoveHandlers.Reset();

	CurrentSpringArm = NewTarget->FindComponentByClass<USpringArmComponentACS>();
	if (CurrentSpringArm)
	{
		CurrentCamera = Cast<UCameraComponent>(NewTarget->FindComponentByClass(UCameraComponent::StaticClass()));
	}
	else
	{
		UE_LOG(LogACS, Error, TEXT("[%s] CurrentSpringArm NOT VALID"), *GetNameSafe(this));
	}
}

void APlayerCameraManagerACS::UpdateCamera(float DeltaTime)
{
	Super::UpdateCamera(DeltaTime);
	if (!FMath::IsNearlyEqual(DefaultFOV, TargetFOV, 0.10f))
	{
		UpdateCameraFOV(DeltaTime);
	}
#if !UE_BUILD_SHIPPING
	if (ACSCvars::ACSDebug)
	{
		PrintAllOneTimeCamera();
		DebugAndPrintCameraSettings();
	}
#endif
}

void APlayerCameraManagerACS::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
	OneTimeWaitingList.Empty();
	OneTimeCameraModesApplied.Empty();
	DisableDitherFX();
}

void APlayerCameraManagerACS::Internal_ToggleOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	IsOneTimeCameraModeApplied(OneTimeCameraMode)
		? InternalRemoveOneTimeCameraMode(OneTimeCameraMode)
		: Internal_ApplyOneTimeCameraMode(OneTimeCameraMode);
}

void APlayerCameraManagerACS::Internal_ApplyPermanentCameraMode(UPermanentCameraMode* NewPermanentMode)
{
	const FCameraConfig& CurrentModeConfig = NewPermanentMode->CameraConfig;
	if (IsValid(CurrentSpringArm))
	{
		CurrentSpringArm->SetSpringArmLengthLimits(CurrentModeConfig.SpringArmSettings.MinLength,
		                                           CurrentModeConfig.SpringArmSettings.MaxLength,
		                                           CurrentModeConfig.SpringArmSettings.LengthTransitionSpeed);

		CurrentSpringArm->ChangeSpringArmLength(CurrentModeConfig.SpringArmSettings.NewLength,
		                                        CurrentModeConfig.SpringArmSettings.LengthTransitionSpeed);

		CurrentSpringArm->SetSocketOffset(CurrentModeConfig.SpringArmSettings.SocketOffsetModifier,
		                                  CurrentModeConfig.SpringArmSettings.SocketOffsetTransitionSpeed);
		CurrentSpringArm->SetTargetOffset(CurrentModeConfig.SpringArmSettings.TargetOffset);
	}

	TargetFOV = CurrentModeConfig.FOVSettings.FOV;
	UpdateCameraSettings(CurrentModeConfig);
	PCM_ChangeCurrentModifiers(NewPermanentMode);
	CurrentPermanentCameraMode = NewPermanentMode;
}

void APlayerCameraManagerACS::Internal_ApplyOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	const FCameraConfig& CurrentConfig = OneTimeCameraMode->CameraConfig;
	// It will disable the current permanent mode active and override with the One Time mode
	if (OneTimeCameraMode->bCameraModeDisable)
	{
		if (CurrentSpringArm)
		{
			CurrentSpringArm->SetSpringArmLengthLimits(CurrentConfig.SpringArmSettings.MinLength,
			                                           CurrentConfig.SpringArmSettings.MaxLength,
			                                           CurrentConfig.SpringArmSettings.LengthTransitionSpeed);
			CurrentSpringArm->ChangeSpringArmLength(CurrentConfig.SpringArmSettings.NewLength,
			                                        CurrentConfig.SpringArmSettings.LengthTransitionSpeed);
		}
		if (OneTimeCameraMode->bCameraModifierDisable)
		{
			PCM_DisableCameraModifiers();
		}
	}
	else
	{
		if (CurrentSpringArm)
		{
			CurrentSpringArm->SetSpringArmLengthLimits(CurrentConfig.SpringArmSettings.MinLength,
			                                           CurrentConfig.SpringArmSettings.MaxLength,
			                                           CurrentConfig.SpringArmSettings.LengthTransitionSpeed);
		}
	}
	TargetFOV = CurrentConfig.FOVSettings.FOV;
	if (CurrentSpringArm)
	{
		CurrentSpringArm->SetSocketOffset(CurrentConfig.SpringArmSettings.SocketOffsetModifier,
		                                  CurrentConfig.SpringArmSettings.SocketOffsetTransitionSpeed);
	}
	OneTimeCameraModesApplied.Add(OneTimeCameraMode->GetUniqueID(), OneTimeCameraMode);

	OTCM_AddToRemoveDelegate(OneTimeCameraMode);
	OTCM_ApplyCurrentModifiers(OneTimeCameraMode);
	UpdateCameraSettings(CurrentConfig);
}

void APlayerCameraManagerACS::InternalRemoveOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode)
{
	const FCameraConfig& CurrentModeConfig = CurrentPermanentCameraMode->CameraConfig;
	const FCameraConfig& CurrentOneTimeCMConfig = OneTimeCameraMode->CameraConfig;
	OneTimeCameraModesApplied.FindAndRemoveChecked(OneTimeCameraMode->GetUniqueID());

	OTCM_RemoveCurrentModifiers(OneTimeCameraMode);

	TargetFOV = CurrentModeConfig.FOVSettings.FOV;
	if (CurrentSpringArm)
	{
		CurrentSpringArm->SetSpringArmLengthLimits(CurrentModeConfig.SpringArmSettings.MinLength,
		                                           CurrentModeConfig.SpringArmSettings.MaxLength,
		                                           CurrentOneTimeCMConfig.SpringArmSettings.LengthTransitionSpeed);
		CurrentSpringArm->ChangeSpringArmLength(CurrentModeConfig.SpringArmSettings.NewLength,
		                                        CurrentModeConfig.SpringArmSettings.LengthTransitionSpeed);
		CurrentSpringArm->SetSocketOffset(CurrentModeConfig.SpringArmSettings.SocketOffsetModifier,
		                                  CurrentOneTimeCMConfig.SpringArmSettings.SocketOffsetTransitionSpeed);
	}
	UpdateCameraSettings(CurrentModeConfig);
	if (OneTimeCameraModesApplied.IsEmpty())
	{
		CurrentPriority = 0;
		if (!OneTimeWaitingList.IsEmpty())
		{
#if USE_SORTED_PRIORITY
			OTCM_ApplyFromWaitingListSorted();
#else
			OTCM_ApplyFromWatingList();
#endif
		}
	}
	else
	{
		OTCM_ApplyTheOtherCamInList();
	}
}

void APlayerCameraManagerACS::UpdateCameraSettings(const FCameraConfig& NewCameraConfig)
{
	ViewPitchMin = NewCameraConfig.CamRotationSettings.MinPitch;
	ViewPitchMax = NewCameraConfig.CamRotationSettings.MaxPitch;

	if (const APawn* Player = PCOwner->GetPawn();
		IsValid(Player))
	{
		const float PlayerYaw = Player->GetActorRotation().Yaw;
		YawLowerBound = NewCameraConfig.CamRotationSettings.YawRange.GetLowerBoundValue();
		ViewYawMin = PlayerYaw + YawLowerBound;
		YawUpperBound = NewCameraConfig.CamRotationSettings.YawRange.GetUpperBoundValue();
		ViewYawMax = PlayerYaw + YawUpperBound;
	}
	else
	{
		ViewYawMin = 0.0f;
		ViewYawMax = 359.9f;
	}

	MinFOV = NewCameraConfig.FOVSettings.MinFOV;
	MaxFOV = NewCameraConfig.FOVSettings.MaxFOV;
	FOVLerpSpeed = NewCameraConfig.FOVSettings.FOVLerpSpeed;
	MinDitherCameraThreshold = NewCameraConfig.MinDistanceCamPlayer;
	MaxDitherCameraThreshold = NewCameraConfig.MaxDistanceCamPlayer;
	DitherCameraThresholdSquared = FVector2D{
		MaxDitherCameraThreshold * MaxDitherCameraThreshold,
		MinDitherCameraThreshold * MinDitherCameraThreshold
	};
	if (CurrentSpringArm)
	{
		if (NewCameraConfig.SpringArmSettings.bCameraLocationLag)
		{
			if (IsValid(NewCameraConfig.SpringArmSettings.CameraLocationLagCurve))
			{
				EnableSpringArmLocationLag(NewCameraConfig.SpringArmSettings.CameraLocationLagCurve,
				                           NewCameraConfig.SpringArmSettings.MaxLagDistance);
			}
			else
			{
				CurrentSpringArm->LocationLagCurve = nullptr;
				EnableSpringArmLocationLag(NewCameraConfig.SpringArmSettings.CameraLocationLagSpeed,
				                           NewCameraConfig.SpringArmSettings.MaxLagDistance);
			}
		}
		else
		{
			DisableSpringArmLocationLag();
		}
		if (NewCameraConfig.SpringArmSettings.bCameraRotationLag)
		{
			if (IsValid(NewCameraConfig.SpringArmSettings.CameraLocationLagCurve))
			{
				EnableSpringArmRotationLag(NewCameraConfig.SpringArmSettings.CameraRotationLagCurve);
			}
			else
			{
				CurrentSpringArm->RotationLagCurve = nullptr;
				EnableSpringArmRotationLag(NewCameraConfig.SpringArmSettings.CameraRotationLagSpeed);
			}
		}
		else
		{
			DisableSpringArmRotationLag();
		}
	}
	// Camera postprocess
	CurrentCamera->PostProcessSettings = NewCameraConfig.CamPostProcessSettings;
}

void APlayerCameraManagerACS::PCM_ChangeCurrentModifiers(const UPermanentCameraMode* NewPermanentCameraMode)
{
	// need to know that the currentCameraModeSettings has been used before.
	// this is invalid when play begins.
	if (CurrentPermanentCameraMode != nullptr && !CurrentPermanentCameraMode->CameraModifiersToApply.IsEmpty())
	{
		// Remove ald Camera Modifiers
		TSet<UCameraModifier*> ToBeRemove;
		for (const TObjectPtr<UCameraModifier>& Modifier : ModifierList)
		{
			if (CurrentPermanentCameraMode->CameraModifiersToApply.Contains(Modifier.GetClass()))
			{
				ToBeRemove.Add(Modifier);
			}
		}
		for (auto Modifier : ToBeRemove)
		{
#if !UE_BUILD_SHIPPING
			DebugCameraModifiers(Modifier, true);
#endif
			RemoveCameraModifier(Modifier);
		}
	}
	// Add new camera modifiers
	for (const auto& NewModifier : NewPermanentCameraMode->CameraModifiersToApply)
	{
#if !UE_BUILD_SHIPPING
		DebugCameraModifiers(NewModifier.GetDefaultObject());
#endif
		AddNewCameraModifier(NewModifier);
	}
}

void APlayerCameraManagerACS::OTCM_ApplyCurrentModifiers(const UOneTimeCameraMode* OneTimeCameraMode)
{
	// need to know that the currentCameraModeSettings has been used before.
	// this is invalid when play begins.
	if (OneTimeCameraMode->CameraModifiersToApply.IsEmpty())
	{
		return;
	}
	for (const auto& NewModifier : OneTimeCameraMode->CameraModifiersToApply)
	{
		auto newCameraModifier = AddNewCameraModifier(NewModifier);
#if !UE_BUILD_SHIPPING
		DebugCameraModifiers(newCameraModifier);
#endif
	}
}

void APlayerCameraManagerACS::OTCM_DisableModifiers(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (ModifierList.IsEmpty()) return;
	for (const TObjectPtr<UCameraModifier>& NewModifier : ModifierList)
	{
		if (OneTimeCameraMode->CameraModifiersToApply.Contains(NewModifier.GetClass()))
		{
			NewModifier->DisableModifier(true);
		}
	}
}

void APlayerCameraManagerACS::OTCM_RemoveCurrentModifiers(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (!ModifierList.IsEmpty())
	{
		TSet<UCameraModifier*> ToBeRemove;
		for (auto NewModifier : ModifierList)
		{
			if (OneTimeCameraMode->CameraModifiersToApply.Contains(NewModifier.GetClass()))
			{
				ToBeRemove.Add(NewModifier);
			}
			else if (OneTimeCameraMode->bCameraModifierDisable)
			{
				NewModifier->EnableModifier();
			}
		}
		for (const auto& Modifier : ToBeRemove)
		{
#if !UE_BUILD_SHIPPING
			DebugCameraModifiers(Modifier, true);
#endif
			RemoveCameraModifier(Modifier);
		}
	}
}

void APlayerCameraManagerACS::AddFOV(const float Value)
{
	TargetFOV += Value;
}

void APlayerCameraManagerACS::SubFOV(const float Value)
{
	TargetFOV -= Value;
}

void APlayerCameraManagerACS::UpdateCameraFOV(float DeltaTime)
{
	const float ResultFOV = FMath::FInterpConstantTo(DefaultFOV, TargetFOV, DeltaTime, FOVLerpSpeed);
	DefaultFOV = FMath::Clamp(ResultFOV, MinFOV, MaxFOV);
	CurrentCamera->SetFieldOfView(DefaultFOV);
}

float APlayerCameraManagerACS::GetCameraToPawnDistSquared() const
{
	if (!IsValid(GetViewTarget()))
	{
		return 0.0f;
	}
	return FVector::DistSquared(GetCameraLocation(), GetViewTarget()->GetActorLocation());
}

void APlayerCameraManagerACS::PCM_DisableCameraModifiers()
{
	if (ModifierList.IsEmpty()) return;
	for (const TObjectPtr<UCameraModifier>& NewModifier : ModifierList)
	{
		if (CurrentPermanentCameraMode->CameraModifiersToApply.Contains(NewModifier.GetClass()))
		{
			NewModifier->DisableModifier(true);
		}
	}
}

bool APlayerCameraManagerACS::OTCM_IsInTheWaitingList(const UOneTimeCameraMode* OneTimeCameraMode) const
{
	if (OneTimeWaitingList.IsEmpty())
	{
		return false;
	}
	const bool Found = OneTimeWaitingList.ContainsByPredicate([&](const UOneTimeCameraMode* Item)
	{
		return Item && Item->GetUniqueID() == OneTimeCameraMode->GetUniqueID();
	});
	return Found;
}
#if !USE_SORTED_PRIORITY
void APlayerCameraManagerACS::OTCM_ApplyFromWatingList()
{
	int NewPriority = OneTimeWaitingList[0]->Priority;
	if (CurrentPriority > NewPriority)
	{
		return;
	}
	for (const UOneTimeCameraMode* CurrentOneTime : OneTimeWaitingList)
	{
		OneTimeCameraModesApplied.Add(CurrentOneTime->GetUniqueID(), CurrentOneTime);
		Internal_ApplyOneTimeCameraMode(CurrentOneTime);
#if !UE_BUILD_SHIPPING
		if (ACSCvars::ACSDebug)
		{
			UE_LOG(LogACS, Warning, TEXT("TO APPly next OTCM %s, with priority : %d"), *CurrentOneTime->GetName(),
				   CurrentOneTime->Priority);
		}
		DebugCameraModeType(CurrentOneTime);
#endif
	}
	CurrentPriority = NewPriority;
	OneTimeWaitingList.Empty();
}
#endif
#if USE_SORTED_PRIORITY
void APlayerCameraManagerACS::OTCM_ApplyFromWaitingListSorted()
{
	OneTimeWaitingList.Sort([&](const UOneTimeCameraMode& CamA, const UOneTimeCameraMode& CamB)
	{
		return CamA.Priority > CamB.Priority;
	});
	int NewPriority = OneTimeWaitingList[0]->Priority;
	UE_LOG(LogACS, Warning, TEXT("New priority : %d"), NewPriority);
	if (CurrentPriority > NewPriority)
	{
		return;
	}
	for (TArray<const UOneTimeCameraMode*>::TIterator It(OneTimeWaitingList); It; ++It)
	{
		auto CurrentOneTime = *It;
		if (CurrentOneTime->Priority == NewPriority)
		{
			OneTimeCameraModesApplied.Add(CurrentOneTime->GetUniqueID(), CurrentOneTime);
			Internal_ApplyOneTimeCameraMode(CurrentOneTime);
#if !UE_BUILD_SHIPPING
			if (ACSCvars::ACSDebug)
			{
				UE_LOG(LogACS, Warning, TEXT("TO APPly next OTCM %s, with priority : %d"), *CurrentOneTime->GetName(),
					   CurrentOneTime->Priority);
			}
			DebugCameraModeType(CurrentOneTime);
#endif
			It.RemoveCurrent();
		}
		CurrentPriority = NewPriority;
	}
}
#endif

// TODO : ver esto 
bool APlayerCameraManagerACS::OTCM_MoveAllAppliedToWaitingList()
{
	if (OneTimeCameraModesApplied.IsEmpty())
	{
		return false;
	}
	for (auto It = OneTimeCameraModesApplied.CreateIterator(); It; ++It)
	{
		const UOneTimeCameraMode* Current = It.Value();
		if (!IsValid(Current))
		{
			continue;
		}
		// move applied to waiting list
		OTCM_RemoveCurrentModifiers(Current);
#if USE_SORTED_PRIORITY
		OTCM_InsertInWaitingListSorted(Current);
#else
		OTCM_InsertInWaitingList(Current);
#endif

		if (Current->Priority < CurrentPriority)
		{
			It.RemoveCurrent();
		}
	}
	OneTimeCameraModesApplied.Reset();
	return true;
}

void APlayerCameraManagerACS::CalculateDitherEffect()
{
	if (!OnCameraDistanceToDitherFX.IsBound())
	{
		return;
	}
	const float NewDistanceToOwner = GetCameraToPawnDistSquared();
	if (!FMath::IsNearlyEqual(NewDistanceToOwner, CurrentDistCameraToOwnerPawn))
	{
		CurrentDistCameraToOwnerPawn = NewDistanceToOwner;
		const float ResultFromDistance = FMath::GetMappedRangeValueClamped(
			DitherCameraThresholdSquared,
			FVector2D{1.0f, 0.f},
			CurrentDistCameraToOwnerPawn);
		OnCameraDistanceToDitherFX.Execute(ResultFromDistance);
	}
}

void APlayerCameraManagerACS::OTCM_AddToRemoveDelegate(const UOneTimeCameraMode* OneTimeCameraMode)
{
	if (OneTimeCameraMode->EffectDuration > 0.0f)
	{
		FTimerHandle& TimerHandle = OneTimeRemoveHandlers.FindOrAdd(OneTimeCameraMode->GetUniqueID());
		FTimerDelegate RemoveDelegate;

		RemoveDelegate.BindUObject(this, &ThisClass::RemoveOneTimeCameraMode, OneTimeCameraMode);
		GetWorldTimerManager().SetTimer(TimerHandle, RemoveDelegate, OneTimeCameraMode->EffectDuration, false);
	}
}
#if !USE_SORTED_PRIORITY
void APlayerCameraManagerACS::OTCM_InsertInWaitingList(const UOneTimeCameraMode* NewOTCM)
{
	// puedo anadirla a la waitinglist
	if (!OneTimeWaitingList.IsEmpty())
	{
		const bool bIsUnique = OneTimeWaitingList.ContainsByPredicate([&](const UOneTimeCameraMode* Item)
		{
			return Item && Item->GetUniqueID() != NewOTCM->GetUniqueID();
		});
		if (!bIsUnique)
		{
			UE_LOG(LogACS, Warning,
			       TEXT("CanInsertInWaitingList : One time camera mode IS already in the waitingList"));
			return;
		}
		const int NewPriority = NewOTCM->Priority;
		const int WaiterPriority = OneTimeWaitingList[0]->Priority;
		if (NewPriority == WaiterPriority)
		{
			OneTimeWaitingList.Add(NewOTCM);
			OTCM_AddToRemoveDelegate(NewOTCM);
			return;
		}
		if (NewPriority < WaiterPriority)
		{
			return;
		}
		if (NewPriority > WaiterPriority)
		{
			OneTimeWaitingList.Empty();
		}
	}
	// First entry or new entry base on priority
	OneTimeWaitingList.Add(NewOTCM);
	OTCM_AddToRemoveDelegate(NewOTCM);
}
#endif

#if USE_SORTED_PRIORITY
void APlayerCameraManagerACS::OTCM_InsertInWaitingListSorted(const UOneTimeCameraMode* NewOTCM)
{
	// puedo anadirla a la waitinglist
	if (!OneTimeWaitingList.IsEmpty())
	{
		const bool bIsUnique = OneTimeWaitingList.ContainsByPredicate([&](const UOneTimeCameraMode* Item)
		{
			return Item && Item->GetUniqueID() != NewOTCM->GetUniqueID();
		});
		if (!bIsUnique)
		{
			UE_LOG(LogACS, Warning,
				   TEXT("CanInsertInWaitingList : One time camera mode IS already in the waitingList"));
			return;
		}
		OneTimeWaitingList.Add(NewOTCM);
		OTCM_AddToRemoveDelegate(NewOTCM);
		return;
	}
	// First entry or new entry base on priority
	OneTimeWaitingList.Add(NewOTCM);
	OTCM_AddToRemoveDelegate(NewOTCM);
}
#endif

void APlayerCameraManagerACS::OTCM_ApplyTheOtherCamInList()
{
	for (auto It = OneTimeCameraModesApplied.CreateIterator(); It; ++It)
	{
		const UOneTimeCameraMode* Current = It.Value();
		if (!IsValid(Current))
		{
			continue;
		}
		// apply the config from this cam.
		Internal_ApplyOneTimeCameraMode(Current);
		break;
	}
}

#if !UE_BUILD_SHIPPING
void APlayerCameraManagerACS::DebugCameraModifiers(const UCameraModifier* Modifier, bool ToBeRemoved)
{
	if (!ACSCvars::ACSDebug)
	{
		return;
	}
	if (GEngine)
	{
		const FString Action = ToBeRemoved ? TEXT("Removed") : TEXT("Added");
		const FColor Color = ToBeRemoved ? FColor::Red : FColor::Green;
		GEngine->AddOnScreenDebugMessage(-1, 15.0f, Color,
		                                 FString::Printf(
			                                 TEXT("OneTimeCM Camera Modifier to be %s: %s"), *Action,
			                                 *Modifier->GetName()));
	}
}
#endif

#if !UE_BUILD_SHIPPING
void APlayerCameraManagerACS::DebugCameraModeType(const UDataAsset* CameraMode, bool ToBeRemoved)
{
	if (!ACSCvars::ACSDebug)
	{
		return;
	}
	if (GEngine)
	{
		const FString Action = ToBeRemoved ? TEXT("Removed") : TEXT("Added");
		const FColor Color = ToBeRemoved ? FColor::Orange : FColor::Cyan;
		GEngine->AddOnScreenDebugMessage(-1, 15.0f, Color,
		                                 FString::Printf(
			                                 TEXT("OneTimeCameraMode %s : %s | id: %d"), *Action,
			                                 *CameraMode->GetName(), CameraMode->GetUniqueID()));
	}
}
#endif

#if !UE_BUILD_SHIPPING
void APlayerCameraManagerACS::PrintAllOneTimeCamera() const
{
	int key = 100;
	if (!OneTimeWaitingList.IsEmpty())
	{
		for (const auto& Otcm : OneTimeWaitingList)
		{
			GEngine->AddOnScreenDebugMessage(key++,
			                                 0.0f,
			                                 FColor::Green,
			                                 FString::Printf(TEXT("%s | id: %d | priority: %d"),
			                                                 *Otcm->GetName(), Otcm->GetUniqueID(), Otcm->Priority));
		}
		GEngine->AddOnScreenDebugMessage(key,
		                                 0.0f,
		                                 FColor::Green,
		                                 FString::Printf(TEXT("One Time CM Waiting List :")));
	}
	key = 200;
	if (!OneTimeCameraModesApplied.IsEmpty())
	{
		for (const auto Otcm : OneTimeCameraModesApplied)
		{
			GEngine->AddOnScreenDebugMessage(key++, 0.0f, FColor::Orange,
			                                 FString::Printf(
				                                 TEXT("%s | id: %d | priority: %d"), *Otcm.Value->GetName(),
				                                 Otcm.Value->GetUniqueID(), Otcm.Value->Priority));
		}
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Orange,
		                                 FString::Printf(TEXT("One Time CM Applied :")));
	}
	GEngine->AddOnScreenDebugMessage(300, 0.0f, FColor::Magenta,
	                                 FString::Printf(TEXT("Current Priority : %d"), CurrentPriority));
}

void APlayerCameraManagerACS::DebugAndPrintCameraSettings() const
{
	if (!ACSCvars::ACSDebug)
	{
		return;
	}
	if (GEngine)
	{
		int key = 3000;
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Green, FString::Printf(TEXT("Camera Settings :")));
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Orange,
		                                 FString::Printf(TEXT("TargetFOV : %f"), TargetFOV));
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Orange,
		                                 FString::Printf(TEXT("DefaultFOV : %f"), DefaultFOV));
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Yellow,
		                                 FString::Printf(
			                                 TEXT("Pitch : %f"),
			                                 GetOwningPlayerController()->GetControlRotation().Pitch));
		GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Yellow,
		                                 FString::Printf(
			                                 TEXT("Yaw : %f"),
			                                 GetOwningPlayerController()->GetControlRotation().Yaw));
		if (IsValid(CurrentCamera))
		{
			GEngine->AddOnScreenDebugMessage(key, 0.0f, FColor::Orange,
			                                 FString::Printf(TEXT("CurrentFOV : %f"), CurrentCamera->FieldOfView));
		}
	}
}
#endif
