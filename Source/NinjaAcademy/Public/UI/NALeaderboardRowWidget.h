// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NALeaderboardRowWidget.generated.h"

class UNAPanel;
class UTextBlock;

UCLASS()
class NINJAACADEMY_API UNALeaderboardRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetRowData(int32 Rank, const FString& Nickname, int32 Score, bool bIsLocalPlayer, bool bIsAlive);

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
	TObjectPtr<UTextBlock> Txt_Rank;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_UserName;

	// 내 행에만 보이는 표시 (글자는 WBP에서 지정, 예: "(나)")
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_LocalTag;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_Score;

	/* Settings - Text */
protected:
	// 순위 문구 ({0}: 순위)
	UPROPERTY(EditAnywhere, Category = "Leaderboard|Text")
	FText RankFormat = NSLOCTEXT("NALeaderboard", "Rank", "{0}등");

	// 적발된 학생의 순위 자리 문구
	UPROPERTY(EditAnywhere, Category = "Leaderboard|Text")
	FText EliminatedRankText = NSLOCTEXT("NALeaderboard", "Unranked", "—");

	// 점수 문구 ({0}: 점수)
	UPROPERTY(EditAnywhere, Category = "Leaderboard|Text")
	FText ScoreFormat = NSLOCTEXT("NALeaderboard", "Score", "{0}점");

	/* Settings - Local Player */
protected:
	// 내 행 배경색
	UPROPERTY(EditAnywhere, Category = "Leaderboard|LocalPlayer")
	FLinearColor LocalRowFillColor = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD8, 0x4D));

	// 내 행 테두리 색
	UPROPERTY(EditAnywhere, Category = "Leaderboard|LocalPlayer")
	FLinearColor LocalRowOutlineColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	// 내 행 닉네임 색
	UPROPERTY(EditAnywhere, Category = "Leaderboard|LocalPlayer")
	FLinearColor LocalNicknameColor = FLinearColor::FromSRGBColor(FColor(0x1F, 0x23, 0x40));

	/* Settings - Other Players */
protected:
	// 다른 플레이어 행 배경색 (기본: 투명)
	UPROPERTY(EditAnywhere, Category = "Leaderboard|OtherPlayer")
	FLinearColor DefaultRowFillColor = FLinearColor::Transparent;

	// 다른 플레이어 행 테두리 색 (기본: 투명)
	UPROPERTY(EditAnywhere, Category = "Leaderboard|OtherPlayer")
	FLinearColor DefaultRowOutlineColor = FLinearColor::Transparent;

	// 적발된 학생 행 투명도
	UPROPERTY(EditAnywhere, Category = "Leaderboard|OtherPlayer", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float EliminatedOpacity = 0.7f;
};
