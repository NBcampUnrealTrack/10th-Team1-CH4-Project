// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Character/NAPlayerCharacter.h"
#include "Character/XRay.h"
#include "Data/Struct/DisguiseStruct.h"

#include "StudentCharacter.generated.h"

class ANAPlayerState;
class UStaticMeshComponent;
class UInteractionComponent;
class UDisguiseComponent;
class UStudentMinigameComponent;
class UAnimalCryingComponent;
class UAnimalEatingComponent;

UCLASS()
class NINJAACADEMY_API AStudentCharacter : public ANAPlayerCharacter, public IXRay
{
	GENERATED_BODY()

public:
	AStudentCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PawnClientRestart() override;

	// Pawn A가 Pawn B를 밟으려 할 때 B에서 아래 함수 호출 후 A에 반환, true면 발판 삼아 올라갈 수 있음
	virtual bool CanBeBaseForCharacter(APawn* Pawn) const override;

protected:
	virtual void SetActorComponentSetting() override;

public:
	void EnablePawn();
	void DisablePawn();
	void Disguise();

	void SetDisguiseStaticMesh(UStaticMesh* StaticMesh);
	void SetDisguiseStaticMeshZLocation(float Location);
	void SetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData);

	void OnHitByShuriken();

	// 테스트용. 수리검에 맞았을 때 기절 상태를 클라이언트에서 확인하기 위해 사용.
	UFUNCTION(Client, Reliable)
	void ClientGetFaint();
	void RecoverFromFaint();

	virtual void ActivateXRay() override;
	virtual void DeactivateXRay() override;

	FORCEINLINE UInteractionComponent* GetInteractionComponent() const { return InteractionComponent; };
	FORCEINLINE UDisguiseComponent* GetDisguiseComponent() const { return DisguiseComponent; };
	FORCEINLINE UStudentMinigameComponent* GetStudentMinigameComponent() const { return StudentMinigameComponent; };
	FORCEINLINE UAnimalCryingComponent* GetAnimalCryingComponent() const { return AnimalCryingComponent; };
	FORCEINLINE UAnimalEatingComponent* GetAnimalEatingComponent() const { return AnimalEatingComponent; };

private:
	UFUNCTION()
	void OnRep_SetDisguiseStaticMesh();

	UFUNCTION()
	void OnRep_SetDisguiseStaticMeshLocation();

	UFUNCTION(Server, Reliable)
	void ServerSetDisguiseStaticMesh(UStaticMesh* StaticMesh);

	UFUNCTION(Server, Reliable)
	void ServerSetDisguiseStaticMeshZLocation(float ZLocation);

	// test
	UFUNCTION(Server, Reliable)
	void ServerSetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData);

	void HandleDisguiseInput(const FInputActionValue& InValue);

	void HandleViewInfoInput(const FInputActionValue& InValue);
	void HandleStopViewingInfoInput(const FInputActionValue& InValue);

	void HandleCryInput(const FInputActionValue& InValue);
	void HandleEatInput(const FInputActionValue& InValue);

	void HandleMiniGameUpInput(const FInputActionValue& InValue);
	void HandleMiniGameDownInput(const FInputActionValue& InValue);
	void HandleMiniGameLeftInput(const FInputActionValue& InValue);
	void HandleMiniGameRightInput(const FInputActionValue& InValue);

protected:
	UPROPERTY(ReplicatedUsing = OnRep_SetDisguiseStaticMesh)
	TObjectPtr<UStaticMesh> DisguiseStaticMesh;

	UPROPERTY(ReplicatedUsing = OnRep_SetDisguiseStaticMeshLocation)
	float DisguiseStaticMeshZLocation;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStaticMeshComponent> DisguiseStaticMeshComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UInteractionComponent> InteractionComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UDisguiseComponent> DisguiseComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UStudentMinigameComponent> StudentMinigameComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UAnimalCryingComponent> AnimalCryingComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Component")
	TObjectPtr<UAnimalEatingComponent> AnimalEatingComponent;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> DisguiseAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input")
	TObjectPtr<UInputAction> ViewInfoAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> CryAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Animal")
	TObjectPtr<UInputAction> EatAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameUpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameDownAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameLeftAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "StudentCharacter|Input|Minigame")
	TObjectPtr<UInputAction> MiniGameRightAction;
};
