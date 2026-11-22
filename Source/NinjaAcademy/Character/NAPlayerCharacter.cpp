// Copyright OneBee Studios. All rights reserved.

#include "Character/NAPlayerCharacter.h"

#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

#include "Camera/CameraComponent.h"
#include "Character/NACharacterMovementComponent.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/NAPlayerNameComponent.h"
#include "Component/SkillCooldownComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/NACollision.h"
#include "Core/NAGameState.h"
#include "Core/NAPlayerState.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Manager/GameEventManager.h"
#include "Manager/GameSettingManager.h"
#include "Manager/PlayerEventManager.h"
#include "Manager/UserSettingsManager.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UI/NAUIManagerSubsystem.h"
#include "Manager/SessionManager.h"
#include "HAL/PlatformApplicationMisc.h"

namespace
{
bool IsOppositeRole(const ANAPlayerCharacter* A, const ANAPlayerCharacter* B)
{
	return (A->IsA<AStudentCharacter>() && B->IsA<AProfessorCharacter>() || A->IsA<AProfessorCharacter>() && B->IsA<AStudentCharacter>());
}
bool IsPreparation(const UWorld* World)
{
	if (!IsValid(World))
	{
		return false;
	}

	ANAGameState* NAGameState = World->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return false;
	}

	if (NAGameState->GetGamePhase() != EGamePhase::Preparation)
	{
		return false;
	}

	return true;
}
ERoleType GetRoleOf(const ANAPlayerCharacter* Character)
{
	if (Character->IsA<AStudentCharacter>())
	{
		return ERoleType::Student;
	}

	if (Character->IsA<AProfessorCharacter>())
	{
		return ERoleType::Professor;
	}

	return ERoleType::None;
}
} // namespace

ANAPlayerCharacter::ANAPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UNACharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;

	PlayerSkeletalMeshLocation = GetMesh()->GetRelativeLocation();
	PlayerCapsuleHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	PlayerCapsuleRadius = GetCapsuleComponent()->GetScaledCapsuleRadius();

	// 캡슐의 Pawn 응답은 여기(생성자)서 바꾸지 않는다. 생성자 값은 클래스 기본 객체(CDO)에도 적용되는데,
	// 엔진의 시작 지점 선택(ChoosePlayerStart)이 이 CDO 캡슐로 "이미 서 있는 캐릭터의 메시가 있는지"를 검사하기 때문이다.
	// 캐릭터끼리 캡슐로 막히지 않게 하는 설정은 스폰된 인스턴스에만 BeginPlay의 ApplyBodyCollision에서 적용한다.

	NAPlayerNameComponent = CreateDefaultSubobject<UNAPlayerNameComponent>(TEXT("NAPlayer Name Component"));
	NAPlayerNameComponent->SetupAttachment(GetRootComponent());
	NAPlayerNameComponent->SetHiddenInGame(false);
	NAPlayerNameComponent->SetVisibility(true);
	NAPlayerNameComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->TargetArmLength = 300.f;
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->SetupAttachment(GetRootComponent());
	SpringArm->CameraLagSpeed = 15.f; // 카메라 랙은 관전 대상(플레이어가 조종하지 않는 캐릭터)에만 켠다.

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->bUsePawnControlRotation = false;
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);

	SkillCooldownComponent = CreateDefaultSubobject<USkillCooldownComponent>(TEXT("SkillCooldownComponent"));

	// 카메라(컨트롤러) 회전과 캐릭터 회전을 분리한다.
	// 가만히 있을 때는 카메라만 돌고, 이동할 때만 캐릭터가 이동 방향을 바라본다. (이동 방향 자체는 HandleMoveInput에서 카메라 기준으로 계산)
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 360.f, 0.f);
}

void ANAPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	// 클라이언트의 다른 플레이어 캐릭터는 Controller가 복제되지 않아 NotifyControllerChanged가 오지 않으므로 여기서 정한다.
	UpdateCameraLag();

	if (IsValid(GetWorld()) && IsValid(GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			DefaultWalkSpeed = GameSettingManager->GetWalkSpeed();
			DefaultRunSpeed = GameSettingManager->GetRunSpeed();
			NicknameOffset = GameSettingManager->GetNicknameOffset();
			SmokeParticleSystem = GameSettingManager->GetSmokeParticleSystem();
		}
	}

	if (IsValid(NAPlayerNameComponent))
	{
		NicknameLocation.Z = PlayerCapsuleHeight + NicknameOffset;
		NAPlayerNameComponent->SetRelativeLocation(NicknameLocation);
	}

	// BP에 저장된 콜리전 값이 생성자 값을 덮어쓸 수 있으므로, 실제 충돌 설정은 BeginPlay에서 다시 적용한다.
	ApplyBodyCollision();

	StartLocation = GetActorLocation();

	SetCharacterVisibility();

	SetPlayerWalkSpeed(DefaultWalkSpeed);
	SetPlayerRunSpeed(DefaultRunSpeed);
}

void ANAPlayerCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ANAPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (IsValid(EnhancedInput))
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleMoveInput);

		EnhancedInput->BindAction(RunAction, ETriggerEvent::Started, this, &ANAPlayerCharacter::HandleRunInput);
		EnhancedInput->BindAction(RunAction, ETriggerEvent::Completed, this, &ANAPlayerCharacter::HandleStopRunningInput);
		EnhancedInput->BindAction(RunAction, ETriggerEvent::Canceled, this, &ANAPlayerCharacter::HandleStopRunningInput);

		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ANAPlayerCharacter::HandleLookInput);

		// IA_Exit에는 트리거가 없어서 Triggered는 키를 누르고 있는 동안 매 프레임 발생한다.
		// Esc 한 번에 한 번만 처리하도록 Started를 쓴다. (미니게임 취소 직후 메뉴가 바로 뜨는 것도 막는다)
		EnhancedInput->BindAction(ExitAction, ETriggerEvent::Started, this, &ANAPlayerCharacter::HandleExitInput);

		EnhancedInput->BindAction(ToggleKeyGuideAction, ETriggerEvent::Started, this, &ANAPlayerCharacter::HandleToggleKeyGuideInput);

		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		EnhancedInput->BindAction(CopyRoomCodeAction, ETriggerEvent::Started, this, &ANAPlayerCharacter::HandleCopyRoomCodeInput);
	}
}

void ANAPlayerCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, bIsSkeletalMeshVisible);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMesh);
	DOREPLIFETIME(ThisClass, PlayerSkeletalMeshLocation);
	DOREPLIFETIME(ThisClass, PlayerAnimInstance);
	DOREPLIFETIME(ThisClass, PlayerCapsuleHeight);
	DOREPLIFETIME(ThisClass, PlayerCapsuleRadius);

	DOREPLIFETIME(ThisClass, CurrentWalkSpeed);
	DOREPLIFETIME(ThisClass, CurrentRunSpeed);

	DOREPLIFETIME(ThisClass, NicknameLocation);
}

void ANAPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	SetCharacterVisibility();
}

void ANAPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	SetCharacterVisibility(); // 리슨 서버 호스트용
}

void ANAPlayerCharacter::NotifyControllerChanged()
{
	Super::NotifyControllerChanged();

	UpdateCameraLag();
}

void ANAPlayerCharacter::UpdateCameraLag()
{
	if (!IsValid(SpringArm))
	{
		return;
	}

	// 플레이어가 조종하지 않는 캐릭터의 카메라 랙을 켜서 관전 할 때 부드럽게 보이도록 한다.
	SpringArm->bEnableCameraLag = !IsLocallyControlled();
}

void ANAPlayerCharacter::SetActorComponentSetting()
{
	if (!IsLocallyControlled())
	{
		return;
	}

	if (IsValid(NAPlayerNameComponent))
	{
		APlayerController* PlayerController = Cast<APlayerController>(GetController());
		if (IsValid(PlayerController))
		{
			NAPlayerNameComponent->SetOwnerPlayer(PlayerController->GetLocalPlayer());
		}
	}
}

void ANAPlayerCharacter::SetPlayerSkeletalMeshVisibility(bool bIsVisible)
{
	// 변신 외형은 서버만 정한다.
	if (HasAuthority() == false)
	{
		return;
	}

	bIsSkeletalMeshVisible = bIsVisible;
	OnRep_SetSkeletalMeshVisibility();
}

