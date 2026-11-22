// Copyright OneBee Studios. All rights reserved.

#include "Character/StudentCharacter.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "NinjaAcademy.h"
#include "TimerManager.h"

#include "AI/Component/AnimalCryingComponent.h"
#include "AI/Component/AnimalHiComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Character/NACharacterMovementComponent.h"
#include "Character/StudentMinigameComponent.h"
#include "Component/DisguiseComponent.h"
#include "Component/InteractionComponent.h"
#include "Component/NAPlayerNameComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/NACollision.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "Core/NAServerTime.h"
#include "Data/Enum/PlayerFormType.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UI/NAUIManagerSubsystem.h"

namespace
{
constexpr double DisguiseFailurePartDuration = 2.0;
}

AStudentCharacter::AStudentCharacter()
{
	DisguiseStaticMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Static Mesh"));
	DisguiseStaticMeshComponent->SetupAttachment(GetRootComponent());
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_WorldDynamic);

	DisguiseFailurePartComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Disguise Failure Part"));
	DisguiseFailurePartComponent->SetupAttachment(GetMesh());
	DisguiseFailurePartComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	DisguiseFailurePartComponent->SetGenerateOverlapEvents(false);
	DisguiseFailurePartComponent->SetCanEverAffectNavigation(false);

	InteractionComponent = CreateDefaultSubobject<UInteractionComponent>(TEXT("Interaction Component"));
	DisguiseComponent = CreateDefaultSubobject<UDisguiseComponent>(TEXT("Disguise Component"));
	StudentMinigameComponent = CreateDefaultSubobject<UStudentMinigameComponent>(TEXT("Student Minigame Component"));
	AnimalCryingComponent = CreateDefaultSubobject<UAnimalCryingComponent>(TEXT("Animal Crying Component"));
	AnimalHiComponent = CreateDefaultSubobject<UAnimalHiComponent>(TEXT("Animal Hi Component"));

	if (IsValid(GetMesh()))
	{
		GetMesh()->SetCollisionObjectType(ECC_Pawn);
	}
}

void AStudentCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (IsValid(DisguiseStaticMeshComponent))
	{
		DisguiseStaticMeshComponent->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));
	}
}

void AStudentCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 이동 고정을 해제할 때 되돌릴 기본값
	bDefaultOrientRotationToMovement = GetCharacterMovement()->bOrientRotationToMovement;

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);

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
		EnhancedInput->BindAction(HiAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleHiInput);

		EnhancedInput->BindAction(MiniGameUpAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameUpInput);
		EnhancedInput->BindAction(MiniGameDownAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameDownInput);
		EnhancedInput->BindAction(MiniGameLeftAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameLeftInput);
		EnhancedInput->BindAction(MiniGameRightAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleMiniGameRightInput);

		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Started, this, &AStudentCharacter::HandleRotationLockStarted);
		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandleRotationLockEnded);
		EnhancedInput->BindAction(RotationLockAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandleRotationLockEnded);

		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Started, this, &AStudentCharacter::HandlePositionLockStarted);
		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Completed, this, &AStudentCharacter::HandlePositionLockEnded);
		EnhancedInput->BindAction(PositionLockAction, ETriggerEvent::Canceled, this, &AStudentCharacter::HandlePositionLockEnded);
	}
}

void AStudentCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, DisguiseStaticMesh);
	DOREPLIFETIME(ThisClass, DisguiseFailurePartState);
}

void AStudentCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (IsLocallyControlled())
	{
		InteractionComponent->SetComponentTickEnabled(true);

		// 재빙의 시 입력 매핑이 다시 구성되므로, 버튼을 뗐다는 이벤트를 놓쳤을 수 있다.
		ClearMovementLock();
	}
}

void AStudentCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	// 이동 고정 입력은 이 캐릭터를 조종하는 로컬 플레이어의 것만 처리한다.
	if (!IsLocallyControlled())
	{
		return;
	}

	const EMovementLockMode DesiredMode = ResolveMovementLockMode();
	if (DesiredMode != MovementLockMode)
	{
		SetMovementLockMode(DesiredMode);
	}
}

