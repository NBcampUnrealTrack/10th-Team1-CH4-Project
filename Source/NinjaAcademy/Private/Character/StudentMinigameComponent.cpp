// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentMinigameComponent.h"

#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Character/StudentCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/NAPlayerController.h"
#include "Data/Enum/GamePhase.h"
#include "Data/Enum/MiniGameResult.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "UI/NACommandInputWidget.h"
#include "UI/NAUIManagerSubsystem.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FName HandSealSlot(TEXT("HandSeal"));
constexpr float HandSealBlendIn = 0.10f;
constexpr float HandSealReleaseBlendIn = 0.02f;
constexpr float HandSealBlendOut = 0.12f;
// The first seven frames at 60 fps open the hands and close the same seal again.
constexpr float HandSealResealTime = 7.f / 60.f;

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

	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Up(
		TEXT("/Game/MeshyImports/StudentNinja/HandSeals/AS_Seal_TwinBlade"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Down(
		TEXT("/Game/MeshyImports/StudentNinja/HandSeals/AS_Seal_DownFang"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Left(
		TEXT("/Game/MeshyImports/StudentNinja/HandSeals/AS_Seal_FingerKnot"));
	static ConstructorHelpers::FObjectFinderOptional<UAnimSequence> Right(
		TEXT("/Game/MeshyImports/StudentNinja/HandSeals/AS_Seal_TriangleGate"));
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> Contact(
		TEXT("/Game/Fab/Interface_And_Item_Sounds/WAV/Click_03"));
	static ConstructorHelpers::FObjectFinderOptional<UParticleSystem> FinishEffect(
		TEXT("/Game/Fab/Realistic_Starter_VFX_Pack_Vol2/Particles/Explosion/P_Explosion_Smoke"));

	HandSeals.Add(EMiniGameCommand::ArrowUp, Up.Get());
	HandSeals.Add(EMiniGameCommand::ArrowDown, Down.Get());
	HandSeals.Add(EMiniGameCommand::ArrowLeft, Left.Get());
	HandSeals.Add(EMiniGameCommand::ArrowRight, Right.Get());
	HandSealContactSound = Contact.Get();
	HandSealFinishEffect = FinishEffect.Get();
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
			MaxCommandLength = GameSettingManager->GetStudentMaxCommandLength();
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

	// 폰이 파괴되거나 레벨이 바뀔 때 미니게임 UI와 타이머가 남지 않도록 하는 안전망
	CancelMiniGame();

	Super::EndPlay(EndPlayReason);
}

void UStudentMinigameComponent::SetOwner(AStudentCharacter* Owner)
{
	if (!IsValid(Owner))
	{
		return;
	}

	OwnerCharacter = Owner;

	SetSetting();
}

void UStudentMinigameComponent::SetSetting()
{
	// TODO: 학생 캐릭터로 교체
	OwnerController = OwnerCharacter && OwnerCharacter->GetController() ? Cast<ANAPlayerController>(OwnerCharacter->GetController()) : nullptr;
}

void UStudentMinigameComponent::ConvertInputToMiniGame()
{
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

void UStudentMinigameComponent::TryDisguise(const int32 CommandLength)
{
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	// 이미 미니게임이 진행 중이면 아무 동작도 하지 않음
	if (bInMiniGame == true)
	{
		return;
	}

	bInMiniGame = true;

	ConvertInputToMiniGame();

	TargetMiniGameCommand.Reset();
	CurrentCommandIndex = 0;
	CorrectCommandCount = 0;

	ServerCreateMiniGameCommand(CommandLength);
}

void UStudentMinigameComponent::TypeMiniGameCommand(const EMiniGameCommand InputCommand)
{
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	// 서버가 만든 커맨드가 아직 도착하지 않았거나, 이미 모든 커맨드를 처리한 뒤의 입력은 무시한다.
	if (PendingMiniGameResult.IsSet() || !TargetMiniGameCommand.IsValidIndex(CurrentCommandIndex))
	{
		return;
	}

	// 맞든 틀리든 이 커맨드는 처리된 것으로 보고 다음 커맨드로 넘어간다. 맞힌 경우에만 정답 수가 오른다.
	if (InputCommand == TargetMiniGameCommand[CurrentCommandIndex])
	{
		++CorrectCommandCount;
	}
	++CurrentCommandIndex;
	PlayHandSeal(InputCommand);

	// 처리한 커맨드를 미니게임 UI에서 제거 (정답/오답 구분 없이 동일)
	if (UNACommandInputWidget* CommandInput = MiniGameUIInstance.Get())
	{
		CommandInput->PopFrontCommand();
	}

	// 모든 커맨드를 처리하면 제한시간을 기다리지 않고 바로 끝낸다.
	if (CurrentCommandIndex == TargetMiniGameCommand.Num())
	{
		EndMiniGame();
	}
}

void UStudentMinigameComponent::PlayHandSeal(EMiniGameCommand InputCommand)
{
	USkeletalMeshComponent* Mesh = OwnerCharacter->GetMesh();
	UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
	UAnimSequence* Sequence = HandSeals.FindRef(InputCommand);
	if (!AnimInstance || !Sequence || !Mesh->GetSkeletalMeshAsset() ||
		Mesh->GetSkeletalMeshAsset()->GetSkeleton() != Sequence->GetSkeleton())
	{
		return;
	}

	UAnimMontage* PreviousMontage = HandSealMontage.Get();
	const bool bRepeat = PreviousMontage && PreviousMontage->GetFirstAnimReference() == Sequence &&
		AnimInstance->Montage_IsActive(PreviousMontage);
	FMontageBlendSettings BlendIn(bRepeat ? HandSealReleaseBlendIn : HandSealBlendIn);
	BlendIn.BlendMode = EMontageBlendMode::Inertialization;

	UAnimMontage* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage_WithBlendSettings(
		Sequence, HandSealSlot, BlendIn, FMontageBlendSettings(HandSealBlendOut));
	if (!Montage)
	{
		return;
	}

	Montage->bEnableAutoBlendOut = false;
	const float StartTime = bRepeat ? 0.f : HandSealResealTime;
	if (AnimInstance->Montage_PlayWithBlendSettings(Montage, BlendIn, 1.f,
		EMontagePlayReturnType::MontageLength, StartTime, false) > 0.f)
	{
		HandSealMontage = Montage;
		GetWorld()->GetTimerManager().SetTimer(HandSealContactTimer, this,
			&UStudentMinigameComponent::PlayHandSealContact, bRepeat ? HandSealResealTime : HandSealBlendIn);
	}
}

void UStudentMinigameComponent::PlayHandSealContact()
{
	if (HandSealContactSound && IsValid(OwnerCharacter) && OwnerCharacter->IsLocallyControlled())
	{
		UGameplayStatics::PlaySound2D(this, HandSealContactSound, 0.45f);
	}
	if (PendingMiniGameResult.IsSet())
	{
		FinishMiniGame(PendingMiniGameResult.GetValue());
	}
}

void UStudentMinigameComponent::StopHandSeal()
{
	UAnimMontage* Montage = HandSealMontage.Get();
	HandSealMontage.Reset();
	if (Montage && IsValid(OwnerCharacter))
	{
		if (UAnimInstance* AnimInstance = OwnerCharacter->GetMesh()->GetAnimInstance())
		{
			AnimInstance->Montage_Stop(HandSealBlendOut, Montage);
		}
	}
}

void UStudentMinigameComponent::StartMiniGame()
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
	AddMiniGameUI();

	// 제한시간이 끝나면 그때까지 맞힌 개수로 결과를 판정한다.
	GetWorld()->GetTimerManager().SetTimer(MiniGameTimerHandle, this, &UStudentMinigameComponent::EndMiniGame, MiniGameDuration, false);
}

void UStudentMinigameComponent::EndMiniGame()
{
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	// 아래에서 값을 초기화하기 전에, 맞힌 개수로 결과를 판정한다.
	const int32 TotalCommandCount = TargetMiniGameCommand.Num();
	const EMiniGameResult Result = EvaluateMiniGameResult(CorrectCommandCount, TotalCommandCount);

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

	const FString ResultMessage = FString::Printf(TEXT("MiniGame %s! (%d/%d)"), ResultText, CorrectCommandCount, TotalCommandCount);
	UKismetSystemLibrary::PrintString(this, ResultMessage, true, true, ResultColor, 2.f);

	// 손이 마지막 수인에 닿는 순간에 맞춰 변신한다.
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(MiniGameTimerHandle);
	if (Timers.TimerExists(HandSealContactTimer))
	{
		PendingMiniGameResult = Result;
		return;
	}

	FinishMiniGame(Result);
}

void UStudentMinigameComponent::FinishMiniGame(EMiniGameResult Result)
{
	if (!IsValid(OwnerCharacter) || !OwnerCharacter->IsLocallyControlled())
	{
		ResetMiniGameState();
		return;
	}

	const bool bPlayEffect = HandSealMontage.IsValid();

	ConvertInputToMainGame();

	ResetMiniGameState();

	// Fail이면 변신하지 않는다. Partial과 Success만 변신하고, 결과는 변신 점수 계산에 쓰인다.
	if (Result != EMiniGameResult::Fail)
	{
		if (bPlayEffect && HandSealFinishEffect)
		{
			const FVector Chest = OwnerCharacter->GetMesh()->GetSocketLocation(TEXT("Spine02"));
			UGameplayStatics::SpawnEmitterAtLocation(this, HandSealFinishEffect, Chest,
				FRotator::ZeroRotator, FVector(0.4f));
		}
		OwnerCharacter->Disguise(Result);
	}
}

void UStudentMinigameComponent::CancelMiniGame(const bool bRestoreInput)
{
	// 미니게임은 조종하는 로컬 클라이언트에서만 진행되므로, 진행 여부는 bInMiniGame으로 판단한다.
	// 탈락 시점에는 컨트롤러가 이미 폰에서 떨어졌을 수 있어 IsLocallyControlled()로는 판별할 수 없다.
	if (bInMiniGame == false)
	{
		return;
	}

	// 폰이 계속 유지되는 경우(플레이어의 취소)에만 입력 매핑을 메인게임으로 되돌린다.
	// 탈락하면 관전 전환이 입력 매핑을 새로 구성하므로, 되돌리면 관전자에게 이동·시점 입력이 다시 붙는다.
	if (bRestoreInput)
	{
		ConvertInputToMainGame();
	}

	ResetMiniGameState();
}

void UStudentMinigameComponent::HandleGamePhaseUpdated(const EGamePhase GamePhase)
{
	// 미니게임은 준비·플레이 단계에서만 진행한다. UIManager가 미니게임 UI를 닫는 기준과 같다.
	if (GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play)
	{
		return;
	}

	// 그 밖의 단계(예: Finished)로 넘어갈 때 중단하지 않으면 타이머가 끝나는 순간 결과 화면 뒤에서 변신이 실행될 수 있다.
	// 이 경우 폰은 그대로 유지되므로 입력 매핑도 메인게임으로 되돌린다.
	// 되돌리지 않으면 이동 입력 무시(SetIgnoreMoveInput)가 컨트롤러에 남는데,
	// 레벨 이동은 심리스 트래블이라 컨트롤러가 유지되어 다음 레벨에서도 이동할 수 없게 될 수 있다.
	// 진행 중이 아니거나 로컬 플레이어의 폰이 아니면 CancelMiniGame이 바로 반환한다.
	CancelMiniGame(true);
}

void UStudentMinigameComponent::ResetMiniGameState()
{
	// EndPlay 중에도 불릴 수 있으므로 월드가 있을 때만 타이머를 정리한다.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(MiniGameTimerHandle);
		World->GetTimerManager().ClearTimer(HandSealContactTimer);
	}
	PendingMiniGameResult.Reset();
	StopHandSeal();

	bInMiniGame = false;

	// 미니게임 UI 제거
	RemoveMiniGameUI();

	TargetMiniGameCommand.Reset();
	CurrentCommandIndex = 0;
	CorrectCommandCount = 0;
}

void UStudentMinigameComponent::AddMiniGameUI()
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

	CommandInput->SetCommandSequence(TargetMiniGameCommand, MiniGameDuration);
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

UNAUIManagerSubsystem* UStudentMinigameComponent::FindUIManager() const
{
	// 폰의 컨트롤러 → LocalPlayer → 서브시스템 순서로 찾는다.
	// 리슨 서버 호스트에서 다른 플레이어의 컨트롤러는 LocalPlayer가 없으므로 nullptr를 반환한다.
	// 캐싱된 OwnerCharacter는 초기화 시점에 의존하므로, 오너는 사용할 때 GetOwner()로 얻는다.
	const APawn* OwnerPawn = GetOwner<APawn>();
	const APlayerController* PC = IsValid(OwnerPawn) ? OwnerPawn->GetController<APlayerController>() : nullptr;
	const ULocalPlayer* LocalPlayer = IsValid(PC) ? PC->GetLocalPlayer() : nullptr;

	return IsValid(LocalPlayer) ? LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>() : nullptr;
}

void UStudentMinigameComponent::ServerCreateMiniGameCommand_Implementation(const int32 CommandLength)
{
	TArray<EMiniGameCommand> NewCommand;

	// 클라이언트가 보낸 값을 그대로 쓰지 않고 허용 범위로 제한한다.
	const int32 ClampedLength = FMath::Clamp(CommandLength, 1, MaxCommandLength);

	// ClampedLength 길이만큼 랜덤 커맨드 생성
	for (int32 i = 0; i < ClampedLength; ++i)
	{
		int32 RandomIndex = FMath::RandRange(0, static_cast<int32>(EMiniGameCommand::ArrowRight));
		NewCommand.Add(static_cast<EMiniGameCommand>(RandomIndex));
	}

	// 미니게임을 요청한 플레이어에게만 전달한다. 리슨 서버 호스트가 요청한 경우에는 로컬에서 바로 실행된다.
	ClientStartMiniGame(NewCommand);
}

void UStudentMinigameComponent::ClientStartMiniGame_Implementation(const TArray<EMiniGameCommand>& NewCommand)
{
	// RPC가 도착하기 전에 조종 권한을 잃은 경우(예: 수리검에 맞아 탈락)에는 미니게임을 시작하지 않는다.
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	// 요청 후 RPC가 도착하기 전에 미니게임이 중단된 경우(CancelMiniGame)에는 시작하지 않는다.
	// 이 가드가 없으면 닫을 방법이 없는 UI가 새로 뜬다.
	if (bInMiniGame == false)
	{
		return;
	}

	TargetMiniGameCommand = NewCommand;
	CurrentCommandIndex = 0;
	CorrectCommandCount = 0;

	StartMiniGame();
}
