// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorAttackComponent.h"

#include "DrawDebugHelpers.h"
#include "EngineUtils.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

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
#include "Manager/PlayerEventManager.h"
#include "Sound/SoundBase.h"

// 콘솔에 NA.ProfessorAttack.Debug 1 → 교수 공격 판정을 그림 (빨강 = 궤적 라인, 노랑 = 구가 쓸고 간 끝 위치, 초록 = 구에 맞은 대상)
// 판정은 서버에서만 하므로 리슨 서버 호스트 화면에만 보인다.
static TAutoConsoleVariable<bool> CVarProfessorAttackDebug(TEXT("NA.ProfessorAttack.Debug"), false, TEXT("교수 공격 판정(라인, 구) 그리기"));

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

	// 로비(연습)와 플레이 단계에만 공격할 수 있다. 맞는 대상은 단계마다 다르다. (DoShot 참고)
	return IsValid(NAGameState) && NAGameState->IsSkillUsablePhase(ESkillType::Attack);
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
			AttackHitRadius = GameSettingManager->GetAttackHitRadius();
			AttackCooldown = GameSettingManager->GetProfessorAttackCooldown();
		}
	}
}

void UProfessorAttackComponent::ClientNotifyStudentHit_Implementation()
{
	UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwner());

	if (!PlayerEventManager)
	{
		return;
	}

	PlayerEventManager->NotifyProfessorHitStudent();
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
			// TODO: 추후 확실하게 필요 없어지면 삭제
			// 준비 단계에는 공격 요청을 거부하므로(IsAttackablePhase) 지금은 이 분기에 들어오지 않는다.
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

	// 2. 수리검 판정
	const FVector ShurikenStart = OwnerCharacter->GetActorLocation(); // TODO: 필요하다면 수리검 던지는 위치를 소켓/컴포넌트/액터 등으로 정교하게 수정
	const FVector ShurikenDirection = (CameraHitPoint - ShurikenStart).GetSafeNormal();
	const FVector ShurikenEnd = ShurikenStart + (ShurikenDirection * AttackRange);

	// 2-1. 라인 trace: 수리검이 날아가는 선. 벽, 바닥, 동물 등은 이 선에 닿을 때만 수리검을 막는다.
	// (구로 막으면 굵기 때문에 대상보다 바닥이나 벽 모서리에 먼저 닿아서, 라인으로는 맞던 샷이 빗나가게 된다.
	// 그렇다고 벽이나 바닥을 무시하면 벽 뒤의 학생을 맞출 수 있게 되므로 라인이 장애물에 먼저 닿는 경우, sphere를 장애물 위치까지만 쏜다.)
	FHitResult LineResult;
	const bool bLineHit = GetWorld()->LineTraceSingleByChannel(LineResult, ShurikenStart, ShurikenEnd, ECC_ProfessorAttack, Params);
	const float BlockDistance = bLineHit ? LineResult.Distance : AttackRange;

	// 2-2. 구 판정: 막힌 지점까지 같은 선을 구로 쓸어서, 선에서 조금 벗어난 대상도 맞힌다. (공격 판정을 관대하게)
	FHitResult SweepResult;
	const bool bSweepHit = FindSweepTarget(ShurikenStart, ShurikenDirection, BlockDistance, Params, SweepResult);

	FVector TrailEnd = bLineHit ? FVector(LineResult.ImpactPoint) : ShurikenEnd;
	if (bSweepHit)
	{
		// 궤적은 구의 중심(선 위의 점)까지 그리고, 피격 이펙트는 대상 표면(ImpactPoint)에서 재생한다.
		// 시작부터 겹친 경우(대상이 교수에게 붙어 있음)에는 ImpactPoint가 시작점(교수 위치)과 같으므로 대상 위치를 쓴다.
		TrailEnd = SweepResult.Location;
		const FVector HitLocation = SweepResult.bStartPenetrating ? SweepResult.GetActor()->GetActorLocation() : FVector(SweepResult.ImpactPoint);
		ApplyShotHit(SweepResult.GetActor(), HitLocation);
	}
	else if (bLineHit)
	{
		// 구에 걸린 대상이 없으면 라인에 맞은 것을 처리한다. (라인에 정확히 맞은 대상은 구가 놓쳐도 맞는다)
		ApplyShotHit(LineResult.GetActor(), LineResult.ImpactPoint);
	}

	if (CVarProfessorAttackDebug.GetValueOnGameThread())
	{
		DrawDebugLine(GetWorld(), ShurikenStart, bLineHit ? FVector(LineResult.ImpactPoint) : ShurikenEnd, FColor::Red, false, 3.f, 0, 1.f);
		if (bSweepHit)
		{
			DrawDebugSphere(GetWorld(), SweepResult.Location, AttackHitRadius, 12, FColor::Green, false, 3.f);
		}
	}

	MulticastPlayShotEffect(ShurikenStart, TrailEnd);
}

