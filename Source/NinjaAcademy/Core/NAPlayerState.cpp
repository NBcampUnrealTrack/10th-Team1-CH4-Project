// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerState.h"

#include "EngineUtils.h"

#include "Character/NAPlayerCharacter.h"
#include "Character/ProfessorCharacter.h"
#include "Manager/GameEventManager.h"
#include "Net/UnrealNetwork.h"

ANAPlayerState::ANAPlayerState()
{
	bReplicates = true;

	DisguisePoints.Empty();
}

void ANAPlayerState::PostInitializeComponents()
{
	// GameEventManager 이벤트 바인딩
	BindGameEvents();

	Super::PostInitializeComponents();
}

void ANAPlayerState::BeginPlay()
{
	Super::BeginPlay();
}

void ANAPlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 이벤트 바인딩 해제
	UnbindGameEvents();

	Super::EndPlay(EndPlayReason);
}

void ANAPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerNickname);
	DOREPLIFETIME(ThisClass, RoleType);
	DOREPLIFETIME(ThisClass, bIsReady);
	DOREPLIFETIME(ThisClass, GameResult);

	DOREPLIFETIME(ThisClass, StudentScore);
	DOREPLIFETIME(ThisClass, bIsDisguising);
	DOREPLIFETIME(ThisClass, bIsAlive);

	DOREPLIFETIME(ThisClass, ProfessorScore);
}

void ANAPlayerState::CopyProperties(APlayerState* NewPlayerState)
{
	Super::CopyProperties(NewPlayerState);

	if (ANAPlayerState* NewNAPS = Cast<ANAPlayerState>(NewPlayerState))
	{
		NewNAPS->SetPlayerNickname(PlayerNickname);
		NewNAPS->SetRoleType(RoleType);
	}
}

void ANAPlayerState::OnRep_SetPlayerNickname()
{
	GetGameEventManager()->OnPlayerNicknameUpdated.Broadcast(this, PlayerNickname);
}

void ANAPlayerState::OnRep_SetRoleType()
{
	RefreshAllNicknameVisibility();
	// RefreshAllCharacterVisibility();
	GetGameEventManager()->OnPlayerRoleTypeUpdated.Broadcast(this, RoleType);
}

void ANAPlayerState::OnRep_SetReady()
{
	GetGameEventManager()->OnPlayerReadyStateUpdated.Broadcast(this, bIsReady);
}

void ANAPlayerState::OnRep_SetGameResult()
{
	GetGameEventManager()->OnPlayerGameResultUpdated.Broadcast(this, GameResult);
}

void ANAPlayerState::ServerSetPlayerNickname_Implementation(const FString& NewNickname)
{
	if (!HasAuthority())
	{
		return;
	}

	if (PlayerNickname == NewNickname)
	{
		return;
	}

	PlayerNickname = NewNickname;
	OnRep_SetPlayerNickname();
}

void ANAPlayerState::ServerSetRoleType_Implementation(ERoleType NewRoleType)
{
	if (!HasAuthority())
	{
		return;
	}

	/*if (RoleType == NewRoleType)
	{
		return;
	}*/

	RoleType = NewRoleType;
	OnRep_SetRoleType();
}

void ANAPlayerState::ServerSetReady_Implementation(bool bNewReadyState)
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
	OnRep_SetReady();
}

void ANAPlayerState::ServerSetGameResult_Implementation(EGameResult NewGameResult)
{
	if (!HasAuthority())
	{
		return;
	}

	if (GameResult == NewGameResult)
	{
		return;
	}

	GameResult = NewGameResult;
	OnRep_SetGameResult();
}

void ANAPlayerState::OnRep_SetStudentScore()
{
	GetGameEventManager()->OnPlayerStudentScoreUpdated.Broadcast(this, StudentScore);
}

void ANAPlayerState::OnRep_SetDisguising()
{
	GetGameEventManager()->OnPlayerDisguisingStateUpdated.Broadcast(this, bIsDisguising);
}

void ANAPlayerState::OnRep_SetAlive()
{
	GetGameEventManager()->OnPlayerAliveStateUpdated.Broadcast(this, bIsAlive);
}

void ANAPlayerState::OnRep_SetProfessorScore()
{
	GetGameEventManager()->OnPlayerProfessorScoreUpdated.Broadcast(this, ProfessorScore);
}

void ANAPlayerState::ServerSetStudentScore_Implementation(int32 NewStudentScore)
{
	if (!HasAuthority())
	{
		return;
	}

	if (StudentScore == NewStudentScore)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Emerald, TEXT("Not Updated"));
		return;
	}

	StudentScore = NewStudentScore;
	OnRep_SetStudentScore();
}

void ANAPlayerState::ServerSetDisguising_Implementation(bool bNewDisguisingState)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bIsDisguising == bNewDisguisingState)
	{
		return;
	}

	bIsDisguising = bNewDisguisingState;
	OnRep_SetDisguising();
}

