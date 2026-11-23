// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentMinigameComponent.h"

#include "NinjaAcademy.h"
#include "Character/StudentCharacter.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Component/SkillCooldownComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GamePhase.h"
#include "Data/Enum/MiniGameResult.h"
#include "Data/Enum/SkillType.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "UI/NACommandInputWidget.h"
#include "UI/NAUIManagerSubsystem.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
// 변신 대상에 데이터 에셋이 없을 때 쓰는 커맨드 개수
constexpr int32 DefaultCommandLength = 5;

// 클라이언트는 카메라에서 InteractionDistance만큼 trace해서 변신 대상을 찾는다.
// 서버는 캐릭터 위치로 거리를 검사하므로, 카메라와 캐릭터 사이 거리(스프링암 길이 + 여유)만큼 더 허용한다.
constexpr float CameraDistanceTolerance = 600.f;

// 맞힌 커맨드 개수로 미니게임 결과를 판정한다.
// 전부 맞히면 Success, 절반(정수 나눗셈의 몫) 이상이면 Partial, 그 미만이면 Fail.
EMiniGameResult EvaluateMiniGameResult(const int32 CorrectCount, const int32 TotalCount)
{
	if (TotalCount <= 0)
	{
		return EMiniGameResult::Fail;
	}

	if (CorrectCount >= TotalCount)
	{
		return EMiniGameResult::Success;
	}

	// 커맨드가 1개일 때는 절반이 0이 되므로, 하나도 못 맞혀도 Partial이 되지 않게 최소 1개로 둔다.
	const int32 PartialThreshold = FMath::Max(1, TotalCount / 2);

	return CorrectCount >= PartialThreshold ? EMiniGameResult::Partial : EMiniGameResult::Fail;
}
} // namespace

UStudentMinigameComponent::UStudentMinigameComponent()
{
	SetIsReplicatedByDefault(true);
}

void UStudentMinigameComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld() && IsValid(GetWorld()->GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			MiniGameDuration = GameSettingManager->GetStudentMiniGameDuration();
			MaxCommandLength = FMath::Max(GameSettingManager->GetStudentMaxCommandLength(), 1);
			DisguiseCooldown = GameSettingManager->GetStudentDisguiseCooldown();
		}

		// 게임 단계가 바뀌면 진행 중인 미니게임을 정리하기 위해 구독한다.
		UGameEventManager* GameEventManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameEventManager>();
		if (IsValid(GameEventManager))
		{
			GameEventManager->OnGamePhaseUpdated.AddUObject(this, &UStudentMinigameComponent::HandleGamePhaseUpdated);
		}
	}
}

void UStudentMinigameComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GameInstance = World->GetGameInstance())
		{
			if (UGameEventManager* GameEventManager = GameInstance->GetSubsystem<UGameEventManager>())
			{
				GameEventManager->OnGamePhaseUpdated.RemoveAll(this);
			}
		}
	}

	// 폰이 파괴되거나 레벨이 바뀔 때 미니게임 UI, 타이머, 서버 세션이 남지 않도록 하는 안전망
	CancelMiniGame();

	Super::EndPlay(EndPlayReason);
}

void UStudentMinigameComponent::ConvertInputToMiniGame()
{
	AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>();
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerCharacter) || !IsValid(OwnerController))
	{
		return;
	}

	// 미니게임이 끝나고 캐릭터가 계속 달리는 것을 방지하기 위해 강제로 달리기를 멈춤
	OwnerCharacter->ForceStopRunning();

	// 미니게임 IMC로 전환
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(OwnerController->GetLocalPlayer()))
	{
		Sub->RemoveMappingContext(OwnerController->MoveMappingContext);
		Sub->RemoveMappingContext(OwnerController->LookMappingContext);
		Sub->AddMappingContext(OwnerController->StudentMiniGameMappingContext, 0);
	}

	// 미니게임 시작 시 캐릭터 이동을 멈추고 이동 입력을 무시하도록 설정
	OwnerCharacter->GetCharacterMovement()->StopMovementImmediately();
	OwnerController->SetIgnoreMoveInput(true);
}

