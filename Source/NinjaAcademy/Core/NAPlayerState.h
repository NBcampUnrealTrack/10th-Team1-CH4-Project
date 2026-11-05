// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/PlayerRole.h"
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

	/* Player Role */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_PlayerRole)
	EPlayerRole PlayerRole = EPlayerRole::None;

	UFUNCTION()
	void OnRep_PlayerRole();

public:
	FORCEINLINE EPlayerRole GetPlayerRole() const { return PlayerRole; }

	void SetPlayerRole(EPlayerRole NewPlayerRole);

	/* Lobby - Ready State */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_IsReady)
	bool bIsReady = false;

	UFUNCTION()
	void OnRep_IsReady();

public:
	FORCEINLINE bool IsReady() const { return bIsReady; }

	void SetReady(bool bNewReadyState);

	/* Game - Is Dead */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead = false;

	UFUNCTION()
	void OnRep_IsDead();

public:
	FORCEINLINE bool IsDead() const { return bIsDead; }

	void SetDead(bool bNewDeadState);

	/* Game - Total Score */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_TotalScore)
	int32 TotalScore = 0;

	UFUNCTION()
	void OnRep_TotalScore();

public:
	FORCEINLINE int32 GetTotalScore() const { return TotalScore; }

	void SetTotalScore(int32 NewTotalScore);
};
