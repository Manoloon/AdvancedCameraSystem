// // Copyright Pablo Rodrigo Sanchez, Inc. All Rights Reserved.

#pragma once

#include "Camera/PlayerCameraManager.h"
#include "CoreMinimal.h"
#include "PlayerCameraManagerACS.generated.h"

class UCameraComponent;
class USpringArmComponentACS;
class UOneTimeCameraMode;
class UPermanentCameraMode;
struct FCameraConfig;

DECLARE_DELEGATE_OneParam(FOnCameraDistanceToDitherFX, float /*DitherValue*/);
/**
 * @brief This is the custom PlayerCameraManager required for the system to work.
 * 
 * Its need to be set in the PlayerController as the default PlayerCameraManager.
 */
/// @addtogroup Core 
/// @{
UCLASS(Blueprintable)
class ACAMSYS_API APlayerCameraManagerACS : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	/// @return A pointer to a UPermanentCameraMode
	UFUNCTION(BlueprintCallable)
	UPermanentCameraMode* GetCurrentCameraModeSettings() const;

	/// @brief Apply a Camera mode by class, make it easy for designers.
	/// @param PermanentCameraModeClass
	UFUNCTION(BlueprintCallable)
	void ApplyCameraModeSettingsByClass(const TSubclassOf<UPermanentCameraMode>& PermanentCameraModeClass);

	/// @brief Apply a Camera mode by pointer.
	/// @param PermanentCameraMode 
	UFUNCTION(BlueprintCallable)
	void ApplyCameraModeSettings(UPermanentCameraMode* PermanentCameraMode);

	/** @brief Enables or disables the one-time camera mode by its class, by creating an instance of it.
	*	If the new One time Camera mode is being used, it will be removed. 
	*	Otherwise, a new instance of the specified class will be activated.
	* @param OneTimeCameraModeClass One-Time Camera Mode by class 
	**/
	
	UFUNCTION(BlueprintCallable)
	void ToggleOneTimeCameraModeByClass(const TSubclassOf<UOneTimeCameraMode>& OneTimeCameraModeClass);
	/** @brief Enables or disables the one-time camera mode.
	*	If the new One time Camera mode is being used, it will be removed. 
	*	Otherwise, it will become active.
	* @param OneTimeCameraMode One-Time Camera Mode instance to toggle.
	**/
	UFUNCTION(BlueprintCallable)
	void ToggleOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);
	
	/// @return true if the UOneTimeCameraMode is being applied at the moment, otherwise, false.
	/// @param OneTimeCameraMode
	UFUNCTION(BlueprintCallable)
	bool IsOneTimeCameraModeApplied(const UOneTimeCameraMode* OneTimeCameraMode) const;

	/** @brief Remove the one-time camera mode instance from the system.
	* All settings from the camera mode are remove with it.
	* @param OneTimeCameraMode
	**/
	UFUNCTION(BlueprintCallable)
	void RemoveOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);

	/**
	 * @brief Apply the one-time camera mode by creating an instance of the class: 
	 * If the priority is 0, first it checks if no other 
	 * one-time camera mode its being applied, otherwise, it will be discarded.
	 * If the priority is 1, it will apply, this could overwrite other one-time parameters at the time.
	 * @param OneTimeCameraModeClass 
	 */
	UFUNCTION(BlueprintCallable)
	void ApplyOneTimeCameraModeByClass(const TSubclassOf<UOneTimeCameraMode>& OneTimeCameraModeClass);
	
	/**
	 * @brief Apply an instance of one-time camera mode. 
	 * If the priority is 0, first it checks if no other 
	 * one-time camera mode its being applied, otherwise, it will be discarded.
	 * If the priority is 1, it will apply, this could overwrite other one-time parameters at the time.
	 * @param OneTimeCameraMode
	 */
	UFUNCTION(BlueprintCallable)
	void ApplyOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);

	/// @return the ACS spring arm component.
	UFUNCTION(BlueprintCallable)
	USpringArmComponentACS* GetSpringArmComponent() const;

	/// @return the current Camera Component from the View Target
	UFUNCTION(BlueprintCallable)
	UCameraComponent* GetCameraComponent() const;
	/**
	 * @brief Change the Spring Arm Length, is useful for the camera modifiers
	 * since they get direct access to the Player Camera Manager
	 * @param NewLength 
	 */
	void SetSpringArmLength(const float NewLength) const;
	/**
	 * @brief Useful for the camera modifiers
	 * since they get direct access to the Player Camera Manager
	 * @return the Max FOV value for the camera saved in the PlayerCameraManager set by Any Camera Mode instance.
	 */
	float GetMaxCameraFOV() const;
	/**
	 * @brief Useful for the camera modifiers
	 * since they get direct access to the Player Camera Manager
	 * @return the Min FOV value for the camera saved in the PlayerCameraManager set by Any Camera Mode instance.
	 */
	float GetMinCameraFOV() const;

	/**
	 * @brief Enable the use of a Shader material to dither the player mesh if 
	 * its occlude the camera view. It could also be used to dither other objects,
	 * but it needs more implementation on those actors.
	 * It apply the effect accordingly to the squared distance between the camera and the ViewTarget
	 */
	UFUNCTION(BlueprintCallable)
	void EnableDitherFX();
	
	/// Disable the dithered Fx, useful when you are doing cinematics.
	UFUNCTION(BlueprintCallable)
	void DisableDitherFX();

	/// Callback to be bind by an actor if needs to update dither Fx on his mesh.
	/// @brief Example : PlayerCharacter : 
	/// CameraManager->OnCameraDistanceToDitherFX.BindUObject(this, &APlayer::UpdateDitherFXOpacity);
	FOnCameraDistanceToDitherFX OnCameraDistanceToDitherFX;
	
	/// Update pawn Rotation data to handle rotation axis
	UFUNCTION(BlueprintCallable)
	void UpdateMinAndMaxYaw(const float NewYaw);
	
	// Set this to FALSE if you want to avoid micro manage priority inside
	// the waiting list and only handle the one with the second best priority.
	// UPROPERTY(EditDefaultsOnly,Category = Settings)
	// bool bAllowSortingPriorities = true;
	/// @cond INTERNAL
	virtual void AssignViewTarget(AActor* NewTarget, FTViewTarget& VT,
	                              FViewTargetTransitionParams TransitionParams) override;
	virtual void UpdateCamera(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	/// @endcond 
private:
	void EnableSpringArmRotationLag(const float RotationLagSpeed) const;
	void EnableSpringArmRotationLag(const TObjectPtr<class UCurveFloat>& RotationLagCurve) const;
	void DisableSpringArmRotationLag() const;

	void EnableSpringArmLocationLag(const float LocationLagSpeed, const float LagMaxDistance) const;
	void EnableSpringArmLocationLag(const TObjectPtr<class UCurveFloat>& LocationLagCurve,
									const float LagMaxDistance) const;
	void DisableSpringArmLocationLag() const;
	void Internal_ToggleOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);
	void Internal_ApplyPermanentCameraMode(UPermanentCameraMode* NewPermanentMode);
	void Internal_ApplyOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);

	void InternalRemoveOneTimeCameraMode(const UOneTimeCameraMode* OneTimeCameraMode);
	void UpdateCameraSettings(const FCameraConfig& NewCameraConfig);
	
	void AddFOV(const float Value);
	void SubFOV(const float Value);
	void UpdateCameraFOV(float DeltaTime);
	float GetCameraToPawnDistSquared() const;
	void PCM_ChangeCurrentModifiers(const UPermanentCameraMode* NewPermanentCameraMode);
	void PCM_DisableCameraModifiers();
	// TODO : Create an enableModifiers for PCM
	
	void OTCM_ApplyCurrentModifiers(const UOneTimeCameraMode* OneTimeCameraMode);
	void OTCM_DisableModifiers(const UOneTimeCameraMode* OneTimeCameraMode);
	// TODO : Create an enableModifiers for OTCM
	void OTCM_RemoveCurrentModifiers(const UOneTimeCameraMode* OneTimeCameraMode);
	bool OTCM_IsInTheWaitingList(const UOneTimeCameraMode* OneTimeCameraMode) const;
	void OTCM_ApplyTheOtherCamInList();
	bool OTCM_MoveAllAppliedToWaitingList();
	
