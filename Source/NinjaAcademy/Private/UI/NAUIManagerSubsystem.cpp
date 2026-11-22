// Copyright OneBee Studios. All rights reserved.

#include "UI/NAUIManagerSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Character/StudentCharacter.h"
#include "Core/NAAdvancedFriendsGameInstance.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/DataAsset/NAUIDataAsset.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Sound/SoundBase.h"
#include "UI/NACommandInputWidget.h"
#include "UI/NADisguiseListWidget.h"
#include "UI/NAGameEndBannerWidget.h"
#include "UI/NAGameSettingWidget.h"
#include "UI/NAPhaseStartBannerWidget.h"
#include "UI/NAResultGrade.h"
#include "UI/NASettingsMenuWidget.h"
#include "UI/NASpectatorPanelWidget.h"

namespace
{
// UI Only 모드로 전환할 때 플레이어 컨트롤러에 남아 있는 이전 게임플레이 입력을 정리함
void ResetGameplayInput(APlayerController* PlayerController)
{
	ANAPlayerController* NAPlayerController = Cast<ANAPlayerController>(PlayerController);
	if (IsValid(NAPlayerController))
	{
		NAPlayerController->ResetGameplayInput();
	}
}
} // namespace

void UNAUIManagerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameInstance* GameInstance = GetLocalPlayer()->GetGameInstance())
	{
		if (const UNAAdvancedFriendsGameInstance* NAGameInstance = Cast<UNAAdvancedFriendsGameInstance>(GameInstance))
		{
			UIDataAsset = NAGameInstance->GetUIDataAsset();
		}

		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnGamePhaseUpdated.AddUObject(this, &ThisClass::HandleGamePhaseUpdated);
			Events->OnByakuganUsed.AddUObject(this, &ThisClass::HandleByakuganUsed);
			Events->OnPlayerRoleTypeUpdated.AddUObject(this, &ThisClass::HandlePlayerRoleTypeUpdated);
			Events->OnResultScreenRequested.AddUObject(this, &ThisClass::RefreshMatchResults);
			const auto RefreshOpenResults = [this](const ANAPlayerState*, auto)
			{
				if (Cast<UNAResultWidget>(CurrentScreen.Get()))
				{
					RefreshMatchResults();
				}
			};
			Events->OnPlayerProfessorScoreUpdated.AddWeakLambda(this, RefreshOpenResults);
			Events->OnPlayerStudentScoreUpdated.AddWeakLambda(this, RefreshOpenResults);
			Events->OnPlayerAliveStateUpdated.AddWeakLambda(this, RefreshOpenResults);
		}
	}
}

void UNAUIManagerSubsystem::Deinitialize()
{
	if (UGameInstance* GameInstance = GetLocalPlayer()->GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnGamePhaseUpdated.RemoveAll(this);
			Events->OnByakuganUsed.RemoveAll(this);
			Events->OnPlayerRoleTypeUpdated.RemoveAll(this);
			Events->OnResultScreenRequested.RemoveAll(this);
			Events->OnPlayerProfessorScoreUpdated.RemoveAll(this);
			Events->OnPlayerStudentScoreUpdated.RemoveAll(this);
			Events->OnPlayerAliveStateUpdated.RemoveAll(this);
		}
	}

	HideDisguiseList();
	HideCommandInput();
	HideGameEndBanner();
	HidePhaseStartBanner();
	Super::Deinitialize();
}

void UNAUIManagerSubsystem::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);
	HideDisguiseList();
	HideCommandInput();
	HideGameEndBanner();
	HidePhaseStartBanner();

	if (NewPlayerController)
	{
		if (const ANAGameState* GameState = NewPlayerController->GetWorld()->GetGameState<ANAGameState>())
		{
			HandleGamePhaseUpdated(GameState->GetGamePhase());
		}
	}
}