bool AStudentCharacter::CanBeBaseForCharacter(APawn* Pawn) const
{
	// 물체로 변신한 동안에만 올라설 수 있다. (동물 변신, 학생 모습은 올라설 수 없음)
	// 이 캐릭터에 복제되는 DisguiseStaticMesh만 보고 정한다. PlayerState는 복제 시점이 달라서, 올라선 뒤에 잠깐 false가 되면 올라선 플레이어가 튕겨 난다.
	// 올라선 플레이어는 이 캐릭터가 움직여도 떨어지지 않고 무브먼트 베이스로 같이 실려 간다.
	return IsValid(DisguiseStaticMesh);
}

bool AStudentCharacter::GetObjectBodyCapsuleSize(float& OutRadius, float& OutHalfHeight) const
{
	// 물체 모습: 스켈레탈 메시가 숨겨지고 스태틱 메시가 있음. (ApplyBodyCollision의 bObjectForm과 같은 기준)
	// 변신을 풀 때는 스켈레탈 메시가 먼저 보이게 되므로(ToAnimal → 가시성), 그 순간부터 사람 캡슐로 돌아가 튕겨내기가 새 캡슐로 겹침을 본다.
	if (bIsSkeletalMeshVisible || IsValid(DisguiseStaticMesh) == false || IsValid(DisguiseStaticMeshComponent) == false)
	{
		return false;
	}

	// 메시를 캡슐 기준으로 옮긴 상자 (발바닥 중심이 원점, 똑바로 선 상태)
	// 경사에 맞춰 기운 것은 보이는 메시뿐이므로, 컴포넌트의 현재 회전 대신 블루프린트에 설정된 원래 회전을 쓴다.
	const USceneComponent* DefaultMesh = CastChecked<USceneComponent>(DisguiseStaticMeshComponent->GetArchetype());
	const FTransform MeshToCapsule(DefaultMesh->GetRelativeRotation(), FVector::ZeroVector, DisguiseStaticMeshComponent->GetRelativeScale3D());
	const FBox Box = DisguiseStaticMesh->GetBoundingBox().TransformBy(MeshToCapsule);

	// 피벗에서 가장 가까운 옆면까지의 거리. 피벗이 메시 밖에 있으면 음수가 되므로 아래에서 최소 반지름으로 자른다.
	const float NearestSide = FMath::Min(FMath::Min(-Box.Min.X, Box.Max.X), FMath::Min(-Box.Min.Y, Box.Max.Y));
	OutRadius = FMath::Clamp(NearestSide, ObjectCapsuleMinRadius, FMath::Max(ObjectCapsuleMinRadius, ObjectCapsuleMaxRadius));

	const float MeshTop = FMath::Max(Box.Max.Z, 0.f);
	const float StepHeight = GetCharacterMovement()->MaxStepHeight;
	OutHalfHeight = FMath::Max3(OutRadius, MeshTop * 0.5f, (StepHeight + OutRadius) * 0.5f);

	return true;
}

UPrimitiveComponent* AStudentCharacter::GetDisguiseBodyComponent() const
{
	// 물체 변신 = 리플리케이트된 DisguiseStaticMesh가 있음
	if (DisguiseStaticMesh != nullptr)
	{
		return DisguiseStaticMeshComponent;
	}

	// 동물 변신 / 학생 모습은 부모에서 판단
	return Super::GetDisguiseBodyComponent();
}

void AStudentCharacter::SetPlayerObjectDisguiseData(const FObjectDisguiseData& ObjectDisguiseData)
{
	// 변신 외형은 서버만 정한다.
	if (HasAuthority() == false)
	{
		return;
	}

	DisguiseStaticMesh = ObjectDisguiseData.StaticMesh;

	OnRep_SetDisguiseStaticMesh();
}

