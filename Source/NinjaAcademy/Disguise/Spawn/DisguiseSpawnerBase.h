// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DisguiseSpawnerBase.generated.h"

class UBillboardComponent;
class UBoxComponent;

// 이 스포너(구역)에서 무엇을 몇 개 스폰할지
USTRUCT()
struct FDisguiseSpawnEntry
{
	GENERATED_BODY()

	// 스폰할 변신 대상 BP (동물 스포너는 동물, 오브젝트 스포너는 변신 오브젝트만 스폰됨)
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (MustImplement = "/Script/NinjaAcademy.DisguisableInterface"))
	TSoftClassPtr<AActor> ActorClass;

	// 이 구역에 스폰할 개수 (Min~Max 사이 랜덤, 같으면 정확히 그 개수)
	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MinCount = 1;

	UPROPERTY(EditAnywhere, Category = "Spawn", meta = (ClampMin = "0"))
	int32 MaxCount = 1;
};

UCLASS()
class NINJAACADEMY_API ADisguiseSpawnerBase : public AActor
{
	GENERATED_BODY()

public:
	ADisguiseSpawnerBase();

protected:
	virtual void BeginPlay() override;

public:
	void StartSpawn();

public:
	void SpawnDisguiseActor();

protected:
	// 이 스포너가 스폰할 수 있는 클래스의 부모 (동물: ANAAnimalBase, 오브젝트: ANADisguiseObject)
	virtual UClass* GetSpawnBaseClass() const;

	bool IsValidSpawnClass(const UClass* SpawnClass) const;

	// 스폰할 클래스의 크기 박스 (액터 피벗 기준, 회전 0)
	virtual FBox GetLocalBounds(UClass* SpawnClass) const;

	// LineTrace로 찾은 바닥 위치에 스폰해도 되는지 (동물: 네비게이션 위인지)
	virtual bool IsValidGroundLocation(const FVector& GroundLocation) const;

	// 맵에 원래 있던 물체(벽, 가구 등)와 겹치는지 검사
	bool IsOverlappingWorld(const FBox& LocalBounds, const FTransform& Candidate) const;

private:
	// 랜덤 XY + LineTrace로 바닥 위치를 찾고, 이미 스폰된 액터와 겹치지 않는 Transform 반환
	bool FindSpawnTransform(const FBox& LocalBounds, FTransform& OutTransform);

	// 이번 판에 스폰된 액터들과 겹치는지 검사
	bool IsOverlappingSpawned(const FBox& WorldBox) const;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Spawn")
	TObjectPtr<UBillboardComponent> BillboardComp;

	UPROPERTY(VisibleAnywhere, Category = "Handle")
	TObjectPtr<UBoxComponent> SpawnArea;

	// 이 구역에 스폰할 대상과 개수
	UPROPERTY(EditAnywhere, Category = "Handle")
	TArray<FDisguiseSpawnEntry> SpawnEntries;

	// 액터 하나당 위치 찾기 시도 횟수 (전부 겹치면 그 액터는 스폰 안 함)
	UPROPERTY(EditAnywhere, Category = "Handle", meta = (ClampMin = "1"))
	int32 MaxTryCount = 20;

	// 스폰된 액터끼리 최소 간격
	UPROPERTY(EditAnywhere, Category = "Handle", meta = (ClampMin = "0"))
	float SpawnGap = 20.f;

	// 벽 겹침 검사 시 무시할 바닥 높이 (바닥 요철/경사에 박스 아랫면이 살짝 닿는 건 허용)
	UPROPERTY(EditAnywhere, Category = "Handle", meta = (ClampMin = "0"))
	float FloorTolerance = 5.f;

private:
	// 이번 판에 스폰된 액터들의 월드 박스
	TArray<FBox> SpawnedBoxes;
};
