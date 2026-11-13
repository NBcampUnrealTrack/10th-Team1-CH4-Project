// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalEatingComponent.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/PlayerFormType.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

AStudentCharacter::AStudentCharacter()
{
	DisguiseStaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Static Mesh"));
	DisguiseStaticMeshComponent->SetupAttachment(GetRootComponent());

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
	DisguiseComponent = CreateDefaultSubobject<UDisguiseComponent>(TEXT("Disguise Component"));
	StudentMinigameComponent = CreateDefaultSubobject<UStudentMinigameComponent>(TEXT("Student Minigame Component"));
	AnimalCryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("Animal Crying Component"));
	AnimalEatingComponent = CreateDefaultSubobject<UAnimalEatingComponent>(TEXT("Animal Eating Component"));
}

void AStudentCharacter::BeginPlay()
{
	Super::BeginPlay();

	DisguiseStaticMeshComponent->SetStaticMesh(nullptr);

	SetActorComponentSetting();
}

void AStudentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(DisguiseAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleDisguiseInput);

		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleViewInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandleStopViewingInfoInput);
		EnhancedInput->BindAction(ViewInfoAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandleStopViewingInfoInput);

		EnhancedInput->BindAction(CryAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleCryInput);
		EnhancedInput->BindAction(EatAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleEatInput);

		EnhancedInput->BindAction(MiniGameUpAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameUpInput);
		EnhancedInput->BindAction(MiniGameDownAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameDownInput);
		EnhancedInput->BindAction(MiniGameLeftAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameLeftInput);
		EnhancedInput->BindAction(MiniGameRightAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameRightInput);
	}
}

void AStudentCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, DisguiseStaticMesh);
	DOREPLIFETIME(ThisClass, DisguiseStaticMeshLocation);
}

void AStudentCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (IsLocallyControlled())
	{
		InteractionComponent->SetComponentTickEnabled(true);
	}
}

bool AStudentCharacter::CanBeBaseForCharacter(APawn* Pawn) const
{
	if (!IsValid(GetPlayerState()))
	{
		return false;
	}

	ANAPlayerState* NAPlayerState = Cast<ANAPlayerState>(GetPlayerState());
	if (!IsValid(NAPlayerState))
	{
		return false;
	}

	if (NAPlayerState->IsDisguising())
	{
		return true;
	}

	return Super::CanBeBaseForCharacter(Pawn);
}

void AStudentCharacter::SetActorComponentSetting()
{
	Super::SetActorComponentSetting();

	if (IsValid(DisguiseComponent))
	{
		DisguiseComponent->SetOwner(this);
	}

	if (IsValid(StudentMinigameComponent))
	{
		StudentMinigameComponent->SetOwner(this);
	}
}

void AStudentCharacter::Disguise(EMiniGameResult MiniGameResult)
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->Disguise(MiniGameResult);
}

void AStudentCharacter::SetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData)
{
	ServerSetPlayerObjectDisguiseData(ObjectDisguiseData);
}

void AStudentCharacter::SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound)
{
	ServerSetPlayerAnimalComponent(CryMontage, EatMontage, CrySound);
}

void AStudentCharacter::OnHitByShuriken()
{
	UKismetSystemLibrary::PrintString(this, FString(TEXT("HitByShuriken")));

	if (ANAPlayerState* NAPS = GetPlayerState<ANAPlayerState>())
	{
		NAPS->SetAlive(false);
	}
	if (ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController()))
	{
		NAPC->ChangeStateToSpectator();
	}
	SetLifeSpan(2.f); // 사망 이펙트 등을 출력할 시간

	MulticastDisableStudent();
	// ClientGetFaint(); // 테스트용 5초 기절
}

void AStudentCharacter::MulticastDisableStudent_Implementation()
{
	// 미니게임 도중 탈락한 경우, 로컬 플레이어의 미니게임 UI와 타이머를 정리한다.
	// 그 외 머신(다른 플레이어)에서는 bInMiniGame이 false라 바로 반환한다.
	if (IsValid(StudentMinigameComponent))
	{
		StudentMinigameComponent->CancelMiniGame();
	}

	DisablePawn();
}

