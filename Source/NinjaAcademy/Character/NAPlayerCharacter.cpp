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
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UI/NAUIManagerSubsystem.h"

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

	// 캡슐/메시의 충돌 응답은 여기(생성자)서 바꾸지 않는다. 생성자 값은 클래스 기본 객체(CDO)에도 적용되는데,
	// 엔진의 시작 지점 선택(ChoosePlayerStart)이 이 CDO 캡슐로 "이미 서 있는 캐릭터가 있는지"를 검사하기 때문이다.
	// 모습(사람, 동물, 물체)에 따른 충돌 설정은 스폰된 인스턴스에만 BeginPlay의 ApplyBodyCollision에서 적용한다.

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

bool ANAPlayerCharacter::GetObjectBodyCapsuleSize(float& OutRadius, float& OutHalfHeight) const
{
	// 물체 변신은 학생만 한다. (AStudentCharacter가 정한다)
	return false;
}

void ANAPlayerCharacter::UpdateCapsuleSize()
{
	float Radius = 0.f;
	float HalfHeight = 0.f;
	const bool bObjectCapsule = GetObjectBodyCapsuleSize(Radius, HalfHeight);

	if (bObjectCapsule == false)
	{
		// 사람, 동물 모습의 캡슐은 PlayerCapsule*를 따르는 OnRep_SetPlayerSkeletalMesh가 정한다. 물체 크기로 맞춘 적이 있을 때만 여기서 되돌린다.
		if (bObjectCapsuleApplied == false)
		{
			return;
		}

		bObjectCapsuleApplied = false;
		Radius = PlayerCapsuleRadius;
		HalfHeight = PlayerCapsuleHeight;
	}
	else
	{
		bObjectCapsuleApplied = true;
	}

	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (FMath::IsNearlyEqual(Capsule->GetScaledCapsuleRadius(), Radius, 0.01f) == false || FMath::IsNearlyEqual(Capsule->GetScaledCapsuleHalfHeight(), HalfHeight, 0.01f) == false)
	{
		const IConsoleVariable* LogVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("NA.Collision.Log"));
		if (LogVariable != nullptr && LogVariable->GetBool())
		{
			UE_LOG(LogTemp, Warning, TEXT("[NACol] %s capsule %.1f/%.1f -> %.1f/%.1f (radius/halfHeight, objectForm=%d)"), *GetNameSafe(this), Capsule->GetScaledCapsuleRadius(),
				   Capsule->GetScaledCapsuleHalfHeight(), Radius, HalfHeight, bObjectCapsule);
		}

		ApplyCapsuleSize(Radius, HalfHeight);
	}

	// 카메라는 사람 모습일 때와 같은 높이를 본다. 스프링암이 캡슐 중심에 붙어 있어서, 캡슐이 작아지면 중심이 내려가 카메라가 바닥에 붙는다.
	// 동물 모습은 지금까지 캡슐을 따라 낮아졌으므로 건드리지 않는다.
	if (IsValid(SpringArm))
	{
		const ANAPlayerCharacter* Default = GetClass()->GetDefaultObject<ANAPlayerCharacter>();
		FVector ArmLocation = Default->SpringArm->GetRelativeLocation();
		if (bObjectCapsule)
		{
			ArmLocation.Z += Default->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - Capsule->GetScaledCapsuleHalfHeight();
		}
		SpringArm->SetRelativeLocation(ArmLocation);
	}
}

