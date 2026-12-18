#include "ACSSettings.h"

FName UACSSettings::GetCategoryName() const
{
	return TEXT("Plugins");
}
#if WITH_EDITOR
void UACSSettings::PostEditChangeProperty(struct FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UACSSettings,bUseSortedPriority))
	{
		bRestartRequired = true;
	}
}
#endif
