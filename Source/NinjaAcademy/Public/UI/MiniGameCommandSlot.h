// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MiniGameCommandSlot.generated.h"

class UTextBlock;
class USizeBox;
class UBorder;

/**
 * 
 */
UCLASS()
class NINJAACADEMY_API UMiniGameCommandSlot : public UUserWidget
{
	GENERATED_BODY()
	
public:
	// 커맨드 슬롯의 텍스트를 설정함.
	void SetCommandText(const FText& InText);

	// 커맨드 슬롯의 Border 색상을 설정함.
	void SetBorderColor(const FLinearColor& InColor);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox_Wrapper;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UBorder> Border_Wrapper;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TextBlock_Command;
};
