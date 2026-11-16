// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerState.h"

#include "EngineUtils.h"

#include "Character/NAPlayerCharacter.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NAGameState.h"
#include "Core/NALobbyGameMode.h"
#include "Core/NANicknameRule.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "Manager/GameEventManager.h"
#include "Manager/SaveManager.h"
#include "Net/UnrealNetwork.h"
#include "Save/NASaveGame.h"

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

	if (IsValid(GetGameEventManager()) == true)
	{
		GameEventManager->OnPlayerStateReady.Broadcast(this);
	}

	// 서버에서 원격 클라이언트의 PlayerState에는 세이브를 적용하지 않음
	// 리슨 서버의 세이브(호스트 닉네임)가 접속한 클라이언트에 덮어써지는 것을 방지
	// 원격 클라이언트의 닉네임은 Seamless Travel 시 CopyProperties, 최초 접속 시 ClientInitialize에서 전달됨
	const APlayerController* OwningController = Cast<APlayerController>(GetOwner());
	const bool bIsRemotePlayerOnServer =
		HasAuthority() == true &&
		(IsValid(OwningController) == false || OwningController->IsLocalController() == false);

	// 로드된 세이브 적용
	if (bIsRemotePlayerOnServer == false)
	{
		ApplyLoadedSaveGame();
	}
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

void ANAPlayerState::PostNetInit()
{
	Super::PostNetInit();

	if (IsValid(GetGameEventManager()) == true)
	{
		GameEventManager->OnPlayerStateReady.Broadcast(this);
	}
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

		UWorld* DestinationWorld = NewNAPS->GetWorld();
		if (!IsValid(DestinationWorld))
		{
			return;
		}

		bool bTravelToLobby = DestinationWorld && IsValid(DestinationWorld->GetAuthGameMode<ANALobbyGameMode>());

		if (!bTravelToLobby)
		{
			NewNAPS->SetRoleType(RoleType);
		}
	}
}

void ANAPlayerState::ClientInitialize(AController* C)
{
	// Super에서 Owner가 설정되어 이후부터 Server RPC 전송 가능
	Super::ClientInitialize(C);

	// 클라이언트가 가진 자신의 닉네임을 서버에 전달
	// PostInitializeComponents 시점에는 Owner가 없어 Server RPC가 전달되지 않으므로 여기서 다시 동기화
	SetPlayerNickname(PlayerNickname);
}

void ANAPlayerState::ApplyLoadedSaveGame()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (USaveManager* SaveManager = GameInstance->GetSubsystem<USaveManager>())
		{
			const UNASaveGame* SaveGame = SaveManager->GetSaveGame();

			if (!IsValid(SaveGame))
			{
				return;
			}

			const FPlayerData& PlayerData = SaveGame->PlayerData;
			SetPlayerNickname(PlayerData.Nickname);
		}
	}
}

void ANAPlayerState::OnRep_SetPlayerNickname()
{
	GetGameEventManager()->OnPlayerNicknameUpdated.Broadcast(this, PlayerNickname);
}

void ANAPlayerState::OnRep_SetRoleType()
{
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

	// 클라이언트 UI 제한은 RPC로 우회할 수 있어서 서버에서도 같은 규칙을 적용
	const FString Sanitized = NANicknameRule::Sanitize(GetGameInstance(), NewNickname);
	if (Sanitized.IsEmpty() || PlayerNickname == Sanitized)
	{
		return;
	}

	PlayerNickname = Sanitized;
	OnRep_SetPlayerNickname();
	ForceNetUpdate(); // 다음 갱신 틱을 기다리지 않고 바로 복제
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
	ForceNetUpdate(); // 다음 갱신 틱을 기다리지 않고 바로 복제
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

	ServerSetRoleType(NewRoleType);
}

void ANAPlayerState::SetReady(bool bNewReadyState)
{
	ServerSetReady(bNewReadyState);
}

