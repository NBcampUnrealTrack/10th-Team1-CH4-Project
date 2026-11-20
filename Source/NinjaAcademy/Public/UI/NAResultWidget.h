// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "UI/NAResultGrade.h"

#include "NAResultWidget.generated.h"

class UImage;
class UNAPanel;
class UNAResultProfessorRowWidget;
class UNAResultStudentRowWidget;
class UTextBlock;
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

	// 성적
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ENAStudentGrade Grade = ENAStudentGrade::D;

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
	// Students는 표시 순서대로 넘긴다 (생존 학생 점수순 → 적발된 학생)
	UFUNCTION(BlueprintCallable, Category = "Result")
	void SetResults(bool bProfessorWon, const TArray<FNAStudentResult>& Students,
					const TArray<FNAProfessorResult>& Professors);

protected:
	// 로비 복귀 시각 이벤트 구독 및 현재 값으로 초기 표시
	virtual void NativeConstruct() override;

	// 이벤트 구독 해제 및 타이머 정리
	virtual void NativeDestruct() override;

private:
	// 왼쪽 위 '나의 결과' 카드 (관전자처럼 결과에 없으면 숨김)
	void RefreshMyResult(bool bProfessorWon, int32 MinPassScore, int32 PassedCount,
						 const TArray<FNAStudentResult>& Students, const TArray<FNAProfessorResult>& Professors);

	// 나의 결과 카드의 성적 상자 (학생이 아니면 숨김)
	void RefreshMyGrade(const FNAStudentResult* MyStudent);

	// 오른쪽 위 팀 결과
	void RefreshTeamResult(bool bProfessorWon, int32 PassedCount);

	// 합격자 발표판
	void RefreshStudentRows(int32 MinPassScore, const TArray<FNAStudentResult>& Students);

	// 교수진 목록
	void RefreshProfessorRows(const TArray<FNAProfessorResult>& Professors);

	// 로비 복귀 서버 시각 변경 핸들러
	void HandleReturnToLobbyServerTimeUpdated(double NewReturnToLobbyServerTime);

	// 로비 복귀까지 남은 초 갱신
	void UpdateReturnToLobbyCountdown();

	// 로비로 복귀하는 서버 시각
	double ReturnToLobbyServerTime = 0.0;

	// 마지막으로 표시한 남은 시간 (초)
	int32 DisplayedReturnToLobbySeconds = INDEX_NONE;

	FTimerHandle ReturnToLobbyCountdownHandle;

	// 남은 시간 갱신 간격 (초)
	float ReturnToLobbyUpdateInterval = 0.1f;

	/* Widgets - My Result */
private:
	// 나의 결과 카드 (WBP_NAPanel, 이기면 승리 색 / 지면 패배 색)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_MyResult;

	// "학생 · 나의 결과" / "교수 · 나의 결과"
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MyRole;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MyName;

	// 큰 숫자 (학생: 내 점수, 교수: 내 적발 수)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MyMainValue;

	// 큰 숫자 옆 보조 숫자 (학생: 합격 점수, 교수: 교수 팀 적발 수)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MySubValue;

	// 결과 이유 한 줄
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MyReason;

	// 도장 테두리 (WBP_NAPanel, 테두리 색이 결과에 따라 바뀜)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_Stamp;

	// 도장 글자 (합격 / 불합격 / 적발 / 승리 / 패배)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_Stamp;

	// 성적 상자 (WBP_NAPanel, 학생만 보이고 교수는 숨김)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_MyGrade;

	// 성적 글자 (A+ ~ F)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_MyGrade;

	/* Widgets - Team Result */
private:
	// 팀 결과 배지 (WBP_NAPanel)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UNAPanel> NAPanel_TeamResult;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_TeamResult;

	// 팀 결과 그림
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Img_ResultScene;

	/* Widgets - Board */
private:
	// "합격선 50점"
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_PassLine;

	// 합격자 발표판 행이 들어갈 곳
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_StudentRows;

	// 교수진 행이 들어갈 곳
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> VB_ProfessorRows;

	/* Widgets - Return To Lobby */
private:
	// 로비 복귀까지 남은 시간 (복귀 시각이 정해지지 않으면 숨김)
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Txt_ReturnToLobby;

	/* Settings - Row Classes */
protected:
	// 합격자 발표판 한 줄 (WBP의 Class Defaults에서 지정)
	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSubclassOf<UNAResultStudentRowWidget> StudentRowClass;

	// 교수진 한 줄 (WBP의 Class Defaults에서 지정)
	UPROPERTY(EditDefaultsOnly, Category = "Result")
	TSubclassOf<UNAResultProfessorRowWidget> ProfessorRowClass;

	/* Settings - My Result Text */