void UStudentMinigameComponent::ConvertInputToMainGame()
{
	// 조종하는 컨트롤러가 없으면 되돌릴 입력 설정도 없다.
	ANAPlayerController* OwnerController = GetOwnerController();
	if (!IsValid(OwnerController))
	{
		return;
	}

	// 메인게임 IMC로 전환
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(OwnerController->GetLocalPlayer()))
	{
		Sub->RemoveMappingContext(OwnerController->StudentMiniGameMappingContext);
		Sub->AddMappingContext(OwnerController->MoveMappingContext, 0);
		Sub->AddMappingContext(OwnerController->LookMappingContext, 0);
	}

	// 미니게임 종료 시 캐릭터 이동 입력을 다시 허용하도록 설정
	OwnerController->SetIgnoreMoveInput(false);
}

void UStudentMinigameComponent::TryDisguise(AActor* TargetActor)
{
	if (IsOwnerLocallyControlled() == false || IsValid(TargetActor) == false)
	{
		return;
	}

	// 이미 미니게임이 진행 중이거나 이전 미니게임의 결과를 기다리는 중이면 아무 동작도 하지 않음
	if (bInMiniGame == true || bAwaitingResult == true)
	{
		return;
	}

	bInMiniGame = true;

	// 서버 응답을 기다리는 동안 움직이지 않도록 입력을 먼저 바꾼다.
	ConvertInputToMiniGame();

	TargetMiniGameCommand.Reset();
	InputMiniGameCommand.Reset();

	// 리슨 서버 호스트도 같은 검증을 거치도록 항상 서버 함수로 요청한다. (서버에서 호출하면 RPC 없이 바로 실행됨)
	ServerRequestMiniGame(TargetActor);
}

void UStudentMinigameComponent::TypeMiniGameCommand(const EMiniGameCommand InputCommand)
{
	UE_LOG(LogTemp, Warning, TEXT("Input Command: %d"), static_cast<int32>(InputCommand));
	if (IsOwnerLocallyControlled() == false || bInMiniGame == false)
	{
		return;
	}

	// 서버가 만든 커맨드가 아직 도착하지 않았거나, 이미 모든 커맨드를 입력한 뒤의 입력은 무시한다.
	// (마지막 수인이 끝나기를 기다리는 동안의 입력도 여기서 걸러진다)
	if (TargetMiniGameCommand.IsValidIndex(InputMiniGameCommand.Num()) == false || static_cast<uint8>(InputCommand) > static_cast<uint8>(EMiniGameCommand::ArrowRight))
	{
		return;
	}

	// 맞든 틀리든 입력한 방향의 수인을 바로 보여준다.
	AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>();
	if (IsValid(OwnerCharacter))
	{
		OwnerCharacter->PlayHandSeal(InputCommand);
	}

	// 맞든 틀리든 입력한 커맨드를 기록하고 다음 커맨드로 넘어간다. 판정은 제출 후 서버가 한다.
	InputMiniGameCommand.Add(InputCommand);

	// 로컬에서 커맨드 입력 효과음 재생. 사운드 재생에만 클라에서 커맨드가 정확한지 확인한다.
	int32 LastTypedCommandIndex = InputMiniGameCommand.Num() - 1;
	if (TargetMiniGameCommand.IsValidIndex(LastTypedCommandIndex))
	{
		if (TargetMiniGameCommand[LastTypedCommandIndex] == InputCommand)
		{
			if (IsValid(MiniGameCorrectTypeSound))
			{
				UGameplayStatics::PlaySound2D(this, MiniGameCorrectTypeSound);
			}
		}
		else
		{
			if (IsValid(MiniGameIncorrectTypeSound))
			{
				UGameplayStatics::PlaySound2D(this, MiniGameIncorrectTypeSound);
			}
		}
	}

	// 처리한 커맨드를 미니게임 UI에서 제거 (정답/오답 구분 없이 동일)
	if (UNACommandInputWidget* CommandInput = MiniGameUIInstance.Get())
	{
		CommandInput->PopFrontCommand();
	}

	// 모든 커맨드를 입력하면 제한시간을 기다리지 않고 제출한다. 마지막 수인이 재생 중이면 끝난 뒤 제출해서
	// 변신(서버 판정 후 적용)이 수인을 끊지 않게 한다. 기다리는 동안 제한시간이 끝나면 제한시간 타이머가 먼저 제출한다.
	if (InputMiniGameCommand.Num() == TargetMiniGameCommand.Num())
	{
		const float RemainingTime = IsValid(OwnerCharacter) ? OwnerCharacter->GetHandSealRemainingTime() : 0.f;
		if (RemainingTime > KINDA_SMALL_NUMBER)
		{
			RemoveMiniGameUI();
			GetWorld()->GetTimerManager().SetTimer(HandSealSubmitTimerHandle, this, &UStudentMinigameComponent::SubmitMiniGame, RemainingTime, false);
		}
		else
		{
			SubmitMiniGame();
		}
	}
}

