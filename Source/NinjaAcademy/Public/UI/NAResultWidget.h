// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"

#include "NAResultWidget.generated.h"

class UButton;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;

// 학생 한 명의 시험 결과 (서버 ANAGameMode::HandleGameFinished와 같은 기준)
UENUM(BlueprintType)
enum class ENAStudentOutcome : uint8
{
	LowScore UMETA(DisplayName = "불합격 - 점수 부족"),
	Caught UMETA(DisplayName = "불합격 - 적발"),
	Passed UMETA(DisplayName = "합격"),
};

USTRUCT(BlueprintType)
struct FNAStudentResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Nickname;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Score = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENAStudentOutcome Outcome = ENAStudentOutcome::LowScore;

	// 이 화면을 보는 플레이어 본인인지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsLocalPlayer = false;
};

USTRUCT(BlueprintType)
struct FNAProfessorResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Nickname;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SubduedCount = 0;

	// 이 화면을 보는 플레이어 본인인지
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsLocalPlayer = false;
};

UCLASS()
class NINJAACADEMY_API UNAResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Result")
	void SetResults(bool bProfessorWon, const TArray<FNAStudentResult>& Students,
					const TArray<FNAProfessorResult>& Professors);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TXT_Winner;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UUniformGridPanel> UGP_StudentCards;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_ProfessorCards;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSoftClassPtr<UUserWidget> StudentCardClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_StudentResultCard.WBP_StudentResultCard_C"))};

	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSoftClassPtr<UUserWidget> ProfessorCardClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_ProfessorResultCard.WBP_ProfessorResultCard_C"))};
};
