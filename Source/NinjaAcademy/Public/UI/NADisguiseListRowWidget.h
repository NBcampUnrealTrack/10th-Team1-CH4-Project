// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/NADisguiseListWidget.h"
#include "NADisguiseListRowWidget.generated.h"

class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNADisguiseListRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void SetRowData(const FDisguiseListEntry& Entry);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_DisguiseListCheckbox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_DisguiseListName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_DisguiseListPoint;
};