void ANAPlayerState::ServerSetAlive_Implementation(bool bNewAliveState)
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
	OnRep_SetAlive();
}

void ANAPlayerState::ServerSetProfessorScore_Implementation(int32 NewProfessorScore)
{
	if (!HasAuthority())
	{
		return;
	}

	if (ProfessorScore == NewProfessorScore)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Emerald, TEXT("ProfessorScore Not Updated"));
		return;
	}

	ProfessorScore = NewProfessorScore;
	OnRep_SetProfessorScore();
}

void ANAPlayerState::SetPlayerNickname(const FString& NewNickname)
{
	// 클라이언트는 서버 응답을 기다리지 말고 로컬에 즉시 반영하고 이후 서버에서 복제된 값으로 조정
	if (HasAuthority() == false)
	{
		PlayerNickname = NewNickname;
		OnRep_SetPlayerNickname();
	}

	ServerSetPlayerNickname(NewNickname);
}

void ANAPlayerState::SetRoleType(ERoleType NewRoleType)
{
	// 클라이언트는 서버 응답을 기다리지 말고 로컬에 즉시 반영하고 이후 서버에서 복제된 값으로 조정
	/*if (HasAuthority() == false)
	{
		RoleType = NewRoleType;
		OnRep_SetRoleType();
	}*/

	if (APawn* Pawn = GetPawn())
	{
		if (ANAPlayerCharacter* Character = Cast<ANAPlayerCharacter>(Pawn))
		{
			Character->SetNicknameVisibility();
			// Character->SetCharacterVisibility();
		}
	}
	// 로컬 플레이어의 역할이 바뀐 경우에는 모든 캐릭터 재갱신
	if (APlayerController* PC = GetPlayerController(); PC && PC->IsLocalController())
	{
		for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
		{
			It->SetNicknameVisibility();
			// It->SetCharacterVisibility();
		}
	}

	ServerSetRoleType(NewRoleType);
}

void ANAPlayerState::SetReady(bool bNewReadyState)
{
	ServerSetReady(bNewReadyState);
}

void ANAPlayerState::RefreshAllNicknameVisibility()
{
	if (!IsValid(GetWorld()))
	{
		return;
	}

	for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
	{
		It->SetNicknameVisibility();
	}
}

void ANAPlayerState::RefreshAllCharacterVisibility()
{
	if (!IsValid(GetWorld()))
	{
		return;
	}

	for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
	{
		It->SetCharacterVisibility();
	}
}

void ANAPlayerState::SetAllCharacterVisibility(EGamePhase GamePhase)
{
	if (!(GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play))
	{
		return;
	}

	if (!IsValid(GetWorld()))
	{
		return;
	}

	if (GamePhase == EGamePhase::Preparation)
	{
		for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
		{
			It->SetCharacterVisibility();
		}
	}
	else if (GamePhase == EGamePhase::Play)
	{
		for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
		{
			It->ResetCharacterVisibility();
		}
	}
}

void ANAPlayerState::SetGameResult(EGameResult NewGameResult)
{
	ServerSetGameResult(NewGameResult);
}

void ANAPlayerState::AddStudentScore(int32 ScoreChange)
{
	const int32 NewStudentScore = StudentScore + ScoreChange;

	// 클라이언트는 서버 응답을 기다리지 말고 로컬에 즉시 반영하고 이후 서버에서 복제된 값으로 조정
	if (HasAuthority() == false)
	{
		StudentScore = NewStudentScore;
		OnRep_SetStudentScore();
	}

	ServerSetStudentScore(NewStudentScore);
}

void ANAPlayerState::SetDisguisePoint(FName ObjectName, int32 DisguisePoint)
{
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

void ANAPlayerState::AddProfessorScore(int32 ScoreChange)
{
	const int32 NewProfessorScore = ProfessorScore + ScoreChange;

	FString Message = FString::Printf(TEXT("Professor Score : %d, Score Change : %d"), NewProfessorScore, ScoreChange);
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Green, Message);

	// 클라이언트는 서버 응답을 기다리지 말고 로컬에 즉시 반영하고 이후 서버에서 복제된 값으로 조정
	if (HasAuthority() == false)
	{
		ProfessorScore = NewProfessorScore;
		OnRep_SetProfessorScore();
	}

	ServerSetProfessorScore(NewProfessorScore);
}

UGameEventManager* ANAPlayerState::GetGameEventManager()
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

void ANAPlayerState::BindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnGamePhaseUpdated.AddUObject(this, &ANAPlayerState::SetAllCharacterVisibility);
}

void ANAPlayerState::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제
	if (GameEventManager->OnGamePhaseUpdated.IsBound())
	{
		GameEventManager->OnGamePhaseUpdated.RemoveAll(this);
	}
}
