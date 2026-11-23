// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAKeyGuideWidget.generated.h"

UCLASS()
class NINJAACADEMY_API UNAKeyGuideWidget : public UUserWidget
{
	GENERATED_BODY()

	/* UUserWidget Interfaces */
protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/* Event Handlers */
protected:
	UFUNCTION()
	void HandleToggled(bool bExpanded);
};