void AStudentCharacter::ShowDisguiseFailurePart(UDisguiseDataAsset* DataAsset)
{
	if (!HasAuthority() || IsEliminated())
	{
		return;
	}

	if (!IsValid(DataAsset) || !IsValid(DataAsset->FailurePartMesh) || !GetMesh()->DoesSocketExist(DataAsset->FailurePartSocket))
	{
		ClearDisguiseFailurePart();
		return;
	}

	DisguiseFailurePartState.DataAsset = DataAsset;
	DisguiseFailurePartState.EndServerTime = NAServerTime::GetServerWorldTime(this) + DisguiseFailurePartDuration;
	OnRep_DisguiseFailurePart();
	ForceNetUpdate();
}

void AStudentCharacter::ClearDisguiseFailurePart()
{
	GetWorldTimerManager().ClearTimer(DisguiseFailurePartTimer);
	DisguiseFailurePartComponent->SetStaticMesh(nullptr);

	if (HasAuthority() && DisguiseFailurePartState.DataAsset)
	{
		DisguiseFailurePartState = {};
		ForceNetUpdate();
	}
}

void AStudentCharacter::OnRep_DisguiseFailurePart()
{
	const UDisguiseDataAsset* DataAsset = DisguiseFailurePartState.DataAsset;
	const double Remaining = DisguiseFailurePartState.EndServerTime - NAServerTime::GetServerWorldTime(this);
	if (bHandSealsDisabled || Remaining <= 0.0 || !IsValid(DataAsset) || !IsValid(DataAsset->FailurePartMesh) ||
		!GetMesh()->DoesSocketExist(DataAsset->FailurePartSocket))
	{
		ClearDisguiseFailurePart();
		return;
	}

	DisguiseFailurePartComponent->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepRelativeTransform, DataAsset->FailurePartSocket);
	DisguiseFailurePartComponent->SetRelativeTransform(DataAsset->FailurePartRelativeTransform);
	DisguiseFailurePartComponent->SetStaticMesh(DataAsset->FailurePartMesh);
	GetWorldTimerManager().SetTimer(DisguiseFailurePartTimer, this, &AStudentCharacter::ClearDisguiseFailurePart, static_cast<float>(Remaining), false);
}

bool AStudentCharacter::CanPlayHandSeal() const
{
	const ANAPlayerState* State = GetPlayerState<ANAPlayerState>();
	const ANAGameState* GameState = GetWorld()->GetGameState<ANAGameState>();
	if (bHandSealsDisabled || !IsValid(State) || !State->IsAlive() || State->IsDisguising() || !IsValid(GameState))
	{
		return false;
	}
	return GameState->IsSkillUsablePhase();
}

void AStudentCharacter::PlayHandSeal(EMiniGameCommand Command)
{
	if (!IsLocallyControlled() || !CanPlayHandSeal() || !HandSealMontages.Contains(Command))
	{
		return;
	}
	PlayHandSealLocal(Command);
	ServerPlayHandSeal(Command);
}

void AStudentCharacter::ServerPlayHandSeal_Implementation(EMiniGameCommand Command)
{
	// 서버에 미니게임 세션이 있을 때만 전달한다. (미니게임 밖에서 보낸 요청은 무시)
	const bool bInServerSession = IsValid(StudentMinigameComponent) && StudentMinigameComponent->IsServerSessionActive();
	if (bInServerSession && CanPlayHandSeal() && HandSealMontages.Contains(Command))
	{
		MulticastPlayHandSeal(Command);
	}
}

void AStudentCharacter::MulticastPlayHandSeal_Implementation(EMiniGameCommand Command)
{
	// 오너는 입력 시 이미 재생했다. 지연되어 돌아온 RPC로 다시 시작하지 않는다.
	if (!IsLocallyControlled() && CanPlayHandSeal())
	{
		PlayHandSealLocal(Command);
	}
}

