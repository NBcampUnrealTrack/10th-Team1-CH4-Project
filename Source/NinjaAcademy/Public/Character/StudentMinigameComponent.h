// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StudentMinigameComponent.generated.h"

enum class EMiniGameCommand : uint8;

// TODO: 프로토타이밍 끝나면 Blueprintable 제거 및 BlueprintImplementableEvent 제거하고 C++에서 구현하도록 변경
// 해당 컴포넌트 변수를 DOREPLIFETIME으로 설정해야함.
UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable )
class NINJAACADEMY_API UStudentMinigameComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStudentMinigameComponent();

	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION(BlueprintImplementableEvent)
	void ConvertInputToMiniGame();

	UFUNCTION(BlueprintImplementableEvent)
	void ConvertInputToMainGame();

	UFUNCTION(BlueprintCallable)
	void TryDisguise();

	UFUNCTION(Server, Reliable)
	void ServerCreateMiniGameCommand(const int32 CommandLength = 5);

	UFUNCTION(BlueprintCallable)
	void TypeMiniGameCommand(const EMiniGameCommand InputCommand);

	UPROPERTY(ReplicatedUsing = OnRep_TargetMiniGameCommand)
	TArray<EMiniGameCommand> TargetMiniGameCommand;

	UPROPERTY()
	TArray<EMiniGameCommand> InputMiniGameCommand;

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AController> OwnerController;

	UPROPERTY(BlueprintReadWrite)
	bool bInMiniGame = false;

private:
	UFUNCTION()
	void OnRep_TargetMiniGameCommand();

	void StartMiniGame();
	void EndMiniGame(const bool bClear);
	//void MiniGameFailed();

	//UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	//float MiniGameDuration = 5.f;

	FTimerHandle MiniGameTimerHandle;
};