bool UProfessorAttackComponent::FindSweepTarget(const FVector& Start, const FVector& Direction, const float BlockDistance, const FCollisionQueryParams& Params, FHitResult& OutHit) const
{
	UWorld* World = GetWorld();
	if (AttackHitRadius <= 0.f || !IsValid(World))
	{
		return false;
	}

	// 벽 바로 뒤에 붙은 대상이 벽 너머로 맞지 않도록, 구의 앞면이 막힌 지점에 닿는 곳까지만 쓴다.
	const float SweepDistance = BlockDistance - AttackHitRadius;
	if (SweepDistance <= 0.f)
	{
		return false;
	}
	const FVector SweepEnd = Start + (Direction * SweepDistance);

	// 이 쿼리가 모든 오브젝트 타입을 Overlap으로 받도록 낮춰서, 막히지 않고 경로 위의 모든 것을 거리순으로 받는다.
	// 각 컴포넌트의 ECC_ProfessorAttack 응답은 그대로 따르므로, 이 채널을 무시하는 플레이어 캡슐 등은 여전히 맞지 않는다. (메시만 맞음)
	const FCollisionResponseParams OverlapAll(ECR_Overlap);

	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, SweepEnd, FQuat::Identity, ECC_ProfessorAttack, FCollisionShape::MakeSphere(AttackHitRadius), Params, OverlapAll);

	if (CVarProfessorAttackDebug.GetValueOnGameThread())
	{
		DrawDebugSphere(World, SweepEnd, AttackHitRadius, 12, FColor::Yellow, false, 3.f);
	}

	// 결과는 가까운 순서로 정렬되어 있다. 대상이 아닌 것(벽, 동물 등)은 건너뛴다.
	for (const FHitResult& Hit : Hits)
	{
		if (IsSweepTarget(Hit.GetActor()))
		{
			OutHit = Hit;
			return true;
		}
	}

	return false;
}

bool UProfessorAttackComponent::IsSweepTarget(const AActor* Actor)
{
	if (const AStudentCharacter* Student = Cast<AStudentCharacter>(Actor))
	{
		// 이미 탈락한 학생은 건너뛰고 그 뒤의 대상을 찾는다.
		return Student->IsEliminated() == false;
	}

	// 로비 연습용 허수아비
	return IsValid(Actor) && Actor->IsA<ATrainingDummy>();
}

void UProfessorAttackComponent::ApplyShotHit(AActor* HitActor, const FVector& HitLocation)
{
	if (AStudentCharacter* HitStudent = Cast<AStudentCharacter>(HitActor))
	{
		// 이미 탈락한 학생이면 점수를 주지 않는다. (탈락 처리 직후 같은 학생을 다시 맞힌 경우)
		if (HitStudent->IsEliminated() == false)
		{
			// 피격 이펙트는 학생을 비활성화(OnHitByShuriken)하기 전에 보낸다.
			HitStudent->MulticastPlayHitEffects(HitLocation);
			HitStudent->OnHitByShuriken();

			// 교수 화면에 히트 마커 표시용
			ClientNotifyStudentHit();

			AProfessorCharacter* Professor = GetOwner<AProfessorCharacter>();
			if (IsValid(Professor))
			{
				Professor->EliminateStudent();
			}
		}
	}
	else if (ATrainingDummy* HitDummy = Cast<ATrainingDummy>(HitActor))
	{
		// 로비 연습용 허수아비
		HitDummy->OnHitByShuriken();

		// 연습 중에도 히트 마커가 뜨도록 교수 화면에 알린다.
		ClientNotifyStudentHit();
	}
}
