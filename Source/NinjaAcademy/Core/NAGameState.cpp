// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameState.h"

#include "EngineUtils.h"

#include "Character/NAPlayerCharacter.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GameEndReason.h"
#include "Data/Enum/SkillType.h"
#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"

ANAGameState::ANAGameState()
{
	bReplicates = true;
}

void ANAGameState::PostInitializeComponents()
{
	// GameEventManager 이벤트 바인딩
	BindGameEvents();

	Super::PostInitializeComponents();
}

void ANAGameState::BeginPlay()
{
	Super::BeginPlay();
}

void ANAGameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindGameEvents();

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
		// 플레이어 정보
		const int32 PlayerId = NAPlayerState->GetPlayerId();
		const ERoleType RoleType = NAPlayerState->GetRoleType();

		UE_LOG(LogTemp, Warning,
			   TEXT("[AddPlayerState] PlayerId: %d, PlayerState: %s"),
			   PlayerId,
			   *GetNameSafe(NAPlayerState));

		// 플레이어 등록
		PlayerStateSet.Add(NAPlayerState);
		PlayerRoleMap.Add(NAPlayerState, RoleType);

		// 현재 플레이어 수 업데이트
		SetCurrentPlayerCount(CurrentPlayerCount + 1);

		// 준비한 플레이어 수 업데이트
		if (NAPlayerState->IsReady() == true)
		{
			SetReadyPlayerCount(ReadyPlayerCount + 1);
		}

		// 역할 수 업데이트
		switch (RoleType)
		{
		case ERoleType::Professor:
			SetProfessorCount(ProfessorCount + 1);
			break;
		case ERoleType::Student:
			SetStudentCount(StudentCount + 1);
			break;
		}

		// 남은 학생 수 업데이트
		if (RoleType == ERoleType::Student &&
			NAPlayerState->IsAlive() == true)
		{
			SetAliveStudentCount(AliveStudentCount + 1);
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
		// 플레이어 ID
		const int32 PlayerId = NAPlayerState->GetPlayerId();

		// 등록 시점의 RoleType
		const ERoleType RoleType = PlayerRoleMap.Contains(NAPlayerState) == true
									   ? PlayerRoleMap[NAPlayerState]
									   : ERoleType::None;

		// 플레이어 제거
		PlayerStateSet.Remove(NAPlayerState);
		PlayerRoleMap.Remove(NAPlayerState);

		// 현재 플레이어 수 업데이트
		SetCurrentPlayerCount(CurrentPlayerCount - 1);

		// 준비한 플레이어 수 업데이트
		if (NAPlayerState->IsReady() == true)
		{
			SetReadyPlayerCount(ReadyPlayerCount - 1);
		}

		// 역할 수 업데이트
		switch (RoleType)
		{
		case ERoleType::Professor:
			SetProfessorCount(ProfessorCount - 1);
			break;
		case ERoleType::Student:
			SetStudentCount(StudentCount - 1);
			break;
		}

		// 남은 학생 수 업데이트
		if (RoleType == ERoleType::Student &&
			NAPlayerState->IsAlive() == true)
		{
			SetAliveStudentCount(AliveStudentCount - 1);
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
	DOREPLIFETIME(ThisClass, LobbyCountdownEndServerTime);
	DOREPLIFETIME(ThisClass, PreparationEndServerTime);
	DOREPLIFETIME(ThisClass, PlayEndServerTime);
	DOREPLIFETIME(ThisClass, GameEndReason);
	DOREPLIFETIME(ThisClass, ReturnToLobbyServerTime);
	DOREPLIFETIME(ThisClass, ProfessorCount);
	DOREPLIFETIME(ThisClass, StudentCount);
	DOREPLIFETIME(ThisClass, AliveStudentCount);
	DOREPLIFETIME(ThisClass, MinPassScore);
	DOREPLIFETIME(ThisClass, NAEditableData);
}

UGameEventManager* ANAGameState::GetGameEventManager()
{
	// 기존에 캐싱된 GameEventManager 반환
	if (IsValid(GameEventManager) == true)
	{
		return GameEventManager;
	}

	// GameEventManager 초기화 시도
	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance) == true)
	{
		GameEventManager = GameInstance->GetSubsystem<UGameEventManager>();

		if (IsValid(GameEventManager) == true)
		{
			return GameEventManager;
		}
	}

	// GameEventManager 초기화 실패
	return nullptr;
}

void ANAGameState::BindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnPlayerReadyStateUpdated.AddUObject(this, &ThisClass::HandlePlayerReadyStateUpdated);
	GameEventManager->OnPlayerRoleTypeUpdated.AddUObject(this, &ThisClass::HandlePlayerRoleTypeUpdated);
	GameEventManager->OnPlayerAliveStateUpdated.AddUObject(this, &ThisClass::HandlePlayerAliveStateUpdated);
}

void ANAGameState::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제
	GameEventManager->OnPlayerReadyStateUpdated.RemoveAll(this);
	GameEventManager->OnPlayerRoleTypeUpdated.RemoveAll(this);
	GameEventManager->OnPlayerAliveStateUpdated.RemoveAll(this);
}

