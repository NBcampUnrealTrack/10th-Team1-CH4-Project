// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorAttackComponent.h"

#include "EngineUtils.h"

#include "Actor/TrainingDummy.h"
#include "Character/ProfessorCharacter.h"
#include "Character/StudentCharacter.h"
#include "Component/SkillCooldownComponent.h"
#include "Core/NACollision.h"
#include "Core/NAGameState.h"
#include "GameFramework/Character.h" // TODO: 교수 캐릭터로 교체
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Manager/GameSettingManager.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

UProfessorAttackComponent::UProfessorAttackComponent()
{
	// 수리검 이펙트가 날아가는 동안에만 틱을 켠다.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	// ServerTryAttack, MulticastPlayShotEffect RPC를 쓰므로 복제하도록 한다. (복제하지 않으면 Multicast가 클라이언트에 도착하지 않는다)
	SetIsReplicatedByDefault(true);
}

void UProfessorAttackComponent::ServerTryAttack_Implementation(FVector_NetQuantize CamLocation, FVector_NetQuantizeNormal CamDirection)
{
	const AProfessorCharacter* Professor = GetOwner<AProfessorCharacter>();
	if (!IsValid(Professor))
	{
		return;
	}

	USkillCooldownComponent* SkillCooldownComponent = Professor->GetSkillCooldownComponent();
	if (!IsValid(SkillCooldownComponent))
	{
		return;
	}

	// 공격할 수 없는 단계면 거부
	if (IsAttackablePhase() == false)
	{
		SkillCooldownComponent->RejectPrediction(ESkillType::Attack);
		return;
	}

	// 카메라가 폰에서 터무니없이 멀리 있으면 거부 (스프링암 길이 + 여유)
	constexpr float MaxCamDist = 600.f;
	if (FVector::DistSquared(CamLocation, Professor->GetActorLocation()) > FMath::Square(MaxCamDist))
	{
		SkillCooldownComponent->RejectPrediction(ESkillType::Attack);
		return;
	}

	// 서버가 아는 컨트롤 회전과 방향이 크게 다르면 거부
	// 컨트롤러를 모르면 이 검증을 할 수 없으므로 공격을 거부한다. (검증을 건너뛰고 통과시키지 않는다)
	const AController* OwnerController = Professor->GetController();
	if (!IsValid(OwnerController))
	{
		SkillCooldownComponent->RejectPrediction(ESkillType::Attack);
		return;
	}

	const FVector ServerDirection = OwnerController->GetControlRotation().Vector();
	if (FVector::DotProduct(ServerDirection, CamDirection) < 0.9f) // 약 25도, 지연 감안해서 느슨하게
	{
		SkillCooldownComponent->RejectPrediction(ESkillType::Attack);
		return;
	}

	// 쿨타임 확인과 시작 (쿨타임 중이면 TryStartCooldown이 클라이언트의 예측을 되돌린다)
	if (SkillCooldownComponent->TryStartCooldown(ESkillType::Attack, AttackCooldown) == false)
	{
		return;
	}

	DoShot(CamLocation, CamDirection);
}

bool UProfessorAttackComponent::CanAttack() const
{
	if (IsAttackablePhase() == false)
	{
		return false;
	}

	const ANAPlayerCharacter* OwnerCharacter = GetOwner<ANAPlayerCharacter>();
	const USkillCooldownComponent* SkillCooldownComponent = IsValid(OwnerCharacter) ? OwnerCharacter->GetSkillCooldownComponent() : nullptr;
	if (!IsValid(SkillCooldownComponent))
	{
		return false;
	}

	return SkillCooldownComponent->IsOnCooldown(ESkillType::Attack) == false;
}

bool UProfessorAttackComponent::IsAttackablePhase() const
{
	const UWorld* World = GetWorld();
	const ANAGameState* NAGameState = IsValid(World) ? World->GetGameState<ANAGameState>() : nullptr;

	// 로비(연습)와 준비 단계에도 공격할 수 있다. 맞는 대상은 단계마다 다르다. (DoShot 참고)
	return IsValid(NAGameState) && NAGameState->IsSkillUsablePhase();
}