void UNAUIManagerSubsystem::HandleGamePhaseUpdated(EGamePhase Phase)
{
	// 게임 진행 단계에서만 쓰는 UI는 다른 단계로 넘어갈 때 닫는다.
	if (Phase != EGamePhase::Preparation && Phase != EGamePhase::Play)
	{
		HideDisguiseList();

		// 커맨드 입력 UI(변신 미니게임)는 로비에서도 쓴다.
		if (Phase != EGamePhase::Lobby)
		{
			HideCommandInput();
		}
	}

	// "시험 종료!" 배너는 Finished 단계에서만 쓴다.
	if (Phase != EGamePhase::Finished)
	{
		HideGameEndBanner();
	}

	// 단계 시작 안내 배너는 준비/시험 단계에서만 쓴다.
	if (Phase != EGamePhase::Preparation && Phase != EGamePhase::Play)
	{
		HidePhaseStartBanner();
	}

	switch (Phase)
	{
	case EGamePhase::MainMenu:
		HideHUD();
		HideSpectatorPanel();
		ShowMainMenu();
		break;
	case EGamePhase::Lobby:
		if (Cast<UNAResultWidget>(CurrentScreen.Get()))
		{
			CloseCurrentScreen();
		}
		ShowHUD(UIDataAsset->LobbyHUDClass.LoadSynchronous());
		HideSpectatorPanel();
		break;
	case EGamePhase::Preparation:
	case EGamePhase::Play:
		// 준비 단계부터 게임 HUD 표시
		ShowHUD(UIDataAsset->GameHUDClass.LoadSynchronous());
		ShowPhaseStartBanner(Phase);
		break;
	case EGamePhase::Finished:
		// 결과 화면은 서버의 결과 화면 표시 이벤트(OnResultScreenRequested)를 받을 때만 띄우고,
		// 그 전까지는 "시험 종료!" 배너를 표시한다.
		ShowGameEndBanner();
		break;
	default:
		break;
	}
}

void UNAUIManagerSubsystem::RefreshMatchResults()
{
	const UWorld* World = GetWorld();
	const ANAGameState* GameState = World ? World->GetGameState<ANAGameState>() : nullptr;
	if (!GameState)
	{
		return;
	}

	// 서버(ANAGameMode::HandleGameFinished)와 같은 기준으로 결과를 정리한다.
	// 학생: 적발 = 불합격(적발), 생존 + 합격 점수 이상 = 합격, 그 외 = 불합격(점수 부족)
	// 교수: 합격한 학생이 한 명도 없으면 교수 팀 승리
	const ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const APlayerController* LocalPC = LocalPlayer ? LocalPlayer->GetPlayerController(World) : nullptr;
	const APlayerState* LocalPlayerState = LocalPC ? LocalPC->PlayerState.Get() : nullptr;
	const int32 MinPassScore = GameState->GetMinPassScore();

	TArray<const ANAPlayerState*> StudentStates;
	TArray<FNAProfessorResult> Professors;
	for (const APlayerState* PlayerState : GameState->PlayerArray)
	{
		const ANAPlayerState* Participant = Cast<ANAPlayerState>(PlayerState);
		if (!IsValid(Participant))
		{
			continue;
		}

		switch (Participant->GetRoleType())
		{
		case ERoleType::Student:
			StudentStates.Add(Participant);
			break;
		case ERoleType::Professor:
		{
			FNAProfessorResult& Professor = Professors.AddDefaulted_GetRef();
			Professor.Nickname = FText::FromString(Participant->GetNickname());
			Professor.SubduedCount = Participant->GetProfessorScore();
			Professor.bIsLocalPlayer = Participant == LocalPlayerState;
			break;
		}
		default:
			break;
		}
	}

	// 생존 학생을 점수 순으로 먼저, 적발된 학생은 뒤에 둔다.
	StudentStates.Sort([](const ANAPlayerState& Left, const ANAPlayerState& Right)
					   {
		if (Left.IsAlive() != Right.IsAlive())
		{
			return Left.IsAlive();
		}
		if (Left.GetStudentScore() != Right.GetStudentScore())
		{
			return Left.GetStudentScore() > Right.GetStudentScore();
		}
		return Left.GetPlayerId() < Right.GetPlayerId(); });

	bool bProfessorWon = true;
	TArray<FNAStudentResult> Students;
	Students.Reserve(StudentStates.Num());
	for (const ANAPlayerState* StudentState : StudentStates)
	{
		FNAStudentResult& Student = Students.AddDefaulted_GetRef();
		Student.Nickname = FText::FromString(StudentState->GetNickname());
		Student.Score = StudentState->GetStudentScore();
		Student.bIsLocalPlayer = StudentState == LocalPlayerState;

		if (!StudentState->IsAlive())
		{
			Student.Outcome = ENAStudentOutcome::Caught;
		}
		else if (Student.Score >= MinPassScore)
		{
			Student.Outcome = ENAStudentOutcome::Passed;
			bProfessorWon = false;
		}
		else
		{
			Student.Outcome = ENAStudentOutcome::LowScore;
		}
	}

	// 판정이 모두 정해진 뒤 합격자 순위로 성적을 매긴다.
	NAResultGrade::AssignStudentGrades(Students);

	if (UNAResultWidget* ExistingResult = Cast<UNAResultWidget>(CurrentScreen.Get()))
	{
		ExistingResult->SetResults(bProfessorWon, Students, Professors);
		return;
	}

	// 결과 화면 표시
	ShowMatchResults(bProfessorWon, Students, Professors);

	// 관전자 패널 숨기기
	HideSpectatorPanel();
}

