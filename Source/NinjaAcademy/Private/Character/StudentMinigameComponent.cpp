// Copyright OneBee Studios. All rights reserved.


#include "Character/StudentMinigameComponent.h"

#include "NinjaAcademy.h"

#include "GameFramework/Character.h"
#include "Net/UnrealNetwork.h"

UStudentMinigameComponent::UStudentMinigameComponent()
{
	SetIsReplicatedByDefault(true);
}

void UStudentMinigameComponent::BeginPlay()
{
	Super::BeginPlay();

	// TODO: 학생 캐릭터로 교체
	OwnerCharacter = Cast<ACharacter>(GetOwner());
	OwnerController = OwnerCharacter ? OwnerCharacter->GetController() : nullptr;
}

void UStudentMinigameComponent::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, TargetMiniGameCommand);
}

void UStudentMinigameComponent::TryDisguise()
{
	if (OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	ServerCreateMiniGameCommand();
}

void UStudentMinigameComponent::TypeMiniGameCommand(const EMiniGameCommand InputCommand)
{
}

void UStudentMinigameComponent::OnRep_TargetMiniGameCommand()
{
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

	UE_LOG(LogTemp, Warning, TEXT("MiniGame Command: %s"), *LogText);
	
	// 캐싱되어있던 커맨드 초기화
	TargetMiniGameCommand.Reset();
	InputMiniGameCommand.Reset();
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
}
