// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/Actor.h"

#include "ReadyZone.generated.h"

class UBoxComponent;
class UGameEventManager;
enum class EGamePhase : uint8;

UCLASS()
class NINJAACADEMY_API AReadyZone : public AActor
{
	GENERATED_BODY()

protected:
	UPROPERTY(EditInstanceOnly, Category = Component)
	TObjectPtr<UBoxComponent> CollisionBox;

protected:
	// GameEventManager
	TObjectPtr<UGameEventManager> GameEventManager;

protected:
	// 플레이어 ID를 통해 현재 전체 ReadyZone에 겹친 횟수 관리
	static TMap<int32, int32> OverlappingCountMap;

public:
	AReadyZone();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/* Overlap Event Handlers */
protected:
	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void HandleEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	/* GameEventManager Event Handlers */
protected:
	UFUNCTION()
	void HandleGamePhaseUpdated(EGamePhase NewGamePhase);
};
