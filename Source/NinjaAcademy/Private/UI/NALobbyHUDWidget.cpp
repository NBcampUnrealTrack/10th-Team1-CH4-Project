// Copyright OneBee Studios. All rights reserved.

#include "UI/NALobbyHUDWidget.h"

#include "Components/TextBlock.h"
#include "Core/NAGameState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Manager/GameEventManager.h"
#include "Manager/SessionManager.h"
#include "UI/Common/NAProgressBar.h"

void UNALobbyHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnCurrentPlayerCountUpdated.AddUObject(this, &ThisClass::HandleCurrentPlayerCountUpdated);
			Events->OnMaxPlayerCountUpdated.AddUObject(this, &ThisClass::HandleMaxPlayerCountUpdated);
			Events->OnReadyPlayerCountUpdated.AddUObject(this, &ThisClass::HandleReadyPlayerCountUpdated);
			Events->OnLobbyCountdownEndServerTimeUpdated.AddUObject(this, &ThisClass::HandleLobbyCountdownEndServerTimeUpdated);
		}
	}

	// HUD가 먼저 생성된 경우 GameState 설정 시 초기 표시
	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);

		HandleGameStateSet(World->GetGameState());
	}
}

void UNALobbyHUDWidget::NativeDestruct()
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnCurrentPlayerCountUpdated.RemoveAll(this);
			Events->OnMaxPlayerCountUpdated.RemoveAll(this);
			Events->OnReadyPlayerCountUpdated.RemoveAll(this);
			Events->OnLobbyCountdownEndServerTimeUpdated.RemoveAll(this);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->GameStateSetEvent.RemoveAll(this);

		// 타이머 제거
		World->GetTimerManager().ClearTimer(CountdownTimerHandle);
	}

	Super::NativeDestruct();
}

void UNALobbyHUDWidget::HandleGameStateSet(AGameStateBase* GameState)
{
	ANAGameState* NAGameState = Cast<ANAGameState>(GameState);
	if (NAGameState != nullptr)
	{
		// 현재 인원 수
		const int32 CurrentPlayerCount = NAGameState->GetCurrentPlayerCount();
		Txt_CurrentPlayerCount->SetText(FText::AsNumber(CurrentPlayerCount));

		// 최대 인원 수
		const int32 MaxPlayerCount = NAGameState->GetMaxPlayerCount();
		Txt_MaxPlayerCount->SetText(FText::AsNumber(MaxPlayerCount));

		// 방 코드 (방장과 참가자 모두 로컬 세션 설정에 방 코드가 있음)
		if (const UGameInstance* GameInstance = GetGameInstance())
		{
			if (const USessionManager* SessionManager = GameInstance->GetSubsystem<USessionManager>())
			{
				FString RoomCode;
				if (SessionManager->GetRoomCode(RoomCode))
				{
					Txt_RoomCode->SetText(FText::FromString(RoomCode));
				}
			}
		}

		// 준비한 인원
		const int32 ReadyPlayerCount = NAGameState->GetReadyPlayerCount();
		Txt_ReadyPlayerCount->SetText(FText::AsNumber(ReadyPlayerCount));

		// 준비 대상 전체
		Txt_ReadyTotalCount->SetText(FText::AsNumber(CurrentPlayerCount));

		// 준비 프로그래스 바
		RefreshReadyProgressBar();

		// 카운트다운 진행 - HUD가 늦게 생성되어 카운트다운이 이미 진행 중일 때 처리
		HandleLobbyCountdownEndServerTimeUpdated(NAGameState->GetLobbyCountdownEndServerTime());
	}
}

void UNALobbyHUDWidget::HandleCurrentPlayerCountUpdated(int32 PlayerCount)
{
	Txt_CurrentPlayerCount->SetText(FText::AsNumber(PlayerCount));
	Txt_ReadyTotalCount->SetText(FText::AsNumber(PlayerCount));

	_TotalPlayerCount = PlayerCount;

	RefreshReadyProgressBar();
}

void UNALobbyHUDWidget::HandleMaxPlayerCountUpdated(int32 MaxPlayerCount)
{
	Txt_MaxPlayerCount->SetText(FText::AsNumber(MaxPlayerCount));
}

void UNALobbyHUDWidget::HandleReadyPlayerCountUpdated(int32 ReadyPlayerCount)
{
	Txt_ReadyPlayerCount->SetText(FText::AsNumber(ReadyPlayerCount));

	_ReadyPlayerCount = ReadyPlayerCount;

	RefreshReadyProgressBar();
}

void UNALobbyHUDWidget::HandleLobbyCountdownEndServerTimeUpdated(double NewLobbyCountdownEndServerTime)
{
	// 카운트다운 종료 서버 시각 반영
	CountdownEndServerTime = NewLobbyCountdownEndServerTime;

	const double ServerTime = GetServerWorldTimeSeconds();

	if (NewLobbyCountdownEndServerTime <= 0.0 ||
		ServerTime <= 0.0 ||
		NewLobbyCountdownEndServerTime <= ServerTime)
	{
		DeactivateCountdown();
		return;
	}

	// 타이머 활성화
	ActivateCountdown();
}

double UNALobbyHUDWidget::GetServerWorldTimeSeconds() const
{
	if (UWorld* World = GetWorld())
	{
		if (AGameStateBase* GameState = World->GetGameState())
		{
			return GameState->GetServerWorldTimeSeconds();
		}
	}

	return 0.0;
}

void UNALobbyHUDWidget::ActivateCountdown()
{
	// 카운트다운 패널 보이기
	Widget_CountdownPanel->SetVisibility(ESlateVisibility::HitTestInvisible);

	// 남은 카운트다운 시간
	const float RemainingTime = CountdownEndServerTime - GetServerWorldTimeSeconds();

	// 카운트다운 시간 설정
	Txt_Countdown->SetText(ToDisplayCountdownText(RemainingTime));

	if (UWorld* World = GetWorld())
	{
		// 타이머 시작
		World->GetTimerManager().SetTimer(
			CountdownTimerHandle,
			this,
			&ThisClass::UpdateCountdown,
			CountdownUpdateInterval,
			true);
	}
}

void UNALobbyHUDWidget::DeactivateCountdown()
{
	// 카운트다운 패널 숨기기
	Widget_CountdownPanel->SetVisibility(ESlateVisibility::Hidden);

	if (UWorld* World = GetWorld())
	{
		// 타이머 제거
		World->GetTimerManager().ClearTimer(CountdownTimerHandle);
	}
}

FText UNALobbyHUDWidget::ToDisplayCountdownText(float RemainingTime) const
{
	// 올림 처리 - 시작 시 설정한 시간 그대로 표시하고, 0은 표시하지 않음 (0 이하면 UpdateCountdown에서 패널을 숨김)
	return FText::AsNumber(FMath::CeilToInt(FMath::Max(0.f, RemainingTime)));
}

void UNALobbyHUDWidget::RefreshReadyProgressBar()
{
	NAPB_ReadyPercentage->SetPercent(static_cast<float>(_ReadyPlayerCount) / _TotalPlayerCount);
}

void UNALobbyHUDWidget::UpdateCountdown()
{
	// 남은 카운트다운 시간
	const float RemainingTime = CountdownEndServerTime - GetServerWorldTimeSeconds();

	// 카운트다운 종료 검증
	if (RemainingTime <= 0)
	{
		DeactivateCountdown();
		return;
	}

	// 카운트다운 시간 설정
	Txt_Countdown->SetText(ToDisplayCountdownText(RemainingTime));
}
