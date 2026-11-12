// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAJoinMenuWidget.generated.h"

class UNAButton;
class UEditableTextBox;

UCLASS()
class NINJAACADEMY_API UNAJoinMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	// 초대 코드 입력창
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> ETB_InviteCode;

	// 게임 참가 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_JoinGame;

	// 뒤로 가기 버튼
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Back;

	// 게임 참가 버튼 클릭 이벤트
	UFUNCTION()
	void HandleJoinGameClicked();

	// 뒤로 가기 버튼 클릭 이벤트
	UFUNCTION()
	void HandleBackClicked();
};