void ANAPlayerCharacter::ApplyCapsuleSize(float Radius, float HalfHeight)
{
	// Capsule Component의 Height와 Radius는 각각 재설정 시 자체적으로 값 보정이 들어감
	// InitCapsuleSize()나 SetCapsuleSize()를 통해 설정해주어야 원하는 값으로 재설정이 일어남
	// InitCapusleSize()은 생성자에서, SetCapsuleSize()는 런타임에서 사용하는 것이 알맞음
	// InitCapsuleSize()는 런타임 갱신 없이 처리하기에 런타임에 설정 시 컴포넌트와의 충돌이 발생할 수 있음
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const float OldHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	Capsule->SetCapsuleSize(Radius, HalfHeight);

	// 캡슐은 중심을 기준으로 커지고 줄어서 발바닥이 움직인다. 커지면 발이 땅에 파묻히고, 줄면 공중에서 떨어진다.
	// (파묻힌 캡슐은 엔진이 위로 밀어 올리는데, 근처에 다른 캐릭터가 있으면 막혀서 못 올라온다)
	// 발바닥 높이가 그대로이도록 중심을 옮긴다. 다른 사람 화면의 캐릭터는 서버가 보내는 위치를 따르고,
	// 게임 시작 전의 초기 복제도 이미 맞는 위치로 오므로 옮기지 않는다.
	const float HalfHeightDelta = Capsule->GetScaledCapsuleHalfHeight() - OldHalfHeight;
	if (HasActorBegunPlay() && GetLocalRole() != ROLE_SimulatedProxy && FMath::IsNearlyZero(HalfHeightDelta) == false)
	{
		AddActorWorldOffset(FVector(0.f, 0.f, HalfHeightDelta), false, nullptr, ETeleportType::TeleportPhysics);
	}

	// 캡슐이 바뀌었으니 바닥을 다시 찾는다. (이전 크기로 찾은 바닥을 그대로 쓰지 않는다)
	GetCharacterMovement()->bForceNextFloorCheck = true;
}

void ANAPlayerCharacter::ApplyBodyCollision()
{
	// 캡슐 크기를 먼저 정한다. 아래 튕겨내기가 새 모습의 캡슐로 겹침을 봐야 한다.
	UpdateCapsuleSize();

	// 모습별로 캐릭터끼리 무엇이 부딪히는가
	//  - 사람 모습 (학생, 교수): 캡슐이 막는다. 메시는 Pawn을 무시한다. (팔다리 애니메이션 때문에 닿는 곳이 매 틱 바뀌어 떨리는 것을 막음)
	//  - 동물 모습 (동물로 변신): 캡슐과 메시(Physics Asset)가 모두 막는다. 캡슐 바깥의 몸은 NACharacterMovementComponent가 이동 전에 따로 검사한다.
	//  - 물체 모습: 스태틱 메시만 막는다. (AStudentCharacter::ApplyBodyCollision)
	// 모습은 복제되는 값(bIsSkeletalMeshVisible, PlayerSkeletalMesh)으로 정하므로 서버와 클라이언트가 같은 상태가 된다.
	const bool bObjectForm = bIsSkeletalMeshVisible == false;
	const bool bAnimalForm = IsAnimalForm();

	// 캡슐
	//  - Pawn: 물체 변신 중에만 무시 → 그 외에는 다른 캐릭터와 부딪힌다. (엔진 기본 동작. 밀지 않고 막히기만 하고, 위에 올라서면 CanBeBaseForCharacter를 따른다)
	//  - ProfessorAttack 무시 → 교수의 공격은 캡슐이 아니라 mesh만 맞는다.
	//  - Camera 무시 → 카메라가 캡슐에 걸리지 않음
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const bool bWasObjectForm = Capsule->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Ignore;
	Capsule->SetCollisionResponseToChannel(ECC_Pawn, bObjectForm ? ECR_Ignore : ECR_Block);
	Capsule->SetCollisionResponseToChannel(ECC_ProfessorAttack, ECR_Ignore);
	Capsule->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// 물체 변신을 풀어 캡슐이 다시 생기는 순간, 이 물체 위에 서 있던 캐릭터나 가까이 있던 캐릭터는 새 캡슐 안에 들어와 있다. 밀지 않으므로 겹친 채로 남는다.
	// 서버가 바깥으로 튕겨 낸다. 모든 머신에서 부르는 것은, 조종하는 클라이언트도 튕겨 나는 동안 이 캐릭터를 무시해야 서버와 같은 이동을 예측하기 때문이다.
	if (bWasObjectForm && bObjectForm == false)
	{
		EjectOverlappingCharacters();
	}

	USkeletalMeshComponent* SkeletalMesh = GetMesh();
	SkeletalMesh->SetCollisionObjectType(ECC_Pawn);

	// 메시 위로 걸어서 오르지 않는다. 다른 캐릭터에 막히면 미끄러짐
	SkeletalMesh->CanCharacterStepUpOn = ECanBeCharacterBase::ECB_No;

	// 물체 변신 중에는 스켈레탈 메시가 보이지 않으므로 충돌도 없어야 한다. (충돌은 스태틱 메시에서만)
	if (bObjectForm)
	{
		SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}

	// 메시: 동물 모습일 때만 Pawn을 막는다.
	SkeletalMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_Pawn, bAnimalForm ? ECR_Block : ECR_Ignore);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_ProfessorAttack, ECR_Block);
	SkeletalMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
}

