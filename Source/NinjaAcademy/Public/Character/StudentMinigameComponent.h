// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "StudentMinigameComponent.generated.h"

enum class EMiniGameCommand : uint8;
class ANAPlayerController;
class AStudentCharacter;
class UNACommandInputWidget;
class UNAUIManagerSubsystem;

// TODO: character가 아니라 controller에 붙이는 게 더 맞는 것 같기도 하다. 생각해보고 추후 수정.
// TODO: 프로토타이밍 끝나면 Blueprintable 제거 및 BlueprintImplementableEvent 제거하고 C++에서 구현하도록 변경
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent), Blueprintable)
class NINJAACADEMY_API UStudentMinigameComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UStudentMinigameComponent();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	void SetOwner(AStudentCharacter* Owner);
	void SetSetting();

	void ConvertInputToMiniGame();
	void ConvertInputToMainGame();

	// CommandLength: 입력해야 하는 커맨드 개수. 변신 대상의 난이도에 따라 DisguiseComponent가 넘긴다.
	UFUNCTION(BlueprintCallable)
	void TryDisguise(const int32 CommandLength = 5);

	// 서버가 커맨드를 생성한다. CommandLength는 서버에서 MaxCommandLength 이하로 제한된다.
	UFUNCTION(Server, Reliable)
	void ServerCreateMiniGameCommand(const int32 CommandLength);

	// 서버가 생성한 커맨드를 미니게임을 요청한 플레이어에게만 전달하고 미니게임을 시작한다.
	// 시작을 프로퍼티 복제가 아닌 RPC로 알리므로, 같은 커맨드가 다시 생성되어도 항상 도착한다.
	UFUNCTION(Client, Reliable)
	void ClientStartMiniGame(const TArray<EMiniGameCommand>& NewCommand);

	UFUNCTION(BlueprintCallable)
	void TypeMiniGameCommand(const EMiniGameCommand InputCommand);

	// 결과를 판정하지 않고 미니게임을 중단한다. 변신도 하지 않는다. (예: 탈락, 폰 파괴)
	// 진행 중이 아니면 아무 동작도 하지 않으므로, 로컬 플레이어 여부와 관계없이 호출해도 된다.
	// 입력 매핑은 되돌리지 않는다. 탈락 시에는 관전 전환이 입력 매핑을 새로 구성하기 때문이다.
	void CancelMiniGame();

	// 미니게임을 진행하는 로컬 플레이어의 클라이언트에서만 사용하는 값. 복제하지 않는다.
	UPROPERTY()
	TArray<EMiniGameCommand> TargetMiniGameCommand;

protected:
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AStudentCharacter> OwnerCharacter;

	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<ANAPlayerController> OwnerController;

	UPROPERTY(BlueprintReadWrite)
	bool bInMiniGame = false;

private:
	void StartMiniGame();

	// 맞힌 개수로 결과(Fail/Partial/Success)를 판정하고 미니게임을 끝낸다.
	// 모든 커맨드를 맞혔을 때와 제한시간이 끝났을 때 호출된다.
	void EndMiniGame();

	// 미니게임 진행 상태를 모두 초기화한다: 타이머, UI, 진행 플래그, 입력한 커맨드.
	// 정상 종료(EndMiniGame)와 중단(CancelMiniGame)이 함께 쓴다. 입력 매핑은 다루지 않는다.
	void ResetMiniGameState();

	void AddMiniGameUI();
	void RemoveMiniGameUI();

	// 이 폰을 조종하는 로컬 플레이어의 UIManager를 찾는다. 로컬 플레이어가 조종하지 않는 폰이면 nullptr.
	UNAUIManagerSubsystem* FindUIManager() const;

	// 미니게임 UI는 UIManager가 생성하고 소유한다. 여기서는 커맨드 갱신에 쓸 약한 참조만 둔다.
	// UIManager가 먼저 닫을 수 있으므로(예: 결과 화면 표시) 사용하기 전에 유효한지 확인한다.
	TWeakObjectPtr<UNACommandInputWidget> MiniGameUIInstance;

	// 미니게임 UI를 띄운 UIManager. 닫을 때 컨트롤러를 거치지 않고 접근하기 위해 캐싱해 둔다.
	TWeakObjectPtr<UNAUIManagerSubsystem> CachedUIManager;

	// UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float MiniGameDuration;
	// float MiniGameDuration = 5.f;

	UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1.0"))
	float MiniGameDuration = 5.f;

	// 서버가 허용하는 커맨드 개수의 상한. UDisguiseDataAsset::MiniGameCommandCount의 최대값과 맞춘다.
	// UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "1"))
	int32 MaxCommandLength;
	// int32 MaxCommandLength = 40;

	// 커맨드를 틀렸을 때 이후 입력을 무시하는 시간(초). 방향키 연타로 미니게임을 쉽게 통과하는 것을 막는다.
	// UPROPERTY(EditDefaultsOnly, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float WrongInputLockDuration;
	// float WrongInputLockDuration = 0.4f;

	// 지금까지 순서대로 맞힌 커맨드 개수. 틀린 입력은 버리므로, 다음에 입력할 커맨드는 TargetMiniGameCommand[CorrectCommandCount]이다.
	int32 CorrectCommandCount = 0;

	// 이 시각(월드 시간, 초) 전까지는 입력을 무시한다. 틀린 입력이 들어오면 갱신되고, 미니게임이 시작되거나 끝나면 0으로 되돌린다.
	double InputLockEndTime = 0.0;

	FTimerHandle MiniGameTimerHandle;
};
