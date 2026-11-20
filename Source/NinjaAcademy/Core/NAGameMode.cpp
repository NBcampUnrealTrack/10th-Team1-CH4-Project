// Copyright OneBee Studios. All rights reserved.

#include "Core/NAGameMode.h"

#include "EngineUtils.h"

#include "Algo/RandomShuffle.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/GameEndReason.h"
#include "Data/Enum/GameResult.h"
#include "Data/Enum/RoleType.h"
#include "Disguise/Spawn/DisguiseObjectSpawner.h"
#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "Engine/PlayerStartPIE.h"
#include "GameFramework/PlayerStart.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"

ANAGameMode::ANAGameMode()
{
	bUseSeamlessTravel = true;
}

UClass* ANAGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
	if (const ANAPlayerState* NAPS = InController ? InController->GetPlayerState<ANAPlayerState>() : nullptr)
	{
		if (NAPS->GetRoleType() == ERoleType::Professor && ProfessorCharacterClass)
			return ProfessorCharacterClass;
		if (NAPS->GetRoleType() == ERoleType::Student && StudentCharacterClass)
			return StudentCharacterClass;
	}
	return Super::GetDefaultPawnClassForController_Implementation(InController);
}

void ANAGameMode::HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer)
{
	if (ANAPlayerState* NAPS = NewPlayer->GetPlayerState<ANAPlayerState>())
	{
		// 로비에서 이미 정해졌다면 건드리지 않음
		if (NAPS->GetRoleType() == ERoleType::None)
		{
			bool bHasProfessor = false;
			for (APlayerState* Other : GameState->PlayerArray)
			{
				const ANAPlayerState* O = Cast<ANAPlayerState>(Other);
				if (O && O != NAPS && O->GetRoleType() == ERoleType::Professor)
				{
					bHasProfessor = true;
					break;
				}
			}
			NAPS->SetRoleType(bHasProfessor ? ERoleType::Student : ERoleType::Professor);
		}
	}

	Super::HandleStartingNewPlayer_Implementation(NewPlayer);
}

AActor* ANAGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	// Choose a player start
	APlayerStart* FoundPlayerStart{};
	UClass* PawnClass = GetDefaultPawnClassForController(Player);
	APawn* PawnToFit = PawnClass ? PawnClass->GetDefaultObject<APawn>() : nullptr;
	TArray<APlayerStart*> UnOccupiedStartPoints{};
	TArray<APlayerStart*> OccupiedStartPoints{};

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		APlayerStart* PlayerStart = *It;

		if (IsValid(PlayerStart) && PlayerStart->IsA<APlayerStartPIE>())
		{
			// Always prefer the first "Play from Here" PlayerStart, if we find one while in PIE mode
			FoundPlayerStart = PlayerStart;
			break;
		}
		else
		{
			FVector ActorLocation = PlayerStart->GetActorLocation();
			const FRotator ActorRotation = PlayerStart->GetActorRotation();

			if (!World->EncroachingBlockingGeometry(PawnToFit, ActorLocation, ActorRotation))
			{
				UnOccupiedStartPoints.Add(PlayerStart);
			}
			else if (World->FindTeleportSpot(PawnToFit, ActorLocation, ActorRotation))
			{
				OccupiedStartPoints.Add(PlayerStart);
			}
		}
	}

	if (FoundPlayerStart == nullptr)
	{
		if (UnOccupiedStartPoints.Num() > 0)
		{
			FoundPlayerStart = UnOccupiedStartPoints[FMath::RandRange(0, UnOccupiedStartPoints.Num() - 1)];
		}
		else if (OccupiedStartPoints.Num() > 0)
		{
			FoundPlayerStart = OccupiedStartPoints[FMath::RandRange(0, OccupiedStartPoints.Num() - 1)];
		}
	}

	return FoundPlayerStart;
}

bool ANAGameMode::CanSpectate_Implementation(APlayerController* Viewer, APlayerState* ViewTarget)
{
	const ANAPlayerState* NAPS = Cast<ANAPlayerState>(ViewTarget);
	return NAPS && NAPS->IsAlive() && Viewer->PlayerState != ViewTarget;
}