// void ANAPlayerState::RefreshAllCharacterVisibility()
//{
//	if (!IsValid(GetWorld()))
//	{
//		return;
//	}
//
//	for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
//	{
//		It->SetCharacterVisibility();
//	}
// }

// void ANAPlayerState::SetAllCharacterVisibility(EGamePhase GamePhase)
//{
//	if (!(GamePhase == EGamePhase::Preparation || GamePhase == EGamePhase::Play))
//	{
//		return;
//	}
//
//	if (!IsValid(GetWorld()))
//	{
//		return;
//	}
//
//	if (GamePhase == EGamePhase::Preparation)
//	{
//		for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
//		{
//			It->SetCharacterVisibility();
//		}
//	}
//	else if (GamePhase == EGamePhase::Play)
//	{
//		for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
//		{
//			It->ResetCharacterVisibility();
//		}
//	}
// }

void ANAPlayerState::SetGameResult(EGameResult NewGameResult)
{
	ServerSetGameResult(NewGameResult);
}

const ANAPlayerState* ANAPlayerState::GetLocalViewerPlayerState(const UWorld* World)
{
	if (!IsValid(GEngine) || !IsValid(World))
	{
		return nullptr;
	}

	APlayerController* LocalPlayerController = GEngine->GetFirstLocalPlayerController(World);
	if (!IsValid(LocalPlayerController))
	{
		return nullptr;
	}

	ANAPlayerState* LocalPlayerState = LocalPlayerController->GetPlayerState<ANAPlayerState>();
	if (!IsValid(LocalPlayerState))
	{
		return nullptr;
	}

	return LocalPlayerState;
}

bool ANAPlayerState::ShouldHideNickname(ERoleType ViewerRole, ERoleType TargetRole)
{
	if (ViewerRole == ERoleType::Professor && TargetRole == ERoleType::Student)
	{
		return true;
	}

	return false;
}

void ANAPlayerState::RefreshAllNicknameVisibility() const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
	{
		It->SetCharacterVisibility();
		// It->RefreshNicknameVisibility();
	}
}

void ANAPlayerState::HandlePlayerRoleTypeUpdated(const ANAPlayerState* UpdatedPlayerState, ERoleType NewRoleType)
{
	if (!IsValid(UpdatedPlayerState))
	{
		return;
	}

	// 로컬 Player State에서만 처리
	if (!IsValid(GetWorld()) || this != GetLocalViewerPlayerState(GetWorld()))
	{
		return;
	}

	// 본인 역할이 바뀌었을 때
	if (UpdatedPlayerState == this)
	{
		RefreshAllNicknameVisibility();
		return;
	}

	// 다른 플레이어의 역할이 바뀌었을 때
	// 다른 플레이어의 폰이 아직 없으면 후에 폰 쪽 BeginPlay / OnRep_PlayerState / PossessedBy에서 처리됨
	APawn* TargetPawn = UpdatedPlayerState->GetPawn();
	if (!IsValid(TargetPawn))
	{
		return;
	}

	ANAPlayerCharacter* TargetCharacter = Cast<ANAPlayerCharacter>(TargetPawn);
	if (!IsValid(TargetCharacter))
	{
		return;
	}

	TargetCharacter->SetCharacterVisibility();
	// TargetCharacter->RefreshNicknameVisibility();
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
	GameEventManager->OnPlayerRoleTypeUpdated.AddUObject(this, &ANAPlayerState::HandlePlayerRoleTypeUpdated);
	// GameEventManager->OnGamePhaseUpdated.AddUObject(this, &ANAPlayerState::SetAllCharacterVisibility);
}

void ANAPlayerState::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제 (바인딩한 이벤트는 모두 RemoveAll)
	GameEventManager->OnPlayerRoleTypeUpdated.RemoveAll(this);
	// GameEventManager->OnGamePhaseUpdated.RemoveAll(this);
}
