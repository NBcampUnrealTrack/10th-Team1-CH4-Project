// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "UI/NAResultWidget.h"

#include "NAResultProfessorRowWidget.generated.h"

class UNAPanel;
class UTextBlock;

// 결과 화면 교수진 목록의 교수 한 줄
UCLASS()
class NINJAACADEMY_API UNAResultProfessorRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetRowData(const FNAProfessorResult& Result);

protected:
	virtual void NativeOnInitialized() override;

private:
	// 내 행 여부에 따라 배경·테두리·닉네임 색과 내 행 표시를 전환
	void ApplyLocalPlayerStyle(bool bIsLocalPlayer);

	// WBP에서 지정한 닉네임 기본 색 (다른 플레이어 행에 사용)
	FSlateColor DefaultNicknameColor;

	/* Widgets */
private:
	// 행 배경 (WBP_NAPanel, 내 행이면 강조색으로 변경)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAPanel> NAPanel_Row;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;

	// 내 행에만 보이는 표시 (글자는 WBP에서 지정, 예: "(나)")
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_LocalTag;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_SubduedCount;

	/* Settings - Text */
protected:
	// 적발 수 문구 ({0}: 적발한 학생 수)
	UPROPERTY(EditAnywhere, Category = "Result|Text")
	FText SubduedFormat = NSLOCTEXT("NAResult", "RowSubdued", "적발 {0}명");

	/* Settings - Local Player */
protected:
	// 내 행 배경색
	UPROPERTY(EditAnywhere, Category = "Result|LocalPlayer")
	FLinearColor LocalRowFillColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD8, 0x4D));

	// 내 행 테두리 색
	UPROPERTY(EditAnywhere, Category = "Result|LocalPlayer")
	FLinearColor LocalRowOutlineColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	// 내 행 닉네임 색
	UPROPERTY(EditAnywhere, Category = "Result|LocalPlayer")
	FLinearColor LocalNicknameColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	/* Settings - Other Players */
protected:
	// 다른 교수 행 배경색
	UPROPERTY(EditAnywhere, Category = "Result|OtherPlayer")
	FLinearColor DefaultRowFillColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xFD, 0xF5));

	// 다른 교수 행 테두리 색
	UPROPERTY(EditAnywhere, Category = "Result|OtherPlayer")
	FLinearColor DefaultRowOutlineColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));
};