void ANAGameMode::PostInitializeComponents()
{
	// GameEventManager 이벤트 바인딩
	BindGameEvents();

	Super::PostInitializeComponents();
}

void ANAGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Preparation 시작
	StartPreparation();

	// 변신가능 동물,물체 스폰시작
	StartSpawnDisguiseActors();
}

void ANAGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// GameEventManager 이벤트 바인딩 해제
	UnbindGameEvents();

	Super::EndPlay(EndPlayReason);
}

void ANAGameMode::InitGameState()
{
	Super::InitGameState();

	// NAGameState 초기화
	NAGameState = GetGameState<ANAGameState>();

	if (IsValid(NAGameState) == true)
	{
		if (UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>())
		{
			// 최대 플레이어 수 반영
			NAGameState->SetMaxPlayerCount(GameSettingManager->GetMaxPlayerCount());

			// 합격 최소 점수 반영
			NAGameState->SetMinPassScore(GameSettingManager->GetMinPassScore());

			// 게임 셋팅
			NAGameState->SetEditableData(GameSettingManager->GetEditableData());
		}
	}
}

UGameEventManager* ANAGameMode::GetGameEventManager()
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

void ANAGameMode::BindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩
	GameEventManager->OnGameEndRequested.AddUObject(this, &ThisClass::HandleGameEndRequested);
	GameEventManager->OnPlayerAliveStateUpdated.AddUObject(this, &ThisClass::HandlePlayerAliveStateUpdated);
}

void ANAGameMode::UnbindGameEvents()
{
	// GameEventManager 초기화 보장
	if (IsValid(GetGameEventManager()) == false)
	{
		return;
	}

	// GameEventManager 이벤트 바인딩 해제
	GameEventManager->OnGameEndRequested.RemoveAll(this);
	GameEventManager->OnPlayerAliveStateUpdated.RemoveAll(this);
}

void ANAGameMode::StartPreparation()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Started"));

	// Preparation 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Preparation);

	// 역할 할당
	AssignPlayerRoles();

	// 게임 준비 종료 서버 시각 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const double PreparationEndServerTime = NAGameState->GetServerWorldTimeSeconds() + GameSettingManager->GetPreparationDuration();
	NAGameState->SetPreparationEndServerTime(PreparationEndServerTime);

	// Preparation 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		PreparationTimerHandle,
		this,
		&ThisClass::HandlePreparationTimerExpired,
		GameSettingManager->GetPreparationDuration(),
		false);
}

void ANAGameMode::HandlePreparationTimerExpired()
{
	UE_LOG(LogTemp, Warning, TEXT("Preparation Finished"));

	GetWorldTimerManager().ClearTimer(PreparationTimerHandle);

	StartPlayPhase();
}

void ANAGameMode::AssignPlayerRoles()
{
	// 월드의 PlayerController 배열
	TArray<ANAPlayerController*> PlayerControllers;

	// PlayerControllers 초기화
	for (FConstPlayerControllerIterator Iterator = GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		ANAPlayerController* PlayerController = Cast<ANAPlayerController>(Iterator->Get());

		if (IsValid(PlayerController) == true)
		{
			PlayerControllers.Add(PlayerController);
		}
	}

	// 랜덤 셔플
	Algo::RandomShuffle(PlayerControllers);

	// 목표 교수 수
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const int32 TargetProfessorCount = GameSettingManager->GetTargetProfessorCount();

	// 역할 할당
	for (int32 Index = 0; Index < PlayerControllers.Num(); ++Index)
	{
		ANAPlayerController* PlayerController = PlayerControllers[Index];

		// 교수 역할
		if (Index < TargetProfessorCount)
		{
			// TODO: 플레이어에 교수 역할 할당
			// ex) PlayerController->AssignPlayerRole(ERoleType::Professor)
		}
		// 학생 역할
		else
		{
			// TODO: 플레이어에 학생 역할 할당
			// ex) PlayerController->AssignPlayerRole(ERoleType::Student)
		}
	}
}

