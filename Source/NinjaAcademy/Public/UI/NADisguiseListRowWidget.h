// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "UI/NADisguiseListWidget.h"

#include "NADisguiseListRowWidget.generated.h"

class UImage;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNADisguiseListRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void SetRowData(const FDisguiseListEntry& Entry);

	/* Widgets */
protected:
	//  변신 체크박스 (빈칸 / 일부 / 완료)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Img_Checkbox;

	// 변신 목표 이름
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;

	// 얻은 점수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_EarnedScore;

	// 최대 점수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_MaxScore;

	/* Settings - Checkbox */
protected:
	// 아직 점수를 얻지 못한 변신
	UPROPERTY(EditAnywhere, Category = "DisguiseList|Checkbox")
	FSlateBrush EmptyCheckboxBrush;

	// 점수를 일부만 얻은 변신
	UPROPERTY(EditAnywhere, Category = "DisguiseList|Checkbox")
	FSlateBrush PartialCheckboxBrush;

	// 최대 점수를 모두 얻은 변신
	UPROPERTY(EditAnywhere, Category = "DisguiseList|Checkbox")
	FSlateBrush CompletedCheckboxBrush;
};