UUserWidget* UNAUIManagerSubsystem::ShowMainMenu()
{
	UClass* WidgetClass = UIDataAsset->MainMenuClass.LoadSynchronous();

	// 이미 메인 메뉴가 떠 있으면 다시 만들지 않는다
	if (IsValid(CurrentScreen) && CurrentScreen->GetClass() == WidgetClass &&
		CurrentScreen->IsInViewport())
	{
		return CurrentScreen.Get();
	}

	return ShowScreen(WidgetClass);
}

UUserWidget* UNAUIManagerSubsystem::ShowHostMenu()
{
	return ShowScreen(UIDataAsset->HostMenuClass.LoadSynchronous());
}

UUserWidget* UNAUIManagerSubsystem::ShowFindMenu()
{
	return ShowScreen(UIDataAsset->FindMenuClass.LoadSynchronous());
}

UUserWidget* UNAUIManagerSubsystem::ShowJoinMenu()
{
	return ShowPopup(UIDataAsset->JoinMenuClass.LoadSynchronous());
}

UUserWidget* UNAUIManagerSubsystem::ShowEscMenu()
{
	return ShowPopup(UIDataAsset->EscMenuClass.LoadSynchronous());
}

UUserWidget* UNAUIManagerSubsystem::ShowSettingsMenu()
{
	// 이미 설정 메뉴가 떠 있으면 그대로 둔다
	if (IsValid(CurrentPopup) && CurrentPopup->IsA<UNASettingsMenuWidget>())
	{
		return CurrentPopup.Get();
	}

	// ShowPopup이 기존 팝업을 지우기 전에 클래스를 받아 둔다
	const TSubclassOf<UUserWidget> PreviousPopupClass = IsValid(CurrentPopup) ? CurrentPopup->GetClass() : nullptr;

	UUserWidget* SettingsMenu = ShowPopup(UIDataAsset->SettingsMenuClass.LoadSynchronous());

	// 설정 메뉴가 실제로 떴을 때만 이전 팝업을 기억한다 (실패하면 기존 팝업이 그대로 남아 있음)
	if (IsValid(SettingsMenu))
	{
		PopupClassBeforeSettings = PreviousPopupClass;
	}

	return SettingsMenu;
}

void UNAUIManagerSubsystem::CloseSettingsMenu()
{
	const TSubclassOf<UUserWidget> PreviousPopupClass = PopupClassBeforeSettings;
	PopupClassBeforeSettings = nullptr;

	// ESC 메뉴 등에서 열었으면 그 팝업으로 돌아가고, 아니면(메인 메뉴) 팝업만 닫는다
	if (PreviousPopupClass)
	{
		ShowPopup(PreviousPopupClass);
	}
	else
	{
		ClosePopup();
	}
}