protected:
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText StudentRoleText = NSLOCTEXT("NAResult", "StudentRole", "학생 · 나의 결과");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText ProfessorRoleText = NSLOCTEXT("NAResult", "ProfessorRole", "교수 · 나의 결과");

	// 학생 큰 숫자 ({0}: 내 점수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText StudentScoreFormat = NSLOCTEXT("NAResult", "StudentScore", "{0}점");

	// 학생 보조 숫자 ({0}: 합격 점수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText PassScoreFormat = NSLOCTEXT("NAResult", "PassScore", "합격 {0}점");

	// 교수 큰 숫자 ({0}: 내 적발 수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText ProfessorSubduedFormat = NSLOCTEXT("NAResult", "ProfessorSubdued", "적발 {0}명");

	// 교수 보조 숫자 ({0}: 교수 팀 적발 수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText TeamSubduedFormat = NSLOCTEXT("NAResult", "TeamSubdued", "교수 팀 {0}명");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText PassedReason = NSLOCTEXT("NAResult", "PassedReason", "합격 점수를 넘기고 끝까지 숨었어요");

	// 점수 부족 이유 ({0}: 모자란 점수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText LowScoreReasonFormat = NSLOCTEXT("NAResult", "LowScoreReason", "끝까지 숨었지만 합격까지 {0}점이 모자랐어요");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText CaughtReason = NSLOCTEXT("NAResult", "CaughtReason", "시험 도중 교수에게 적발됐어요");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText ProfessorWonReason = NSLOCTEXT("NAResult", "ProfessorWonReason", "합격자 없이 시험을 마쳤어요");

	// 교수 패배 이유 ({0}: 합격한 학생 수)
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Text")
	FText ProfessorLostReasonFormat = NSLOCTEXT("NAResult", "ProfessorLostReason", "학생 {0}명이 합격해서 교수 팀이 졌어요");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Stamp")
	FText PassedStampText = NSLOCTEXT("NAResult", "PassedStamp", "합격");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Stamp")
	FText LowScoreStampText = NSLOCTEXT("NAResult", "LowScoreStamp", "불합격");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Stamp")
	FText CaughtStampText = NSLOCTEXT("NAResult", "CaughtStamp", "적발");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Stamp")
	FText ProfessorWonStampText = NSLOCTEXT("NAResult", "ProfessorWonStamp", "승리");

	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Stamp")
	FText ProfessorLostStampText = NSLOCTEXT("NAResult", "ProfessorLostStamp", "패배");

	/* Settings - My Result Color */
protected:
	// 이겼을 때 카드 바탕색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor WinCardColor = FLinearColor::FromSRGBColor(FColor(0x9F, 0xE8, 0xD0));

	// 졌을 때 카드 바탕색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor LoseCardColor = FLinearColor::FromSRGBColor(FColor(0xC9, 0xCC, 0xD6));

	// 합격 / 교수 승리 도장 색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor WinStampColor = FLinearColor::FromSRGBColor(FColor(0x2E, 0x8B, 0x3A));

	// 점수 부족 도장 색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor LowScoreStampColor = FLinearColor::FromSRGBColor(FColor(0x6B, 0x6B, 0x6B));

	// 적발 도장 색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor CaughtStampColor = FLinearColor::FromSRGBColor(FColor(0xC2, 0x41, 0x2D));

	// 교수 패배 도장 색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Color")
	FLinearColor ProfessorLostStampColor = FLinearColor::FromSRGBColor(FColor(0x6B, 0x6B, 0x6B));

	/* Settings - My Result Grade */
protected:
	// 성적별 글자·색
	UPROPERTY(EditAnywhere, Category = "Result|MyResult|Grade")
	TMap<ENAStudentGrade, FNAGradeStyle> LetterGradeStyles = NAResultGrade::DefaultGradeStyles;

	/* Settings - Team Result */
protected:
	// 학생 팀 승리 문구 ({0}: 합격한 학생 수)
	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FText StudentTeamWonFormat = NSLOCTEXT("NAResult", "StudentTeamWon", "학생 {0}명 합격 · 교수 팀 패배");

	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FText ProfessorTeamWonText = NSLOCTEXT("NAResult", "ProfessorTeamWon", "합격자 없음 · 교수 팀 승리");

	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FLinearColor StudentTeamWonColor = FLinearColor::FromSRGBColor(FColor(0x9F, 0xE8, 0xD0));

	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FLinearColor ProfessorTeamWonColor = FLinearColor::FromSRGBColor(FColor(0xF5, 0xC4, 0xB3));

	// 학생 팀이 이겼을 때 그림
	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FSlateBrush StudentTeamWonSceneBrush;

	// 교수 팀이 이겼을 때 그림
	UPROPERTY(EditAnywhere, Category = "Result|TeamResult")
	FSlateBrush ProfessorTeamWonSceneBrush;

	/* Settings - Board */
protected:
	// 합격선 문구 ({0}: 합격 점수)
	UPROPERTY(EditAnywhere, Category = "Result|Board")
	FText PassLineFormat = NSLOCTEXT("NAResult", "PassLine", "합격선 {0}점");

	/* Settings - Return To Lobby */
protected:
	// 로비 복귀 안내 문구 ({0}: 남은 초)
	UPROPERTY(EditAnywhere, Category = "Result|ReturnToLobby")
	FText ReturnToLobbyFormat = NSLOCTEXT("NAResult", "ReturnToLobby", "{0}초 후 로비로 돌아가요");
};
