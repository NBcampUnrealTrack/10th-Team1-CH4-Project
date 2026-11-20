// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "NAResultGrade.generated.h"

struct FNAStudentResult;

// 학생 성적
UENUM(BlueprintType)
enum class ENAStudentGrade : uint8
{
	APlus UMETA(DisplayName = "A+"),
	A UMETA(DisplayName = "A"),

	BPlus UMETA(DisplayName = "B+"),
	B UMETA(DisplayName = "B"),

	CPlus UMETA(DisplayName = "C+"),
	C UMETA(DisplayName = "C"),

	DPlus UMETA(DisplayName = "D+"),
	D UMETA(DisplayName = "D"),

	F UMETA(DisplayName = "F"),
};

// 성적을 화면에 표시하는 방법
USTRUCT(BlueprintType)
struct FNAGradeStyle
{
	GENERATED_BODY()

	// 표시할 텍스트
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FText Text;

	// 텍스트 색상
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	FLinearColor Color = FLinearColor::White;
};

namespace NAResultGrade
{
// 판정 및 점수가 정해진 학생들에게 성적을 할당함.
NINJAACADEMY_API void AssignStudentGrades(TArray<FNAStudentResult>& Students);

// 성적 별 기본 표시 스타일
extern NINJAACADEMY_API const TMap<ENAStudentGrade, FNAGradeStyle> DefaultGradeStyles;
} // namespace NAResultGrade
