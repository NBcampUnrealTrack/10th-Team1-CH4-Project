// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "NAEditableData.generated.h"

USTRUCT(BlueprintType)
struct FNAEditableData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	int32 MaxPlayerCount = 5; // 최대 인원 수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	int32 TargetProfessorCount = 2; // 목표 교수 수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	float ProfessorAttackCooldown = 3.0f; // 교수의 공격 딜레이

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	float ProfessorSkillCooldown = 30.f; // 교수의 스킬 딜레이

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	float StudentDisguiseCooldown = 15.f; // 학생의 변신 딜레이

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable", meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float MiniGameDuration = 5.f; // 학생의 미니게임 시간

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable", meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 MaxCommandLength = 40; // 서버가 허용하는 커맨드 개수의 상한

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float WrongInputLockDuration = 0.4f; // 커맨드를 틀렸을 때 이후 입력을 무시하는 시간(초)

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	int32 MinPassScore = 50; // 합격 최소 점수

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	float PreparationDuration = 30.f; // 게임 준비 시간

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Editable")
	float PlayDuration = 300.f; // 게임 플레이 시간
};
