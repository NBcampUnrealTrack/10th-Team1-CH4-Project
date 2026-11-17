// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "DisguisableInterface.generated.h"

class UDisguiseDataAsset;

UINTERFACE(MinimalAPI)
class UDisguisableInterface : public UInterface
{
	GENERATED_BODY()
};

class NINJAACADEMY_API IDisguisableInterface
{
	GENERATED_BODY()

public:
	// Player가 이걸로 변신할 수 있는지 (근처에 겹치지 않는 자리가 없으면 false = 너무 좁은 곳)
	// OutLocation: 변신 후 메시가 벽, 물체, 동물, 플레이어와 겹치지 않는 가장 가까운 액터 위치 (높이는 그대로)
	// OutRotation: 그 자리에서의 액터 회전 (지금 회전으로 안 들어가면 돌려서라도 들어가는 회전)
	UFUNCTION(BlueprintNativeEvent, Category = "Disguise")
	bool CanDisguise(AActor* Player, FVector& OutLocation, FRotator& OutRotation) const;

	UFUNCTION(BlueprintNativeEvent, Category = "Disguise")
	UDisguiseDataAsset* GetDisguiseDataAsset() const;

protected:
	// 동물/물체 공용: 메시를 감싸는 상자를 Player 발밑에 놓아 보고, 겹치면 주변으로 옮겨 가며 안 겹치는 첫 위치를 찾음
	// 지금 회전으로 주변 어디에도 안 들어가면 45도씩 돌려 가며 다시 찾음
	// MeshBox: 메시 기준 상자 (피벗 = 발바닥) / MeshRelativeRotation: 액터 기준 메시 회전 (동물 메시는 보통 Yaw -90)
	static bool FindFreeLocation(const AActor* Player, const FBox& MeshBox, const FQuat& MeshRelativeRotation, FVector& OutLocation, FRotator& OutRotation);
};
