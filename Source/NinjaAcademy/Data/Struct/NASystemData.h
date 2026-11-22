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

	// 밟고 있는 플레이어가 움직이면 떨어질지 여부
	UPROPERTY(EditAnywhere, Category = "Knock Off")
	bool bKnockOffFromMovingPlayer = true;

	// 밑 플레이어가 이 속도(cm/s)보다 빠르게 움직이면 "움직인다"고 본다. (정지 직전의 미세한 속도로 떨어지지 않게)
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "0", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffBaseSpeed = 10.f;

	// 튕겨 낼 때 밑 플레이어가 움직이는 반대 방향으로 미는 속도(cm/s). 밑 플레이어 위를 벗어날 만큼 커야 다시 올라서지 않는다.
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "0", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffPushSpeed = 350.f;

	// 튕겨 낼 때 위로 띄우는 속도(cm/s). 0이면 바로 다시 밑 플레이어 위에 착지하므로 0보다 커야 한다.
	UPROPERTY(EditAnywhere, Category = "Knock Off", meta = (ClampMin = "1", EditCondition = "bKnockOffFromMovingPlayer"))
	float KnockOffHopSpeed = 250.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 NicknameMaxWeight = 16; // 닉네임 최대 길이. 한글 2, 영문/숫자 1로 계산한 가중치 합

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	float NicknameOffset = 10.f;

	// 이 거리(cm)보다 카메라에서 멀면 닉네임을 그리지 않는다. 0 이하면 거리 제한 없음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "0.0"))
	float NicknameMaxVisibleDistance = 2000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AttackRange = 1000.f;

	// 교수 공격 판정 반지름(cm). 수리검 궤적에서 이 거리 안에 있는 대상(학생, 허수아비)도 맞는다. 0이면 라인 트레이스와 같다.
	// 벽과 바닥은 이 값과 관계없이 line trace에 닿을 때만 수리검을 막는다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "0.0"))
	float AttackHitRadius = 15.f;

	// 피격, 변신 때 공용으로 재생하는 연기 이펙트
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "System")
	TObjectPtr<UParticleSystem> SmokeParticleSystem;

	// 교수가 백안을 썼을 때 다른 플레이어에게 띄우는 알림이 화면에 남아 있는 시간(초)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "0.1"))
	float ByakuganNoticeDuration = 3.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float LobbyCountdownDuration = 5.f; // 로비 대기 시간

	// 맵 로드가 끝난 뒤에도 로딩 화면을 최소한 유지하는 시간(초). 복제 액터(플레이어, 동물, 변신 오브젝트)가 도착하는 동안 가린다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System|Loading Screen", meta = (ClampMin = "0.0"))
	float LoadingScreenMinHoldTime = 1.f;

	// 맵 로드가 끝난 뒤 로딩 화면을 유지하는 최대 시간(초). 준비 조건이 채워지지 않아도 이 시간이 지나면 로딩 화면을 끈다.
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System|Loading Screen", meta = (ClampMin = "0.0"))
	float LoadingScreenMaxHoldTime = 10.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinMaxPlayerCount = 2; // 최소 최대 인원 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MaxMaxPlayerCount = 12; // 최대 최대 인원 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinTargetProfessorCount = 1; // 최소 목표 교수 수

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System")
	int32 MinMinPassScore = 0; // 최소 합격 점수

	// 설정 메뉴에서 고를 수 있는 마우스 감도 배율 최솟값 (슬라이더 범위로도 쓰인다)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System|User Settings", meta = (ClampMin = "0.01"))
	float MinMouseSensitivity = 0.01f;

	// 설정 메뉴에서 고를 수 있는 마우스 감도 배율 최댓값 (슬라이더 범위로도 쓰인다)
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "System|User Settings", meta = (ClampMin = "0.01"))
	float MaxMouseSensitivity = 5.f;
};
