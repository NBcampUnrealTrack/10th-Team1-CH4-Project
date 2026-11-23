// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Data/Enum/GameSettingType.h"
#include "NAGameSettingRowWidget.generated.h"

class UNAButton;
class UTextBlock;

// +/- 버튼을 누르면 (어떤 설정, 바꿀 양)을 알림
DECLARE_DELEGATE_TwoParams(FOnSettingChangeRequested, EGameSettingType /* Type */, float /* Delta */);

// 게임 설정 한 줄: [이름] [-] [값] [+]
// WBP_GameSetting 안에 여러 개 배치하고, 각각 Details에서 SettingType만 바꿔 주면 됨
UCLASS()
class NINJAACADEMY_API UNAGameSettingRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	EGameSettingType GetSettingType() const { return SettingType; }

	// BindWidget이 다 연결됐는지 (C++ 클래스를 직접 배치하면 false)
	bool IsValidRow() const { return LabelText && ValueText && UpButton && DownButton; }

	void SetValue(float Value);

	// false면 +/- 버튼을 숨김 (클라이언트는 보기만)
	void SetEditable(bool bEditable);

	FOnSettingChangeRequested OnChangeRequested;

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void HandleUpClicked();

	UFUNCTION()
	void HandleDownClicked();

protected:
	// 이 줄이 바꿀 설정 (이름 텍스트도 이걸로 자동 표시)
	UPROPERTY(EditAnywhere, Category = "Setting")
	EGameSettingType SettingType = EGameSettingType::TargetProfessorCount;

	// 한 번 누를 때 바뀌는 양 (게임 시간은 30처럼 크게)
	UPROPERTY(EditAnywhere, Category = "Setting", meta = (ClampMin = "1.0"))
	float Step = 1.f;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> LabelText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ValueText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> UpButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> DownButton;
};