void AStudentCharacter::ClientGetFaint_Implementation()
{
	ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController());
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(NAPC->GetLocalPlayer()))
	{
		Sub->RemoveMappingContext(NAPC->MoveMappingContext);
		UKismetSystemLibrary::PrintString(this, FString(TEXT("Removed MoveInput")));
	}
	ForceStopRunning();

	FTimerHandle FaintTimer;
	GetWorldTimerManager().SetTimer(FaintTimer, this, &AStudentCharacter::RecoverFromFaint, 5.f, false);
}

void AStudentCharacter::RecoverFromFaint()
{
	ANAPlayerController* NAPC = Cast<ANAPlayerController>(GetController());
	if (auto* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(NAPC->GetLocalPlayer()))
	{
		Sub->AddMappingContext(NAPC->MoveMappingContext, 0);
	}
}

void AStudentCharacter::ActivateXRay()
{
	DisguiseStaticMeshComponent->SetRenderCustomDepth(true);
	DisguiseStaticMeshComponent->SetCustomDepthStencilValue(CUSTOM_STENCIL_XRAY);
	GetMesh()->SetRenderCustomDepth(true);
	GetMesh()->SetCustomDepthStencilValue(CUSTOM_STENCIL_XRAY);
}

void AStudentCharacter::DeactivateXRay()
{
	DisguiseStaticMeshComponent->SetRenderCustomDepth(false);
	GetMesh()->SetRenderCustomDepth(false);
}

void AStudentCharacter::OnRep_SetDisguiseStaticMesh()
{
	if (!IsValid(DisguiseStaticMeshComponent))
	{
		return;
	}

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);
	DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	DisguiseStaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
	DisguiseStaticMeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	DisguiseStaticMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Yes;

	DisguiseStaticMeshComponent->SetRelativeLocation(DisguiseStaticMeshLocation);
}

void AStudentCharacter::ServerSetPlayerObjectDisguiseData_Implementation(FObjectDisguiseData ObjectDisguiseData)
{
	DisguiseStaticMesh = ObjectDisguiseData.StaticMesh;
	DisguiseStaticMeshLocation = ObjectDisguiseData.StaticMeshLocation;

	OnRep_SetDisguiseStaticMesh();
}

void AStudentCharacter::ServerSetPlayerAnimalComponent_Implementation(UAnimMontage* CryMontage, UAnimMontage* EatMontage, USoundBase* CrySound)
{
	AnimalCryingComponent->SetMontage(CryMontage);
	AnimalCryingComponent->SetSound(CrySound);
	AnimalEatingComponent->SetMontage(EatMontage);
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->HandleDisguiseInput();
}

void AStudentCharacter::HandleExitInput(const FInputActionValue& InValue)
{
	// 미니게임 중에는 Esc가 메뉴 대신 미니게임을 취소한다.
	if (IsValid(StudentMinigameComponent) && StudentMinigameComponent->IsInMiniGame())
	{
		// 폰이 계속 유지되므로 이동·시점 입력도 메인게임 상태로 되돌린다.
		StudentMinigameComponent->CancelMiniGame(true);
		return;
	}

	Super::HandleExitInput(InValue);
}

void AStudentCharacter::HandleViewInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(GetWorld()))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	EGamePhase GamePhase = NAGameState->GetGamePhase();

	if (GamePhase != EGamePhase::Preparation && GamePhase != EGamePhase::Play)
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("View"));

	UIManager->ShowDisguiseList();
}

void AStudentCharacter::HandleStopViewingInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(PlayerController))
	{
		return;
	}

	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!IsValid(LocalPlayer))
	{
		return;
	}

	UNAUIManagerSubsystem* UIManager = LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>();
	if (!IsValid(UIManager))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Stop Viewing"));

	UIManager->HideDisguiseList();
}

void AStudentCharacter::HandleCryInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalCryingComponent))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Cry Cry"));

	// crying action
	AnimalCryingComponent->StartCrying();
}

void AStudentCharacter::HandleEatInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalEatingComponent))
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Yummy"));

	// eating action
	AnimalEatingComponent->StartEating();
}

void AStudentCharacter::HandleMiniGameUpInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowUp);
}

void AStudentCharacter::HandleMiniGameDownInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowDown);
}

void AStudentCharacter::HandleMiniGameLeftInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowLeft);
}

void AStudentCharacter::HandleMiniGameRightInput(const FInputActionValue& InValue)
{
	StudentMinigameComponent->TypeMiniGameCommand(EMiniGameCommand::ArrowRight);
}
