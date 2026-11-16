// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "NASystemData.generated.h"

USTRUCT(BlueprintType)
struct FNASystemData
{
	GENERATED_USTRUCT_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	float WalkSpeed = 450.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	float RunSpeed = 900.f;

	// 학생이 위치 고정 중 A/D로 제자리에서 회전하는 속도 (초당 도)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "0.0"))
	float PositionLockTurnRate = 120.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 NicknameMaxWeight = 16; // 닉네임 최대 길이. 한글 2, 영문/숫자 1로 계산한 가중치 합

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	float NicknameOffset = 10.f;

	// 이 거리(cm)보다 카메라에서 멀면 닉네임을 그리지 않는다. 0 이하면 거리 제한 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "0.0"))
	float NicknameMaxVisibleDistance = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AttackRange = 1000.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "System")
	TObjectPtr<UParticleSystem> HitParticleSystem;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float LobbyCountdownDuration = 5.f; // 로비 대기 시간

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinMaxPlayerCount = 2; // 최소 최대 인원 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MaxMaxPlayerCount = 12; // 최대 최대 인원 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinTargetProfessorCount = 1; // 최소 목표 교수 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinMinPassScore = 0; // 최소 합격 점수
};
