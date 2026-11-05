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

	DOREPLIFETIME(ThisClass, RoleType);
	DOREPLIFETIME(ThisClass, bIsReady);
	DOREPLIFETIME(ThisClass, bIsDead);
	DOREPLIFETIME(ThisClass, TotalScore);
}

void ANAPlayerState::OnRep_RoleType()
{
	GameEventManager->OnPlayerRoleUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::SetPlayerRole(ERoleType NewRoleType)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (RoleType == NewRoleType)
	{
		return;
	}

	RoleType = NewRoleType;

	GameEventManager->OnPlayerRoleUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::OnRep_IsReady()
{
	GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::SetReady(bool bNewReadyState)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (bIsReady == bNewReadyState)
	{
		return;
	}

	bIsReady = bNewReadyState;

	GameEventManager->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::OnRep_IsDead()
{
	GameEventManager->OnPlayerDeadStateUpdated.Broadcast(this, bIsDead);
}

void ANAPlayerState::SetDead(bool bNewDeadState)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (bIsDead == bNewDeadState)
	{
		return;
	}

	bIsDead = bNewDeadState;

	GameEventManager->OnPlayerDeadStateUpdated.Broadcast(this, bIsDead);
}

void ANAPlayerState::OnRep_TotalScore()
{
	GameEventManager->OnPlayerTotalScoreUpdated.Broadcast(this, TotalScore);
}

void ANAPlayerState::SetTotalScore(int NewTotalScore)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (TotalScore == NewTotalScore)
	{
		return;
	}

	TotalScore = NewTotalScore;

	GameEventManager->OnPlayerTotalScoreUpdated.Broadcast(this, TotalScore);
}
