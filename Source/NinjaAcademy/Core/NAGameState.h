// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/Enum/GamePhase.h"
#include "GameFramework/GameStateBase.h"

#include "NAGameState.generated.h"

UCLASS()
class NINJAACADEMY_API ANAGameState : public AGameStateBase
{
	GENERATED_BODY()

protected:
	// GameEventManager
	TObjectPtr<class UGameEventManager> GameEventManager;

public:
	ANAGameState();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const;

	/* Game Phase */
protected:
	UPROPERTY(ReplicatedUsing = OnRep_GamePhase)
	EGamePhase GamePhase = EGamePhase::None;

	UFUNCTION()
	void OnRep_GamePhase();

public:
	FORCEINLINE EGamePhase GetGamePhase() const { return GamePhase; }

	void SetGamePhase(EGamePhase NewGamePhase);
};
