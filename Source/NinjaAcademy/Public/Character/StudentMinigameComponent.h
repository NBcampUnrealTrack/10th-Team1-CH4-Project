// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "StudentMinigameComponent.generated.h"

enum class EMiniGameCommand : uint8;
class ANAPlayerController;
class AStudentCharacter;
class UNACommandInputWidget;

// TODO: character가 아니라 controller에 붙이는 게 더 맞는 것 같기도 하다. 생각해보고 추후 수정.
// TODO: 프로토타이밍 끝나면 Blueprintable 제거 및 BlueprintImplementableEvent 제거하고 C++에서 구현하도록 변경
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class NINJAACADEMY_API UStudentMinigameComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStudentMinigameComponent();

	virtual void BeginPlay() override;

	void SetOwner(AStudentCharacter* Owner);
	void SetSetting();

	void ConvertInputToMiniGame();
	void ConvertInputToMainGame();

	UFUNCTION(BlueprintCallable)
	void TryDisguise();

	// 서버가 커맨드를 생성한다.
	UFUNCTION(Server, Reliable)
	void ServerCreateMiniGameCommand(const int32 CommandLength = 5);

	// 서버가 생성한 커맨드를 미니게임을 요청한 플레이어에게만 전달하고 미니게임을 시작한다.
	// 시작을 프로퍼티 복제가 아닌 RPC로 알리므로, 같은 커맨드가 다시 생성되어도 항상 도착한다.
	UFUNCTION(Client, Reliable)
	void ClientStartMiniGame(const TArray<EMiniGameCommand>& NewCommand);

	UFUNCTION(BlueprintCallable)
	void TypeMiniGameCommand(const EMiniGameCommand InputCommand);

	// 미니게임을 진행하는 로컬 플레이어의 클라이언트에서만 사용하는 값. 복제하지 않는다.
	UPROPERTY()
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
	void StartMiniGame();
	void EndMiniGame(const bool bClear);
	void MiniGameFailed();

	void AddMiniGameUI();
	void RemoveMiniGameUI();

	UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float MiniGameDuration = 5.f;

	FTimerHandle MiniGameTimerHandle;
};