void UProfessorAttackComponent::MulticastPlayShotEffect_Implementation(const FVector& Start, const FVector& End)
{
	if (IsValid(ShotSound))
	{
		// AttenuationSettings을 넘기지 않으면 사운드 에셋이 가진 Attenuation을 사용.
		UGameplayStatics::PlaySoundAtLocation(this, ShotSound, Start, (End - Start).Rotation());
	}

	if (!IsValid(ShotTrailEffect))
	{
		// 이펙트가 지정되지 않았으면 디버그 선으로 대신한다.
		UKismetSystemLibrary::DrawDebugLine(this, Start, End, FLinearColor::Red, 1.0f, 5.0f);
		return;
	}

	// 이펙트를 Start에 놓고 End를 향하게 한 뒤, TickComponent에서 End까지 이동시킨다.
	// Start와 End는 모든 머신에 같은 값이 오므로, 각 머신이 같은 이동을 따로 계산한다.
	UNiagaraComponent* Effect = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		this, ShotTrailEffect, Start, (End - Start).Rotation());
	if (!IsValid(Effect))
	{
		return;
	}

	FShotEffect& Shot = ActiveShotEffects.AddDefaulted_GetRef();
	Shot.Effect = Effect;
	Shot.Start = Start;
	Shot.End = End;
	// 거리 / 속도로 정하되, 가까운 대상에서 비행 시간이 너무 짧아(1~2프레임) 궤적이 안 보이는 일이 없도록 최소 시간을 둔다.
	Shot.Duration = FMath::Max(FVector::Dist(Start, End) / ShotEffectSpeed, ShotEffectMinDuration);

	SetComponentTickEnabled(true);
}

void UProfessorAttackComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	for (int32 Index = ActiveShotEffects.Num() - 1; Index >= 0; --Index)
	{
		FShotEffect& Shot = ActiveShotEffects[Index];

		UNiagaraComponent* Effect = Shot.Effect.Get();
		if (!IsValid(Effect))
		{
			ActiveShotEffects.RemoveAtSwap(Index);
			continue;
		}

		Shot.Elapsed += DeltaTime;
		const float Alpha = Shot.Duration > 0.f ? FMath::Clamp(Shot.Elapsed / Shot.Duration, 0.f, 1.f) : 1.f;
		Effect->SetWorldLocation(FMath::Lerp(Shot.Start, Shot.End, Alpha));

		// 도착하면 이펙트를 끈다. 이미 생긴 입자는 남아서 사라지고, 모두 사라지면 이펙트가 자동으로 파괴된다.
		if (Alpha >= 1.f)
		{
			Effect->Deactivate();
			ActiveShotEffects.RemoveAtSwap(Index);
		}
	}

	if (ActiveShotEffects.IsEmpty())
	{
		SetComponentTickEnabled(false);
	}
}

void UProfessorAttackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 날아가는 도중 교수가 사라지면(탈락, 레벨 이동 등) 이펙트가 허공에 남지 않게 끈다.
	// 이펙트는 이 컴포넌트와 별개로 월드에 있어서, 끄지 않으면 루프하는 이펙트가 계속 남는다.
	for (const FShotEffect& Shot : ActiveShotEffects)
	{
		if (UNiagaraComponent* Effect = Shot.Effect.Get())
		{
			Effect->Deactivate();
		}
	}
	ActiveShotEffects.Reset();

	Super::EndPlay(EndPlayReason);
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
			AttackCooldown = GameSettingManager->GetProfessorAttackCooldown();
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

	// 리슨 서버 호스트도 같은 검증을 거치도록 항상 서버 함수로 요청한다. (서버에서 호출하면 RPC 없이 바로 실행됨)
	ServerTryAttack(CamLocation, CamDirection);
}

void UProfessorAttackComponent::SetAttackRange(const float InAttackRange)
{
	AttackRange = InAttackRange;
}

void UProfessorAttackComponent::DoShot(const FVector& CamLocation, const FVector& CamDirection)
{
	ACharacter* OwnerCharacter = GetOwner<ACharacter>();
	if (!IsValid(OwnerCharacter))
	{
		return;
	}

	// 공격 요청이 받아들여진 시점에 다른 클라이언트에도 몽타주 재생
	AProfessorCharacter* Professor = Cast<AProfessorCharacter>(OwnerCharacter);
	if (IsValid(Professor))
	{
		Professor->MulticastPlayAttackMontage();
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
				// 이미 탈락한 학생이면 점수를 주지 않는다. (탈락 처리 직후 같은 학생을 다시 맞힌 경우)
				if (HitStudent->IsEliminated() == false)
				{
					// 피격 이펙트는 학생을 비활성화(OnHitByShuriken)하기 전에 보낸다.
					HitStudent->MulticastPlayHitEffects(TargetPoint);
					HitStudent->OnHitByShuriken();

					if (IsValid(Professor))
					{
						Professor->EliminateStudent();
					}
				}
			}
		}
		else if (ATrainingDummy* HitDummy = Cast<ATrainingDummy>(ShotResult.GetActor()))
		{
			// 로비 연습용 허수아비
			HitDummy->OnHitByShuriken();
		}
	}
	MulticastPlayShotEffect(ShurikenStart, TargetPoint);
}