void AStudentCharacter::PlayHandSealLocal(EMiniGameCommand Command)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const TObjectPtr<UAnimMontage>* Montage = HandSealMontages.Find(Command);
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (!Montage || !IsValid(*Montage) || !IsValid(AnimInstance))
	{
		return;
	}
	// 같은 방향을 연타해도 0초부터 다시 재생한다. 같은 슬롯 그룹 내에서는 새 수인으로 블렌딩된다.
	AnimInstance->Montage_StopGroupByName((*Montage)->GetDefaultBlendInTime(), (*Montage)->GetGroupName());
	if (AnimInstance->Montage_Play(*Montage, 1.f, EMontagePlayReturnType::MontageLength, 0.f, false) > 0.f)
	{
		HandSealAnimInstance = AnimInstance;
		ActiveHandSealMontage = *Montage;
	}
}

float AStudentCharacter::GetHandSealRemainingTime() const
{
	const UAnimInstance* AnimInstance = HandSealAnimInstance.Get();
	if (!AnimInstance || !ActiveHandSealMontage || !AnimInstance->Montage_IsActive(ActiveHandSealMontage))
	{
		return 0.f;
	}
	return FMath::Max(0.f, ActiveHandSealMontage->GetPlayLength() - AnimInstance->Montage_GetPosition(ActiveHandSealMontage));
}

void AStudentCharacter::StopHandSeals()
{
	StopHandSealsLocal();
	if (IsLocallyControlled() && !IsActorBeingDestroyed())
	{
		ServerStopHandSeals();
	}
}

void AStudentCharacter::ServerStopHandSeals_Implementation()
{
	MulticastStopHandSeals();
}

void AStudentCharacter::MulticastStopHandSeals_Implementation()
{
	// 이전 미니게임의 정리 RPC가 새 미니게임의 로컬 수인을 끊지 않도록 한다.
	if (!IsLocallyControlled())
	{
		StopHandSealsLocal();
	}
}

void AStudentCharacter::StopHandSealsLocal()
{
	if (UAnimInstance* AnimInstance = HandSealAnimInstance.Get(); AnimInstance && ActiveHandSealMontage)
	{
		AnimInstance->Montage_StopGroupByName(0.06f, ActiveHandSealMontage->GetGroupName());
	}
	ActiveHandSealMontage = nullptr;
	HandSealAnimInstance.Reset();
}

void AStudentCharacter::MoveToDisguiseLocation(const FVector& NewLocation, const FRotator& NewRotation)
{
	// 변신 자리는 서버가 찾는다. (UDisguiseManager::Disguise)
	if (HasAuthority() == false)
	{
		return;
	}

	SetActorLocationAndRotation(NewLocation, NewRotation);

	// 조종하는 클라이언트도 바로 옮긴다. 리슨 서버 호스트의 캐릭터면 서버에서 바로 실행되어 같은 자리로 다시 옮긴다.
	ClientMoveToDisguiseLocation(NewLocation, NewRotation);
}

void AStudentCharacter::ClientMoveToDisguiseLocation_Implementation(FVector NewLocation, FRotator NewRotation)
{
	if (HasAuthority() == true)
	{
		return;
	}

	SetActorLocationAndRotation(NewLocation, NewRotation);
}

void AStudentCharacter::SetPlayerAnimalComponent(UAnimMontage* CryMontage, UAnimMontage* HiMontage, USoundBase* CrySound)
{
	// 변신 외형은 서버만 정한다. (몽타주와 사운드는 각 컴포넌트에서 복제됨)
	if (HasAuthority() == false)
	{
		return;
	}

	AnimalCryingComponent->SetMontage(CryMontage);
	AnimalCryingComponent->SetSound(CrySound);
	AnimalHiComponent->SetMontage(HiMontage);
}