void ANAGameMode::StartPlayPhase()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Started"));

	// Play 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Play);

	// Teleport Professors to PlayerStart location
	TeleportProfessorToStartLocation();

	// 게임 플레이 종료 서버 시각 설정
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();
	const double PlayEndServerTime = NAGameState->GetServerWorldTimeSeconds() + GameSettingManager->GetPlayDuration();
	NAGameState->SetPlayEndServerTime(PlayEndServerTime);

	// Play 타이머 업데이트
	GetWorldTimerManager().SetTimer(
		PlayTimerHandle,
		this,
		&ThisClass::HandlePlayTimerExpired,
		GameSettingManager->GetPlayDuration(),
		false);
}

void ANAGameMode::TeleportProfessorToStartLocation()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	for (TActorIterator<AProfessorCharacter> It(World); It; ++It)
	{
		AProfessorCharacter* Professor = *It;
		if (!IsValid(Professor))
		{
			continue;
		}

		AController* Controller = Professor->GetController();
		if (!IsValid(Controller))
		{
			continue;
		}

		AActor* PlayerStart = ChoosePlayerStart_Implementation(Controller);
		if (!IsValid(PlayerStart))
		{
			continue;
		}

		const FVector Location = PlayerStart->GetActorLocation();
		FRotator Rotation = PlayerStart->GetActorRotation();
		Professor->TeleportTo(Location, Rotation);
	}
}

void ANAGameMode::HandlePlayTimerExpired()
{
	GetGameEventManager()->OnGameEndRequested.Broadcast(EGameEndReason::TimerExpired);
}

void ANAGameMode::HandleGameFinished()
{
	UE_LOG(LogTemp, Warning, TEXT("Game Finished"));

	GetWorldTimerManager().ClearTimer(PlayTimerHandle);
	GetWorldTimerManager().ClearTimer(PreparationTimerHandle);

	// Finished 단계 설정
	NAGameState->SetGamePhase(EGamePhase::Finished);

	// 결과 화면에 최종 점수나 생존 여부 등의 정보가 동시에 반영되도록 PlayerState를 Finished와 함께 즉시 복제
	NAGameState->ForceNetUpdate();
	for (APlayerState* PlayerState : NAGameState->PlayerArray)
	{
		if (IsValid(PlayerState))
		{
			PlayerState->ForceNetUpdate();
		}
	}

	// 모든 교수의 PlayerState
	TArray<ANAPlayerState*> ProfessorPlayerStates;

	// 교수 패배 여부 (교수 진영은 결과를 공유)
	bool bIsProfessorDefeated = false;

	// 교수의 패배 여부 확인
	for (APlayerState* PlayerState : NAGameState->PlayerArray)
	{
		ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(PlayerState);

		if (IsValid(NAPlayerState) == false)
		{
			continue;
		}

		const ERoleType RoleType = NAPlayerState->GetRoleType();

		// 학생
		if (RoleType == ERoleType::Student)
		{
			const bool bIsAlive = NAPlayerState->IsAlive();
			const int32 StudentScore = NAPlayerState->GetStudentScore();

			// 생존 실패
			if (bIsAlive == false)
			{
				NAPlayerState->SetGameResult(EGameResult::Defeat);
			}
			// 생존하였으나 최소 점수 획득 실패
			else if (IsPassingScore(StudentScore) == false)
			{
				NAPlayerState->SetGameResult(EGameResult::Defeat);
			}
			// 시험 통과
			else
			{
				NAPlayerState->SetGameResult(EGameResult::Victory);

				// 교수 패배 (통과한 학생 존재)
				bIsProfessorDefeated = true;
			}
		}
		else if (RoleType == ERoleType::Professor)
		{
			ProfessorPlayerStates.Add(NAPlayerState);
		}
	}

	// 교수의 게임 결과 처리
	for (ANAPlayerState* NAPlayerState : ProfessorPlayerStates)
	{
		NAPlayerState->SetGameResult(bIsProfessorDefeated == true
										 ? EGameResult::Defeat
										 : EGameResult::Victory);
	}

	// 결과 화면 표시 대기 시간이 지나면 모든 클라이언트에 결과 화면 표시를 알림
	if (ResultScreenDelay > 0.f)
	{
		GetWorldTimerManager().SetTimer(
			ResultScreenTimerHandle,
			this,
			&ThisClass::HandleResultScreenTimerExpired,
			ResultScreenDelay,
			false);
	}
	else
	{
		HandleResultScreenTimerExpired();
	}
}

