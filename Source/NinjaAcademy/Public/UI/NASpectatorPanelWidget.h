// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NASpectatorPanelWidget.generated.h"

class UTextBlock;
class UNAButton;

DECLARE_MULTICAST_DELEGATE(FNASpectatorTargetRequested);

UCLASS()
class NINJAACADEMY_API UNASpectatorPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 관전 대상이 확정되면 대상 PlayerState의 닉네임과 역할을 표시용 FText로 변환해 전달합니다.
	// 다른 관전 대상이 있을 때만 bCanSwitchTarget을 true로 넘깁니다.
	void SetSpectatorTarget(const FText& UserName, const FText& Role, bool bCanSwitchTarget);

	// 관전 대상 변경 버튼 활성/비활성화
	void SetEnableSwitchButton(const bool bCanSwitchTarget);

	// 유효한 관전 대상이 없으면 안내 문구를 표시하고 전환 버튼을 비활성화합니다.
	void ClearSpectatorTarget();

	// 이전다음 버튼의 요청 신호. 관전자 PlayerController에서 구독해 UE 관전 대상 전환을 요청합니다.
	FNASpectatorTargetRequested OnPreviousRequested;
	FNASpectatorTargetRequested OnNextRequested;

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandlePreviousClicked();

	UFUNCTION()
	void HandleNextClicked();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_UserName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Role;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Previous;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Next;
};