void ANAGameState::OnRep_GamePhase()
{
	// 준비 시간이 시작/끝났을 때 교수↔학생 충돌 무시를 이 클라이언트에서도 바로 맞춘다.
	// PlayerState::HandleGamePhaseUpdated는 로컬 PlayerState가 준비된 뒤에야 불려서, 그 전에 단계가 바뀌면 충돌 규칙이 어긋난다.
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
		{
			It->ApplyPreparationCollision();
		}
	}

	GetGameEventManager()->OnGamePhaseUpdated.Broadcast(GamePhase);
}

bool ANAGameState::IsSkillUsablePhase(ESkillType Skill) const
{
	switch (Skill)
	{
	case ESkillType::Attack:
	case ESkillType::XRay:
		// 교수 스킬은 준비 단계에 쓸 수 없다.
		return GamePhase == EGamePhase::Lobby || GamePhase == EGamePhase::Play;
	default:
		return IsSkillUsablePhase();
	}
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

	// 준비 시간 충돌 규칙(교수↔학생 이동 무시)은 서버의 이동 판정에도 필요하다.
	// PlayerState::HandleGamePhaseUpdated는 로컬 PlayerState에서만 불려서 서버에서는 동작하지 않으므로 서버가 직접 갱신한다.
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
		{
			It->ApplyPreparationCollision();
		}
	}

	GetGameEventManager()->OnGamePhaseUpdated.Broadcast(GamePhase);
}

void ANAGameState::OnRep_MaxPlayerCount()
{
	GetGameEventManager()->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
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

	GetGameEventManager()->OnMaxPlayerCountUpdated.Broadcast(MaxPlayerCount);
}

void ANAGameState::OnRep_CurrentPlayerCount()
{
	GetGameEventManager()->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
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

	GetGameEventManager()->OnCurrentPlayerCountUpdated.Broadcast(CurrentPlayerCount);
}

void ANAGameState::OnRep_ReadyPlayerCount()
{
	GetGameEventManager()->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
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

	GetGameEventManager()->OnReadyPlayerCountUpdated.Broadcast(ReadyPlayerCount);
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

	// 플레이어 ID
	const int32 PlayerId = NAPlayerState->GetPlayerId();

	// 미등록 플레이어 제외
	if (PlayerStateSet.Contains(NAPlayerState) == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("Player not assigned"));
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

void ANAGameState::OnRep_LobbyCountdownEndServerTime()
{
	GetGameEventManager()->OnLobbyCountdownEndServerTimeUpdated.Broadcast(LobbyCountdownEndServerTime);
}

void ANAGameState::SetLobbyCountdownEndServerTime(double NewLobbyCountdownEndServerTime)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (LobbyCountdownEndServerTime == NewLobbyCountdownEndServerTime)
	{
		return;
	}

	LobbyCountdownEndServerTime = FMath::Max(0.0, NewLobbyCountdownEndServerTime);

	GetGameEventManager()->OnLobbyCountdownEndServerTimeUpdated.Broadcast(LobbyCountdownEndServerTime);
}

void ANAGameState::OnRep_PreparationEndServerTime()
{
	GetGameEventManager()->OnPreparationEndServerTimeUpdated.Broadcast(PreparationEndServerTime);
}

void ANAGameState::SetPreparationEndServerTime(double NewPreparationEndServerTime)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (PreparationEndServerTime == NewPreparationEndServerTime)
	{
		return;
	}

	PreparationEndServerTime = FMath::Max(0.0, NewPreparationEndServerTime);

	GetGameEventManager()->OnPreparationEndServerTimeUpdated.Broadcast(PreparationEndServerTime);
}

void ANAGameState::OnRep_PlayEndServerTime()
{
	GetGameEventManager()->OnPlayEndServerTimeUpdated.Broadcast(PlayEndServerTime);
}

void ANAGameState::SetPlayEndServerTime(double NewPlayEndServerTime)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (PlayEndServerTime == NewPlayEndServerTime)
	{
		return;
	}

	PlayEndServerTime = FMath::Max(0.0, NewPlayEndServerTime);

	GetGameEventManager()->OnPlayEndServerTimeUpdated.Broadcast(PlayEndServerTime);
}

void ANAGameState::SetGameEndReason(EGameEndReason NewGameEndReason)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	GameEndReason = NewGameEndReason;
}

void ANAGameState::OnRep_ReturnToLobbyServerTime()
{
	GetGameEventManager()->OnReturnToLobbyServerTimeUpdated.Broadcast(ReturnToLobbyServerTime);
}

void ANAGameState::SetReturnToLobbyServerTime(double NewReturnToLobbyServerTime)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (ReturnToLobbyServerTime == NewReturnToLobbyServerTime)
	{
		return;
	}

	ReturnToLobbyServerTime = FMath::Max(0.0, NewReturnToLobbyServerTime);

	GetGameEventManager()->OnReturnToLobbyServerTimeUpdated.Broadcast(ReturnToLobbyServerTime);
}

