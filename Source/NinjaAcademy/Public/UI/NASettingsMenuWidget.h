// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Data/Enum/GraphicsQuality.h"
#include "Types/SlateEnums.h"

#include "NASettingsMenuWidget.generated.h"

class UEditableTextBox;
class UNAButton;
class USlider;
class UTextBlock;
class UUserSettingsManager;

/**
 * 설정 메뉴 팝업 (전역 볼륨, 마우스 감도, 그래픽 퀄리티)
 * 값을 바꾸면 바로 적용되고, 닫을 때 세이브 파일에 저장된다.
 * 메인 메뉴와 ESC 메뉴에서 UNAUIManagerSubsystem::ShowSettingsMenu()로 연다.
 */
UCLASS()
class NINJAACADEMY_API UNASettingsMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UNASettingsMenuWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	/* Event Handlers */
private:
	UFUNCTION()
	void HandleMasterVolumeChanged(float NewValue);

	UFUNCTION()
	void HandleMouseSensitivityChanged(float NewValue);

	// 입력칸에서 Enter를 누르거나 포커스가 빠지면 값을 적용한다 (잘못된 입력은 현재 값으로 되돌린다)
	UFUNCTION()
	void HandleMasterVolumeTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleMouseSensitivityTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleGraphicsQualityPrevClicked();

	UFUNCTION()
	void HandleGraphicsQualityNextClicked();

	UFUNCTION()
	void HandleCloseClicked();

	/* Refresh */
private:
	// 현재 설정 값으로 슬라이더, 텍스트, 버튼 상태를 모두 갱신
	void RefreshAll();
	void RefreshMasterVolumeText(float MasterVolume);
	void RefreshMouseSensitivityText(float MouseSensitivity);
	void RefreshGraphicsQuality(EGraphicsQuality GraphicsQuality);

	// 그래픽 퀄리티를 Direction(-1 / +1)만큼 이동 (양 끝에서는 멈춘다)
	void StepGraphicsQuality(int32 Direction);

	// 입력 글자에서 숫자만 읽는다 (볼륨 형식의 "%" 같은 글자는 무시). 숫자가 없으면 false
	static bool TryParseNumber(const FText& Text, float& OutValue);

	// 마우스 감도를 표시 자릿수(MouseSensitivityFractionDigits)에 맞춰 반올림
	float RoundMouseSensitivity(float MouseSensitivity) const;

	UUserSettingsManager* GetUserSettingsManager() const;

	/* Settings - Text */
protected:
	// 볼륨 입력칸 표시 형식. {0}에 0 ~ 100 정수가 들어간다 (입력할 때 숫자 외 글자는 무시)
	UPROPERTY(EditAnywhere, Category = "Settings|Text")
	FText MasterVolumeFormat = NSLOCTEXT("NASettings", "MasterVolume", "{0}%");

	// 마우스 감도 입력칸 표시 형식. {0}에 감도 배율이 들어간다
	UPROPERTY(EditAnywhere, Category = "Settings|Text")
	FText MouseSensitivityFormat = NSLOCTEXT("NASettings", "MouseSensitivity", "{0}");

	// 마우스 감도 값의 소수점 자릿수. 직접 입력한 값도 이 자릿수로 반올림한다
	UPROPERTY(EditAnywhere, Category = "Settings|Text", meta = (ClampMin = "0", ClampMax = "3"))
	int32 MouseSensitivityFractionDigits = 2;

	// 그래픽 퀄리티 단계별 표시 이름 (기본값은 생성자에서 채운다)
	UPROPERTY(EditAnywhere, Category = "Settings|Text")
	TMap<EGraphicsQuality, FText> GraphicsQualityLabels;

	/* Widgets */
protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_MasterVolume;

	// 볼륨 값 표시 겸 직접 입력칸 (0 ~ 100 정수)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> ETB_MasterVolume;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_MouseSensitivity;

	// 마우스 감도 값 표시 겸 직접 입력칸 (감도 범위 안, 소수점 MouseSensitivityFractionDigits 자리)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> ETB_MouseSensitivity;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_GraphicsQualityPrev;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_GraphicsQualityValue;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_GraphicsQualityNext;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAButton> NABtn_Close;
};