void ANAGameMode::HandleResultScreenTimerExpired()
{
	// 모든 클라이언트에 결과 화면 표시 이벤트 송출
	NAGameState->MulticastShowResultScreen();

	// 로비 복귀 대기 시간
	float ReturnToLobbyDelay = 10.f;

	// 대기 시간이 지난 후 자동으로 로비 복귀
	GetWorldTimerManager().SetTimer(
		ReturnToLobbyTimerHandle,
		this,
		&ThisClass::ReturnToLobby,
		ReturnToLobbyDelay,
		false);

	// 결과 화면에 로비 복귀까지 남은 시간을 표시할 수 있도록 복귀 서버 시각을 알림
	NAGameState->SetReturnToLobbyServerTime(NAGameState->GetServerWorldTimeSeconds() + ReturnToLobbyDelay);
}

bool ANAGameMode::IsPassingScore(int32 Score) const
{
	UGameSettingManager* GameSettingManager = GetGameInstance()->GetSubsystem<UGameSettingManager>();

	// 합격 최소 점수
	const int32 MinPassScore = GameSettingManager->GetMinPassScore();

	return Score >= MinPassScore;
}

void ANAGameMode::ReturnToLobby()
{
	UNAAdvancedFriendsGameInstance* NAAdvancedFriendsGameInstance = GetGameInstance<UNAAdvancedFriendsGameInstance>();

	// 로비 맵 전환
	NAAdvancedFriendsGameInstance->TravelToLobby();
}

void ANAGameMode::SwitchSpectatorsWatching(const APlayerState* LostTarget)
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ANAPlayerController* NAPC = Cast<ANAPlayerController>(It->Get());
		if (!NAPC || !NAPC->IsInState(NAME_Spectating))
		{
			continue;
		}
		if (NAPC->GetSpectateTarget() != LostTarget) // 현재 관전중인 플레이어가 사망한 게 아니라면 버튼 활성화만 갱신
		{
			NAPC->JudgeCanSwitchViewTarget();
			continue;
		}

		NAPC->SwitchSpectateTarget(1); // 현재 관전중인 플레이어가 사망했다면 다음 플레이어 시점으로 넘어감
	}
}

void ANAGameMode::HandleGameEndRequested(EGameEndReason Reason)
{
	// Play 단계 확인
	if (NAGameState->GetGamePhase() != EGamePhase::Preparation &&
		NAGameState->GetGamePhase() != EGamePhase::Play)
	{
		return;
	}

	UE_LOG(
		LogTemp,
		Warning,
		TEXT("Reason: %s (%d)"),
		*UEnum::GetValueAsString(Reason),
		static_cast<int32>(Reason));

	// 종료 사유 설정 (Finished 단계와 함께 클라이언트에 전달되도록 단계 설정 전에 정함)
	NAGameState->SetGameEndReason(Reason);

	HandleGameFinished();
}

void ANAGameMode::StartSpawnDisguiseActors()
{
	GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Green, FString::Printf(TEXT("SpawnStart !")));
	TArray<ADisguiseSpawnerBase*> AreaSpawners;
	for (TActorIterator<ADisguiseSpawnerBase> It(GetWorld()); It; ++It)
	{
		ADisguiseSpawnerBase* Spawner = *It;
		const ADisguiseObjectSpawner* ObjectSpawner = Cast<ADisguiseObjectSpawner>(Spawner);
		if (ObjectSpawner && ObjectSpawner->HasObjectLayouts())
		{
			Spawner->StartSpawn();
		}
		else
		{
			AreaSpawners.Add(Spawner);
		}
	}

	// Let random-area spawns work around objects placed in authored slots.
	for (ADisguiseSpawnerBase* Spawner : AreaSpawners)
	{
		if (IsValid(Spawner))
		{
			Spawner->StartSpawn();
		}
	}
}

void ANAGameMode::HandlePlayerAliveStateUpdated(const ANAPlayerState* NAPlayerState, bool bNewAliveState)
{
	if (bNewAliveState == false)
	{
		SwitchSpectatorsWatching(NAPlayerState);
	}
}
