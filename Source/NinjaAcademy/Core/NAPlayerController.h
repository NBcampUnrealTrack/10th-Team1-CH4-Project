// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/PlayerController.h"

#include "NAPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
struct FInputActionValue;
class AStudentCharacter;
class ANAPlayerCharacter;

UCLASS()
class NINJAACADEMY_API ANAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANAPlayerController();
	virtual void PawnPendingDestroy(APawn* InPawn) override;
	virtual void OnRep_Pawn() override;

protected:
	virtual void BeginPlay() override;
	virtual void ReceivedPlayer() override;
	virtual void OnRep_PlayerState() override;
	virtual void OnPossess(APawn* InPawn) override;

public:
	void SetInputMappingContext();
	void AddAnimalMappingContext();
	void RemoveAnimalMappingContext();

	UFUNCTION(Client, Reliable)
	void ClientSetSpectateTarget(APlayerState* Target, bool bCanSwitchTarget);

	UFUNCTION(Server, Reliable)
	void ServerSwitchSpectateTarget(const int32 Dir); // 다음(+1)/이전(-1) 대상으로 전환

	UFUNCTION(Client, Reliable)
	void ClientSetEnabledSwitchViewTargetButton(const bool bCanSwitchTarget);

	void SwitchSpectateTarget(const int32 Dir);
	void ChangeStateToSpectator();
	void SetSpectateTarget(APlayerState* Target);
	void ApplySpectateViewTarget();
	void JudgeCanSwitchViewTarget();
	FORCEINLINE APlayerState* GetSpectateTarget() const { return SpectateTarget; }

	FORCEINLINE ANAPlayerCharacter* GetPossessingCharacter() const { return NAPlayerCharacter; }

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> MoveMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> LookMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input")
	TObjectPtr<UInputMappingContext> AdditionalMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentInteractionMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Student")
	TObjectPtr<UInputMappingContext> StudentMiniGameMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Professor")
	TObjectPtr<UInputMappingContext> ProfessorMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Animal")
	TObjectPtr<UInputMappingContext> AnimalMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NAPlayerController|Input|Spectator")
	TObjectPtr<UInputMappingContext> SpectatorMappingContext;

private:
	void InitializeNickname();

	UPROPERTY()
	TObjectPtr<ANAPlayerCharacter> NAPlayerCharacter;

	UPROPERTY(Transient)
	TObjectPtr<APlayerState> SpectateTarget; // 서버용. 현재 관전 대상

	UPROPERTY(Transient)
	TObjectPtr<APlayerState> ClientSpectateTarget; // 클라 로컬용. 관전 대상을 캐싱.
};
