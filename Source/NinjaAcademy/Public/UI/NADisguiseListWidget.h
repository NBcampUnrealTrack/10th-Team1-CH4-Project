// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NADisguiseListWidget.generated.h"

class UDisguiseDataAsset;
class UNADisguiseListRowWidget;
class UNAProgressBar;
class UTextBlock;
class UVerticalBox;

USTRUCT(BlueprintType)
struct FDisguiseListEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	FText DisplayName;

	// 이 변신으로 얻을 수 있는 최대 점수
	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	int32 MaxScore = 0;

	// 이 변신으로 지금까지 얻은 점수 (0: 미획득, MaxScore 미만: 일부 획득)
	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	int32 EarnedScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	bool bIsAnimal = false;

	// 최대 점수를 모두 얻었는지
	UPROPERTY(BlueprintReadOnly, Category = "Disguise List")
	bool bCompleted = false;
};

UCLASS()
class NINJAACADEMY_API UNADisguiseListWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void GetDisguiseList(int32& OutStudentScore, TArray<FDisguiseListEntry>& OutEntries) const;

	UFUNCTION(BlueprintCallable, Category = "Disguise List")
	void RefreshDisguiseList();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	// 내 점수 / 합격 점수, 진행 바, 남은 점수 문구 갱신
	void RefreshScore(int32 StudentScore);

	// WBP에서 지정한 합격 전 색 (합격 후 색에서 되돌릴 때 사용)
	FSlateColor DefaultStudentScoreColor;
	FSlateColor DefaultPassRemainingColor;

	// 목록 한 줄에 쓸 위젯 (WBP의 Class Defaults에서 WBP_DisguiseListRow 등을 지정)
	UPROPERTY(EditDefaultsOnly, Category = "Disguise List")
	TSubclassOf<UNADisguiseListRowWidget> RowWidgetClass;

	// Entries appear in the same order as this list.
	UPROPERTY(EditDefaultsOnly, Category = "Disguise List")
	TArray<TObjectPtr<UDisguiseDataAsset>> DisguiseEntries;

	/* Widgets */
private:
	// 내 점수
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Txt_StudentScore;

	// 합격 점수 (PassScoreFormat으로 표시, 예: "/50")
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PassScore;

	// 합격까지 남은 점수, 합격 후에는 합격 문구
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PassRemaining;

	// 합격 점수 대비 내 점수 진행 바 (WBP_NAProgressBar)
	// 합격하면 꽉 차서 NAProgressBar의 완료 색으로 바뀐다. 합격 전/후 색은 WBP에서 Fill/Complete Fill Color로 지정
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAProgressBar> NAPB_PassScore;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_ObjectRows;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_AnimalRows;

	/* Settings - Text */
protected:
	// 합격 점수 문구 ({0}: 합격 점수)
	UPROPERTY(EditAnywhere, Category = "Disguise List|Text")
	FText PassScoreFormat = NSLOCTEXT("NADisguiseList", "PassScore", "/{0}");

	// 합격 전 남은 점수 문구 ({0}: 남은 점수)
	UPROPERTY(EditAnywhere, Category = "Disguise List|Text")
	FText PassRemainingFormat = NSLOCTEXT("NADisguiseList", "PassRemaining", "합격까지 {0}점");

	// 합격 후 문구
	UPROPERTY(EditAnywhere, Category = "Disguise List|Text")
	FText PassedText = NSLOCTEXT("NADisguiseList", "Passed", "합격!");

	/* Settings - Passed (합격 전 색은 WBP에서 지정한 색을 그대로 사용) */
protected:
	// 합격 후 내 점수 색
	UPROPERTY(EditAnywhere, Category = "Disguise List|Passed")
	FLinearColor PassedScoreColor = FLinearColor::FromSRGBColor(FColor(0x2E, 0x8B, 0x3A));

	// 합격 후 문구 색
	UPROPERTY(EditAnywhere, Category = "Disguise List|Passed")
	FLinearColor PassedRemainingColor = FLinearColor::FromSRGBColor(FColor(0x2E, 0x8B, 0x3A));
};