void UNAUIManagerSubsystem::ShowDisguiseList()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (!PC || !Cast<AStudentCharacter>(PC->GetPawn()))
	{
		return;
	}

	if (IsValid(CurrentDisguiseList) && CurrentDisguiseList->GetOwningPlayer() == PC &&
		CurrentDisguiseList->IsInViewport())
	{
		CurrentDisguiseList->RefreshDisguiseList();
		return;
	}

	HideDisguiseList();
	if (UClass* WidgetClass = UIDataAsset->DisguiseListClass.LoadSynchronous())
	{
		UNADisguiseListWidget* Widget = CreateWidget<UNADisguiseListWidget>(PC, WidgetClass);
		if (Widget && Widget->AddToPlayerScreen(ToZOrder(ENAUILayer::DisguiseList)))
		{
			CurrentDisguiseList = Widget;
		}
	}
}

void UNAUIManagerSubsystem::HideDisguiseList()
{
	if (IsValid(CurrentDisguiseList))
	{
		CurrentDisguiseList->RemoveFromParent();
	}
	CurrentDisguiseList = nullptr;
}

UNAResultWidget* UNAUIManagerSubsystem::ShowMatchResults(
	bool bProfessorWon,
	const TArray<FNAStudentResult>& Students,
	const TArray<FNAProfessorResult>& Professors)
{
	UClass* WidgetClass = UIDataAsset->ResultScreenClass.LoadSynchronous();
	if (!WidgetClass)
	{
		return nullptr;
	}

	ClosePopup();
	UNAResultWidget* Result = Cast<UNAResultWidget>(ShowScreen(WidgetClass));
	if (Result)
	{
		HideHUD();
		HideCommandInput();
		HideGameEndBanner();
		Result->SetResults(bProfessorWon, Students, Professors);
	}
	return Result;
}

// 새로운 화면 표시
UUserWidget* UNAUIManagerSubsystem::ShowScreen(
	TSubclassOf<UUserWidget> WidgetClass)
{
	// 팝업이 열려 있으면 화면 전환 차단 // WBP로도 전환 막음. 2중으로 막음.
	if (IsValid(CurrentPopup))
	{
		return nullptr;
	}

	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("UI WidgetClass is null"));
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!LocalPlayer)
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		UE_LOG(LogTemp, Warning, TEXT("UI PlayerController is invalid"));
		return nullptr;
	}

	UUserWidget* NewScreen =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewScreen))
	{
		return nullptr;
	}

	// 아래는 적용 프로세스에 대한 주석
	// 새 위젯을 먼저 표시하고 성공 여부 확인
	if (!NewScreen->AddToPlayerScreen(ToZOrder(ENAUILayer::Screen)))
	{
		return nullptr;
	}

	// 기존 화면 제거
	if (IsValid(CurrentScreen))
	{
		CurrentScreen->RemoveFromParent();
	}

	// 새 화면 저장
	CurrentScreen = NewScreen;

	// UI 전용 입력 모드
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(NewScreen->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(
		EMouseLockMode::DoNotLock);

	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;

	ResetGameplayInput(PC);

	UE_LOG(LogTemp, Log, TEXT("UI Screen Changed"));

	return CurrentScreen.Get();
}

// 현재 화면 닫기
void UNAUIManagerSubsystem::CloseCurrentScreen()
{
	if (IsValid(CurrentScreen))
	{
		CurrentScreen->RemoveFromParent();
	}

	CurrentScreen = nullptr;

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	APlayerController* PC = LocalPlayer
								? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld())
								: nullptr;

	if (IsValid(PC))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

// 새로운 HUD 표시
UUserWidget* UNAUIManagerSubsystem::ShowHUD(
	TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	if (IsValid(CurrentHUD) && CurrentHUD->GetClass() == WidgetClass &&
		CurrentHUD->GetOwningPlayer() == PC && CurrentHUD->IsInViewport())
	{
		return CurrentHUD.Get();
	}

	UUserWidget* NewHUD =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewHUD))
	{
		return nullptr;
	}

	if (!NewHUD->AddToPlayerScreen(ToZOrder(ENAUILayer::HUD)))
	{
		return nullptr;
	}

	if (IsValid(CurrentHUD))
	{
		CurrentHUD->RemoveFromParent();
	}

	CurrentHUD = NewHUD;

	return CurrentHUD.Get();
}

