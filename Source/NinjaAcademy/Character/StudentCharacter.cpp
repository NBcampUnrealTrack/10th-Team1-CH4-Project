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
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Data/Enum/PlayerFormType.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"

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

	// DisguiseStaticMeshComponent->SetStaticMesh(nullptr);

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
	DOREPLIFETIME(ThisClass, DisguiseStaticMeshZLocation);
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
	if (IsValid(DisguiseStaticMesh))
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

void AStudentCharacter::EnablePawn()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
}

void AStudentCharacter::DisablePawn()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}

void AStudentCharacter::Disguise()
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->Disguise();
}

void AStudentCharacter::SetDisguiseStaticMesh(UStaticMesh* StaticMesh)
{
	ServerSetDisguiseStaticMesh(StaticMesh);
}

void AStudentCharacter::SetDisguiseStaticMeshZLocation(float Location)
{
	ServerSetDisguiseStaticMeshZLocation(Location);
}

void AStudentCharacter::SetPlayerObjectDisguiseData(FObjectDisguiseData ObjectDisguiseData)
{
	ServerSetPlayerObjectDisguiseData(ObjectDisguiseData);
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
	//ClientGetFaint(); // 테스트용 5초 기절
}

void AStudentCharacter::MulticastDisableStudent_Implementation()
{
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

	if (DisguiseStaticMeshComponent->CanCharacterStepUpOn == ECanBeCharacterBase::ECB_Yes)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Emerald, TEXT("CanCharacterStepUpOn"));
	}

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);
	DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_PhysicsBody);
	DisguiseStaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
	// DisguiseStaticMeshComponent->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
	DisguiseStaticMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Yes;

	GetMesh()->SetCollisionResponseToAllChannels(ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
}

void AStudentCharacter::OnRep_SetDisguiseStaticMeshLocation()
{
	if (!IsValid(DisguiseStaticMeshComponent))
	{
		return;
	}

	FVector Location = DisguiseStaticMeshComponent->GetRelativeLocation();
	Location.Z = DisguiseStaticMeshZLocation;
	DisguiseStaticMeshComponent->SetRelativeLocation(Location);
}

void AStudentCharacter::ServerSetDisguiseStaticMesh_Implementation(UStaticMesh* StaticMesh)
{
	DisguiseStaticMesh = StaticMesh;

	OnRep_SetDisguiseStaticMesh();
}

void AStudentCharacter::ServerSetDisguiseStaticMeshZLocation_Implementation(float ZLocation)
{
	DisguiseStaticMeshZLocation = ZLocation;

	OnRep_SetDisguiseStaticMeshLocation();
}

void AStudentCharacter::ServerSetPlayerObjectDisguiseData_Implementation(FObjectDisguiseData ObjectDisguiseData)
{
	DisguiseStaticMesh = ObjectDisguiseData.StaticMesh;
	DisguiseStaticMeshZLocation = ObjectDisguiseData.ZLocation;

	OnRep_SetDisguiseStaticMesh();
	OnRep_SetDisguiseStaticMeshLocation();
}

void AStudentCharacter::HandleDisguiseInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(DisguiseComponent))
	{
		return;
	}

	DisguiseComponent->HandleDisguiseInput();
}

void AStudentCharacter::HandleViewInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	// show object list widget
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("View"));

	// test code
	ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	FString Message = FString::Printf(TEXT("Current Score : %d"), NAPlayerState->GetStudentScore());
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Magenta, Message);
}

void AStudentCharacter::HandleStopViewingInfoInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled())
	{
		return;
	}

	// hide object list widget
	GEngine->AddOnScreenDebugMessage(-1, 3.f, FColor::Blue, TEXT("Stop Viewing"));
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
