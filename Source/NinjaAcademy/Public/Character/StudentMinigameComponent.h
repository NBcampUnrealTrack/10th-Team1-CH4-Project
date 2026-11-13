// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "StudentMinigameComponent.generated.h"

enum class EGamePhase : uint8;
enum class EMiniGameCommand : uint8;
enum class EMiniGameResult : uint8;
class ANAPlayerController;
class AStudentCharacter;
class UAnimMontage;
class UAnimSequence;
class UNACommandInputWidget;
class UNAUIManagerSubsystem;
class UParticleSystem;
class USoundBase;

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

	// 미니게임이 진행 중인지 여부. 미니게임을 진행하는 로컬 클라이언트에서만 true가 된다.
	FORCEINLINE bool IsInMiniGame() const { return bInMiniGame; }

	/**
	 * 판정하지 않고 미니게임을 중단한다. 변신도 하지 않는다. (예: 탈락, 폰 파괴, 플레이어의 Esc 취소, 게임 종료)
	 * 진행 중이 아니면 아무 동작도 하지 않으므로, 로컬 플레이어 여부와 관계없이 호출해도 된다.
	 * @param bRestoreInput 입력 매핑을 메인게임으로 되돌릴지 여부. 폰이 계속 유지되는 경우(플레이어의 취소, 게임 종료)에만 true로 넘긴다.
	 */
	void CancelMiniGame(const bool bRestoreInput = false);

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
	// 모든 커맨드를 처리했을 때(맞히거나 틀렸을 때)와 제한시간이 끝났을 때 호출된다.
	void EndMiniGame();
	void FinishMiniGame(EMiniGameResult Result);

	void PlayHandSeal(EMiniGameCommand InputCommand);
	void PlayHandSealContact();
	void StopHandSeal();

	// 미니게임 진행 상태를 모두 초기화한다: 타이머, UI, 진행 플래그, 입력한 커맨드.
	// 정상 종료(EndMiniGame)와 중단(CancelMiniGame)이 함께 쓴다. 입력 매핑은 다루지 않는다.
	void ResetMiniGameState();

	// 게임 단계가 바뀔 때 호출된다. 미니게임을 진행할 수 없는 단계로 넘어가면 진행 중인 미니게임을 중단한다.
	void HandleGamePhaseUpdated(EGamePhase GamePhase);

	void AddMiniGameUI();
	void RemoveMiniGameUI();

	// 이 폰을 조종하는 로컬 플레이어의 UIManager를 찾는다. 로컬 플레이어가 조종하지 않는 폰이면 nullptr.
	UNAUIManagerSubsystem* FindUIManager() const;

	// 미니게임 UI는 UIManager가 생성하고 소유한다. 여기서는 커맨드 갱신에 쓸 약한 참조만 둔다.
	// UIManager가 먼저 닫을 수 있으므로(예: 결과 화면 표시) 사용하기 전에 유효한지 확인한다.
	TWeakObjectPtr<UNACommandInputWidget> MiniGameUIInstance;

	// 미니게임 UI를 띄운 UIManager. 닫을 때 컨트롤러를 거치지 않고 접근하기 위해 캐싱해 둔다.
	TWeakObjectPtr<UNAUIManagerSubsystem> CachedUIManager;

	float MiniGameDuration;

	// 서버가 허용하는 커맨드 개수의 상한. UDisguiseDataAsset::MiniGameCommandCount의 최대값과 맞춘다.
	int32 MaxCommandLength;

	// 지금까지 처리한(맞히거나 틀린) 커맨드 개수. 다음에 입력할 커맨드는 TargetMiniGameCommand[CurrentCommandIndex]이다.
	int32 CurrentCommandIndex = 0;

	// 처리한 커맨드 중 맞힌 개수. 결과(Fail/Partial/Success) 판정에 쓴다.
	int32 CorrectCommandCount = 0;

	FTimerHandle MiniGameTimerHandle;
	FTimerHandle HandSealContactTimer;
	TOptional<EMiniGameResult> PendingMiniGameResult;

	UPROPERTY()
	TMap<EMiniGameCommand, TObjectPtr<UAnimSequence>> HandSeals;

	UPROPERTY()
	TObjectPtr<USoundBase> HandSealContactSound;

	UPROPERTY()
	TObjectPtr<UParticleSystem> HandSealFinishEffect;

	TWeakObjectPtr<UAnimMontage> HandSealMontage;
};