// 현재 HUD 숨기기
void UNAUIManagerSubsystem::HideHUD()
{
	if (IsValid(CurrentHUD))
	{
		CurrentHUD->RemoveFromParent();
	}

	CurrentHUD = nullptr;
}

// 커맨드 입력 UI 표시
UNACommandInputWidget* UNAUIManagerSubsystem::ShowCommandInput()
{
	UClass* WidgetClass = UIDataAsset->CommandInputClass.LoadSynchronous();

	if (!WidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("CommandInput WidgetClass is null"));
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	UNACommandInputWidget* NewCommandInput =
		CreateWidget<UNACommandInputWidget>(PC, WidgetClass);

	if (!IsValid(NewCommandInput))
	{
		return nullptr;
	}

	// HUD보다 앞에 표시
	if (!NewCommandInput->AddToPlayerScreen(ToZOrder(ENAUILayer::CommandInput)))
	{
		return nullptr;
	}

	// 기존 커맨드창 제거
	if (IsValid(CurrentCommandInput))
	{
		CurrentCommandInput->RemoveFromParent();
	}

	// 새 커맨드창 저장
	CurrentCommandInput = NewCommandInput;

	return CurrentCommandInput.Get();
}

// 관전 패널 표시
UUserWidget* UNAUIManagerSubsystem::ShowSpectatorPanel()
{
	if (!UIDataAsset->SpectatorPanelClass)
	{
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC = LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	if (IsValid(CurrentSpectatorPanel) && CurrentSpectatorPanel->GetOwningPlayer() == PC &&
		CurrentSpectatorPanel->IsInViewport())
	{
		return CurrentSpectatorPanel.Get();
	}

	HideSpectatorPanel();
	if (UClass* WidgetClass = UIDataAsset->SpectatorPanelClass.LoadSynchronous())
	{
		UNASpectatorPanelWidget* Widget = CreateWidget<UNASpectatorPanelWidget>(PC, WidgetClass);
		if (Widget && Widget->AddToPlayerScreen(ToZOrder(ENAUILayer::SpectatorPanel)))
		{
			CurrentSpectatorPanel = Widget;

			// 입력모드 설정
			FInputModeGameAndUI InputMode;
			InputMode.SetHideCursorDuringCapture(false);
			PC->SetInputMode(InputMode);
			PC->bShowMouseCursor = true;

			return CurrentSpectatorPanel.Get();
		}
	}
	return nullptr;
}

// 커맨드 입력창 숨기기
void UNAUIManagerSubsystem::HideCommandInput()
{
	if (IsValid(CurrentCommandInput))
	{
		CurrentCommandInput->RemoveFromParent();
	}

	CurrentCommandInput = nullptr;
}

// 관전 패널 숨기기
void UNAUIManagerSubsystem::HideSpectatorPanel()
{
	if (IsValid(CurrentSpectatorPanel))
	{
		CurrentSpectatorPanel->RemoveFromParent();
	}
	CurrentSpectatorPanel = nullptr;
}

// 새로운 Popup 표시
UUserWidget* UNAUIManagerSubsystem::ShowPopup(
	TSubclassOf<UUserWidget> WidgetClass)
{
	if (!WidgetClass)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("WidgetClass not exist"));
		return nullptr;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return nullptr;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return nullptr;
	}

	UUserWidget* NewPopup =
		CreateWidget<UUserWidget>(PC, WidgetClass);

	if (!IsValid(NewPopup))
	{
		return nullptr;
	}

	// 기존 화면보다 앞에 팝업 표시
	if (!NewPopup->AddToPlayerScreen(ToZOrder(ENAUILayer::Popup)))
	{
		return nullptr;
	}

	// 기존 팝업 제거
	if (IsValid(CurrentPopup))
	{
		CurrentPopup->RemoveFromParent();
	}

	// 새 팝업 저장
	CurrentPopup = NewPopup;

	// 팝업에 입력 포커스 설정
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(NewPopup->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(
		EMouseLockMode::DoNotLock);

	PC->SetInputMode(InputMode);
	PC->bShowMouseCursor = true;

	ResetGameplayInput(PC);

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Cyan, TEXT("Show Pop up"));
	return CurrentPopup.Get();
}

