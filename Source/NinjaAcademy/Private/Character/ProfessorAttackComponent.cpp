// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorAttackComponent.h"

#include "EngineUtils.h"

#include "Actor/TrainingDummy.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Core/NACollision.h"
#include "Core/NAGameState.h"
#include "GameFramework/Character.h" // TODO: 교수 캐릭터로 교체
#include "Kismet/KismetSystemLibrary.h"
#include "Manager/GameSettingManager.h"

UProfessorAttackComponent::UProfessorAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UProfessorAttackComponent::ServerTryAttack_Implementation(FVector_NetQuantize CamLocation, FVector_NetQuantizeNormal CamDirection)
{
	const ACharacter* OwnerCharacter = GetOwner<ACharacter>();
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	// 카메라가 폰에서 터무니없이 멀리 있으면 거부 (스프링암 길이 + 여유)
	constexpr float MaxCamDist = 600.f;
	if (FVector::DistSquared(CamLocation, OwnerCharacter->GetActorLocation()) > FMath::Square(MaxCamDist))
	{
		return;
	}

	// 서버가 아는 컨트롤 회전과 방향이 크게 다르면 거부
	// 컨트롤러를 모르면 이 검증을 할 수 없으므로 공격을 거부한다. (검증을 건너뛰고 통과시키지 않는다)
	const AController* OwnerController = OwnerCharacter->GetController();
	if (!IsValid(OwnerController))
	{
		return;
	}

	const FVector ServerDirection = OwnerController->GetControlRotation().Vector();
	if (FVector::DotProduct(ServerDirection, CamDirection) < 0.9f) // 약 25도, 지연 감안해서 느슨하게
	{
		return;
	}

	DoShot(CamLocation, CamDirection);
}

void UProfessorAttackComponent::MulticastDrawLine_Implementation(const FVector& Start, const FVector& End) const
{
	UKismetSystemLibrary::DrawDebugLine(this, Start, End, FLinearColor::Red, 1.0f, 5.0f);
}

void UProfessorAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetWorld() && IsValid(GetWorld()->GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			AttackRange = GameSettingManager->GetAttackRange();
		}
	}
}

void UProfessorAttackComponent::Fire()
{
	// 로컬에서만 실행
	ACharacter* OwnerCharacter = GetOwner<ACharacter>();
	if (!IsValid(OwnerCharacter) || OwnerCharacter->IsLocallyControlled() == false)
	{
		return;
	}

	// 컨트롤러는 캐싱하지 않고 사용할 때마다 오너에서 얻는다. 빙의 전에는 컨트롤러가 없을 수 있다.
	AController* OwnerController = OwnerCharacter->GetController();
	if (IsValid(OwnerController) == false)
	{
		return;
	}

	FVector CamLocation;
	FRotator CamRotator;
	OwnerController->GetPlayerViewPoint(CamLocation, CamRotator);
	const FVector CamDirection = CamRotator.Vector();

	if (OwnerCharacter->HasAuthority() == true)
	{
		// 리슨서버 호스트는 RPC없이 바로 로컬에서 처리
		DoShot(CamLocation, CamDirection);
	}
	else
	{
		// 클라이언트는 서버에 요청
		ServerTryAttack(CamLocation, CamDirection);
	}
}

void UProfessorAttackComponent::SetAttackRange(const float InAttackRange)
{
	AttackRange = InAttackRange;
}

void UProfessorAttackComponent::DoShot(const FVector& CamLocation, const FVector& CamDirection) const
{
	ACharacter* OwnerCharacter = GetOwner<ACharacter>();
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(WeaponTrace), /*bTraceComplex*/ false, OwnerCharacter);
	Params.AddIgnoredActor(OwnerCharacter);

	if (IsValid(GetWorld()))
	{
		ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
		if (IsValid(NAGameState))
		{
			if (NAGameState->GetGamePhase() == EGamePhase::Preparation)
			{
				for (TActorIterator<AStudentCharacter> It(GetWorld()); It; ++It)
				{
					Params.AddIgnoredActor(*It);
				}
			}
			// 로비: 플레이어(학생, 교수 모두)는 통과하고 허수아비만 맞음
			else if (NAGameState->GetGamePhase() == EGamePhase::Lobby)
			{
				for (TActorIterator<ANAPlayerCharacter> It(GetWorld()); It; ++It)
				{
					Params.AddIgnoredActor(*It);
				}
			}
		}
	}

	// 1. camera trace(카메라와 캐릭터 사이의 물체가 맞지 않도록 trace 시작점을 캐릭터 앞으로 당김)
	const float DistToCharacter = FVector::DotProduct(OwnerCharacter->GetActorLocation() - CamLocation, CamDirection);
	const FVector CamTraceStart = CamLocation + (CamDirection * FMath::Max(DistToCharacter, 0.f));

	// (교수~시작점), (카메라 트레이스), (교수~카메라 트레이스 끝점)이 직각삼각형을 이루고, 수리검 사거리가 빗변임을 이용해 카메라 트레이스의 사거리를 구함.
	// 수리검 사거리가 너무 짧아 삼각형이 만들어지지 않으면 카메라 트레이스 사거리를 0으로 설정
	const float CamTraceStartToCharacterSq = FVector::DistSquared(CamTraceStart, OwnerCharacter->GetActorLocation());
	const float CameraTraceRange = FMath::Sqrt(FMath::Max(FMath::Square(AttackRange) - CamTraceStartToCharacterSq, 0.f));
	const FVector CamTraceEnd = CamTraceStart + (CamDirection * CameraTraceRange);

	FVector CameraHitPoint = CamTraceEnd;
	FHitResult CamHitResult;
	if (GetWorld()->LineTraceSingleByChannel(CamHitResult, CamTraceStart, CamTraceEnd, ECC_ProfessorAttack, Params))
	{
		CameraHitPoint = CamHitResult.ImpactPoint;
	}

	// 2. 수리검 trace
	const FVector ShurikenStart = OwnerCharacter->GetActorLocation(); // TODO: 필요하다면 수리검 던지는 위치를 소켓/컴포넌트/액터 등으로 정교하게 수정
	const FVector ShurikenDirection = (CameraHitPoint - ShurikenStart).GetSafeNormal();
	const FVector ShurikenEnd = ShurikenStart + (ShurikenDirection * AttackRange);

	FVector TargetPoint = ShurikenEnd;
	FHitResult ShotResult;
	if (GetWorld()->LineTraceSingleByChannel(ShotResult, ShurikenStart, ShurikenEnd, ECC_ProfessorAttack, Params))
	{
		TargetPoint = ShotResult.ImpactPoint;

		if (ANAPlayerCharacter* HitPlayer = Cast<ANAPlayerCharacter>(ShotResult.GetActor()))
		{
			if (AStudentCharacter* HitStudent = Cast<AStudentCharacter>(HitPlayer))
			{
				HitStudent->MulticastPlayHitEffects(TargetPoint);
				HitStudent->OnHitByShuriken();

				AProfessorCharacter* Professor = Cast<AProfessorCharacter>(OwnerCharacter);
				if (IsValid(Professor))
				{
					Professor->EliminateStudent();
				}
			}
		}
		else if (ATrainingDummy* HitDummy = Cast<ATrainingDummy>(ShotResult.GetActor()))
		{
			// 로비 연습용 허수아비
			HitDummy->OnHitByShuriken();
		}
	}
	MulticastDrawLine(ShurikenStart, TargetPoint);
}