void ANAPlayerCharacter::SetPlayerAnimalDisguiseData(const FAnimalDisguiseData& AnimalDisguiseData)
{
	// 변신 외형은 서버만 정한다.
	if (HasAuthority() == false)
	{
		return;
	}

	PlayerSkeletalMesh = AnimalDisguiseData.SkeletalMesh;
	PlayerCapsuleHeight = AnimalDisguiseData.CollisionHeight;
	PlayerCapsuleRadius = AnimalDisguiseData.CollisionRadius;
	PlayerSkeletalMeshLocation = AnimalDisguiseData.SkeletalMeshLocation;
	PlayerAnimInstance = AnimalDisguiseData.AnimClass;

	OnRep_SetPlayerSkeletalMesh();
}

void ANAPlayerCharacter::SetNicknameLocation(const FVector& NewNicknameLocation)
{
	// 변신 외형은 서버만 정한다.
	if (HasAuthority() == false)
	{
		return;
	}

	NicknameLocation = NewNicknameLocation;
	NicknameLocation.Z += NicknameOffset;

	OnRep_SetNicknameLocation();
}

void ANAPlayerCharacter::SetNicknameVisibility()
{
	if (!IsValid(GetWorld()) || !IsValid(NAPlayerNameComponent))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	ANAPlayerState* NAPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(NAPlayerState))
	{
		return;
	}

	EGamePhase GamePhase = NAGameState->GetGamePhase();
	if (GamePhase == EGamePhase::Lobby)
	{
		NAPlayerNameComponent->SetNicknameReady(NAPlayerState->IsReady());
		return;
	}

	const ANAPlayerState* ViewerPlayerState = ANAPlayerState::GetLocalViewerPlayerState(GetWorld());
	const ANAPlayerState* TargetPlayerState = GetPlayerState<ANAPlayerState>();
	if (!IsValid(ViewerPlayerState) || !IsValid(TargetPlayerState))
	{
		// 아직 준비 전
		// 이후 OnRep_PlayerState, PlayerController::OnRep_PlayerState, OnPlayerRoleTypeUpdated Broadcast에서 다시 호출됨
		return;
	}

	const bool bIsHidden = ANAPlayerState::ShouldHideNickname(ViewerPlayerState->GetRoleType(), TargetPlayerState->GetRoleType()) || IsSeparatedFromLocalViewer();

	NAPlayerNameComponent->SetHiddenInGame(bIsHidden);

	if (ViewerPlayerState->GetRoleType() == ERoleType::Student && TargetPlayerState->GetRoleType() == ERoleType::Professor)
	{
		NAPlayerNameComponent->SetProfessorNickname();
	}
}

