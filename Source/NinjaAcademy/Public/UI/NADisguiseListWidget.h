// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NADisguiseListWidget.generated.h"

class UDisguiseDataAsset;
class UNADisguiseListRowWidget;

USTRUCT(BlueprintType)
struct FDisguiseListEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	int32 Point = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	bool bIsAnimal = false;

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	bool bCompleted = false;
};

UCLASS()
class NINJAACADEMY_API UNADisguiseListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void GetDisguiseList(int32& OutStudentScore, TArray<FDisguiseListEntry>& OutEntries) const;

	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void RefreshDisguiseList();

protected:
	virtual void NativeConstruct() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Disguise List")
	TSoftClassPtr<UNADisguiseListRowWidget> RowWidgetClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_DisguiseListRow.WBP_DisguiseListRow_C"))};

	// Entries appear in the same order as this list.
	UPROPERTY(EditDefaultsOnly, Category = "Disguise List")
	TArray<TObjectPtr<UDisguiseDataAsset>> DisguiseEntries;
};