void ANAPlayerCharacter::EjectOverlappingCharacters()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	// 방금 생긴 캡슐. (캡슐 크기는 이 시점에 이미 새 모습의 값이다)
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const FCollisionShape CapsuleShape = Capsule->GetCollisionShape();
	const FVector CapsuleLocation = Capsule->GetComponentLocation();
	const FQuat CapsuleRotation = Capsule->GetComponentQuat();

	for (TActorIterator<ANAPlayerCharacter> It(World); It; ++It)
	{
		ANAPlayerCharacter* Other = *It;
		UNACharacterMovementComponent* OtherMovement = IsValid(Other) && Other != this ? Cast<UNACharacterMovementComponent>(Other->GetCharacterMovement()) : nullptr;
		if (OtherMovement == nullptr)
		{
			continue;
		}

		// 준비 시간에 서로 부딪히지 않는 상대(교수↔학생)는 겹쳐도 된다.
		// 캡슐의 이동 무시 목록으로 판단하면 안 된다. 그 목록에는 겹쳐 있는 캐릭터를 풀어 주려고 NACharacterMovementComponent가 넣은 것도 들어 있어서,
		// 물체 위에 서 있던 캐릭터(캡슐 안에 몸이 들어와 있으므로 목록에 들어 있다)가 튕겨 나지 않고 겹친 채로 남는다.
		if (IsPreparation(World) && IsOppositeRole(this, Other))
		{
			continue;
		}

		// 이 물체 위에 서 있던 캐릭터는 바닥이 사라지므로 튕겨 낸다. (새 캡슐 밖에 서 있어도 마찬가지)
		const UPrimitiveComponent* Base = Other->GetMovementBase();
		bool bEject = Base != nullptr && Base->GetOwner() == this;

		// 새 캡슐 안에 몸이 겹친 캐릭터. 사람 모습은 캡슐, 동물/물체 모습은 변신한 몸으로 겹침을 본다. (물체 모습의 캡슐은 Pawn을 무시하므로 보이는 몸이 아니다)
		if (bEject == false)
		{
			const UCapsuleComponent* OtherCapsule = Other->GetCapsuleComponent();
			const UPrimitiveComponent* OtherBody = Other->GetDisguiseBodyComponent();
			bEject = (OtherCapsule->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block && OtherCapsule->OverlapComponent(CapsuleLocation, CapsuleRotation, CapsuleShape))
				|| (OtherBody != nullptr && OtherBody->IsCollisionEnabled() && OtherBody->OverlapComponent(CapsuleLocation, CapsuleRotation, CapsuleShape));
		}

		// 진단 로그 (콘솔 NA.Collision.Log 0으로 끈다)
		const IConsoleVariable* LogVariable = IConsoleManager::Get().FindConsoleVariable(TEXT("NA.Collision.Log"));
		if (LogVariable != nullptr && LogVariable->GetBool())
		{
			UE_LOG(LogTemp, Warning, TEXT("[NACol] %s left object form: other=%s baseOwner=%s eject=%d authority=%d"), *GetNameSafe(this), *GetNameSafe(Other),
				   *GetNameSafe(Base ? Base->GetOwner() : nullptr), bEject, HasAuthority());
		}

		if (bEject)
		{
			OtherMovement->EjectFrom(this, HasAuthority());
		}
	}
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

