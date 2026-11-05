// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameState.h"

#include "Core/NAPlayerState.h"
#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"

ANAGameState::ANAGameState()
{
	bReplicates = true;
}

void ANAGameState::PostInitializeComponents()
{
	// GameInstance 초기화
	UGameInstance* GameInstance = GetGameInstance();

	// GameInstance 유효성 검증
	if (IsValid(GameInstance) == true)
	{
		// GameEventManager 초기화
		GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();

		// GameEventManager 유효성 검증
		if (IsValid(GameEventManager) == true)
		{
			// GameEventManager 이벤트 바인딩
			GameEventManager->OnPlayerReadyStateUpdated.AddUObject(this, &ThisClass::HandlePlayerReadyStateUpdated);
			GameEventManager->OnPlayerRoleUpdated.AddUObject(this, &ThisClass::HandlePlayerRoleUpdated);
			GameEventManager->OnPlayerDeadStateUpdated.AddUObject(this, &ThisClass::HandlePlayerDeadStateUpdated);
		}
	}

	Super::PostInitializeComponents();
}

void ANAGameState::BeginPlay()
{
	Super::BeginPlay();
}

void ANAGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 유효성 검증
	if (IsValid(GameEventManager) == true)
	{
		// GameEventManager 이벤트 바인딩 해제
		GameEventManager->OnPlayerReadyStateUpdated.RemoveAll(this);
		GameEventManager->OnPlayerRoleUpdated.RemoveAll(this);
		GameEventManager->OnPlayerDeadStateUpdated.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ANAGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);

	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// NAPlayerState 초기화
	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(PlayerState);

	if (IsValid(NAPlayerState) == true)
	{
		// 현재 플레이어 수 업데이트
		SetCurrentPlayerCount(CurrentPlayerCount + 1);

		// 준비한 플레이어 수 업데이트
		if (NAPlayerState->IsReady() == true)
		{
			SetReadyPlayerCount(ReadyPlayerCount + 1);
		}

		// 플레이어 ID & PlayerRole
		const int32 PlayerId = NAPlayerState->GetPlayerId();
		const EPlayerRole PlayerRole = NAPlayerState->GetPlayerRole();

		// PlayerRoleMap 업데이트
		if (PlayerRoleMap.Contains(PlayerId) == true)
		{
			PlayerRoleMap[PlayerId] = PlayerRole;
		}
		else
		{
			PlayerRoleMap.Add(PlayerId, PlayerRole);
		}

		// 역할 수 업데이트
		switch (PlayerRole)
		{
		case EPlayerRole::Professor:
			SetProfessorCount(ProfessorCount + 1);
			break;
		case EPlayerRole::Student:
			SetStudentCount(StudentCount + 1);
			break;
		}

		// 남은 학생 수 업데이트
		if (PlayerRole == EPlayerRole::Student &&
			NAPlayerState->IsDead() == false)
		{
			SetRemainingStudentCount(RemainingStudentCount + 1);
		}
	}
}

void ANAGameState::RemovePlayerState(APlayerState* PlayerState)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		Super::RemovePlayerState(PlayerState);
		return;
	}

	// NAPlayerState 초기화
	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(PlayerState);

	if (IsValid(NAPlayerState) == true)
	{
		// 현재 플레이어 수 업데이트
		SetCurrentPlayerCount(CurrentPlayerCount - 1);

		// 준비한 플레이어 수 업데이트
		if (NAPlayerState->IsReady() == true)
		{
			SetReadyPlayerCount(ReadyPlayerCount - 1);
		}

		// 플레이어 ID & PlayerRole
		const int32 PlayerId = NAPlayerState->GetPlayerId();
		const EPlayerRole PlayerRole = NAPlayerState->GetPlayerRole();

		// PlayerRoleMap 업데이트
		if (PlayerRoleMap.Contains(PlayerId) == true)
		{
			PlayerRoleMap.Remove(PlayerId);
		}

		// 역할 수 업데이트
		switch (PlayerRole)
		{
		case EPlayerRole::Professor:
			SetProfessorCount(ProfessorCount - 1);
			break;
		case EPlayerRole::Student:
			SetStudentCount(StudentCount - 1);
			break;
		}

		// 남은 학생 수 업데이트
		if (PlayerRole == EPlayerRole::Student &&
			NAPlayerState->IsDead() == false)
		{
			SetRemainingStudentCount(RemainingStudentCount - 1);
		}
	}

	Super::RemovePlayerState(PlayerState);
}

void ANAGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, GamePhase);
	DOREPLIFETIME(ThisClass, MaxPlayerCount);
	DOREPLIFETIME(ThisClass, CurrentPlayerCount);
	DOREPLIFETIME(ThisClass, ReadyPlayerCount);
	DOREPLIFETIME(ThisClass, LobbyCountdownTimeRemaining);
	DOREPLIFETIME(ThisClass, PreparationTimeRemaining);
	DOREPLIFETIME(ThisClass, GameTimeRemaining);
	DOREPLIFETIME(ThisClass, ProfessorCount);
	DOREPLIFETIME(ThisClass, StudentCount);
	DOREPLIFETIME(ThisClass, RemainingStudentCount);
}

void ANAGameState::OnRep_GamePhase()
{
	GameEventManager->OnGamePhaseUpdated.Broadcast(GamePhase);
}

void ANAGameState::SetGamePhase(EGamePhase NewGamePhase)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (GamePhase == NewGamePhase)
	{
		return;
	}

	GamePhase = NewGamePhase;

	GameEventManager->OnGamePhaseUpdated.Broadcast(GamePhase);
}

void ANAGameState::OnRep_MaxPlayerCount()
{
	GameEventManager->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
}

void ANAGameState::SetMaxPlayerCount(int32 NewMaxPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (MaxPlayerCount == NewMaxPlayerCount)
	{
		return;
	}

	MaxPlayerCount = FMath::Max(0, NewMaxPlayerCount);

	GameEventManager->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
}

void ANAGameState::OnRep_CurrentPlayerCount()
{
	GameEventManager->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
}

void ANAGameState::SetCurrentPlayerCount(int32 NewCurrentPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (CurrentPlayerCount == NewCurrentPlayerCount)
	{
		return;
	}

	CurrentPlayerCount = FMath::Max(0, NewCurrentPlayerCount);

	GameEventManager->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
}

void ANAGameState::OnRep_ReadyPlayerCount()
{
	GameEventManager->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
}

void ANAGameState::SetReadyPlayerCount(int32 NewReadyPlayerCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (ReadyPlayerCount == NewReadyPlayerCount)
	{
		return;
	}

	ReadyPlayerCount = FMath::Max(0, NewReadyPlayerCount);

	GameEventManager->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
}

void ANAGameState::HandlePlayerReadyStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewReadyState)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// NAPlayerState 유효성 검증
	if (IsValid(NAPlayerState) == false)
	{
		return;
	}

	// 현재 GamePhase 확인 - Lobby일 때만 준비 상태 변경 가능
	if (GamePhase != EGamePhase::Lobby)
	{
		return;
	}

	const int32 NewReadyPlayerCount = ReadyPlayerCount + (bNewReadyState ? 1 : -1);

	SetReadyPlayerCount(NewReadyPlayerCount);
}

void ANAGameState::OnRep_LobbyCountdownTimeRemaining()
{
	GameEventManager->OnLobbyCountdownTimeRemainingUpdated.Broadcast(LobbyCountdownTimeRemaining);
}

void ANAGameState::SetLobbyCountdownTimeRemaining(float NewLobbyCountdownTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (LobbyCountdownTimeRemaining == NewLobbyCountdownTimeRemaining)
	{
		return;
	}

	LobbyCountdownTimeRemaining = FMath::Max(0.f, NewLobbyCountdownTimeRemaining);

	GameEventManager->OnLobbyCountdownTimeRemainingUpdated.Broadcast(LobbyCountdownTimeRemaining);
}

void ANAGameState::OnRep_PreparationTimeRemaining()
{
	GameEventManager->OnPreparationTimeRemainingUpdated.Broadcast(PreparationTimeRemaining);
}

void ANAGameState::SetPreparationTimeRemaining(float NewPreparationTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (PreparationTimeRemaining == NewPreparationTimeRemaining)
	{
		return;
	}

	PreparationTimeRemaining = FMath::Max(0.f, NewPreparationTimeRemaining);

	GameEventManager->OnPreparationTimeRemainingUpdated.Broadcast(PreparationTimeRemaining);
}