void UStudentMinigameComponent::StartMiniGame(float TimeLimit)
{
	// 임시로 TargetMiniGameCommand를 로그로 출력
	FString LogText;
	for (const EMiniGameCommand& Command : TargetMiniGameCommand)
	{
		switch (Command)
		{
		case EMiniGameCommand::ArrowUp:
			LogText += TEXT("Up ");
			break;
		case EMiniGameCommand::ArrowDown:
			LogText += TEXT("Down ");
			break;
		case EMiniGameCommand::ArrowLeft:
			LogText += TEXT("Left ");
			break;
		case EMiniGameCommand::ArrowRight:
			LogText += TEXT("Right ");
			break;
		default:
			break;
		}
	}

	UKismetSystemLibrary::PrintString(this, FString(TEXT("Command: ")) + LogText, true, true, FColor::Red, 5.f);

	// 미니게임 UI 출력
	AddMiniGameUI(TimeLimit);

	// 제한시간이 끝나면 그때까지 입력한 커맨드를 제출한다.
	// 제한시간이 없으면(로비) 모든 커맨드를 입력하거나 취소할 때까지 이어진다.
	if (TimeLimit > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(MiniGameTimerHandle, this, &UStudentMinigameComponent::SubmitMiniGame, TimeLimit, false);
	}
}

void UStudentMinigameComponent::SubmitMiniGame()
{
	if (IsOwnerLocallyControlled() == false || bInMiniGame == false)
	{
		return;
	}

	// 아래에서 값을 초기화하기 전에 제출할 입력을 복사해 둔다.
	const TArray<EMiniGameCommand> SubmittedCommands = InputMiniGameCommand;

	// 미니게임 종료. 결과는 서버 응답(ClientFinishMiniGame)으로 받는다.
	// 입력 매핑은 결과가 올 때까지 미니게임 상태로 둔다. 서버는 판정 시점의 서버 위치에서 변신할 자리를 찾으므로,
	// 그 사이 움직이면 변신하면서 서버가 정한 자리로 끌려가게 된다.
	// 타이머(모든 커맨드를 입력해 제한시간 전에 끝난 경우 포함), UI, 진행 상태를 정리
	ResetMiniGameState();

	// 리슨 서버 호스트는 아래 호출 안에서 바로 결과를 받으므로, 반드시 제출보다 먼저 기록한다.
	bAwaitingResult = true;

	ServerSubmitMiniGameInput(SubmittedCommands);
}

void UStudentMinigameComponent::CancelMiniGame(const bool bRestoreInput)
{
	// 서버: 진행 중인 세션을 판정 없이 정리한다.
	const AActor* Owner = GetOwner();
	const bool bHasAuthority = IsValid(Owner) && Owner->HasAuthority();
	if (bHasAuthority)
	{
		ClearServerSession();
	}

	// 취소한 뒤에 도착하는 결과는 무시한다.
	const bool bWasAwaitingResult = bAwaitingResult;
	bAwaitingResult = false;

	// 미니게임은 조종하는 로컬 클라이언트에서만 진행되므로, 진행 여부는 bInMiniGame / bAwaitingResult로 판단한다.
	// 탈락 시점에는 컨트롤러가 이미 폰에서 떨어졌을 수 있어 IsLocallyControlled()로는 판별할 수 없다.
	if (bInMiniGame == false && bWasAwaitingResult == false)
	{
		return;
	}

	// 원격 클라이언트는 진행 중인 서버 세션도 정리하도록 알린다. (서버는 위에서 정리했고, 조종 권한을 잃었으면 보낼 수 없음)
	// 결과를 기다리던 중이면 이미 제출해서 서버 세션이 끝났으므로 알리지 않는다.
	if (bInMiniGame && bHasAuthority == false && IsOwnerLocallyControlled())
	{
		ServerCancelMiniGame();
	}

	// 폰이 계속 유지되는 경우(플레이어의 취소, 게임 종료)에만 입력 매핑을 메인게임으로 되돌린다.
	// 탈락하면 관전 전환이 입력 매핑을 새로 구성하므로, 되돌리면 관전자에게 이동·시점 입력이 다시 붙는다.
	if (bRestoreInput)
	{
		ConvertInputToMainGame();
	}

	// 중단하면 재생 중인 수인도 멈춘다. (제출 후 결과를 기다리던 중이면 이미 끝났거나 곧 끝날 수인이라 그대로 둔다)
	if (bInMiniGame)
	{
		if (AStudentCharacter* OwnerCharacter = GetOwner<AStudentCharacter>())
		{
			OwnerCharacter->StopHandSeals();
		}
		ResetMiniGameState();
	}
}

