// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "StudentMinigameComponent.generated.h"

enum class EGamePhase : uint8;
enum class EMiniGameCommand : uint8;
enum class EMiniGameResult : uint8;
class ANAPlayerController;
class UNACommandInputWidget;
class UNAUIManagerSubsystem;
class UDisguiseDataAsset;
class USoundBase;

/**
 * 변신 미니게임
 *
 * 흐름: 시작 요청(TryDisguise) → 서버 검증 후 커맨드 생성(ServerRequestMiniGame) → 클라이언트 입력 → 입력 제출(SubmitMiniGame)
 *       → 서버 판정, Partial/Success면 서버가 변신 적용 → 결과 통보(ClientFinishMiniGame)
 * - 서버: 변신 대상, 커맨드, 제한시간을 세션으로 기억하고, 제출된 입력으로 결과를 판정한다. 변신 적용과 변신 쿨타임도 서버가 처리한다.
 * - 소유 클라이언트: 미니게임 UI와 입력만 담당한다. 결과는 서버 응답으로만 정해진다.
 */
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

	void ConvertInputToMiniGame();
	void ConvertInputToMainGame();

	// 바라보고 있는 변신 대상(TargetActor)으로 미니게임을 서버에 요청한다. 소유 클라이언트에서만 동작한다.
	// 커맨드 개수(대상 난이도), 제한시간(로비에서는 없음), 결과 판정은 모두 서버가 정한다.
	UFUNCTION(BlueprintCallable)
	void TryDisguise(AActor* TargetActor);

	UFUNCTION(BlueprintCallable)
	void TypeMiniGameCommand(const EMiniGameCommand InputCommand);

	// 미니게임이 진행 중인지 여부. 미니게임을 진행하는 로컬 클라이언트에서만 true가 된다.
	FORCEINLINE bool IsInMiniGame() const { return bInMiniGame; }

	// 서버에 진행 중인 미니게임 세션이 있는지 여부. 서버에서만 의미가 있다. (수인 전달 검증에 쓴다)
	FORCEINLINE bool IsServerSessionActive() const { return ServerSession.IsActive(); }

	/**
	 * 판정하지 않고 미니게임을 중단한다. 변신도 하지 않는다. (예: 탈락, 폰 파괴, 플레이어의 Esc 취소, 게임 종료)
	 * 진행 중이 아니면 아무 동작도 하지 않으므로, 로컬 플레이어 여부와 관계없이 호출해도 된다.
	 * 서버에서 호출되면 서버 세션도 정리한다.
	 * @param bRestoreInput 입력 매핑을 메인게임으로 되돌릴지 여부. 폰이 계속 유지되는 경우(플레이어의 취소, 게임 종료)에만 true로 넘긴다.
	 */
	void CancelMiniGame(const bool bRestoreInput = false);

	// 서버가 만든 커맨드. 미니게임을 진행하는 로컬 클라이언트에서 UI 표시와 입력 개수 확인에 쓴다. 복제하지 않는다.
	UPROPERTY()
	TArray<EMiniGameCommand> TargetMiniGameCommand;

protected:
	/* Server RPC */

	// 서버가 요청을 검증하고, 통과하면 대상 난이도만큼 커맨드를 만들어 세션을 시작한다. 실패하면 ClientRejectMiniGame으로 알린다.
	UFUNCTION(Server, Reliable)
	void ServerRequestMiniGame(AActor* TargetActor);

	// 클라이언트가 입력한 커맨드를 제출한다. 서버가 세션의 커맨드와 비교해 결과를 판정한다.
	UFUNCTION(Server, Reliable)
	void ServerSubmitMiniGameInput(const TArray<EMiniGameCommand>& InputCommands);

	// 클라이언트가 미니게임을 취소했다. 서버 세션을 판정 없이 정리한다.
	UFUNCTION(Server, Reliable)
	void ServerCancelMiniGame();

	/* Client RPC */

	// 서버가 만든 커맨드를 미니게임을 요청한 플레이어에게만 전달하고 미니게임을 시작한다.
	// TimeLimit: 제한시간(초). 0이면 제한시간이 없다. (로비)
	UFUNCTION(Client, Reliable)
	void ClientStartMiniGame(const TArray<EMiniGameCommand>& NewCommand, float TimeLimit);

	// 서버가 시작 요청을 거부했다. 미니게임을 시작하지 않고 입력을 되돌린다.
	UFUNCTION(Client, Reliable)
	void ClientRejectMiniGame();

	// 서버의 판정 결과. 변신은 서버가 이미 적용했으므로 여기서는 결과 표시만 한다.
	// 제출 전에 서버 제한시간이 먼저 끝나면 진행 중에도 도착할 수 있다. (Fail)
	UFUNCTION(Client, Reliable)
	void ClientFinishMiniGame(EMiniGameResult Result, int32 CorrectCount, int32 TotalCount);

protected:
	UPROPERTY(BlueprintReadWrite)
	bool bInMiniGame = false;

	// 서버가 제한시간이 끝난 뒤에도 제출을 기다려 주는 시간(초). 커맨드 전달과 제출에 걸리는 네트워크 지연을 흡수한다.
	// 이 시간까지 제출이 없으면 서버가 Fail로 판정한다.
	UPROPERTY(EditDefaultsOnly, Category = "MiniGame", meta = (ClampMin = "0.0"))
	float SubmitGracePeriod = 1.f;

	/* Owning Client */
