// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerState.h"

#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"

ANAPlayerState::ANAPlayerState()
{
	bReplicates = true;
}

void ANAPlayerState::BeginPlay()
{
	Super::BeginPlay();

	// GameEventManager 초기화
	GameEventManager = GetGameInstance()->GetSubsystem<UGameEventManager>();

	// GameEventManager 유효성 검증
	checkf(
		IsValid(GameEventManager),
		TEXT("GameEventManager is invalid."));

	// GameEventManager 이벤트 바인딩
}

void ANAPlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager의 모든 이벤트 바인딩 해제

	Super::EndPlay(EndPlayReason);
}

void ANAPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerNickname);
	DOREPLIFETIME(ThisClass, RoleType);
	DOREPLIFETIME(ThisClass, bIsReady);

	DOREPLIFETIME(ThisClass, StudentScore);
	DOREPLIFETIME(ThisClass, bIsDisguising);
	DOREPLIFETIME(ThisClass, bIsAlive);
}

void ANAPlayerState::OnRep_SetPlayerNickname()
{
	GameEventManager->OnPlayerNicknameUpdated.Broadcast(this, PlayerNickname);
}

void ANAPlayerState::OnRep_SetRoleType()
{
	GameEventManager->OnPlayerRoleTypeUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::OnRep_IsReady()
{
	GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::OnRep_SetStudentScore()
{
	GameEventManager->OnPlayerStudentScoreUpdated.Broadcast(this, StudentScore);
}

void ANAPlayerState::OnRep_IsDisguising()
{
	GameEventManager->OnPlayerDisguisingStateUpdated.Broadcast(this, bIsDisguising);
}

void ANAPlayerState::OnRep_IsAlive()
{
	GameEventManager->OnPlayerAliveStateUpdated.Broadcast(this, bIsAlive);
}

void ANAPlayerState::SetPlayerNickname(const FString& NewNickname)
{
	// 서버 권한 검증
	if (!HasAuthority())
	{
		return;
	}

	// 동일한 값 변경 방지
	if (PlayerNickname == NewNickname)
	{
		return;
	}

	PlayerNickname = NewNickname;

	GameEventManager->OnPlayerNicknameUpdated.Broadcast(this, PlayerNickname);
}

void ANAPlayerState::SetRoleType(ERoleType& NewRoleType)
{
	if (!HasAuthority())
	{
		return;
	}

	if (RoleType == NewRoleType)
	{
		return;
	}

	RoleType = NewRoleType;

	GameEventManager->OnPlayerRoleTypeUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::SetReady(bool bNewReadyState)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bIsReady == bNewReadyState)
	{
		return;
	}

	bIsReady = bNewReadyState;

	GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::AddStudentScore(int32 ScoreChange)
{
	if (!HasAuthority())
	{
		return;
	}

	StudentScore += ScoreChange;

	GameEventManager->OnPlayerStudentScoreUpdated.Broadcast(this, StudentScore);
}

void ANAPlayerState::SetDisguiseScore(FName ObjectName, int32 DisguiseScore)
{
	if (!HasAuthority())
	{
		return;
	}

	int32 ScoreChange{};

	if (DisguiseScores.Contains(ObjectName))
	{
		int32 OriginScore = DisguiseScores[ObjectName];

		if (OriginScore < DisguiseScore)
		{
			ScoreChange = DisguiseScore - OriginScore;
			DisguiseScores[ObjectName] = DisguiseScore;
		}
	}
	else
	{
		DisguiseScores.Emplace(ObjectName, DisguiseScore);
	}

	if (ScoreChange > 0)
	{
		AddStudentScore(ScoreChange);
	}
}

void ANAPlayerState::SetDisguising(bool bNewDisguisingState)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("SetDisguising"));

	if (!HasAuthority())
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("No HasAuthority"));
		return;
	}

	if (bIsDisguising == bNewDisguisingState)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("Same Value"));
		return;
	}

	bIsDisguising = bNewDisguisingState;

	GameEventManager->OnPlayerDisguisingStateUpdated.Broadcast(this, bIsDisguising);
}

void ANAPlayerState::SetAlive(bool bNewAliveState)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bIsAlive == bNewAliveState)
	{
		return;
	}

	bIsAlive = bNewAliveState;

	GameEventManager->OnPlayerAliveStateUpdated.Broadcast(this, bIsAlive);
}
