// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "NAResultWidget.generated.h"

class UButton;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;

USTRUCT(BlueprintType)
struct FNAStudentResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Nickname;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Grade;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Score = 0;
};

USTRUCT(BlueprintType)
struct FNAProfessorResult
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FText Nickname;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SubduedCount = 0;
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

	UPROPERTY(BlueprintReadOnly, meta = (BindWidget))
	TObjectPtr<UButton> BTN_Confirm;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSoftClassPtr<UUserWidget> StudentCardClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_StudentResultCard.WBP_StudentResultCard_C"))};

	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSoftClassPtr<UUserWidget> ProfessorCardClass{FSoftObjectPath(
		TEXT("/Game/NinjaAcademy/UI/WBP_ProfessorResultCard.WBP_ProfessorResultCard_C"))};
};
