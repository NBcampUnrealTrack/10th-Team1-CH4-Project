// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NASpectatorPanelWidget.generated.h"

class UTextBlock;
class UNAButton;
class UNAPanel;
enum class ERoleType : uint8;

DECLARE_MULTICAST_DELEGATE(FNASpectatorTargetRequested);

UCLASS()
class NINJAACADEMY_API UNASpectatorPanelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 관전 대상이 확정되면 대상 PlayerState의 닉네임과 역할을 전달합니다.
	// 다른 관전 대상이 있을 때만 bCanSwitchTarget을 true로 넘깁니다.
	void SetSpectatorTarget(const FText& UserName, ERoleType Role, bool bCanSwitchTarget);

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

	// 역할에 따라 역할 문구와 역할 패널·글자 색을 바꿉니다.
	void ApplyRoleStyle(ERoleType Role);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_UserName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Role;

	// 역할 문구 배경 (WBP_NAPanel, 역할에 따라 바탕색 변경)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_Role;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Previous;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> Btn_Next;

	/* Settings - Role Text */
protected:
	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FText StudentRoleText = NSLOCTEXT("NASpectatorPanel", "Student", "학생");

	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FText ProfessorRoleText = NSLOCTEXT("NASpectatorPanel", "Professor", "교수");

	/* Settings - Role Color */
protected:
	// 학생 역할 패널 바탕색
	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FLinearColor StudentRolePanelColor = FLinearColor::FromSRGBColor(FColor(0x9F, 0xE8, 0xD0));

	// 학생 역할 글자색
	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FLinearColor StudentRoleTextColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	// 교수 역할 패널 바탕색
	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FLinearColor ProfessorRolePanelColor = FLinearColor::FromSRGBColor(FColor(0xF2, 0x54, 0x5B));

	// 교수 역할 글자색
	UPROPERTY(EditAnywhere, Category = "Spectator|Role")
	FLinearColor ProfessorRoleTextColor = FLinearColor::White;
};