void UStudentMinigameComponent::HandleGamePhaseUpdated(const EGamePhase GamePhase)
{
	// 미니게임은 로비·준비·플레이 단계에서만 진행한다. UIManager가 미니게임 UI를 닫는 기준과 같다.
	if (GamePhase == EGamePhase::Lobby || GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
	{
		return;
	}

	// 그 밖의 단계(예: Finished)로 넘어갈 때 중단하지 않으면 결과 화면 뒤에서 변신이 실행될 수 있다.
	// 이 경우 폰은 그대로 유지되므로 입력 매핑도 메인게임으로 되돌린다.
	// 되돌리지 않으면 이동 입력 무시(SetIgnoreMoveInput)가 컨트롤러에 남는데,
	// 레벨 이동은 심리스 트래블이라 컨트롤러가 유지되어 다음 레벨에서도 이동할 수 없게 될 수 있다.
	// 서버에서는 모든 학생의 세션이 함께 정리된다. 진행 중이 아니거나 로컬 플레이어의 폰이 아니면 클라이언트 쪽 정리는 바로 끝난다.
	CancelMiniGame(true);
}

void UStudentMinigameComponent::ResetMiniGameState()
{
	// EndPlay 중에도 불릴 수 있으므로 월드가 있을 때만 타이머를 정리한다.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MiniGameTimerHandle);
		World->GetTimerManager().ClearTimer(HandSealSubmitTimerHandle);
	}

	bInMiniGame = false;

	// 미니게임 UI 제거
	RemoveMiniGameUI();

	TargetMiniGameCommand.Reset();
	InputMiniGameCommand.Reset();
}

void UStudentMinigameComponent::AddMiniGameUI(float TimeLimit)
{
	UNAUIManagerSubsystem* UIManager = FindUIManager();
	if (!IsValid(UIManager))
	{
		return;
	}

	// 닫을 때 쓸 수 있도록 먼저 기억해 둔다.
	CachedUIManager = UIManager;

	// 위젯 생성과 화면 표시는 UIManager가 맡는다.
	UNACommandInputWidget* CommandInput = UIManager->ShowCommandInput();
	if (!IsValid(CommandInput))
	{
		return;
	}

	// 제한시간이 없으면 0이 넘어가 남은 시간 표시가 꺼진다.
	CommandInput->SetCommandSequence(TargetMiniGameCommand, TimeLimit);
	MiniGameUIInstance = CommandInput;
}

void UStudentMinigameComponent::RemoveMiniGameUI()
{
	// UIManager가 이미 닫은 뒤(예: 결과 화면 표시)에 다시 호출해도 안전하다.
	if (UNAUIManagerSubsystem* UIManager = CachedUIManager.Get())
	{
		UIManager->HideCommandInput();
	}

	MiniGameUIInstance.Reset();
	CachedUIManager.Reset();
}

ANAPlayerController* UStudentMinigameComponent::GetOwnerController() const
{
	const APawn* OwnerPawn = GetOwner<APawn>();
	return IsValid(OwnerPawn) ? OwnerPawn->GetController<ANAPlayerController>() : nullptr;
}