void AStudentCharacter::OnHitByShuriken()
{
	if (HasAuthority() == false || IsEliminated() == true)
	{
		return;
	}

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

bool AStudentCharacter::IsEliminated() const
{
	const ANAPlayerState* NAPS = GetPlayerState<ANAPlayerState>();
	return !IsValid(NAPS) || NAPS->IsAlive() == false;
}

void AStudentCharacter::MulticastPlayDisguiseEffect_Implementation() const
{
	// 변신 자리로 옮긴 뒤 호출되므로 지금 위치가 변신한 자리
	SpawnSmokeEffect(GetActorLocation());
}

void AStudentCharacter::MulticastDisableStudent_Implementation()
{
	bHandSealsDisabled = true;
	StopHandSealsLocal();
	ClearDisguiseFailurePart();

	// 미니게임 도중 탈락한 경우, 로컬 플레이어의 미니게임 UI와 타이머를 정리한다.
	// 서버에서는 진행 중인 미니게임 세션도 판정 없이 정리된다. 그 외 머신(다른 플레이어)에서는 바로 반환한다.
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

void AStudentCharacter::ApplyBodyCollision()
{
	// 캡슐 크기와 스켈레탈 메시 (물체 변신 중에는 캡슐이 Pawn을 무시하고 스켈레탈 메시 충돌이 꺼진다)
	Super::ApplyBodyCollision();

	if (!IsValid(DisguiseStaticMeshComponent))
	{
		return;
	}

	// 물체 메시는 지금 캡슐의 발바닥에 둔다. 캡슐 크기는 변신 모습마다 달라서(물체는 메시에 맞춘 크기), 사람 크기 기준의 위치로는 땅에 파묻히거나 뜬다.
	// (이 값으로 닉네임 위치를 정하는 UDisguiseManager::ToObject보다 먼저 정해진다. 캡슐 크기는 위 Super에서 이미 바뀌었다)
	DisguiseStaticMeshComponent->SetRelativeLocation(FVector(0.f, 0.f, -GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()));

	// 물체 변신 중에만 스태틱 메시가 충돌한다. 변신하지 않았으면 모양이 없더라도 충돌을 확실히 끈다.
	if (!IsValid(DisguiseStaticMesh))
	{
		DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	DisguiseStaticMeshComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	DisguiseStaticMeshComponent->SetCollisionObjectType(ECC_WorldDynamic);
	DisguiseStaticMeshComponent->SetCollisionResponseToAllChannels(ECR_Block);
	DisguiseStaticMeshComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	// 플레이어가 위에 올라설 수 있다. (올라선 플레이어가 튕겨 나지 않도록 CanBeBaseForCharacter도 물체 변신 중에는 true)
	// 걸어서 부딪혀도 턱처럼 올라서고, 점프해서 위에 떨어져도 선다. (물체가 다른 캐릭터 밑으로 파고드는 것은 NACharacterMovementComponent가 이동 전에 막는다)
	DisguiseStaticMeshComponent->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_Yes;
}

void AStudentCharacter::OnRep_SetDisguiseStaticMesh()
{
	if (!IsValid(DisguiseStaticMeshComponent) || !IsValid(NAPlayerNameComponent))
	{
		return;
	}

	DisguiseStaticMeshComponent->SetStaticMesh(DisguiseStaticMesh);

	// 캡슐을 메시에 맞추고 메시를 그 발바닥에 둔다. (ApplyBodyCollision)
	ApplyBodyCollision();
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

	// Esc 메뉴가 열리면 입력이 UI로 넘어가 버튼을 뗐다는 이벤트를 받지 못할 수 있으므로 이동 고정을 풀어 둔다.
	ClearMovementLock();

	Super::HandleExitInput(InValue);
}

void AStudentCharacter::HandleMoveInput(const FInputActionValue& InValue)
{
	if (MovementLockMode != EMovementLockMode::PositionLock)
	{
		Super::HandleMoveInput(InValue);
		return;
	}

	// 위치 고정: 이동하지 않고, 좌우 입력(A/D)으로 제자리에서 회전한다. 앞뒤 입력(W/S)은 무시한다.
	// 회전은 여기서 직접 돌리지 않는다. 이동 컴포넌트가 입력을 이동 데이터에 실어 서버로 보내고,
	// 서버와 클라이언트가 같은 입력으로 같은 회전을 계산한다. (예측, 이동 합치기, 변신 메시 충돌 검사까지 같은 경로)
	if (UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement()))
	{
		NAMovement->SetPositionLockTurnInput(InValue.Get<FVector2D>().Y);
	}
}

bool AStudentCharacter::CanJumpInternal_Implementation() const
{
	// 서버도 이동마다 이동 데이터로 받은 위치 고정 상태로 판단하므로, 클라이언트와 같은 결과가 나온다.
	const UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement());
	if (NAMovement != nullptr && NAMovement->IsPositionLocked())
	{
		return false;
	}

	return Super::CanJumpInternal_Implementation();
}

void AStudentCharacter::ClearMovementLock()
{
	bRotationLockHeld = false;
	bPositionLockHeld = false;

	if (IsLocallyControlled() && MovementLockMode != EMovementLockMode::None)
	{
		SetMovementLockMode(EMovementLockMode::None);
	}
}

void AStudentCharacter::HandleRotationLockStarted(const FInputActionValue& InValue)
{
	bRotationLockHeld = true;
}

void AStudentCharacter::HandleRotationLockEnded(const FInputActionValue& InValue)
{
	bRotationLockHeld = false;
}

void AStudentCharacter::HandlePositionLockStarted(const FInputActionValue& InValue)
{
	bPositionLockHeld = true;
}

void AStudentCharacter::HandlePositionLockEnded(const FInputActionValue& InValue)
{
	bPositionLockHeld = false;
}

EMovementLockMode AStudentCharacter::ResolveMovementLockMode() const
{
	// 현재 모드의 버튼이 계속 눌려 있으면 유지한다. (먼저 누른 쪽 우선)
	if (MovementLockMode == EMovementLockMode::RotationLock && bRotationLockHeld)
	{
		return EMovementLockMode::RotationLock;
	}
	if (MovementLockMode == EMovementLockMode::PositionLock && bPositionLockHeld)
	{
		return EMovementLockMode::PositionLock;
	}

	// 켜진 모드가 없거나 그 버튼을 뗐다면, 아직 눌려 있는 버튼 중에서 고른다.
	// 같은 프레임에 동시에 눌렀다면 회전 고정이 우선이다.
	if (bRotationLockHeld)
	{
		return EMovementLockMode::RotationLock;
	}
	if (bPositionLockHeld)
	{
		return EMovementLockMode::PositionLock;
	}

	return EMovementLockMode::None;
}

void AStudentCharacter::SetMovementLockMode(EMovementLockMode NewMode)
{
	// 서버도 같은 모드여야 회전 고정(이동 방향을 바라보는 동작을 끄는 것)이 맞는다.
	// 위치 고정은 이동 데이터로 전달되므로 이 RPC에 의존하지 않는다.
	if (!HasAuthority())
	{
		ServerSetMovementLockMode(NewMode);
	}

	ApplyMovementLockMode(NewMode);
}

void AStudentCharacter::ApplyMovementLockMode(EMovementLockMode NewMode)
{
	MovementLockMode = NewMode;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!IsValid(Movement))
	{
		return;
	}

	// 이동 방향을 바라보는 동작은 아무 모드도 아닐 때만 쓴다.
	// 회전 고정은 이 값이 꺼진 것처럼 동작하고, 위치 고정은 이동 컴포넌트가 직접 회전하므로 함께 끈다.
	Movement->bOrientRotationToMovement = (NewMode == EMovementLockMode::None) && bDefaultOrientRotationToMovement;

	// 위치 고정 여부를 이동 컴포넌트에 알린다. (이동 컴포넌트가 이동마다 서버로 보내고, 시작 순간의 속도도 없앤다)
	if (UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(Movement))
	{
		NAMovement->SetWantsPositionLock(NewMode == EMovementLockMode::PositionLock);
	}
}

void AStudentCharacter::ServerSetMovementLockMode_Implementation(EMovementLockMode NewMode)
{
	ApplyMovementLockMode(NewMode);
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

	UIManager->HideDisguiseList();
}

void AStudentCharacter::HandleCryInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalCryingComponent))
	{
		return;
	}

	AnimalCryingComponent->StartCrying();
}

void AStudentCharacter::HandleHiInput(const FInputActionValue& InValue)
{
	if (!IsLocallyControlled() || !IsValid(AnimalHiComponent))
	{
		return;
	}

	AnimalHiComponent->StartHi();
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