void ANAGameState::OnRep_GameTimeRemaining()
{
	GameEventManager->OnGameTimeRemainingUpdated.Broadcast(GameTimeRemaining);
}

void ANAGameState::SetGameTimeRemaining(float NewGameTimeRemaining)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (GameTimeRemaining == NewGameTimeRemaining)
	{
		return;
	}

	GameTimeRemaining = FMath::Max(0.f, NewGameTimeRemaining);

	GameEventManager->OnGameTimeRemainingUpdated.Broadcast(GameTimeRemaining);
}

void ANAGameState::OnRep_ProfessorCount()
{
	GameEventManager->OnPlayerRoleCountUpdated.Broadcast(EPlayerRole::Professor, ProfessorCount);
}

void ANAGameState::SetProfessorCount(int32 NewProfessorCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (ProfessorCount == NewProfessorCount)
	{
		return;
	}

	ProfessorCount = NewProfessorCount;

	GameEventManager->OnPlayerRoleCountUpdated.Broadcast(EPlayerRole::Professor, ProfessorCount);
}

void ANAGameState::OnRep_StudentCount()
{
	GameEventManager->OnPlayerRoleCountUpdated.Broadcast(EPlayerRole::Student, StudentCount);
}

void ANAGameState::SetStudentCount(int32 NewStudentCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (StudentCount == NewStudentCount)
	{
		return;
	}

	StudentCount = NewStudentCount;

	GameEventManager->OnPlayerRoleCountUpdated.Broadcast(EPlayerRole::Student, StudentCount);
}

void ANAGameState::HandlePlayerRoleUpdated(const ANAPlayerState* NAPlayerState, EPlayerRole NewPlayerRole)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// NAPlayerState 유효성 검증
	if (IsValid(NAPlayerState) == false)
	{
		return;
	}

	// 플레이어 ID
	const int32 PlayerId = NAPlayerState->GetPlayerId();

	if (PlayerRoleMap.Contains(PlayerId) == false)
	{
		PlayerRoleMap.Add(PlayerId, EPlayerRole::None);
	}

	// 이전 PlayerRole
	const EPlayerRole OldPlayerRole = PlayerRoleMap[PlayerId];

	// 동일한 값 변경 방지
	if (OldPlayerRole == NewPlayerRole)
	{
		return;
	}

	// 역할 업데이트
	PlayerRoleMap[PlayerId] = NewPlayerRole;

	// 역할 수 업데이트 - 이전 PlayerRole 수 감소
	switch (OldPlayerRole)
	{
	case EPlayerRole::Professor:
		SetProfessorCount(ProfessorCount - 1);
		break;
	case EPlayerRole::Student:
		SetStudentCount(StudentCount - 1);
		break;
	}

	// 역할 수 업데이트 - 새 PlayerRole 수 증가
	switch (NewPlayerRole)
	{
	case EPlayerRole::Professor:
		SetProfessorCount(ProfessorCount + 1);
		break;
	case EPlayerRole::Student:
		SetStudentCount(StudentCount + 1);
		break;
	}
}

void ANAGameState::OnRep_RemainingStudentCount()
{
	GameEventManager->OnRemainingStudentCountUpdated.Broadcast(RemainingStudentCount);
}

void ANAGameState::SetRemainingStudentCount(int32 NewRemainingStudentCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (RemainingStudentCount == NewRemainingStudentCount)
	{
		return;
	}

	RemainingStudentCount = NewRemainingStudentCount;

	GameEventManager->OnRemainingStudentCountUpdated.Broadcast(RemainingStudentCount);
}

void ANAGameState::HandlePlayerDeadStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewDeadState)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// NAPlayerState 유효성 검증
	if (IsValid(NAPlayerState) == false)
	{
		return;
	}

	// PlayerRole
	const EPlayerRole PlayerRole = NAPlayerState->GetPlayerRole();

	if (PlayerRole == EPlayerRole::Student)
	{
		if (bNewDeadState == true)
		{
			SetRemainingStudentCount(RemainingStudentCount - 1);
		}
		else
		{
			SetRemainingStudentCount(RemainingStudentCount + 1);
		}
	}
}