bool UStudentMinigameComponent::IsOwnerLocallyControlled() const
{
	const APawn* OwnerPawn = GetOwner<APawn>();
	return IsValid(OwnerPawn) && OwnerPawn->IsLocallyControlled();
}

UNAUIManagerSubsystem* UStudentMinigameComponent::FindUIManager() const
{
	// 폰의 컨트롤러 → LocalPlayer → 서브시스템 순서로 찾는다.
	// 리슨 서버 호스트에서 다른 플레이어의 컨트롤러는 LocalPlayer가 없으므로 nullptr를 반환한다.
	const ANAPlayerController* PC = GetOwnerController();
	const ULocalPlayer* LocalPlayer = IsValid(PC) ? PC->GetLocalPlayer() : nullptr;

	return IsValid(LocalPlayer) ? LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>() : nullptr;
}

/* Server RPC */

void UStudentMinigameComponent::ServerRequestMiniGame_Implementation(AActor* TargetActor)
{
	bool bInLobby = false;
	if (CanStartServerSession(TargetActor, bInLobby) == false)
	{
		ClientRejectMiniGame();
		return;
	}

	// 커맨드 개수는 클라이언트가 아니라 서버가 변신 대상의 데이터 에셋에서 정한다.
	UDisguiseDataAsset* DisguiseDataAsset = IDisguisableInterface::Execute_GetDisguiseDataAsset(TargetActor);
	const int32 CommandLength = IsValid(DisguiseDataAsset) ? DisguiseDataAsset->MiniGameCommandCount : DefaultCommandLength;
	const int32 ClampedLength = FMath::Clamp(CommandLength, 1, MaxCommandLength);

	ServerSession.TargetActor = TargetActor;
	ServerSession.TargetDataAsset = DisguiseDataAsset;
	ServerSession.bInLobby = bInLobby;
	ServerSession.Commands.Reset(ClampedLength);

	// ClampedLength 길이만큼 랜덤 커맨드 생성
	for (int32 i = 0; i < ClampedLength; ++i)
	{
		const int32 RandomIndex = FMath::RandRange(0, static_cast<int32>(EMiniGameCommand::ArrowRight));
		ServerSession.Commands.Add(static_cast<EMiniGameCommand>(RandomIndex));
	}

	// 로비에서는 제한시간이 없다. 그 외에는 제한시간 + 여유 시간 안에 제출이 없으면 Fail로 판정한다.
	const float TimeLimit = bInLobby ? 0.f : MiniGameDuration;
	if (TimeLimit > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(
			ServerSessionTimerHandle, this, &UStudentMinigameComponent::HandleServerSessionExpired, TimeLimit + SubmitGracePeriod, false);
	}

	// 미니게임을 요청한 플레이어에게만 전달한다. 리슨 서버 호스트가 요청한 경우에는 바로 실행된다.
	ClientStartMiniGame(ServerSession.Commands, TimeLimit);
}

void UStudentMinigameComponent::ServerSubmitMiniGameInput_Implementation(const TArray<EMiniGameCommand>& InputCommands)
{
	// 진행 중인 세션이 없으면 무시한다. (제출 전에 제한시간이 지나 이미 Fail로 끝났거나 취소된 경우)
	if (ServerSession.IsActive() == false)
	{
		return;
	}

	// 앞에서부터 같은 위치의 커맨드를 비교한다. 커맨드 개수보다 많이 보낸 입력은 무시한다.
	const TArray<EMiniGameCommand>& Commands = ServerSession.Commands;
	const int32 CompareCount = FMath::Min(InputCommands.Num(), Commands.Num());

	int32 CorrectCount = 0;
	for (int32 i = 0; i < CompareCount; ++i)
	{
		if (InputCommands[i] == Commands[i])
		{
			++CorrectCount;
		}
	}

	FinishServerSession(EvaluateMiniGameResult(CorrectCount, Commands.Num()), CorrectCount);
}

void UStudentMinigameComponent::ServerCancelMiniGame_Implementation()
{
	ClearServerSession();
}

/* Client RPC */

