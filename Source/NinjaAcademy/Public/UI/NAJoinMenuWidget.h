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

	// 초대 코드 입력 변경 이벤트 (방 코드 규칙에 맞춰 자동으로 고침)
	UFUNCTION()
	void HandleInviteCodeChanged(const FText& Text);

	// 게임 참가 버튼 클릭 이벤트
	UFUNCTION()
	void HandleJoinGameClicked();

	// 뒤로 가기 버튼 클릭 이벤트
	UFUNCTION()
	void HandleBackClicked();
};
