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
class UCameraOcclusionComponent;

UCLASS()
class NINJAACADEMY_API ANAPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ANAPlayerController();
	virtual void PawnPendingDestroy(APawn* InPawn) override;
	virtual void OnRep_Pawn() override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_PlayerState() override;
	virtual void GetPlayerViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;

protected:
	virtual void BeginPlay() override;

	virtual void OnPossess(APawn* InPawn) override;

public:
	void SetInputMappingContext();
	void AddAnimalMappingContext();
	void RemoveAnimalMappingContext();

	// 플레이어 이동이 무시되는 상황(UI Only 모드, 컷신 등)에 들어갈 때 호출해서 이전 입력을 정리
	void ResetGameplayInput();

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
	UPROPERTY()
	TObjectPtr<ANAPlayerCharacter> NAPlayerCharacter;

	// 카메라와 뷰 타깃 사이를 가리는 벽/소품을 반투명하게 만든다. 로컬 컨트롤러에서만 틱이 켜진다.
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "NAPlayerController|Component", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraOcclusionComponent> CameraOcclusionComponent;

	UPROPERTY(Transient)
	TObjectPtr<APlayerState> SpectateTarget; // 서버용. 현재 관전 대상

	UPROPERTY(Transient)
	TObjectPtr<APlayerState> ClientSpectateTarget; // 클라 로컬용. 관전 대상을 캐싱.
};