void ANAGameState::MulticastShowResultScreen_Implementation()
{
	GetGameEventManager()->OnResultScreenRequested.Broadcast();
}

void ANAGameState::OnRep_ProfessorCount()
{
	GetGameEventManager()->OnPlayerRoleCountUpdated.Broadcast(ERoleType::Professor, ProfessorCount);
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

	GetGameEventManager()->OnPlayerRoleCountUpdated.Broadcast(ERoleType::Professor, ProfessorCount);

	if (ProfessorCount <= 0)
	{
		GetGameEventManager()->OnGameEndRequested.Broadcast(EGameEndReason::AllProfessorsEliminated);
	}
}

void ANAGameState::OnRep_StudentCount()
{
	GetGameEventManager()->OnPlayerRoleCountUpdated.Broadcast(ERoleType::Student, StudentCount);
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

	GetGameEventManager()->OnPlayerRoleCountUpdated.Broadcast(ERoleType::Student, StudentCount);
}

void ANAGameState::HandlePlayerRoleTypeUpdated(const ANAPlayerState* NAPlayerState, ERoleType NewPlayerRole)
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

	// 미등록 플레이어 제외
	if (PlayerStateSet.Contains(NAPlayerState) == false)
	{
		return;
	}

	// 이전 RoleType
	const ERoleType OldPlayerRole = PlayerRoleMap[NAPlayerState];

	// 동일한 값 변경 방지
	if (OldPlayerRole == NewPlayerRole)
	{
		return;
	}

	// 역할 업데이트
	PlayerRoleMap[NAPlayerState] = NewPlayerRole;

	// 생존 여부
	const bool bIsAlive = NAPlayerState->IsAlive();

	// 이전 역할 수 감소
	switch (OldPlayerRole)
	{
	case ERoleType::Professor:
		SetProfessorCount(ProfessorCount - 1);
		break;
	case ERoleType::Student:
		SetStudentCount(StudentCount - 1);
		if (bIsAlive == true)
		{
			SetAliveStudentCount(AliveStudentCount - 1);
		}
		break;
	}

	// 새 역할 수 증가
	switch (NewPlayerRole)
	{
	case ERoleType::Professor:
		SetProfessorCount(ProfessorCount + 1);
		break;
	case ERoleType::Student:
		SetStudentCount(StudentCount + 1);
		if (bIsAlive == true)
		{
			SetAliveStudentCount(AliveStudentCount + 1);
		}
		break;
	}
}

void ANAGameState::OnRep_AliveStudentCount()
{
	GetGameEventManager()->OnAliveStudentCountUpdated.Broadcast(AliveStudentCount);
}

void ANAGameState::SetAliveStudentCount(int32 NewAliveStudentCount)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (AliveStudentCount == NewAliveStudentCount)
	{
		return;
	}

	AliveStudentCount = NewAliveStudentCount;

	GetGameEventManager()->OnAliveStudentCountUpdated.Broadcast(AliveStudentCount);

	if (AliveStudentCount <= 0)
	{
		GetGameEventManager()->OnGameEndRequested.Broadcast(EGameEndReason::AllStudentsEliminated);
	}
}

void ANAGameState::HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState)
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

	// 미등록 플레이어 제외
	if (PlayerStateSet.Contains(NAPlayerState) == false)
	{
		return;
	}

	// RoleType
	const ERoleType RoleType = NAPlayerState->GetRoleType();

	if (RoleType == ERoleType::Student)
	{
		if (bNewAliveState == true)
		{
			SetAliveStudentCount(AliveStudentCount + 1);
		}
		else
		{
			SetAliveStudentCount(AliveStudentCount - 1);
		}
	}
}

void ANAGameState::OnRep_MinPassScore()
{
	GetGameEventManager()->OnMinPassScoreUpdated.Broadcast(MinPassScore);
}

void ANAGameState::SetMinPassScore(int32 NewMinPassScore)
{
	// 서버 권한 검증
	if (HasAuthority() == false)
	{
		return;
	}

	// 동일한 값 변경 방지
	if (MinPassScore == NewMinPassScore)
	{
		return;
	}

	MinPassScore = FMath::Max(0, NewMinPassScore);

	GetGameEventManager()->OnMinPassScoreUpdated.Broadcast(MinPassScore);
}

void ANAGameState::MulticastByakuganUsed_Implementation(ANAPlayerState* ProfessorPlayerState)
{
	GetGameEventManager()->OnByakuganUsed.Broadcast(ProfessorPlayerState);
}

void ANAGameState::SetEditableData(const FNAEditableData& NewData)
{
	if (HasAuthority() == false)
	{
		return;
	}

	NAEditableData = NewData;
	ForceNetUpdate();

	OnRep_EditableData();
}

void ANAGameState::OnRep_EditableData()
{
	// 설정 값은 서버(GameMode)만 사용 → 클라이언트는 UI 표시용으로만 받음
	GetGameEventManager()->OnEditableDataUpdated.Broadcast(NAEditableData);
}
