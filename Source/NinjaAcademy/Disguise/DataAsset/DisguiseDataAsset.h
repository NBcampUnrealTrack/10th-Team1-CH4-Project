// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DataAsset.h"

#include "DisguiseDataAsset.generated.h"

class UStaticMesh;

UCLASS()
class NINJAACADEMY_API UDisguiseDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	FName DisguiseID;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float WalkSpeed = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float RunSpeed = 450.0f;

	// 변신 미니게임에서 입력해야 하는 커맨드 개수.
	UPROPERTY(EditDefaultsOnly, Category = "Disguise", meta = (ClampMin = "1", UIMin = "1", ClampMax = "40", UIMax = "40"))
	int32 MiniGameCommandCount = 5;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise|Failure Part")
	TObjectPtr<UStaticMesh> FailurePartMesh;

	// 학생 스켈레탈 메시의 본 또는 소켓 이름.
	UPROPERTY(EditDefaultsOnly, Category = "Disguise|Failure Part")
	FName FailurePartSocket = TEXT("Head");

	UPROPERTY(EditDefaultsOnly, Category = "Disguise|Failure Part")
	FTransform FailurePartRelativeTransform = FTransform::Identity;
};