// 팝업 닫기
void UNAUIManagerSubsystem::ClosePopup()
{
	if (IsValid(CurrentPopup))
	{
		CurrentPopup->RemoveFromParent();
	}

	CurrentPopup = nullptr;

	ULocalPlayer* LocalPlayer = GetLocalPlayer();

	if (!IsValid(LocalPlayer))
	{
		return;
	}

	APlayerController* PC =
		LocalPlayer->GetPlayerController(LocalPlayer->GetWorld());

	if (!IsValid(PC))
	{
		return;
	}

	// 현재 플레이어 화면에 표시 중인 메뉴에만 입력 포커스를 복구한다.
	if (IsValid(CurrentScreen) && CurrentScreen->GetOwningPlayer() == PC &&
		CurrentScreen->IsInViewport())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(CurrentScreen->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(
			EMouseLockMode::DoNotLock);

		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
	// 관전중이면 input mode를 관전상태로 설정한다.
	// TODO: UI 팝업 종류가 늘어나면 분기가 늘어남. InputMode 설정 코드도 중복됨. 깔끔한 해결 방법을 생각할 필요가 있다.
	else if (IsValid(CurrentSpectatorPanel) && CurrentSpectatorPanel->GetOwningPlayer() == PC &&
			 CurrentSpectatorPanel->IsInViewport())
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
	else
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

void UNAUIManagerSubsystem::ShowDisguiseFail()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (PC == nullptr || Cast<AStudentCharacter>(PC->GetPawn()) == nullptr)
	{
		return;
	}

	if (CurrentDisguiseFail)
	{
		CurrentDisguiseFail->RemoveFromParent();
	}

	UIDataAsset->DisguiseFailClass.LoadSynchronous();

	if (UIDataAsset->DisguiseFailClass.Get() == nullptr)
	{
		return;
	}

	CurrentDisguiseFail = CreateWidget<UUserWidget>(PC, UIDataAsset->DisguiseFailClass.Get());
	CurrentDisguiseFail->AddToPlayerScreen(ToZOrder(ENAUILayer::Notification));

	PC->GetWorldTimerManager().SetTimer(DisguiseFailTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		CurrentDisguiseFail->RemoveFromParent();
		CurrentDisguiseFail = nullptr;
	}), 4.0f, false);
}

void UNAUIManagerSubsystem::ShowSuccessCopyRoomCode()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (PC == nullptr)
	{
		return;
	}

	if (CurrentSuccessCopyRoomCode)
	{
		CurrentSuccessCopyRoomCode->RemoveFromParent();
	}

	UIDataAsset->SuccessCopyRoomCodeClass.LoadSynchronous();

	if (UIDataAsset->SuccessCopyRoomCodeClass.Get() == nullptr)
	{
		return;
	}

	CurrentSuccessCopyRoomCode = CreateWidget<UUserWidget>(PC, UIDataAsset->SuccessCopyRoomCodeClass.Get());
	CurrentSuccessCopyRoomCode->AddToPlayerScreen(ToZOrder(ENAUILayer::Notification));

	PC->GetWorldTimerManager().SetTimer(SuccessCopyRoomCodeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		CurrentSuccessCopyRoomCode->RemoveFromParent();
		CurrentSuccessCopyRoomCode = nullptr;
	}), 2.0f, false);
}

