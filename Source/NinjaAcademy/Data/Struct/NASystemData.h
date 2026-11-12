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

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	float NicknameOffset = 10.f;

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
