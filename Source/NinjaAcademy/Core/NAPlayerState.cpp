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
	UGameInstance* GI = GetGameInstance();
	if (UGameEventManager* Mgr = GI ? GI->GetSubsystem<UGameEventManager>() : nullptr)
	{
		Mgr->OnPlayerRoleTypeUpdated.Broadcast(this, RoleType);
	}
	//GameEventManager->OnPlayerRoleTypeUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::OnRep_IsReady()
{
	GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::ServerSetPlayerNickname_Implementation(const FString& NewNickname)
{
	PlayerNickname = NewNickname;
	OnRep_SetPlayerNickname();
}

void ANAPlayerState::ServerSetRoleType_Implementation(ERoleType NewRoleType)
{
	RoleType = NewRoleType;
	OnRep_SetRoleType();
}

void ANAPlayerState::ServerIsReady_Implementation(bool bNewReadyState)
{
	bIsReady = bNewReadyState;
	OnRep_IsReady();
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

void ANAPlayerState::ServerSetStudentScore_Implementation(int32 NewStudentScore)
{
	StudentScore = NewStudentScore;
	OnRep_SetStudentScore();
}

void ANAPlayerState::ServerIsDisguising_Implementation(bool bNewDisguisingState)
{
	bIsDisguising = bNewDisguisingState;
	OnRep_IsDisguising();
}

void ANAPlayerState::ServerIsAlive_Implementation(bool bNewAliveState)
{
	bIsAlive = bNewAliveState;
	OnRep_IsAlive();
}

void ANAPlayerState::SetPlayerNickname(const FString& NewNickname)
{
	ServerSetPlayerNickname(NewNickname);
}

void ANAPlayerState::SetRoleType(ERoleType NewRoleType)
{
	ServerSetRoleType(NewRoleType);
}

void ANAPlayerState::SetReady(bool bNewReadyState)
{
	ServerIsReady(bNewReadyState);
}

void ANAPlayerState::AddStudentScore(int32 ScoreChange)
{
	ServerSetStudentScore(StudentScore + ScoreChange);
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
	ServerIsDisguising(bNewDisguisingState);
}

void ANAPlayerState::SetAlive(bool bNewAliveState)
{
	ServerIsAlive(bNewAliveState);
}