bool ANAPlayerCharacter::CanBeBaseForCharacter(APawn* Pawn) const
{
	// 플레이어 위에는 기본적으로 올라설 수 없다. 올라서면 엔진이 튕겨 내서 미끄러지게 한다. (ACharacter::BaseChange → JumpOff)
	// 물체로 변신한 학생만 AStudentCharacter에서 true로 바꾼다.
	return false;
}

bool ANAPlayerCharacter::IsAnimalForm() const
{
	// "지금 동물로 변신한 상태인가?"를 판단한다.
	//
	// PlayerSkeletalMesh에 들어 있는 값은 3가지 경우가 있음
	//  1. nullptr           : 한 번도 변신 안 함           → 사람 모습
	//  2. 학생 기본 메시     : 변신을 풀었음(ToStudent)     → 사람 모습
	//  3. 동물 메시          : 동물 변신(ToAnimal)          → 동물 모습
	//
	// 물체 변신 중에는 스켈레탈 메시가 숨겨져 있으므로(bIsSkeletalMeshVisible == false) 동물 모습이 아님
	if (bIsSkeletalMeshVisible == false || PlayerSkeletalMesh == nullptr)
	{
		return false;
	}

	// 2번 구분: 블루프린트에 원래 설정돼 있던 메시(= 학생 메시)와 같으면 사람 모습
	const USkeletalMeshComponent* DefaultMesh = GetClass()->GetDefaultObject<ACharacter>()->GetMesh();
	return DefaultMesh == nullptr || PlayerSkeletalMesh != DefaultMesh->GetSkeletalMeshAsset();
}

UPrimitiveComponent* ANAPlayerCharacter::GetDisguiseBodyComponent() const
{
	// 동물로 변신한 상태면 스켈레탈 메시를 돌려줌 (사람 모습이면 캡슐이 충돌을 맡으므로 nullptr)
	return IsAnimalForm() ? GetMesh() : nullptr;
}

void ANAPlayerCharacter::OnRep_SetPlayerSkeletalMesh()
{
	GetMesh()->SetSkeletalMesh(PlayerSkeletalMesh);

	// 사람, 동물 모습의 캡슐 크기를 정한다. 물체 모습이면 메시에 맞춘 캡슐을 그대로 둔다. (ApplyBodyCollision의 UpdateCapsuleSize가 정함)
	float ObjectRadius = 0.f;
	float ObjectHalfHeight = 0.f;
	if (GetObjectBodyCapsuleSize(ObjectRadius, ObjectHalfHeight) == false)
	{
		ApplyCapsuleSize(PlayerCapsuleRadius, PlayerCapsuleHeight);
	}

	NAPlayerNameComponent->SetRelativeLocation(FVector(0.f, 0.f, PlayerCapsuleHeight + NicknameOffset));

	GetMesh()->SetRelativeLocation(PlayerSkeletalMeshLocation);

	// 메시 위치 스무딩을 방지하기 위한 코드
	// BaseTranslationOffset : 생성자 시점의 Mesh 상대 위치
	// Simulated Proxy(다른 클라이언트)에서는 CharacterMovementComponent가 메시의 상대 위치를 BaseTranslationOffset을 기준으로 매 프레임 다시 계산해 덮어씀
	// GetRelativeLocation() 값은 PlayerSkeletalMeshLocation여도 실제 렌더링 위치는 이전 값으로 보임
	BaseTranslationOffset = PlayerSkeletalMeshLocation;

	GetMesh()->SetAnimInstanceClass(PlayerAnimInstance);

	// 사람 모습 ↔ 동물 모습에 따라 메시가 Pawn을 막는지가 달라진다.
	ApplyBodyCollision();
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

	const FVector2D LookInput = InValue.Get<FVector2D>();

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
