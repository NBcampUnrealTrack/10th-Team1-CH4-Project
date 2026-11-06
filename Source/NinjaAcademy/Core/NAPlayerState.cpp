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

void ANAPlayerState::CopyProperties(APlayerState* NewPlayerState)
{
	Super::CopyProperties(NewPlayerState);

	if (ANAPlayerState* NewNAPS = Cast<ANAPlayerState>(NewPlayerState))
	{
		NewNAPS->PlayerNickname = PlayerNickname;
		NewNAPS->RoleType = RoleType;
	}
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

void ANAPlayerState::OnRep_SetReady()
{
	UGameInstance* GI = GetGameInstance();
	if (UGameEventManager* Mgr = GI ? GI->GetSubsystem<UGameEventManager>() : nullptr)
	{
		Mgr->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
	}
	//GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::ServerSetPlayerNickname_Implementation(const FString& NewNickname)
{
	if (PlayerNickname == NewNickname)
	{
		return;
	}

	PlayerNickname = NewNickname;
	OnRep_SetPlayerNickname();
}

void ANAPlayerState::ServerSetRoleType_Implementation(ERoleType NewRoleType)
{
	if (RoleType == NewRoleType)
	{
		return;
	}

	RoleType = NewRoleType;
	OnRep_SetRoleType();
}

void ANAPlayerState::ServerSetReady_Implementation(bool bNewReadyState)
{
	if (bIsReady == bNewReadyState)
	{
		return;
	}

	bIsReady = bNewReadyState;
	OnRep_SetReady();
}

void ANAPlayerState::OnRep_SetStudentScore()
{
	GameEventManager->OnPlayerStudentScoreUpdated.Broadcast(this, StudentScore);
}

void ANAPlayerState::OnRep_SetDisguising()
{
	GameEventManager->OnPlayerDisguisingStateUpdated.Broadcast(this, bIsDisguising);
}

void ANAPlayerState::OnRep_SetAlive()
{
	GameEventManager->OnPlayerAliveStateUpdated.Broadcast(this, bIsAlive);
}

void ANAPlayerState::ServerSetStudentScore_Implementation(int32 NewStudentScore)
{
	if (StudentScore == NewStudentScore)
	{
		return;
	}

	StudentScore = NewStudentScore;
	OnRep_SetStudentScore();
}

void ANAPlayerState::ServerSetDisguising_Implementation(bool bNewDisguisingState)
{
	if (bIsDisguising == bNewDisguisingState)
	{
		return;
	}

	bIsDisguising = bNewDisguisingState;
	OnRep_SetDisguising();
}

void ANAPlayerState::ServerSetAlive_Implementation(bool bNewAliveState)
{
	if (bIsAlive == bNewAliveState)
	{
		return;
	}

	bIsAlive = bNewAliveState;
	OnRep_SetAlive();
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
	ServerSetReady(bNewReadyState);
}

void ANAPlayerState::AddStudentScore(int32 ScoreChange)
{
	ServerSetStudentScore(StudentScore + ScoreChange);
}

void ANAPlayerState::SetDisguiseScore(FName ObjectName, int32 DisguisePoint)
{
	if (!HasAuthority())
	{
		return;
	}

	int32 PointChange{};

	if (DisguisePoints.Contains(ObjectName))
	{
		int32 OriginPoint = DisguisePoints[ObjectName];

		if (OriginPoint < DisguisePoint)
		{
			PointChange = DisguisePoint - OriginPoint;
			DisguisePoints[ObjectName] = DisguisePoint;
		}
	}
	else
	{
		PointChange = DisguisePoint;
		DisguisePoints.Emplace(ObjectName, DisguisePoint);
	}

	if (PointChange > 0)
	{
		AddStudentScore(PointChange);
	}

	FString Message = FString::Printf(TEXT("Earn Point : %d, Total Score : %d"), PointChange, StudentScore);
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Magenta, Message);
}

void ANAPlayerState::SetDisguising(bool bNewDisguisingState)
{
	ServerSetDisguising(bNewDisguisingState);
}

void ANAPlayerState::SetAlive(bool bNewAliveState)
{
	ServerSetAlive(bNewAliveState);
}