private:
	// 서버가 보낸 커맨드로 미니게임 UI와 제한시간 타이머를 시작한다.
	void StartMiniGame(float TimeLimit);

	// 입력한 커맨드를 서버에 제출하고 결과를 기다린다. 결과가 올 때까지 움직일 수 없다. (입력 매핑은 미니게임 상태 유지)
	// 모든 커맨드를 입력했을 때와 제한시간이 끝났을 때 호출된다.
	void SubmitMiniGame();

	// 미니게임 진행 상태를 모두 초기화한다: 타이머, UI, 진행 플래그, 커맨드.
	// 제출(SubmitMiniGame)과 중단(CancelMiniGame)이 함께 쓴다. 입력 매핑과 결과 대기 상태는 다루지 않는다.
	void ResetMiniGameState();

	// 게임 단계가 바뀔 때 호출된다. 미니게임을 진행할 수 없는 단계(로비·준비·플레이 외)로 넘어가면 진행 중인 미니게임을 중단한다.
	void HandleGamePhaseUpdated(EGamePhase GamePhase);

	void AddMiniGameUI(float TimeLimit);
	void RemoveMiniGameUI();

	/**
	 * 컨트롤러는 캐싱하지 않고 사용할 때마다 얻는다. BeginPlay 시점에는 아직 빙의 전일 수 있고,
	 * 탈락 등으로 빙의가 풀리면 캐싱한 값이 오래된 값이 되기 때문이다.
	 * @return Owner Pawn을 지금 조종하고 있는 컨트롤러. 조종하는 컨트롤러가 없으면 nullptr.
	 */
	ANAPlayerController* GetOwnerController() const;

	// Owner Pawn을 이 머신의 로컬 플레이어가 조종하고 있는지 여부. 미니게임은 조종하는 로컬 클라이언트에서만 진행한다.
	bool IsOwnerLocallyControlled() const;

	// 이 폰을 조종하는 로컬 플레이어의 UIManager를 찾는다. 로컬 플레이어가 조종하지 않는 폰이면 nullptr.
	UNAUIManagerSubsystem* FindUIManager() const;

	// 미니게임 UI는 UIManager가 생성하고 소유한다. 여기서는 커맨드 갱신에 쓸 약한 참조만 둔다.
	// UIManager가 먼저 닫을 수 있으므로(예: 결과 화면 표시) 사용하기 전에 유효한지 확인한다.
	TWeakObjectPtr<UNACommandInputWidget> MiniGameUIInstance;

	// 미니게임 UI를 띄운 UIManager. 닫을 때 컨트롤러를 거치지 않고 접근하기 위해 캐싱해 둔다.
	TWeakObjectPtr<UNAUIManagerSubsystem> CachedUIManager;

	// 지금까지 입력한 커맨드. 다음에 입력할 커맨드는 TargetMiniGameCommand[InputMiniGameCommand.Num()]이다.
	TArray<EMiniGameCommand> InputMiniGameCommand;

	// 입력을 제출하고 서버 판정을 기다리는 중인지 여부. 기다리는 동안에는 새 미니게임을 시작하지 않고, 움직일 수 없다.
	bool bAwaitingResult = false;

	FTimerHandle MiniGameTimerHandle;

	// 모든 커맨드를 입력한 뒤 마지막 수인이 끝날 때 제출하는 타이머. 제한시간 타이머가 먼저 끝나면 그쪽이 제출한다.
	FTimerHandle HandSealSubmitTimerHandle;

	/* Server */
private:
	// 서버가 진행 중인 미니게임 세션. 복제하지 않는다.
	struct FServerMiniGameSession
	{
		// 미니게임을 요청한 변신 대상
		TWeakObjectPtr<AActor> TargetActor;
		TWeakObjectPtr<UDisguiseDataAsset> TargetDataAsset;

		// 정답 커맨드
		TArray<EMiniGameCommand> Commands;

		// 로비에서 시작했는지 여부. 로비에서는 제한시간과 쿨타임이 없다.
		bool bInLobby = false;

		bool IsActive() const { return Commands.Num() > 0; }
	};

	// 미니게임을 시작할 수 있는 요청인지 검증한다. (게임 단계, 학생 상태, 쿨타임, 대상, 거리, 변신할 자리)
	bool CanStartServerSession(AActor* TargetActor, bool& bOutInLobby) const;

	// 세션을 끝내고 결과를 요청한 플레이어에게 알린다.
	// Fail이면 실패 파츠를 표시한다. Partial/Success로 변신했으면 변신 쿨타임을 시작한다. (로비 제외)
	void FinishServerSession(EMiniGameResult Result, int32 CorrectCount);

	// 제한시간 + SubmitGracePeriod 안에 제출이 없으면 Fail로 판정한다.
	void HandleServerSessionExpired();

	// 판정 없이 세션을 정리한다.
	void ClearServerSession();

	FServerMiniGameSession ServerSession;

	FTimerHandle ServerSessionTimerHandle;

	/* Settings (GameSettingManager) */
private:
	// 미니게임 제한시간(초). 서버가 세션을 시작할 때 쓴다.
	float MiniGameDuration = 0.f;

	// 서버가 허용하는 커맨드 개수의 상한. UDisguiseDataAsset::MiniGameCommandCount의 최대값과 맞춘다.
	int32 MaxCommandLength = 1;

	// 변신 쿨타임(초). 서버가 변신 성공 판정 때 쓴다.
	float DisguiseCooldown = 0.f;

	/* Cosmetic */
protected:
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGameStartSound;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGameCorrectTypeSound;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGameIncorrectTypeSound;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGameSuccessSound;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGamePartialSound;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> MiniGameFailSound;
};
