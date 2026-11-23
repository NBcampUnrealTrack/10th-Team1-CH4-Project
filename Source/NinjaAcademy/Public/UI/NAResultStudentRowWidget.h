// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "UI/NAResultWidget.h"

#include "NAResultStudentRowWidget.generated.h"

class UNAPanel;
class UTextBlock;

// 결과 화면 합격자 발표판의 학생 한 줄
UCLASS()
class NINJAACADEMY_API UNAResultStudentRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Rank: 1부터 시작하는 순위, 0이면 순위 없음(적발)
	void SetRowData(int32 Rank, const FNAStudentResult& Result);

protected:
	virtual void NativeOnInitialized() override;

private:
	// 내 행 여부에 따라 배경·테두리·닉네임 색과 내 행 표시를 전환
	void ApplyLocalPlayerStyle(bool bIsLocalPlayer);

	// 결과에 따라 판정 도장 글자 & 색 전환
	void ApplyOutcome(ENAStudentOutcome Outcome);

	// 성적 글자 글자 & 색 적용
	void ApplyLetterGrade(ENAStudentGrade Grade);

	// WBP에서 지정한 닉네임 기본 색 (다른 플레이어 행에 사용)
	FSlateColor DefaultNicknameColor;

	/* Widgets */
private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UNAPanel> NAPanel_Row;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Rank;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Name;

	// 내 행에만 보이는 표시 (ex. (나))
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_LocalTag;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Score;

	// 판정 도장 테두리 (WBP_NAPanel, 테두리 색이 판정 색으로 바뀜)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_Grade;

	// 판정 도장 글자 (합격 / 불합격 / 적발)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Grade;

	// 성적 표시 글자 (A+ ~ F)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_LetterGrade;

	/* Settings - Text */
protected:
	// 순위 문구 ({0}: 순위)
	UPROPERTY(EditAnywhere, Category = "Result|Text")
	FText RankFormat = NSLOCTEXT("NAResult", "RowRank", "{0}등");

	// 적발된 학생의 순위 자리 문구
	UPROPERTY(EditAnywhere, Category = "Result|Text")
	FText CaughtRankText = NSLOCTEXT("NAResult", "RowCaughtRank", "—");

	// 점수 문구 ({0}: 점수)
	UPROPERTY(EditAnywhere, Category = "Result|Text")
	FText ScoreFormat = NSLOCTEXT("NAResult", "RowScore", "{0}점");

	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FText PassedText = NSLOCTEXT("NAResult", "RowPassed", "합격");

	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FText LowScoreText = NSLOCTEXT("NAResult", "RowLowScore", "불합격");

	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FText CaughtText = NSLOCTEXT("NAResult", "RowCaught", "적발");

	/* Settings - Grade Color */
protected:
	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FLinearColor PassedColor = FLinearColor::FromSRGBColor(FColor(0x2E, 0x8B, 0x3A));

	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FLinearColor LowScoreColor = FLinearColor::FromSRGBColor(FColor(0x6B, 0x6B, 0x6B));

	UPROPERTY(EditAnywhere, Category = "Result|Grade")
	FLinearColor CaughtColor = FLinearColor::FromSRGBColor(FColor(0xC2, 0x41, 0x2D));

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
	// 다른 플레이어 행 배경색 (기본: 투명)
	UPROPERTY(EditAnywhere, Category = "Result|OtherPlayer")
	FLinearColor DefaultRowFillColor = FLinearColor::Transparent;

	// 다른 플레이어 행 테두리 색 (기본: 투명)
	UPROPERTY(EditAnywhere, Category = "Result|OtherPlayer")
	FLinearColor DefaultRowOutlineColor = FLinearColor::Transparent;

	// 적발된 학생 행 투명도
	UPROPERTY(EditAnywhere, Category = "Result|OtherPlayer", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float CaughtOpacity = 0.7f;

	/* Settings - Letter Grade */
protected:
	// 성적별 글자 색
	UPROPERTY(EditAnywhere, Category = "Result|LetterGrade")
	TMap<ENAStudentGrade, FNAGradeStyle> LetterGradeStyles = NAResultGrade::DefaultGradeStyles;
};
