// Copyright OneBee Studios. All rights reserved.

#include "Component/NAPlayerNameComponent.h"

#include "TimerManager.h"

#include "Blueprint/UserWidget.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/NAPlayerState.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"

UNAPlayerNameComponent::UNAPlayerNameComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostUpdateWork; // 프레임 맞추기 위해 카메라 갱신이 끝난 뒤에 회전

	SetWidgetSpace(EWidgetSpace::World);
	SetPivot(FVector2D(0.5, 1.0));
	SetDrawSize(FVector2D(600, 60));
	SetRelativeScale3D(FVector(0.5f)); // 월드 공간에서는 DrawSize 1px = 1cm
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetWindowFocusable(false);

	// 그림자 제거
	SetCastShadow(false);
	bCastDynamicShadow = false;
	SetAffectDynamicIndirectLighting(false);
	SetReceivesDecals(false);
}

void UNAPlayerNameComponent::SetProfessorNickname()
{
	UUserWidget* NameWidget = GetUserWidgetObject();
	if (!IsValid(NameWidget))
	{
		return;
	}

	UTextBlock* NameText = Cast<UTextBlock>(NameWidget->GetWidgetFromName(TEXT("TXT_Nickname")));
	if (!IsValid(NameText))
	{
		return;
	}

	NameText->SetColorAndOpacity(FColor::Red);
}

void UNAPlayerNameComponent::SetNicknameReady(bool bIsReady)
{
	UUserWidget* NameWidget = GetUserWidgetObject();
	if (!IsValid(NameWidget))
	{
		return;
	}

	UImage* NameReadyIcon = Cast<UImage>(NameWidget->GetWidgetFromName(TEXT("IMG_Ready")));
	if (!IsValid(NameReadyIcon))
	{
		return;
	}

	ESlateVisibility Visibility = bIsReady ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden;
	NameReadyIcon->SetVisibility(Visibility);
}

void UNAPlayerNameComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_DedicatedServer)
	{
		SetComponentTickEnabled(false); // 데디 서버는 카메라 없음
		return;
	}

	if (!IsValid(GetWorld()) || !IsValid(GetWorld()->GetGameInstance()))
	{
		return;
	}

	UGameInstance* GameInstance = GetWorld()->GetGameInstance();
	if (!IsValid(GameInstance))
	{
		return;
	}

	UGameSettingManager* Settings = GameInstance->GetSubsystem<UGameSettingManager>();
	if (IsValid(Settings))
	{
		// 렌더러가 카메라 기준 거리로 컬링하므로 Visibility/HiddenInGame 상태와 겹치지 않음
		// 0 이하 값은 SetCullDistance가 무시하므로 거리 제한 없음으로 동작.
		SetCullDistance(Settings->GetNicknameMaxVisibleDistance());
	}

	if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
	{
		Events->OnPlayerNicknameUpdated.AddWeakLambda(this,
													  [this](const ANAPlayerState* UpdatedState, const FString&)
													  {
														  const APawn* Pawn = Cast<APawn>(GetOwner());
														  if (Pawn && Pawn->GetPlayerState() == UpdatedState)
														  {
															  RefreshPlayerName();
														  }
													  });
		Events->OnPlayerReadyStateUpdated.AddWeakLambda(this,
														[this](const ANAPlayerState* UpdatedState, bool bIsReady)
														{
															if (IsValid(GetOwner()))
															{
																const APawn* Pawn = Cast<APawn>(GetOwner());
																if (IsValid(Pawn) && Pawn->GetPlayerState() == UpdatedState)
																{
																	SetNicknameReady(bIsReady);
																}
															}
														});
	}

	// PlayerState and the widget can become available after BeginPlay on clients.
	GetWorld()->GetTimerManager().SetTimer(
		RefreshTimer, this, &ThisClass::RefreshPlayerName, 0.2f, true);
	RefreshPlayerName();
}

void UNAPlayerNameComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetWorld()->GetGameInstance())
	{
		if (UGameEventManager* Events = GameInstance->GetSubsystem<UGameEventManager>())
		{
			Events->OnPlayerNicknameUpdated.RemoveAll(this);
			Events->OnPlayerReadyStateUpdated.RemoveAll(this);
		}
	}
	GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
	Super::EndPlay(EndPlayReason);
}

void UNAPlayerNameComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (!IsValid(PlayerController))
	{
		return;
	}

	APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager.Get();
	if (!IsValid(CameraManager))
	{
		return;
	}

	// 카메라 위치를 바라보게(LookAt) 하면 화면 가장자리에서 이름표가 비스듬히 보인다.
	// 카메라의 회전 축을 그대로 따라가 항상 화면과 평행하게 놓는다. (위젯 앞면은 +X)
	const FRotationMatrix CameraAxes(CameraManager->GetCameraRotation());
	const FVector CameraForward = CameraAxes.GetUnitAxis(EAxis::X);
	const FVector CameraUp = CameraAxes.GetUnitAxis(EAxis::Z);

	SetWorldRotation(FRotationMatrix::MakeFromXZ(-CameraForward, CameraUp).Rotator());
}

void UNAPlayerNameComponent::RefreshPlayerName()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	const ANAPlayerState* NameState = Pawn ? Pawn->GetPlayerState<ANAPlayerState>() : nullptr;
	if (!NameState)
	{
		SetVisibility(false);
		return;
	}

	UUserWidget* NameWidget = GetUserWidgetObject();
	UTextBlock* NameText = NameWidget ? Cast<UTextBlock>(NameWidget->GetWidgetFromName(TEXT("TXT_Nickname"))) : nullptr;
	const FString Nickname = NameState->GetNickname();
	if (!NameText || Nickname.IsEmpty())
	{
		SetVisibility(false);
		return;
	}

	NameText->SetText(FText::FromString(Nickname));
	SetVisibility(true);
	GetWorld()->GetTimerManager().ClearTimer(RefreshTimer);
}