void ANAPlayerCharacter::ApplyBodyCollision()
{
	// 캡슐: 다른 캐릭터와는 절대 충돌하지 않는다. 캐릭터끼리는 아래 스켈레탈 메시(물체 변신이면 스태틱 메시)가 부딪힌다.
	//  - Pawn 무시 → 다른 캐릭터의 캡슐과도 메시와도 캡슐로는 막히지 않음
	//  - ProfessorAttack 무시 → 교수의 공격은 캡슐이 아니라 mesh만 맞는다.
	//  - Camera 무시 → 카메라가 캡슐에 걸리지 않음
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_ProfessorAttack, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	USkeletalMeshComponent* SkeletalMesh = GetMesh();
	SkeletalMesh->SetCollisionObjectType(ECC_Pawn);

	// 덜덜 떨리는 거 방지. 다른 캐릭터의 메시는 걸어서 오르지 않고 막히면 미끄러짐
	SkeletalMesh->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;

	// 물체 변신 중에는 스켈레탈 메시가 보이지 않으므로 충돌도 없어야 한다. (충돌은 스태틱 메시에서만)
	// 이 값은 복제되는 bIsSkeletalMeshVisible로 정하므로 서버와 클라이언트가 같은 상태가 된다.
	if (bIsSkeletalMeshVisible == false)
	{
		SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	// 메시: Pawn 타입 + Pawn Block → NACharacterMovementComponent가 메시 모양으로 서로 막음
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_ProfessorAttack, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ANAPlayerCharacter::ApplyPreparationCollision()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	bool bIsPreparation = IsPreparation(World);

	for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
	{
		ANAPlayerCharacter* OtherCharacter = *It;
		if (OtherCharacter == this || !IsOppositeRole(this, OtherCharacter))
		{
			continue;
		}

		// 양방향 충돌 무시 설정. 액터 단위여서 Capsule, Mesh, DisguiseStaticMesh 전부 포함
		GetCapsuleComponent()->IgnoreActorWhenMoving(OtherCharacter, bIsPreparation);
		OtherCharacter->GetCapsuleComponent()->IgnoreActorWhenMoving(this, bIsPreparation);
	}
}

void ANAPlayerCharacter::SetCharacterVisibility()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	ApplyPreparationCollision();

	bool bIsHidden = IsSeparatedFromLocalViewer();
	if (bIsHidden)
	{
		TInlineComponentArray<UPrimitiveComponent*> Primitives(this);
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			// 닉네임은 RefreshNicknameVisibility()에서 관리
			// 원래 hidden이 기본값인 컴포넌트는 설정 안 함
			if (Primitive == NAPlayerNameComponent || Primitive->bHiddenInGame)
			{
				continue;
			}

			Primitive->SetHiddenInGame(true);
			ComponentsHiddenByPreparation.Add(Primitive);
		}
	}
	else
	{
		for (const TWeakObjectPtr<UPrimitiveComponent>& Hidden : ComponentsHiddenByPreparation)
		{
			if (UPrimitiveComponent* Primitive = Hidden.Get())
			{
				Primitive->SetHiddenInGame(false);
			}
		}

		ComponentsHiddenByPreparation.Reset();
	}

	SetNicknameVisibility();
}

bool ANAPlayerCharacter::IsSeparatedFromLocalViewer() const
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	// 전용 서버는 화면이 없어 숨길 이유가 없음
	if (World->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	if (IsLocallyControlled() || !IsPreparation(World))
	{
		return false;
	}

	const ANAPlayerState* Viewer = ANAPlayerState::GetLocalViewerPlayerState(World);
	if (!IsValid(Viewer))
	{
		return true; // 뷰어 역할 미확정 → 일단 숨김. 확정되면 PC::OnRep_PlayerState가 재계산
	}

	const ERoleType ViewerRole = Viewer->GetRoleType();
	const ERoleType MyRole = GetRoleOf(this);

	// 어느 쪽이든 None이면 false → 같은 역할이나 역할 미지정을 숨기지 않음
	return (ViewerRole == ERoleType::Student && MyRole == ERoleType::Professor) || (ViewerRole == ERoleType::Professor && MyRole == ERoleType::Student);
}

void ANAPlayerCharacter::SetPlayerWalkSpeed(float NewWalkSpeed)
{
	// 서버에서 변경하면 Current 값이 복제되고, 클라이언트는 OnRep_SetPlayerCurrentSpeed에서 이동 컴포넌트에 반영한다.
	CurrentWalkSpeed = FMath::Clamp(NewWalkSpeed, 50.f, 500.f);
	ApplyCurrentSpeed();
}

void ANAPlayerCharacter::SetPlayerRunSpeed(float NewRunSpeed)
{
	CurrentRunSpeed = FMath::Clamp(NewRunSpeed, 100.f, 1000.f);
	ApplyCurrentSpeed();
}

void ANAPlayerCharacter::ResetPlayerSpeed()
{
	// 달리는 중에 변신을 풀어도 달리기 입력은 이동 데이터로 따로 오므로 그대로 유지되어, Default 달리기 속도로 계속 달린다.
	CurrentWalkSpeed = DefaultWalkSpeed;
	CurrentRunSpeed = DefaultRunSpeed;
	ApplyCurrentSpeed();
}

void ANAPlayerCharacter::ForceStopRunning()
{
	SetWantsToRun(false);
}

void ANAPlayerCharacter::ApplyCurrentSpeed()
{
	// 걷기 속도는 MaxWalkSpeed, 달리기 속도는 MaxRunSpeed. 어느 쪽을 쓸지는 이동 컴포넌트가 이동마다 정한다.
	UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement());
	if (!IsValid(NAMovement))
	{
		return;
	}

	NAMovement->MaxWalkSpeed = CurrentWalkSpeed;
	NAMovement->SetMaxRunSpeed(CurrentRunSpeed);
}

