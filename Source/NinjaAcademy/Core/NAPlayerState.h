// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/PlayerState.h"

#include "NAPlayerState.generated.h"

UCLASS()
class NINJAACADEMY_API ANAPlayerState : public APlayerState
{
	GENERATED_BODY()

protected:
	// GameEventManager
	TObjectPtr<class UGameEventManager> GameEventManager;

public:
	ANAPlayerState();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	/* Lobby - Ready State */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_IsReady)
	bool bIsReady = false;

	UFUNCTION()
	void OnRep_IsReady();

public:
	FORCEINLINE bool IsReady() const { return bIsReady; }

	void SetReady(bool bNewReadyState);

	/* TODO: 추가 데이터 */
};