void UNAUIManagerSubsystem::ShowByakuganNotice()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (PC == nullptr || !IsValid(UIDataAsset))
	{
		return;
	}

	// 표시 시간은 시스템 설정(FNASystemData)을 따른다.
	UGameInstance* GameInstance = LocalPlayer->GetGameInstance();
	const UGameSettingManager* GameSettingManager = IsValid(GameInstance) ? GameInstance->GetSubsystem<UGameSettingManager>() : nullptr;
	if (!IsValid(GameSettingManager))
	{
		return;
	}

	// 이미 떠 있으면 지우고 새로 띄워서 표시 시간을 다시 센다.
	if (IsValid(CurrentByakuganNotice))
	{
		CurrentByakuganNotice->RemoveFromParent();
		CurrentByakuganNotice = nullptr;
	}

	// 알림 소리. 이 머신의 로컬 플레이어에게만 들리는 2D 사운드.
	if (USoundBase* NoticeSound = UIDataAsset->ByakuganNoticeSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySound2D(PC, NoticeSound);
	}

	UIDataAsset->ByakuganNoticeClass.LoadSynchronous();
	if (UIDataAsset->ByakuganNoticeClass.Get() == nullptr)
	{
		return;
	}

	CurrentByakuganNotice = CreateWidget<UUserWidget>(PC, UIDataAsset->ByakuganNoticeClass.Get());
	if (!IsValid(CurrentByakuganNotice))
	{
		return;
	}
	CurrentByakuganNotice->AddToPlayerScreen(ToZOrder(ENAUILayer::Notification));

	PC->GetWorldTimerManager().SetTimer(ByakuganNoticeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
																							  {
		if (IsValid(CurrentByakuganNotice))
		{
			CurrentByakuganNotice->RemoveFromParent();
		}
		CurrentByakuganNotice = nullptr; }),
										GameSettingManager->GetByakuganNoticeDuration(), false);
}

void UNAUIManagerSubsystem::HandleByakuganUsed(const ANAPlayerState* ProfessorPlayerState)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (PC == nullptr)
	{
		return;
	}

	// 백안을 쓴 교수 본인에게는 띄우지 않는다. (본인은 흑백 연출과 하이라이트로 이미 안다)
	// 컨트롤러의 PlayerState로 비교하므로, 폰 없이 관전 중인 학생도 알림을 받는다.
	if (ProfessorPlayerState != nullptr && PC->PlayerState == ProfessorPlayerState)
	{
		return;
	}

	ShowByakuganNotice();
}

void UNAUIManagerSubsystem::ShowGameSetting(bool bEditable)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (PC == nullptr || CurrentGameSetting != nullptr)
	{
		return;
	}

	UClass* WidgetClass = UIDataAsset->GameSettingClass.LoadSynchronous();
	if (WidgetClass == nullptr)
	{
		return;
	}

	CurrentGameSetting = CreateWidget<UNAGameSettingWidget>(PC, WidgetClass);
	CurrentGameSetting->AddToPlayerScreen(ToZOrder(ENAUILayer::GameSetting));
	CurrentGameSetting->SetEditable(bEditable);

	if (bEditable)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}
}

void UNAUIManagerSubsystem::HideGameSetting()
{
	if (CurrentGameSetting == nullptr)
	{
		return;
	}

	CurrentGameSetting->RemoveFromParent();
	CurrentGameSetting = nullptr;

	if (APlayerController* PC = GetLocalPlayer()->GetPlayerController(GetWorld()))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}
}

void UNAUIManagerSubsystem::ShowGameEndBanner()
{
	// 결과 화면이 이미 떠 있으면 표시하지 않는다.
	if (Cast<UNAResultWidget>(CurrentScreen.Get()) && CurrentScreen->IsInViewport())
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	const ANAGameState* GameState = PC ? PC->GetWorld()->GetGameState<ANAGameState>() : nullptr;
	if (!PC || !GameState)
	{
		return;
	}

	// 이미 떠 있으면 다시 만들지 않는다.
	if (IsValid(CurrentGameEndBanner) && CurrentGameEndBanner->GetOwningPlayer() == PC &&
		CurrentGameEndBanner->IsInViewport())
	{
		return;
	}

	HideGameEndBanner();

	UClass* WidgetClass = UIDataAsset->GameEndBannerClass.LoadSynchronous();
	if (!WidgetClass)
	{
		return;
	}

	UNAGameEndBannerWidget* Banner = CreateWidget<UNAGameEndBannerWidget>(PC, WidgetClass);
	if (!Banner)
	{
		return;
	}

	// 화면에 올리기 전에 미리 종료 사유를 적용
	Banner->SetGameEndReason(GameState->GetGameEndReason());
	if (Banner->AddToPlayerScreen(ToZOrder(ENAUILayer::Notification)))
	{
		CurrentGameEndBanner = Banner;
	}
}