void ANAPlayerCharacter::SetWantsToRun(bool bInWantsToRun)
{
	// 조종하는 머신에서만 의미가 있다. 서버는 이동 데이터(압축 플래그)로 달리기 여부를 받는다.
	if (UNACharacterMovementComponent* NAMovement = Cast<UNACharacterMovementComponent>(GetCharacterMovement()))
	{
		NAMovement->SetWantsToRun(bInWantsToRun);
	}
}

void ANAPlayerCharacter::ReturnToStartPoint()
{
	SetActorLocation(StartLocation);
}

void ANAPlayerCharacter::EnablePawn()
{
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
	SetActorTickEnabled(true);
}

void ANAPlayerCharacter::DisablePawn()
{
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
	SetActorTickEnabled(false);
}

UPrimitiveComponent* ANAPlayerCharacter::GetDisguiseBodyComponent() const
{
	// "지금 동물로 변신한 상태인가?"를 판단해서, 맞으면 스켈레탈 메시를 돌려줌
	//
	// PlayerSkeletalMesh에 들어 있는 값은 3가지 경우가 있음
	//  1. nullptr           : 한 번도 변신 안 함           → 학생 모습
	//  2. 학생 기본 메시     : 변신을 풀었음(ToStudent)     → 학생 모습
	//  3. 동물 메시          : 동물 변신(ToAnimal)          → 이때만 메시 검사 필요
	//
	// 물체 변신 중에는 스켈레탈 메시가 숨겨져 있으므로(bIsSkeletalMeshVisible == false) 검사 안 함
	if (bIsSkeletalMeshVisible == false || PlayerSkeletalMesh == nullptr)
	{
		return nullptr;
	}

	// 2번 구분: 블루프린트에 원래 설정돼 있던 메시(= 학생 메시)와 같으면 학생 모습
	const USkeletalMeshComponent* DefaultMesh = GetClass()->GetDefaultObject<ACharacter>()->GetMesh();
	if (DefaultMesh != nullptr && PlayerSkeletalMesh == DefaultMesh->GetSkeletalMeshAsset())
	{
		return nullptr;
	}

	return GetMesh();
}

void ANAPlayerCharacter::OnRep_SetPlayerSkeletalMesh()
{
	GetMesh()->SetSkeletalMesh(PlayerSkeletalMesh);

	// Capsule Component의 Height와 Radius는 각각 재설정 시 자체적으로 값 보정이 들어감
	// InitCapsuleSize()나 SetCapsuleSize()를 통해 설정해주어야 원하는 값으로 재설정이 일어남
	// InitCapusleSize()은 생성자에서, SetCapsuleSize()는 런타임에서 사용하는 것이 알맞음
	// InitCapsuleSize()는 런타임 갱신 없이 처리하기에 런타임에 설정 시 컴포넌트와의 충돌이 발생할 수 있음
	GetCapsuleComponent()->SetCapsuleSize(PlayerCapsuleRadius, PlayerCapsuleHeight);
	NAPlayerNameComponent->SetRelativeLocation(FVector(0.f, 0.f, PlayerCapsuleHeight + NicknameOffset));

	GetMesh()->SetRelativeLocation(PlayerSkeletalMeshLocation);

	// 메시 위치 스무딩을 방지하기 위한 코드
	// BaseTranslationOffset : 생성자 시점의 Mesh 상대 위치
	// Simulated Proxy(다른 클라이언트)에서는 CharacterMovementComponent가 메시의 상대 위치를 BaseTranslationOffset을 기준으로 매 프레임 다시 계산해 덮어씀
	// GetRelativeLocation() 값은 PlayerSkeletalMeshLocation여도 실제 렌더링 위치는 이전 값으로 보임
	BaseTranslationOffset = PlayerSkeletalMeshLocation;

	GetMesh()->SetAnimInstanceClass(PlayerAnimInstance);
}

void ANAPlayerCharacter::OnRep_SetSkeletalMeshVisibility()
{
	GetMesh()->SetVisibility(bIsSkeletalMeshVisible, true);

	// 서버와 모든 클라이언트가 같은 충돌 상태가 되도록, 복제된 값이 바뀔 때마다 각 머신에서 직접 적용한다.
	ApplyBodyCollision();
}

