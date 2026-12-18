// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "ACSSettings.generated.h"

/**
 *  Settings
 */
UCLASS(Config=Engine,DefaultConfig,meta=(DisplayName = "Advanced Camera System"))
class ACAMSYS_API UACSSettings : public UDeveloperSettings
{
	GENERATED_BODY()
	
public:
	UPROPERTY(Config,EditAnywhere,meta = (DisplayName ="Use Sorted Priority for OneTime Camera Modes"))
	bool bUseSortedPriority = true;
	UPROPERTY(VisibleAnywhere,Transient,meta=(editCondition = "bRestartRequired",EditConditionHides))
	FString MustRestart = TEXT("Restart the editor and rebuild the project to apply this change.");
	
	virtual FName GetCategoryName() const override;
#if WITH_EDITOR
	virtual void PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	UPROPERTY(Transient)
	bool bRestartRequired = false;
};