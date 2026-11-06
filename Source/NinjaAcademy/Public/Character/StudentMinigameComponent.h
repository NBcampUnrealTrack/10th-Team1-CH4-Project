// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "StudentMinigameComponent.generated.h"

enum class EMiniGameCommand : uint8;
class ANAPlayerController;
class AStudentCharacter;
class UNACommandInputWidget;

// TODO: character가 아니라 controller에 붙이는 게 더 맞는 것 같기도 하다. 다른 유저의 미니게임 커맨드를 replicate 받을 필요가 없음. 생각해보고 추후 수정.
// TODO: 프로토타이밍 끝나면 Blueprintable 제거 및 BlueprintImplementableEvent 제거하고 C++에서 구현하도록 변경
// 해당 컴포넌트 변수를 DOREPLIFETIME으로 설정해야함.
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class NINJAACADEMY_API UStudentMinigameComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStudentMinigameComponent();

	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	void SetOwner(AStudentCharacter* Owner);
	void SetSetting();

	void ConvertInputToMiniGame();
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
	TObjectPtr<AStudentCharacter> OwnerCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ANAPlayerController> OwnerController;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly)
	TSubclassOf<UNACommandInputWidget> MiniGameUIClass;

	UPROPERTY()
	TObjectPtr<UNACommandInputWidget> MiniGameUIInstance;

	UPROPERTY(BlueprintReadWrite)
	bool bInMiniGame = false;

private:
	UFUNCTION()
	void OnRep_TargetMiniGameCommand();

	void StartMiniGame();
	void EndMiniGame(const bool bClear);
	void MiniGameFailed();

	void AddMiniGameUI();
	void RemoveMiniGameUI();

	UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float MiniGameDuration = 5.f;

	FTimerHandle MiniGameTimerHandle;
};