void UStudentMinigameComponent::ClientStartMiniGame_Implementation(const TArray<EMiniGameCommand>& NewCommand, float TimeLimit)
{
	// RPC가 도착하기 전에 조종 권한을 잃은 경우(예: 수리검에 맞아 탈락)에는 미니게임을 시작하지 않는다.
	if (IsOwnerLocallyControlled() == false)
	{
		return;
	}

	// 요청 후 RPC가 도착하기 전에 미니게임이 중단된 경우(CancelMiniGame)에는 시작하지 않는다.
	// 이 가드가 없으면 닫을 방법이 없는 UI가 새로 뜬다. (서버 세션은 취소 요청으로 정리됨)
	if (bInMiniGame == false)
	{
		return;
	}

	TargetMiniGameCommand = NewCommand;
	InputMiniGameCommand.Reset();

	if (IsValid(MiniGameStartSound))
	{
		UGameplayStatics::PlaySound2D(this, MiniGameStartSound);
	}

	StartMiniGame(TimeLimit);
}

void UStudentMinigameComponent::ClientRejectMiniGame_Implementation()
{
	// 이미 취소했으면 할 일이 없다.
	if (bInMiniGame == false)
	{
		return;
	}

	UKismetSystemLibrary::PrintString(this, TEXT("MiniGame Rejected"), true, true, FLinearColor::Red, 2.f);

	ConvertInputToMainGame();
	ResetMiniGameState();
}

void UStudentMinigameComponent::ClientFinishMiniGame_Implementation(EMiniGameResult Result, int32 CorrectCount, int32 TotalCount)
{
	// 결과가 도착하기 전에 조종 권한을 잃은 경우(예: 탈락)에는 무시한다.
	if (IsOwnerLocallyControlled() == false)
	{
		return;
	}

	if (bInMiniGame == true)
	{
		// 제출하기 전에 서버 제한시간이 먼저 끝난 경우: 진행 중인 미니게임을 정리한다.
		ResetMiniGameState();
	}
	else if (bAwaitingResult == false)
	{
		// 이미 취소한 미니게임의 결과
		return;
	}

	bAwaitingResult = false;

	// 결과(와 변신 자리 이동)가 도착했으므로 다시 움직일 수 있게 한다.
	ConvertInputToMainGame();

	// 결과 로그 출력
#if (UE_BUILD_DEBUG || UE_BUILD_DEVELOPMENT)
	const TCHAR* ResultText = TEXT("Failed");
	FLinearColor ResultColor = FLinearColor::Red;
	switch (Result)
	{
	case EMiniGameResult::Success:
		ResultText = TEXT("Success");
		ResultColor = FLinearColor::Blue;
		break;
	case EMiniGameResult::Partial:
		ResultText = TEXT("Partial");
		ResultColor = FLinearColor::Yellow;
		break;
	default:
		break;
	}

	const FString ResultMessage = FString::Printf(TEXT("MiniGame %s! (%d/%d)"), ResultText, CorrectCount, TotalCount);
	UKismetSystemLibrary::PrintString(this, ResultMessage, true, true, ResultColor, 2.f);
#endif

	// 결과 사운드 출력
	switch (Result)
	{
	case EMiniGameResult::Success:
		if (IsValid(MiniGameSuccessSound))
		{
			UGameplayStatics::PlaySound2D(this, MiniGameSuccessSound);
		}
		break;
	case EMiniGameResult::Partial:
		if (IsValid(MiniGamePartialSound))
		{
			UGameplayStatics::PlaySound2D(this, MiniGamePartialSound);
		}
		break;
	default:
		if (IsValid(MiniGameFailSound))
		{
			UGameplayStatics::PlaySound2D(this, MiniGameFailSound);
		}
		break;
	}

	// 변신(외형, 위치, 점수)은 서버가 판정 직후 적용했고, 복제로 반영된다. (FinishServerSession)
}

/* Server */

