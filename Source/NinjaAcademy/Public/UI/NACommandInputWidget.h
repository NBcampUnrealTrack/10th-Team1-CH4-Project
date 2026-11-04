// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NACommandInputWidget.generated.h"

class UTextBlock;
enum class EMiniGameCommand : unit8;

UCLASS()
class NINJAACADEMY_API UNACommandInputWidget : public UUserWidget
{
	GENERATED_BODY()

	public:
	// 미니게임의 목표 커맨드를 입력 순서대로 화면에 표시함.
	void SetCommandSequence(const TArray<EMiniGameCommand>& Commands);

	private:
		// 위젯 바인딩
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_CommandKey_0;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_CommandKey_1;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_CommandKey_2;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_CommandKey_3;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_CommandKey_4;
};
