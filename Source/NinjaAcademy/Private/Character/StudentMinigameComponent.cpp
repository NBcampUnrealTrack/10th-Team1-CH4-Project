// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentMinigameComponent.h"

#include "Character/StudentCharacter.h"
#include "Core/NAPlayerController.h"
#include "UI/NACommandInputWidget.h"
#include "NinjaAcademy.h"

#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"

UStudentMinigameComponent::UStudentMinigameComponent()
{
	SetIsReplicatedByDefault(true);
}

void UStudentMinigameComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UStudentMinigameComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(ThisClass, TargetMiniGameCommand, COND_OwnerOnly);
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

void UStudentMinigameComponent::TryDisguise()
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
	InputMiniGameCommand.Reset();

	ServerCreateMiniGameCommand();
}

void UStudentMinigameComponent::TypeMiniGameCommand(const EMiniGameCommand InputCommand)
{
	UE_LOG(LogTemp, Warning, TEXT("Input Command: %d"), static_cast<int32>(InputCommand));
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	InputMiniGameCommand.Add(InputCommand);
	// 입력된 커맨드가 목표 커맨드와 일치하는지 확인
	if (InputMiniGameCommand.Num() <= TargetMiniGameCommand.Num())
	{
		for (int32 i = 0; i < InputMiniGameCommand.Num(); ++i)
		{
			if (InputMiniGameCommand[i] != TargetMiniGameCommand[i])
			{
				// 하나라도 일치하지 않으면 실패
				EndMiniGame(false);
				return;
			}
		}
		// 일치하면 미니게임 UI에서 해당 커맨드를 제거
		MiniGameUIInstance->PopFrontCommand();

		// 모든 커맨드가 일치하면 미니게임 성공 처리
		if (InputMiniGameCommand.Num() == TargetMiniGameCommand.Num())
		{
			EndMiniGame(true);
			return;
		}
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Abnormal Input Length"));
		InputMiniGameCommand.Reset();
	}
}

void UStudentMinigameComponent::OnRep_TargetMiniGameCommand()
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn || !OwnerPawn->IsLocallyControlled())
	{
		return;
	}

	StartMiniGame();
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

	GetWorld()->GetTimerManager().SetTimer(MiniGameTimerHandle, this, &UStudentMinigameComponent::MiniGameFailed, MiniGameDuration, false);
}

void UStudentMinigameComponent::EndMiniGame(const bool bClear)
{
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	// 미니게임 타이머가 활성화되어 있으면(제한시간 안에 성공/실패한 경우) 타이머를 정리
	GetWorld()->GetTimerManager().ClearTimer(MiniGameTimerHandle);

	if (bClear)
	{
		UKismetSystemLibrary::PrintString(this, FString(TEXT("MiniGame Success!")), true, true, FColor::Blue, 2.f);
	}
	else
	{
		UKismetSystemLibrary::PrintString(this, FString(TEXT("MiniGame Failed!")), true, true, FColor::Red, 2.f);
	}

	// 미니게임 종료
	bInMiniGame = false;
	ConvertInputToMainGame();

	// 미니게임 UI 제거
	RemoveMiniGameUI();

	TargetMiniGameCommand.Reset();
	InputMiniGameCommand.Reset();

	// TODO: 캐릭터 쪽으로 bClear 보내기
	if (bClear)
	{
		OwnerCharacter->Disguise();
	}
}

void UStudentMinigameComponent::MiniGameFailed()
{
	EndMiniGame(false);
}

void UStudentMinigameComponent::AddMiniGameUI()
{
	if (!MiniGameUIClass)
	{
		return;
	}

	if (APlayerController* PC = Cast<APlayerController>(OwnerCharacter->GetController()))
	{
		MiniGameUIInstance = CreateWidget<UNACommandInputWidget>(PC, MiniGameUIClass);
		MiniGameUIInstance->SetCommandSequence(TargetMiniGameCommand, MiniGameDuration);
		MiniGameUIInstance->AddToViewport();
	}
}

void UStudentMinigameComponent::RemoveMiniGameUI()
{
	if (IsValid(MiniGameUIInstance))
	{
		MiniGameUIInstance->RemoveFromParent();
		MiniGameUIInstance = nullptr;
	}
}

void UStudentMinigameComponent::ServerCreateMiniGameCommand_Implementation(const int32 CommandLength)
{
	TArray<EMiniGameCommand> NewCommand;

	// CommandLength 길이만큼 랜덤 커맨드 생성
	for (int32 i = 0; i < CommandLength; ++i)
	{
		int32 RandomIndex = FMath::RandRange(0, static_cast<int32>(EMiniGameCommand::ArrowRight));
		NewCommand.Add(static_cast<EMiniGameCommand>(RandomIndex));
	}

	TargetMiniGameCommand = NewCommand;

	if (OwnerCharacter->IsLocallyControlled() == true)
	{
		StartMiniGame();
	}
}