bool UStudentMinigameComponent::CanStartServerSession(AActor* TargetActor, bool& bOutInLobby) const
{
	AStudentCharacter* Student = GetOwner<AStudentCharacter>();
	const UWorld* World = GetWorld();
	if (!IsValid(Student) || !IsValid(World) || Student->HasAuthority() == false)
	{
		return false;
	}

	// 이미 진행 중인 세션이 있으면 거부
	if (ServerSession.IsActive())
	{
		return false;
	}

	// 게임 단계: 로비, 준비, 플레이
	const ANAGameState* NAGameState = World->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return false;
	}

	if (NAGameState->IsSkillUsablePhase() == false)
	{
		return false;
	}

	bOutInLobby = NAGameState->GetGamePhase() == EGamePhase::Lobby;

	// 살아 있고, 변신하지 않은 학생만 (변신 중이면 먼저 해제해야 함)
	const ANAPlayerState* NAPlayerState = Student->GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState) || NAPlayerState->IsAlive() == false || NAPlayerState->IsDisguising())
	{
		return false;
	}

	// 변신 쿨타임 (로비에서는 쿨타임이 없다)
	if (bOutInLobby == false)
	{
		const USkillCooldownComponent* SkillCooldownComponent = Student->GetSkillCooldownComponent();
		if (!IsValid(SkillCooldownComponent) || SkillCooldownComponent->IsOnCooldown(ESkillType::Disguise))
		{
			return false;
		}
	}

	// 변신 대상
	if (!IsValid(TargetActor) || TargetActor->Implements<UDisguisableInterface>() == false)
	{
		return false;
	}

	// 변신 대상과의 거리
	const UInteractionComponent* InteractionComponent = Student->GetInteractionComponent();
	const float InteractionDistance = IsValid(InteractionComponent) ? InteractionComponent->GetInteractionDistance() : 0.f;
	const float MaxDistance = InteractionDistance + CameraDistanceTolerance;

	const FBox TargetBounds = TargetActor->GetComponentsBoundingBox();
	const double DistanceSquared = TargetBounds.IsValid
									   ? TargetBounds.ComputeSquaredDistanceToPoint(Student->GetActorLocation())
									   : FVector::DistSquared(TargetActor->GetActorLocation(), Student->GetActorLocation());
	if (DistanceSquared > FMath::Square(MaxDistance))
	{
		return false;
	}

	// 근처에 변신할 자리가 없으면(너무 좁은 곳) 거부. 자리는 변신 성공 때 다시 찾는다.
	FVector DisguiseLocation;
	FRotator DisguiseRotation;
	if (IDisguisableInterface::Execute_CanDisguise(TargetActor, Student, DisguiseLocation, DisguiseRotation) == false)
	{
		return false;
	}

	return true;
}

void UStudentMinigameComponent::FinishServerSession(EMiniGameResult Result, int32 CorrectCount)
{
	const int32 TotalCount = ServerSession.Commands.Num();
	const bool bInLobby = ServerSession.bInLobby;
	AActor* TargetActor = ServerSession.TargetActor.Get();
	UDisguiseDataAsset* TargetDataAsset = ServerSession.TargetDataAsset.Get();

	ClearServerSession();

	AStudentCharacter* Student = GetOwner<AStudentCharacter>();
	bool bDisguised = false;
	if (IsValid(Student))
	{
		if (Result == EMiniGameResult::Fail)
		{
			Student->ShowDisguiseFailurePart(TargetDataAsset);
		}
		else if (UDisguiseComponent* DisguiseComponent = Student->GetDisguiseComponent())
		{
			bDisguised = DisguiseComponent->ApplyDisguise(TargetActor, Result);
		}
	}

	// 변신했으면 변신 쿨타임을 시작한다. 로비에서는 쿨타임이 없다.
	if (bDisguised && bInLobby == false)
	{
		if (USkillCooldownComponent* SkillCooldownComponent = Student->GetSkillCooldownComponent())
		{
			SkillCooldownComponent->StartCooldown(ESkillType::Disguise, DisguiseCooldown);
		}
	}

	// 요청한 플레이어에게 결과를 알린다. 리슨 서버 호스트가 요청한 경우에는 바로 실행된다.
	ClientFinishMiniGame(Result, CorrectCount, TotalCount);
}

void UStudentMinigameComponent::HandleServerSessionExpired()
{
	if (ServerSession.IsActive() == false)
	{
		return;
	}

	// 제한시간과 여유 시간이 지나도록 제출이 없었다.
	FinishServerSession(EMiniGameResult::Fail, 0);
}

void UStudentMinigameComponent::ClearServerSession()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ServerSessionTimerHandle);
	}

	ServerSession = FServerMiniGameSession();
}