void ANAPlayerCharacter::OnRep_SetNicknameLocation()
{
	if (!IsValid(NAPlayerNameComponent))
	{
		return;
	}

	NAPlayerNameComponent->SetRelativeLocation(NicknameLocation);
}

void ANAPlayerCharacter::OnRep_SetPlayerCurrentSpeed()
{
	ApplyCurrentSpeed();
}

void ANAPlayerCharacter::HandleMoveInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	const FVector2D MoveInput = InValue.Get<FVector2D>();

	const FRotator ControlRotation = Controller->GetControlRotation();
	const FRotator ControlYawRotation(0.0f, ControlRotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::X);
	const FVector RightDirection = FRotationMatrix(ControlYawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(ForwardDirection, MoveInput.X);
	AddMovementInput(RightDirection, MoveInput.Y);
}

void ANAPlayerCharacter::HandleRunInput(const FInputActionValue& InValue)
{
	SetWantsToRun(true);
}

void ANAPlayerCharacter::HandleStopRunningInput(const FInputActionValue& InValue)
{
	SetWantsToRun(false);
}

void ANAPlayerCharacter::HandleLookInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
	{
		return;
	}

	FVector2D LookInput = InValue.Get<FVector2D>();

	// 설정 메뉴의 마우스 감도 배율 (X, Y 공통)
	if (const UGameInstance* GameInstance = GetGameInstance())
	{
		if (const UUserSettingsManager* UserSettingsManager = GameInstance->GetSubsystem<UUserSettingsManager>())
		{
			LookInput *= UserSettingsManager->GetMouseSensitivity();
		}
	}

	AddControllerYawInput(LookInput.X);
	AddControllerPitchInput(LookInput.Y);
}

void ANAPlayerCharacter::HandleToggleKeyGuideInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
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

	UPlayerEventManager* PlayerEventManager = LocalPlayer->GetSubsystem<UPlayerEventManager>();
	if (!IsValid(PlayerEventManager))
	{
		return;
	}

	PlayerEventManager->ToggleKeyGuide();
}

void ANAPlayerCharacter::HandleCopyRoomCodeInput(const FInputActionValue& InValue)
{
	// 로비에서만 복사 가능
	const ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (NAGameState == nullptr || NAGameState->GetGamePhase() != EGamePhase::Lobby)
	{
		return;
	}

	USessionManager* SessionManager = GetGameInstance()->GetSubsystem<USessionManager>();

	if (SessionManager == nullptr)
	{
		return;
	}

	// 세션이 없으면(메뉴를 거치지 않은 PIE 등) 방 코드가 없으므로 복사/알림 안 함
	FString RoomCode;
	if (SessionManager->GetRoomCode(RoomCode) == false || RoomCode.IsEmpty())
	{
		return;
	}

	FPlatformApplicationMisc::ClipboardCopy(*RoomCode);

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

	UIManager->ShowSuccessCopyRoomCode();
}

void ANAPlayerCharacter::HandleExitInput(const FInputActionValue& InValue)
{
	if (!IsValid(Controller))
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

	UIManager->ShowEscMenu();
}

void ANAPlayerCharacter::MulticastPlayHitEffects_Implementation(const FVector& HitImpactLocation) const
{
	SpawnSmokeEffect(HitImpactLocation);

	if (IsValid(HitSound))
	{
		// 감쇠 설정을 넘기지 않으면 사운드가 가진 Attenuation을 쓴다. 각 머신에서 자기 위치 기준으로 들린다.
		UGameplayStatics::PlaySoundAtLocation(this, HitSound, HitImpactLocation);
	}
}

void ANAPlayerCharacter::SpawnSmokeEffect(const FVector& Location) const
{
	// 준비 시간에 이 캐릭터가 안 보이는 화면(교수 → 학생)에는 연기도 안 보이게
	if (IsSeparatedFromLocalViewer())
	{
		return;
	}

	if (SmokeParticleSystem)
	{
		UGameplayStatics::SpawnEmitterAtLocation(this, SmokeParticleSystem, Location, GetActorRotation());
	}
}