void UNAUIManagerSubsystem::HideGameEndBanner()
{
	if (IsValid(CurrentGameEndBanner))
	{
		CurrentGameEndBanner->RemoveFromParent();
	}

	CurrentGameEndBanner = nullptr;
}

void UNAUIManagerSubsystem::ShowPhaseStartBanner(EGamePhase Phase)
{
	// 같은 단계에서는 한 번만 표시함
	if (PhaseStartBannerPhase == Phase)
	{
		return;
	}

	// 이전 단계 배너 숨기고 새 단계 저장
	HidePhaseStartBanner();
	PhaseStartBannerPhase = Phase;

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	const ANAPlayerState* PlayerState = PC ? PC->GetPlayerState<ANAPlayerState>() : nullptr;
	const ERoleType Role = PlayerState ? PlayerState->GetRoleType() : ERoleType::None;

	// 맵 이동 직후에는 내 역할이 정해질 때 띄운다.
	if (Role == ERoleType::None)
	{
		bPhaseStartBannerWaitingForRole = true;
		return;
	}

	CreatePhaseStartBanner(Phase, Role);
}

void UNAUIManagerSubsystem::HidePhaseStartBanner()
{
	if (IsValid(CurrentPhaseStartBanner))
	{
		CurrentPhaseStartBanner->RemoveFromParent();
	}

	CurrentPhaseStartBanner = nullptr;
	PhaseStartBannerPhase = {};
	bPhaseStartBannerWaitingForRole = false;
}

void UNAUIManagerSubsystem::HandlePlayerRoleTypeUpdated(const ANAPlayerState* PlayerState, ERoleType NewRoleType)
{
	if (!bPhaseStartBannerWaitingForRole || !PlayerState || NewRoleType == ERoleType::None)
	{
		return;
	}

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	const APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	if (!PC)
	{
		return;
	}

	// 내 역할인지 확인
	const bool bIsLocalPlayerState = PC->GetPlayerState<ANAPlayerState>() == PlayerState ||
									 PlayerState->GetOwner() == PC;
	if (!bIsLocalPlayerState)
	{
		return;
	}

	bPhaseStartBannerWaitingForRole = false;
	CreatePhaseStartBanner(PhaseStartBannerPhase, NewRoleType);
}

void UNAUIManagerSubsystem::CreatePhaseStartBanner(EGamePhase Phase, ERoleType Role)
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	APlayerController* PC = LocalPlayer ? LocalPlayer->GetPlayerController(LocalPlayer->GetWorld()) : nullptr;
	const ANAGameState* GameState = PC ? PC->GetWorld()->GetGameState<ANAGameState>() : nullptr;
	if (!PC || !GameState || GameState->GetGamePhase() != Phase)
	{
		return;
	}

	UClass* WidgetClass = UIDataAsset->PhaseStartBannerClass.LoadSynchronous();
	if (!WidgetClass)
	{
		return;
	}

	UNAPhaseStartBannerWidget* Banner = CreateWidget<UNAPhaseStartBannerWidget>(PC, WidgetClass);
	if (!Banner)
	{
		return;
	}

	// 표시하기 전에 단계 및 역할에 맞는 스타일 적용
	const int32 PreparationSeconds = FMath::RoundToInt(GameState->GetEditableData().PreparationDuration);
	if (!Banner->SetPhaseAndRole(Phase, Role, PreparationSeconds, GameState->GetMinPassScore()))
	{
		return;
	}

	if (Banner->AddToPlayerScreen(ToZOrder(ENAUILayer::Notification)))
	{
		CurrentPhaseStartBanner = Banner;
	}
}