#if USE_SORTED_PRIORITY
	void OTCM_InsertInWaitingListSorted(const UOneTimeCameraMode* NewOTCM);
	void OTCM_ApplyFromWaitingListSorted();
#else
	void OTCM_InsertInWaitingList(const UOneTimeCameraMode* NewOTCM);
	void OTCM_ApplyFromWatingList();
#endif
	
	void OTCM_AddToRemoveDelegate(const UOneTimeCameraMode* OneTimeCameraMode);
	UFUNCTION()
	void CalculateDitherEffect();
	
	UPROPERTY(EditAnywhere, Category = Settings)
	TEnumAsByte<ECollisionChannel> LostOfSightProbeChannel = ECC_Camera;
	UPROPERTY()
	UPermanentCameraMode* CurrentPermanentCameraMode;
	UPROPERTY()
	TMap<uint32, const UOneTimeCameraMode*> OneTimeCameraModesApplied;
	UPROPERTY()
	TArray<const UOneTimeCameraMode*> OneTimeWaitingList;
	UPROPERTY()
	USpringArmComponentACS* CurrentSpringArm;
	UPROPERTY()
	TMap<uint32,FTimerHandle> OneTimeRemoveHandlers;
	UPROPERTY()
	UCameraComponent* CurrentCamera;
	bool bEnabledDitherFX = false;
	float FOVLerpSpeed = 20.0f;
	float MaxFOV = 90.0f;
	float MinFOV = 40.0f;
	float TargetFOV = DefaultFOV;
	float CurrentDistCameraToOwnerPawn = 0.0f;
	float MinDitherCameraThreshold = 30.0f;
	float MaxDitherCameraThreshold = 120.0f;
	int CurrentPriority =0;
	float YawLowerBound = -180.f;
	float YawUpperBound = 180.f;
	
	FVector2D DitherCameraThresholdSquared ={MaxDitherCameraThreshold * MaxDitherCameraThreshold,
											MinDitherCameraThreshold * MinDitherCameraThreshold};
	FTimerHandle DitherTimerHandler;

	#if !UE_BUILD_SHIPPING
	void PrintAllOneTimeCamera() const;
	void DebugAndPrintCameraSettings() const;
	void DebugCameraModifiers(const UCameraModifier* Modifier, bool ToBeRemoved = false);
	void DebugCameraModeType(const UDataAsset* CameraMode, bool ToBeRemoved = false);
    #endif
};
/// @}