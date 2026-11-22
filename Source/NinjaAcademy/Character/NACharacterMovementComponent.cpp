// Copyright OneBee Studios. All rights reserved.

#include "Character/NACharacterMovementComponent.h"

#include "DrawDebugHelpers.h"
#include "EngineUtils.h"

#include "Character/NAPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Pawn.h"
#include "ReferenceSkeleton.h"
#include "Manager/GameSettingManager.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace
{
// 다른 캐릭터에 막혔을 때 맞닿지 않고 이만큼(cm) 떨어져 멈춤 (맞닿은 채로 서면 매 틱 닿음 판정이 흔들림)
// 서로 밀 때 걷기 애니메이션으로 팔다리 모양이 매 틱 몇 mm씩 바뀌므로, 그 흔들림에 닿았다 떨어졌다 하며 떨리지 않도록 조금 넉넉히 둔다.
constexpr float PawnBlockGap = 0.5f;

// 다른 캐릭터에 막힌 이동이 끝났을 때, 속도가 이 값(cm/s)보다 작으면 "제자리에 서 있다"고 본다.
constexpr float BlockedVelocityTolerance = 1.f;

// 다른 캐릭터와 이만큼(cm) 이하로 겹친 것은 엔진이 평소처럼 풀게 둔다. (이 정도는 화면에서 보이지 않는다) 이보다 크게 겹친 것은 밀어내지 않는다.
constexpr float PawnDepenetrationLimit = 2.f;

// 몸을 쓸어서 캐릭터를 찾을 때, 앞을 막는 다른 닿음을 빼고 다시 쓸어 보는 최대 횟수
constexpr int32 MaxPawnSweepAttempts = 3;

// 물체 몸이 이동을 마친 자리에서 올라설 수 없는 캐릭터와 이 깊이(cm)를 넘게 새로 겹쳤으면 이동 전 자리로 되돌린다.
constexpr float SafetyOverlapDepth = 1.f;

// 진단 로그: 겹침, 튕겨내기, 다른 캐릭터 위에 올라서기를 출력 로그에 남긴다. 콘솔에서 NA.Collision.Log 0으로 끈다.
// 서버와 클라이언트가 한 로그 파일에 섞여 나오므로 줄마다 어느 머신인지(NetMode/Role)를 붙인다.
TAutoConsoleVariable<bool> CVarCollisionLog(TEXT("NA.Collision.Log"), true, TEXT("캐릭터 충돌 진단 로그 출력 (겹침, 튕겨내기, 올라서기)"));

FString DescribeMachine(const ACharacter* Character)
{
	const TCHAR* NetModeName = TEXT("Standalone");
	switch (Character->GetNetMode())
	{
	case NM_DedicatedServer:
		NetModeName = TEXT("DedicatedServer");
		break;
	case NM_ListenServer:
		NetModeName = TEXT("ListenServer");
		break;
	case NM_Client:
		NetModeName = TEXT("Client");
		break;
	default:
		break;
	}

	const TCHAR* RoleName = TEXT("None");
	switch (Character->GetLocalRole())
	{
	case ROLE_Authority:
		RoleName = TEXT("Authority");
		break;
	case ROLE_AutonomousProxy:
		RoleName = TEXT("Autonomous");
		break;
	case ROLE_SimulatedProxy:
		RoleName = TEXT("Simulated");
		break;
	default:
		break;
	}

	return FString::Printf(TEXT("%s/%s"), NetModeName, RoleName);
}
} // namespace

// ============================================================
// 1. 이동 / 회전 검사 (CMC의 모든 이동과 회전이 여기를 거침)
// ============================================================

bool UNACharacterMovementComponent::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
															 FHitResult* OutHit, ETeleportType Teleport)
{
	const UPrimitiveComponent* Body = GetBodyComponent();
	const FTransform OldTransform = UpdatedComponent->GetComponentTransform();

	// 검사 안 하는 경우: 순간이동 / Sweep 없이 강제로 옮김
	const bool bCheckMove = CharacterOwner != nullptr && Body != nullptr && Teleport == ETeleportType::None && (bSweep || Delta.IsNearlyZero());
	const bool bIsProxy = CharacterOwner != nullptr && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy;

	// 다른 캐릭터와의 충돌 검사: 다른 사람 화면의 물체 변신 캐릭터도 한다.
	//  막혀서 제자리에 선 캐릭터는 걷기 애니메이션 때문에 속도가 복제되는데, 다른 사람 화면은 그 속도로 위치를 이어서 움직이다(예측) 서버 위치로 되돌아오기를 반복한다.
	//  캡슐이 Pawn을 무시하는 물체 변신은 이 검사가 없으면 상대 캐릭터 쪽으로 파고들었다 돌아오며 떨린다. (캡슐이 막는 사람, 동물 모습은 엔진이 막는다)
	const bool bCheckPawns = bCheckMove && (bIsProxy == false || Body->IsA<USkeletalMeshComponent>() == false);
	// 벽 검사: 다른 사람 화면의 캐릭터는 하지 않음 (서버가 이미 검사함)
	const bool bCheckWalls = bCheckMove && bIsProxy == false;

	// 0) 변신한 몸이 다른 캐릭터에 닿는 곳까지만 이동하도록 이동량을 줄인다.
	//    - 동물: 캡슐은 다른 캐릭터를 알아서 막지만, 캡슐 바깥으로 튀어나온 몸(머리, 꼬리)은 모른다.
	//    - 물체: 캡슐이 Pawn을 무시하므로 스태틱 메시가 사람 모습의 캡슐 같은 것을 직접 막아야 한다.
	//    닿기 직전(PawnBlockGap)에서 멈추므로 서로 겹치지 않는다. (겹치면 막힌 쪽 캐릭터의 엔진이 자기를 밀어내 떨린다)
	//    줄인 이동은 "그 지점에서 막혔다"는 닿음 정보와 함께 CMC에 돌려주므로, 벽에 막힌 것처럼 미끄러지거나 제자리에 선다. (되돌리지 않으므로 떨리지 않음)
	FVector MoveDelta = Delta;
	float PawnTime = 1.f; // 요청한 이동 중 어디까지 갈 수 있는가 (0~1)
	FHitResult PawnHit;
	if (bCheckPawns && Delta.IsNearlyZero() == false)
	{
		PawnTime = SweepBodyAgainstPawns(Body, Delta, PawnHit);
		if (PawnTime < 1.f)
		{
			PawnTime = static_cast<float>(FMath::Max(0.0, PawnTime - PawnBlockGap / Delta.Size())); // 살짝 떨어져서 멈춤
			MoveDelta = Delta * PawnTime;
		}
	}

	// 1) 캡슐로 이동/회전 (월드와, Pawn을 막는 다른 캐릭터의 캡슐/메시는 엔진이 막는다)
	//    SafeMoveUpdatedComponent는 이미 겹친 물체에서 나가는 이동도 막고 겹침을 풀려고 밀어내는 것을 먼저 시도한다.
	//    캐릭터는 밀어내지 않을 것이므로(GetPenetrationAdjustment), 겹쳐 있어도 밖으로 나가는 이동은 막지 않도록 이 플래그를 이번 이동에서만 뺀다.
	//    (엔진의 p.MoveIgnoreFirstBlockingOverlap 설정과 같은 동작)
	const EMoveComponentFlags SavedMoveFlags = MoveComponentFlags;
	MoveComponentFlags = static_cast<EMoveComponentFlags>(MoveComponentFlags & ~MOVECOMP_NeverIgnoreBlockingOverlaps);
	const bool bMoved = Super::MoveUpdatedComponentImpl(MoveDelta, NewRotation, bSweep, OutHit, Teleport);
	MoveComponentFlags = SavedMoveFlags;

	// 줄인 이동의 닿음 정보를, 요청한 이동 기준으로 CMC에 돌려줌
	if (PawnTime < 1.f && OutHit != nullptr)
	{
		if (OutHit->bBlockingHit)
		{
			OutHit->Time *= PawnTime; // 캡슐이 더 먼저 막음
		}
		else
		{
			*OutHit = PawnHit;
			OutHit->Time = PawnTime;
			OutHit->bStartPenetrating = false;
			OutHit->Location = UpdatedComponent->GetComponentLocation(); // 막힌 순간의 캡슐 위치
			OutHit->TraceStart = OldTransform.GetLocation();
			OutHit->TraceEnd = OldTransform.GetLocation() + Delta;
		}
	}

	// 다른 캐릭터에 막혔으면 기억해 둔다. (이동이 끝난 뒤 걷기 애니메이션을 유지하는 데 씀)
	if (OutHit != nullptr && OutHit->bBlockingHit && Cast<APawn>(OutHit->GetActor()) != nullptr)
	{
		bBlockedByPawn = true;
	}

	// 변신 몸(동물, AI, 물체)이 없거나 검사 안 하는 이동이면 끝
	if (bCheckPawns == false)
	{
		return bMoved;
	}

	// 2) 메시가 벽(과 올라설 수 있는 물체 변신 캐릭터)에 박혔나? 박혔으면 이동 전과 비교
	//    안 박힘 / 살짝 닿음 / 전보다 덜 박힘(빠져나오는 중) → 통과
	bool bBlocked = false;
	FVector BlockPush = FVector::ZeroVector; // 벽에 막힌 이동에서, 겹침을 풀려고 몸을 밀어야 하는 방향 (아래 3번에서 벽을 따라 미끄러질 방향이 된다)
	if (bCheckWalls)
	{
		FVector NewPush = FVector::ZeroVector;
		const float NewDepth = GetPenetrationDepth(Body, UpdatedComponent->GetComponentTransform(), &NewPush);
		bBlocked = NewDepth > DepthTolerance && NewDepth > GetPenetrationDepth(Body, OldTransform) + 0.01f;
		if (bBlocked)
		{
			BlockPush = NewPush;
		}
	}

	// 올라설 수 없는 캐릭터와 새로 겹쳤나? (위 이동 전 검사가 못 막는 제자리 회전 등)
	// 벽과 달리 "살짝 닿음"도 허용하지 않는다. 겹치면 상대가 몸 안으로 파고든 것으로 보인다.
	// 동물 몸의 이동은 위에서 닿기 직전에 멈추므로 제자리 회전만 본다. (매 이동마다 보면 동물이 많을 때 비싸다)
	if (bBlocked == false && (Delta.IsNearlyZero() || Body->IsA<USkeletalMeshComponent>() == false))
	{
		// 이동 전보다 더 깊이 겹칠 때만 막는다. (이미 겹쳐 있으면 빠져나오는 이동은 허용. 0.1cm는 오차)
		const float NewPawnDepth = GetPawnPenetrationDepth(Body, UpdatedComponent->GetComponentTransform());
		if (NewPawnDepth > 0.1f)
		{
			const float OldPawnDepth = GetPawnPenetrationDepth(Body, OldTransform);
			bBlocked = NewPawnDepth > OldPawnDepth + 0.1f;

			// 이미 겹쳐 있으면(상대가 변신을 풀어 캡슐이 생긴 경우 등) 위아래로만 움직이는 것은 막지 않는다.
			// 겹친 채 서 있던 바닥이 사라져서 내려가는 이동까지 "더 깊이 겹친다"며 되돌리면, 상대 몸 속에 떠 있는 채로 걸린다.
			if (bBlocked && OldPawnDepth > SafetyOverlapDepth && Delta.Size2D() < 0.01f && OldTransform.GetRotation().Equals(UpdatedComponent->GetComponentQuat()))
			{
				bBlocked = false;
			}

			// 막힌 회전은 통째로 버리지 않고 막히지 않는 만큼만 돈다.
			// 통째로 버리면 닿는 경계에서 "돈다 → 막힌다"가 매 틱 번갈아 나서(이동하며 닿는 자리가 조금씩 바뀌므로) 몸이 덜덜 떨린다.
			// 돌 수 있는 가장 큰 각도에 붙어 있으면 위치가 바뀌어도 그 각도만 부드럽게 따라간다.
			if (bBlocked && Delta.IsNearlyZero())
			{
				const FQuat TargetRotation = UpdatedComponent->GetComponentQuat();
				for (const float Fraction : {0.5f, 0.25f, 0.125f})
				{
					Super::MoveUpdatedComponentImpl(FVector::ZeroVector, FQuat::Slerp(OldTransform.GetRotation(), TargetRotation, Fraction), false);
					if (GetPawnPenetrationDepth(Body, UpdatedComponent->GetComponentTransform()) <= OldPawnDepth + 0.1f)
					{
						return true;
					}
				}
			}
		}
	}

	if (bBlocked == false)
	{
		return bMoved;
	}

	// 3) 전보다 더 박혔으면 원래 위치/회전으로 되돌림
	Super::MoveUpdatedComponentImpl(OldTransform.GetLocation() - UpdatedComponent->GetComponentLocation(), OldTransform.GetRotation(), false);

	// 공중이면 낙하는 계속 (머리가 벽에 닿은 채 공중에 걸리지 않게)
	if (IsFalling() && FMath::IsNearlyZero(Delta.Z) == false)
	{
		return Super::MoveUpdatedComponentImpl(FVector(0.f, 0.f, Delta.Z), OldTransform.GetRotation(), bSweep, OutHit, Teleport);
	}

	// CMC에 "막혔다"고 알려줌 → 그 방향으로 더 밀지 않음
	// 벽에 막혔으면 그 벽 면의 방향을 알려 준다. CMC가 그 면을 따라 미끄러진다. (이동 방향의 반대를 알려 주면 미끄러질 방향이 없어서 벽에 닿는 순간 제자리에 선다)
	// 메시가 캡슐보다 넓은 물체는 캡슐이 벽에 닿기 전에 메시가 먼저 벽에 닿으므로, 이 처리가 벽을 따라 움직이는 것을 좌우한다.
	if (OutHit != nullptr && Delta.IsNearlyZero() == false)
	{
		FVector BlockNormal = -Delta.GetSafeNormal();
		if (IsMovingOnGround())
		{
			BlockPush.Z = 0.f; // 걸을 때 위로 밀려 올라가지 않게 수평으로
		}
		BlockPush = BlockPush.GetSafeNormal();
		if (BlockPush.IsNearlyZero() == false && FVector::DotProduct(Delta, BlockPush) < 0.f)
		{
			BlockNormal = BlockPush;
		}

		*OutHit = FHitResult(0.f);
		OutHit->bBlockingHit = true;
		OutHit->Normal = OutHit->ImpactNormal = BlockNormal;
		OutHit->Location = OutHit->ImpactPoint = OutHit->TraceStart = OldTransform.GetLocation();
		OutHit->TraceEnd = OldTransform.GetLocation() + Delta;
	}

	return false;
}

FVector UNACharacterMovementComponent::GetPenetrationAdjustment(const FHitResult& Hit) const
{
	// 다른 캐릭터(플레이어, 동물 AI, 물체로 변신한 플레이어)와 겹쳤을 때
	// 엔진은 겹침을 풀려고 최대 MaxDepenetrationWithPawn(100cm)만큼 캐릭터를 밀어낸다. 네트워크 지연으로 상대 위치가 내 캡슐 안으로 들어오기만 해도 내가 밀려난다.
	//  - 크게 겹친 것(2cm 초과): 밀어내지 않는다. 밖으로 나가는 이동은 위의 MoveComponentFlags 처리로 허용되고, 변신 등으로 크게 겹친 것은 UpdateOverlappedPawnIgnores가 푼다.
	//  - 살짝 겹친 것(2cm 이하): 엔진이 평소처럼 푼다. 안 풀면 겹친 채로 위, 옆, 점프 등 나가는 방향이 아닌 모든 이동이 막혀서 옆면에 붙은 채 움직이지도 점프하지도 못한다.
	//    이 정도는 화면에서 보이지 않는 거리라서 밀리는 것으로 느껴지지 않는다.
	const FVector Adjustment = Super::GetPenetrationAdjustment(Hit);
	if (Hit.HitObjectHandle.DoesRepresentClass(APawn::StaticClass()))
	{
		return Hit.PenetrationDepth <= PawnDepenetrationLimit ? Adjustment.GetClampedToMaxSize(PawnDepenetrationLimit + 0.25f) : FVector::ZeroVector;
	}

	return Adjustment;
}

void UNACharacterMovementComponent::JumpOff(AActor* MovementBaseActor)
{
	Super::JumpOff(MovementBaseActor);

	// 엔진 기본은 MaxSpeed(달리기 속도)의 85%만큼 밀고 점프 속도의 절반만큼 띄워서, 달리다 올라서면 너무 세게 튕겨 난다.
	// 방향은 그대로 두고 속도만 줄인다. (서버와 클라이언트가 같은 값으로 계산)
	const FVector Horizontal = FVector(Velocity.X, Velocity.Y, 0.f);
	const float HorizontalSpeed = Horizontal.Size();
	const float ClampedSpeed = FMath::Min(HorizontalSpeed, JumpOffMaxSpeed);
	const FVector ClampedHorizontal = HorizontalSpeed > UE_KINDA_SMALL_NUMBER ? Horizontal * (ClampedSpeed / HorizontalSpeed) : FVector::ZeroVector;
	Velocity = FVector(ClampedHorizontal.X, ClampedHorizontal.Y, FMath::Min(Velocity.Z, JumpOffMaxHopSpeed));
}

void UNACharacterMovementComponent::SetBase(UPrimitiveComponent* NewBase, const FName BoneName, bool bNotifyActor)
{
	// 다른 사람 화면의 캐릭터가 다른 캐릭터 위에 서 있는지는 서버가 정한 것(복제된 베이스)만 따른다.
	// 그 화면의 로컬 몸이 서버보다 앞서 가서 상대 캐릭터에 겹치면, 그 캐릭터의 바닥 검사가 그 몸을 밟은 것으로 잘못 잡는다.
	// 그러면 그 캐릭터가 서버 위치와 상관없이 그 몸에 실려 다닌다. (그 화면에서만 보인다)
	const bool bPawnBase = CharacterOwner != nullptr && NewBase != nullptr && NewBase->GetOwner() != CharacterOwner && Cast<APawn>(NewBase->GetOwner()) != nullptr;
	const bool bRefuse = bPawnBase && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy && NewBase != CharacterOwner->GetReplicatedBasedMovement().MovementBase;

	if (bPawnBase && NewBase != GetMovementBase() && CVarCollisionLog.GetValueOnGameThread())
	{
		const FBox BaseBox = NewBase->Bounds.GetBox();
		UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: %s %s on %s (feetZ=%.1f baseZ=[%.1f..%.1f] loc=%s)"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner),
			   bRefuse ? TEXT("REFUSED to stand") : TEXT("stands"), *GetNameSafe(NewBase->GetOwner()),
			   CharacterOwner->GetActorLocation().Z - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), BaseBox.Min.Z, BaseBox.Max.Z,
			   *CharacterOwner->GetActorLocation().ToCompactString());
	}

	if (bRefuse)
	{
		return;
	}

	Super::SetBase(NewBase, BoneName, bNotifyActor);
}

void UNACharacterMovementComponent::FindFloor(const FVector& CapsuleLocation, FFindFloorResult& OutFloorResult, bool bCanUseCachedLocation, const FHitResult* DownwardSweepResult) const
{
	Super::FindFloor(CapsuleLocation, OutFloorResult, bCanUseCachedLocation, DownwardSweepResult);

	// 다른 캐릭터의 몸 가장자리에 걸친 것은 바닥으로 보지 않는다.
	// 캡슐이 이 반지름(학생 50cm)으로 넓어서, 옆에 있는 낮은 물체의 윗면 가장자리가 캡슐 둥근 아랫부분에 닿는 것만으로 그 몸이 바닥으로 잡힌다.
	// 그러면 캡슐은 땅에 서 있는데도 그 물체가 무브먼트 베이스가 되어 물체가 움직일 때 같이 끌려다니고, 바닥 높이 보정으로 조금씩 위로 올라간다.
	// 캐릭터 위에 정말 서 있으면(밟은 점이 캡슐 중심 가까이) 바닥으로 본다.
	AActor* FloorActor = (CharacterOwner != nullptr && OutFloorResult.bBlockingHit) ? OutFloorResult.HitResult.GetActor() : nullptr;
	if (FloorActor == nullptr || FloorActor == CharacterOwner || Cast<APawn>(FloorActor) == nullptr)
	{
		return;
	}

	const float StandRadius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius() * 0.5f;
	const bool bUnderCenter = FVector::Dist2D(OutFloorResult.HitResult.ImpactPoint, CapsuleLocation) <= StandRadius;

	// 다른 사람 화면의 캐릭터는 서버가 정한 베이스(복제된 무브먼트 베이스)가 그 캐릭터일 때만 바닥으로 본다.
	const UPrimitiveComponent* ReplicatedBase = CharacterOwner->GetReplicatedBasedMovement().MovementBase;
	const bool bServerSaysStanding = CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy && ReplicatedBase != nullptr && ReplicatedBase->GetOwner() == FloorActor;

	if (bUnderCenter || bServerSaysStanding)
	{
		return;
	}

	// 그 캐릭터를 뺀 바닥을 다시 찾는다.
	UpdatedPrimitive->IgnoreActorWhenMoving(FloorActor, true);
	Super::FindFloor(CapsuleLocation, OutFloorResult, false, nullptr);
	UpdatedPrimitive->IgnoreActorWhenMoving(FloorActor, false);
}

bool UNACharacterMovementComponent::CanStepUp(const FHitResult& Hit) const
{
	// 다른 사람 화면의 캐릭터는 올라서지 않는다. 올라서는 것은 서버가 정하고, 그 결과를 위치와 베이스로 받는다.
	// 막혀서 제자리에 선 캐릭터는 걷기 애니메이션 때문에 속도가 복제되는데, 다른 화면은 그 속도로 위치를 이어서 움직이다 가까운 낮은 물체 위로 올라서 버린다.
	if (CharacterOwner != nullptr && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy && Cast<APawn>(Hit.GetActor()) != nullptr)
	{
		return false;
	}

	return Super::CanStepUp(Hit);
}

void UNACharacterMovementComponent::EjectFrom(const AActor* Other, bool bLaunch)
{
	if (HasValidData() == false || Other == nullptr)
	{
		return;
	}

	// 튕겨 나는 동안 Other를 이동에서 무시한다. (모든 머신)
	// 겹친 채로는 이 캐릭터의 몸이 Other의 새 캡슐에 막히거나 이동이 되돌려져서, 튕겨 나는 속도가 있어도 제자리에 걸린다.
	// 조종하는 클라이언트가 무시하지 않으면 서버와 다른 이동을 예측하고, 서버 보정을 받을 때마다 겹친 자리로 되돌아간다.
	if (const AActor* Previous = EjectedFromActor.Get(); Previous != nullptr && Previous != Other)
	{
		UpdatedPrimitive->IgnoreActorWhenMoving(const_cast<AActor*>(Previous), false);
	}
	UpdatedPrimitive->IgnoreActorWhenMoving(const_cast<AActor*>(Other), true);
	EjectedFromActor = Other;
	EjectIgnoreEndTime = GetWorld()->GetTimeSeconds() + EjectIgnoreDuration;

	// 진단: 튕긴 뒤 1.5초 동안 위치를 0.1초마다 기록한다. (UpdateCharacterStateBeforeMovement)
	EjectLogActor = Other;
	EjectLogEndTime = GetWorld()->GetTimeSeconds() + 1.5;
	NextEjectLogTime = 0.0;
	if (CVarCollisionLog.GetValueOnGameThread())
	{
		UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: %s is ejected from %s (launch=%d, ownerLoc=%s, otherLoc=%s, mode=%d)"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner),
			   *GetNameSafe(Other), bLaunch, *UpdatedComponent->GetComponentLocation().ToCompactString(), *Other->GetActorLocation().ToCompactString(), static_cast<int32>(MovementMode.GetValue()));
	}

	// 속도는 서버가 정하고 조종하는 클라이언트는 위치 보정으로 따라온다. (LaunchCharacter는 다음 이동 처리에서 적용된다)
	if (bLaunch == false || CharacterOwner->HasAuthority() == false)
	{
		return;
	}

	// Other의 위치에서 내 쪽으로 수평으로 밀려난다. 바로 위에 있어서 방향이 없으면 Other의 오른쪽으로 (항상 같은 방향이라 어긋나지 않는다)
	FVector Direction = (UpdatedComponent->GetComponentLocation() - Other->GetActorLocation()).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Other->GetActorRightVector().GetSafeNormal2D();
	}

	CharacterOwner->LaunchCharacter(Direction * EjectSpeed + FVector(0.f, 0.f, EjectHopSpeed), true, true);
}

UPrimitiveComponent* UNACharacterMovementComponent::GetBodyComponent() const
{
	if (CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return nullptr;
	}

	// 플레이어: 변신 상태에 따라 캐릭터가 알려줌 (사람 모습이면 nullptr) / AI 동물: 자기 SkeletalMesh
	const ANAPlayerCharacter* Player = Cast<ANAPlayerCharacter>(CharacterOwner);
	UPrimitiveComponent* Body = Player ? Player->GetDisguiseBodyComponent() : CharacterOwner->GetMesh();

	// 메시 콜리전을 꺼두면(NoCollision) 검사 안 함
	return (Body != nullptr && Body->IsCollisionEnabled()) ? Body : nullptr;
}

void UNACharacterMovementComponent::UpdateOverlappedPawnIgnores()
{
	if (HasValidData() == false || IsValid(GetWorld()) == false)
	{
		return;
	}

	// 캡슐이 이미 겹쳐 있는 캐릭터를, 겹침이 풀릴 때까지 이동에서 무시한다. (서로 밀지 않고는 풀 수 없는 겹침이기 때문)
	//  - 탑의 밑 플레이어가 변신을 풀면 사람 크기 캡슐이 생겨서, 위에 있던 플레이어가 그 캡슐 안에 들어온다.
	//  - 물체 모습의 캡슐은 낮은 물체일수록 메시보다 높아서(턱을 오르려고 키운다), 위에 선 플레이어의 메시가 밑 플레이어의 캡슐 안에 들어온다.
	// 엔진은 겹침을 밀어서 풀지만(GetPenetrationAdjustment로 끔), 그러면 겹친 채로 서로 막혀서 영영 못 빠져나온다.
	// 무시하는 동안은 서로 자유롭게 움직여서 걸어 나올 수 있고, 겹침이 풀리면 다시 서로 막는다.
	// 이미 무시 중인 캐릭터도 겹쳐 있는지 계속 봐야 하므로, 겹침 검사에서는 우리가 무시시킨 캐릭터를 빼지 않는다.
	FComponentQueryParams Params(SCENE_QUERY_STAT(NAOverlapIgnore), CharacterOwner);
	for (const AActor* IgnoredActor : UpdatedPrimitive->GetMoveIgnoreActors())
	{
		if (IgnoredActor != nullptr && IgnoredOverlappedPawns.Contains(IgnoredActor) == false)
		{
			Params.AddIgnoredActor(IgnoredActor);
		}
	}

	const FCollisionShape CapsuleShape = GetPawnCapsuleCollisionShape(SHRINK_None);
	const FVector CapsuleLocation = UpdatedComponent->GetComponentLocation();
	const FQuat CapsuleRotation = UpdatedComponent->GetComponentQuat();

	TArray<FOverlapResult> Overlaps;
	GetWorld()->OverlapMultiByChannel(Overlaps, CapsuleLocation, CapsuleRotation, UpdatedComponent->GetCollisionObjectType(), CapsuleShape, Params,
									  FCollisionResponseParams(UpdatedPrimitive->GetCollisionResponseToChannels()));

	const bool bSimulatedProxy = CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy;
	const UPrimitiveComponent* ReplicatedBase = CharacterOwner->GetReplicatedBasedMovement().MovementBase;

	// 물체 몸: 캡슐은 Pawn을 무시하고 몸은 스태틱 메시라서, 캡슐에 다른 물체 변신 플레이어의 메시가 겹쳐도 실제로 겹친 것이 아니다.
	// 이것을 겹침으로 보고 서로 무시하면 두 물체의 메시가 서로 통과해서 겹친다. 물체 몸은 몸 위에 서 있는 캐릭터만 무시한다.
	const UPrimitiveComponent* OwnerBody = GetBodyComponent();
	const bool bObjectOwner = OwnerBody != nullptr && OwnerBody->IsA<USkeletalMeshComponent>() == false;

	TSet<TWeakObjectPtr<const AActor>> NewIgnored;
	for (const FOverlapResult& Overlap : Overlaps)
	{
		const APawn* OverlappedPawn = Cast<APawn>(Overlap.GetActor());
		if (Overlap.bBlockingHit == false || OverlappedPawn == nullptr || Overlap.GetComponent() == nullptr)
		{
			continue;
		}

		if (bObjectOwner)
		{
			const ACharacter* OverlappedCharacter = Cast<ACharacter>(OverlappedPawn);
			if (OverlappedCharacter != nullptr && OverlappedCharacter->GetMovementBase() == OwnerBody && IsStandingOnTop(OverlappedCharacter, OwnerBody))
			{
				NewIgnored.Add(OverlappedPawn);
			}
			continue;
		}

		// 그 캐릭터 위에 서 있는 것(바닥)은 무시하지 않는다. 엔진이 풀어 주는 정도(PawnDepenetrationLimit 이하)로 겹친 것도 무시하지 않는다.
		//  - 내가 조종하거나 서버: 밀어서 겹침을 풀 방향이 위쪽이면 서 있는 것
		//  - 다른 사람 화면의 캐릭터: 서버가 정한 베이스(복제된 무브먼트 베이스)가 그 캐릭터일 때만 서 있는 것
		//    그 화면의 로컬 몸이 서버보다 앞서 가서 겹친 것을 위에 서 있는 것으로 보면, 그 캐릭터가 그 몸에 얹혀 끌려다닌다. (그 화면에서만 보인다)
		FMTDResult MTD;
		if (Overlap.GetComponent()->ComputePenetration(MTD, CapsuleShape, CapsuleLocation, CapsuleRotation) == false || MTD.Distance <= PawnDepenetrationLimit)
		{
			continue;
		}

		const bool bStandingOnIt = bSimulatedProxy
			? (ReplicatedBase != nullptr && ReplicatedBase->GetOwner() == OverlappedPawn)
			: MTD.Direction.Z >= GetWalkableFloorZ();
		if (bStandingOnIt == false)
		{
			NewIgnored.Add(OverlappedPawn);
		}
	}

	for (const TWeakObjectPtr<const AActor>& Old : IgnoredOverlappedPawns)
	{
		// 튕겨 나는 동안의 무시(EjectFrom)는 겹침이 풀려도 여기서 끝내지 않는다.
		if (const AActor* Actor = Old.Get(); Actor != nullptr && NewIgnored.Contains(Old) == false && Actor != EjectedFromActor.Get())
		{
			UpdatedPrimitive->IgnoreActorWhenMoving(const_cast<AActor*>(Actor), false);
			if (CVarCollisionLog.GetValueOnGameThread())
			{
				UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: %s stops ignoring %s"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner), *GetNameSafe(Actor));
			}
		}
	}

	for (const TWeakObjectPtr<const AActor>& New : NewIgnored)
	{
		if (const AActor* Actor = New.Get(); Actor != nullptr && IgnoredOverlappedPawns.Contains(New) == false)
		{
			UpdatedPrimitive->IgnoreActorWhenMoving(const_cast<AActor*>(Actor), true);
			if (CVarCollisionLog.GetValueOnGameThread())
			{
				UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: %s starts ignoring %s (objectOwner=%d ownerLoc=%s otherLoc=%s)"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner),
					   *GetNameSafe(Actor), bObjectOwner, *CapsuleLocation.ToCompactString(), *Actor->GetActorLocation().ToCompactString());
			}
		}
	}

	IgnoredOverlappedPawns = MoveTemp(NewIgnored);
}

// ============================================================
// 2. 검사 모양
// ============================================================

void UNACharacterMovementComponent::GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, bool bExcludeLowShapes, TArray<FBodyShape>& OutShapes) const
{
	// 메시는 캡슐에 붙어 있음 → 메시 상대 Transform × 캡슐 Transform = 메시 월드 Transform
	// (이동 전/후 위치를 검사해야 해서 지금 메시 위치 대신 직접 계산)
	const FTransform MeshTransform = Body->GetRelativeTransform() * CapsuleTransform;

	// 물체: 메시를 감싸는 상자 하나
	const USkeletalMeshComponent* SkeletalMesh = Cast<USkeletalMeshComponent>(Body);
	if (SkeletalMesh == nullptr)
	{
		const FBox LocalBox = Body->CalcBounds(FTransform(FQuat::Identity, FVector::ZeroVector, MeshTransform.GetScale3D())).GetBox();

		// 벽 검사: IgnoreBodyHeight만큼 들어 올린 상자 (턱, 계단은 캡슐이 넘으므로). 경사에 맞춰 기운 메시 그대로
		if (bExcludeLowShapes)
		{
			const FVector Location = MeshTransform.GetLocation() + FVector(0.f, 0.f, IgnoreBodyHeight) + MeshTransform.GetRotation().RotateVector(LocalBox.GetCenter());
			OutShapes.Add({FCollisionShape::MakeBox(LocalBox.GetExtent()), Location, MeshTransform.GetRotation()});
			return;
		}

		// 캐릭터끼리 충돌: 메시 바닥 면적 그대로, 발바닥부터 PawnGuardHeight까지 올라가는 똑바로 선 기둥
		// 메시만 쓰면 작은 물체가 사람 모습 캡슐의 둥근 아랫부분(좁다) 밑으로 파고들거나 낮게 뛴 캐릭터 밑으로 지나갈 수 있다.
		// 기둥은 상대 캡슐의 가장 넓은 부분(원통)에서 막히므로 어느 높이에서든 발 밑으로 들어갈 수 없다.
		// 경사에 맞춰 기운 것은 보이는 메시뿐이다. 기둥까지 기울면 높은 위쪽이 옆으로 크게 밀려서, 경사에서 상대와 엉뚱한 거리에서 막힌다.
		const USceneComponent* DefaultBody = CastChecked<USceneComponent>(Body->GetArchetype());
		const FTransform UprightTransform = FTransform(DefaultBody->GetRelativeRotation(), Body->GetRelativeLocation(), Body->GetRelativeScale3D()) * CapsuleTransform;
		const FVector Center = UprightTransform.GetLocation() + UprightTransform.GetRotation().RotateVector(LocalBox.GetCenter());
		const FVector Extent = LocalBox.GetExtent();
		const float BottomZ = Center.Z - Extent.Z;
		const float HalfHeight = FMath::Max(Extent.Z, PawnGuardHeight * 0.5f);
		OutShapes.Add({FCollisionShape::MakeBox(FVector(Extent.X, Extent.Y, HalfHeight)), FVector(Center.X, Center.Y, BottomZ + HalfHeight), UprightTransform.GetRotation()});
		return;
	}

	// 동물: Physics Asset의 모양들
	const UPhysicsAsset* PhysicsAsset = SkeletalMesh->GetPhysicsAsset();
	if (PhysicsAsset == nullptr)
	{
		return;
	}

	// 벽 검사: 발바닥 + IgnoreBodyHeight 보다 아래로 내려오는 모양(다리)은 제외 (턱, 계단은 캡슐이 넘으므로)
	// 캐릭터끼리 충돌: 제외하지 않음 (작은 동물은 몸 전체가 이 높이 안에 있어서, 제외하면 모양이 하나도 안 남아 아무에게도 막히지 않는다)
	const float IgnoreBelowZ = bExcludeLowShapes
		? CapsuleTransform.GetLocation().Z - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + IgnoreBodyHeight
		: TNumericLimits<float>::Lowest();

	// 애니메이션 포즈가 아니라 기본 포즈(Reference Pose)의 모양을 쓴다.
	// 애니메이션 포즈는 서버와 클라이언트(전용 서버는 애니메이션을 안 돌림)가 다르고 매 틱 바뀌어서, 닿는지 판정이 머신마다 달라지고 팔다리, 꼬리가 흔들릴 때마다 떨린다.
	// 기본 포즈는 같은 메시면 항상 같아서, 위치와 회전만 같으면 서버와 모든 클라이언트가 같은 판정을 한다.
	const USkeletalMesh* MeshAsset = SkeletalMesh->GetSkeletalMeshAsset();
	if (MeshAsset == nullptr)
	{
		return;
	}

	const FReferenceSkeleton& RefSkeleton = MeshAsset->GetRefSkeleton();
	if (RefPoseMesh.Get() != MeshAsset)
	{
		const TArray<FTransform>& LocalPose = RefSkeleton.GetRefBonePose();
		RefPoseComponentSpace.SetNum(LocalPose.Num());
		for (int32 Index = 0; Index < LocalPose.Num(); ++Index)
		{
			const int32 ParentIndex = RefSkeleton.GetParentIndex(Index);
			RefPoseComponentSpace[Index] = ParentIndex == INDEX_NONE ? LocalPose[Index] : LocalPose[Index] * RefPoseComponentSpace[ParentIndex];
		}
		RefPoseMesh = MeshAsset;
	}

	for (const USkeletalBodySetup* BodySetup : PhysicsAsset->SkeletalBodySetups)
	{
		const int32 BoneIndex = BodySetup ? RefSkeleton.FindBoneIndex(BodySetup->BoneName) : INDEX_NONE;
		if (BoneIndex == INDEX_NONE || RefPoseComponentSpace.IsValidIndex(BoneIndex) == false || BodySetup->CollisionReponse == EBodyCollisionResponse::BodyCollision_Disabled)
		{
			continue;
		}

		// 기본 포즈에서 이 본의 월드 Transform (메시 상대 Transform × 캡슐 Transform = 메시 월드 Transform)
		const FTransform BoneTransform = RefPoseComponentSpace[BoneIndex] * MeshTransform;
		const float Scale = BoneTransform.GetScale3D().GetAbsMax();

		// Physics Asset 모양은 본 기준으로 저장돼 있음 → 본 Transform으로 월드에 옮김
		for (const FKSphylElem& Capsule : BodySetup->AggGeom.SphylElems)
		{
			const float Radius = Capsule.Radius * Scale;
			const float HalfLength = Capsule.Length * 0.5f * Scale; // 원통 부분 절반 길이 (양 끝 반구 제외)
			const FVector Location = BoneTransform.TransformPosition(Capsule.Center);
			const FQuat Rotation = BoneTransform.GetRotation() * Capsule.Rotation.Quaternion();

			// 캡슐의 가장 낮은 점: 누워 있으면 중심 - 반지름, 서 있으면 중심 - (절반 길이 + 반지름)
			const float BottomZ = Location.Z - (HalfLength * FMath::Abs(Rotation.GetAxisZ().Z) + Radius);
			if (BottomZ >= IgnoreBelowZ)
			{
				OutShapes.Add({FCollisionShape::MakeCapsule(Radius, HalfLength + Radius), Location, Rotation});
			}
		}

		for (const FKSphereElem& Sphere : BodySetup->AggGeom.SphereElems)
		{
			const float Radius = Sphere.Radius * Scale;
			const FVector Location = BoneTransform.TransformPosition(Sphere.Center);
			if (Location.Z - Radius >= IgnoreBelowZ)
			{
				OutShapes.Add({FCollisionShape::MakeSphere(Radius), Location, FQuat::Identity});
			}
		}

		for (const FKBoxElem& Box : BodySetup->AggGeom.BoxElems)
		{
			const FVector HalfExtent = FVector(Box.X, Box.Y, Box.Z) * 0.5f * Scale;
			const FVector Location = BoneTransform.TransformPosition(Box.Center);
			const FQuat Rotation = BoneTransform.GetRotation() * Box.Rotation.Quaternion();

			// 상자의 가장 낮은 점: 중심 - 각 축 절반 길이가 위아래로 차지하는 높이의 합
			const float BottomZ = Location.Z
				- (FMath::Abs(Rotation.GetAxisX().Z) * HalfExtent.X + FMath::Abs(Rotation.GetAxisY().Z) * HalfExtent.Y + FMath::Abs(Rotation.GetAxisZ().Z) * HalfExtent.Z);
			if (BottomZ >= IgnoreBelowZ)
			{
				OutShapes.Add({FCollisionShape::MakeBox(HalfExtent), Location, Rotation});
			}
		}
	}
}

// ============================================================
// 3. 박힌 깊이 (벽 검사)
// ============================================================

float UNACharacterMovementComponent::GetPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, FVector* OutPushDirection) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터
	FComponentQueryParams Params(SCENE_QUERY_STAT(NABodyCollision), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	const ECollisionChannel Channel = Body->GetCollisionObjectType(); // 무엇에 막히는지는 메시 Collision 설정을 따름

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, CapsuleTransform, true, Shapes); // 벽 검사: 다리는 제외

	float Depth = 0.f;
	FVector Push = FVector::ZeroVector; // 겹침을 풀려는 방향들을 깊이로 가중해서 더한 것
	for (const FBodyShape& Shape : Shapes)
	{
		// 닿은 것 찾기
		//  - 동물: 캡슐 모양으로
		//  - 물체: 상자는 너무 크니 메시의 Simple Collision 그대로 (상자는 아래 깊이 계산에만 사용)
		TArray<FOverlapResult> Overlaps;
		if (Body->IsA<USkeletalMeshComponent>())
		{
			GetWorld()->OverlapMultiByChannel(Overlaps, Shape.Location, Shape.Rotation, Channel, Shape.Shape, Params,
											  FCollisionResponseParams(Body->GetCollisionResponseToChannels()));
		}
		else
		{
			const FTransform MeshTransform = Body->GetRelativeTransform() * CapsuleTransform;
			GetWorld()->ComponentOverlapMultiByChannel(Overlaps, Body, MeshTransform.GetLocation() + FVector(0.f, 0.f, IgnoreBodyHeight),
													   MeshTransform.GetRotation(), Channel, Params);
		}

		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (Overlap.bBlockingHit == false || Overlap.GetComponent() == nullptr)
			{
				continue;
			}

			// 올라설 수 없는 캐릭터(사람, 동물 모습)에 닿은 것은 여기서 막지 않음 (위 이동 전 검사가 처리)
			// 여기서 이동을 되돌리면 서로 밀 때 떨린다.
			// 올라설 수 있는 물체 변신 플레이어는 벽처럼 여기서 막는다. (동물, 물체 몸이 그 메시를 뚫지 않게. 낮은 모양은 빠져 있어서 턱을 올라서는 것은 막지 않는다)
			const APawn* OverlappedPawn = Cast<APawn>(Overlap.GetActor());
			// 동물 몸은 올라설 수 있는 물체 변신 플레이어도 이동 전 검사가 처리하므로 모든 캐릭터를 건너뛴다.
			// 물체 몸은 올라설 수 없는 캐릭터만 건너뛰고, 올라설 수 있는 물체 변신 플레이어는 벽처럼 여기서 막는다.
			if (OverlappedPawn != nullptr && (Body->IsA<USkeletalMeshComponent>() || OverlappedPawn->CanBeBaseForCharacter(CharacterOwner) == false))
			{
				continue;
			}

			const ACharacter* OverlappedCharacter = Cast<ACharacter>(OverlappedPawn);
			if (OverlappedCharacter != nullptr)
			{
				// Pawn을 무시하는 캐릭터의 캡슐은 충돌 대상이 아님 (물체로 변신한 캐릭터의 캡슐)
				// 이 검사의 채널은 스태틱 메시의 WorldDynamic이라서, 캡슐이 Pawn을 무시해도 WorldDynamic에는 Block이면 걸리기 때문에 직접 거른다.
				// 둘 다 물체로 변신했을 때 서로의 캡슐에 막히지 않고, 서로의 스태틱 메시로만 부딪힌다.
				const UCapsuleComponent* OverlappedCapsule = OverlappedCharacter->GetCapsuleComponent();
				if (Overlap.GetComponent() == OverlappedCapsule && OverlappedCapsule->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block)
				{
					continue;
				}

				// 이 몸 위에 서 있는 캐릭터는 막지 않음 (물체로 변신했을 때, 위에 올라선 플레이어 때문에 이동/회전이 계속 되돌려져서 덜덜 떨리지 않게)
				// 몸이 움직이면 올라선 캐릭터는 무브먼트 베이스로 같이 실려 간다.
				if (IsRidingOrCarrying(OverlappedCharacter, Body))
				{
					continue;
				}
			}

			// MTD = 겹침을 풀려면 어느 방향(= 닿은 면의 바깥 방향)으로 몇 cm 밀어야 하는지
			FMTDResult MTD;
			if (Overlap.GetComponent()->ComputePenetration(MTD, Shape.Shape, Shape.Location, Shape.Rotation) == false)
			{
				Depth += DepthTolerance + 1.f; // 계산이 안 되면 "박혔다"로만 취급
				continue;
			}

			// 면이 위를 봄(걸을 수 있는 기울기) = 바닥, 경사로, 계단 → 캡슐 담당이라 무시
			if (MTD.Direction.Z >= GetWalkableFloorZ())
			{
				continue;
			}

			// 캐릭터가 이 몸 위에 있음(몸을 아래로 밀어야 겹침이 풀림) = 천장이 아니라 위에 올라타거나 뛰어오른 것이므로 막지 않음
			if (OverlappedPawn != nullptr && MTD.Direction.Z <= -GetWalkableFloorZ())
			{
				continue;
			}

			Depth += MTD.Distance;
			Push += MTD.Direction * MTD.Distance;
		}
	}

	if (OutPushDirection != nullptr)
	{
		*OutPushDirection = Push.GetSafeNormal();
	}

	return Depth;
}

// ============================================================
// 4. 캐릭터끼리 충돌 (동물 몸 중 캡슐 바깥으로 튀어나온 부분)
// ============================================================

float UNACharacterMovementComponent::SweepBodyAgainstPawns(const UPrimitiveComponent* Body, const FVector& Delta, FHitResult& OutHit) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터 (준비 시간에 서로 부딪히지 않는 다른 역할)
	FComponentQueryParams Params(SCENE_QUERY_STAT(NAPawnSweep), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	const ECollisionChannel Channel = Body->GetCollisionObjectType(); // 무엇에 막히는지는 메시 Collision 설정을 따름

	// 월드의 정적 지형(바닥, 벽, 고정 소품)은 보지 않는다. 여기서는 캐릭터만 찾는다. (벽은 캡슐과 아래 벽 검사가 담당)
	// Sweep은 처음 막는 닿음까지만 알려 준다. 모양이 바닥에 조금이라도 박혀 있거나 벽 옆에 붙어 있으면 그것이 맨 앞에서 막아서, 그 뒤의 캐릭터가 하나도 안 보이고 몸이 그대로 파고든다.
	FCollisionResponseParams ResponseParams(Body->GetCollisionResponseToChannels());
	ResponseParams.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Ignore);

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, UpdatedComponent->GetComponentTransform(), false, Shapes); // 캐릭터끼리 충돌: 모든 모양을 씀 (낮은 모양도 제외하지 않음)

	const bool bSkeletal = Body->IsA<USkeletalMeshComponent>();

	// 이 닿음이 이동을 막는가? 막으면 닿는 시각(0~1)을 돌려줌
	const auto GetBlockingTime = [&](const FHitResult& Hit, float& OutTime) -> bool
	{
		// 캐릭터만
		const APawn* HitPawn = Cast<APawn>(Hit.GetActor());
		if (HitPawn == nullptr)
		{
			return false;
		}

		// 올라설 수 있는 캐릭터(물체로 변신한 플레이어)
		//  - 물체 몸: 캡슐이 맡는다. (캡슐이 그 메시에 막히고, 서로의 메시는 벽 검사가 본다)
		//  - 동물 몸: 몸 모양으로도 막는다. 동물 캡슐은 몸보다 작아서, 캡슐만 막으면 점프해 가장자리에 내려앉을 때 몸이 그 메시에 겹친다.
		//    그 메시 위로 올라서는 것은 아래의 "위를 보는 면은 무시"가 허용한다.
		if (bSkeletal == false && HitPawn->CanBeBaseForCharacter(CharacterOwner))
		{
			return false;
		}

		// 이 몸 위에 서 있는 캐릭터와 내가 서 있는 캐릭터는 막지 않음 (물체로 변신했을 때 위에 올라선 플레이어는 같이 실려 간다)
		if (IsRidingOrCarrying(HitPawn, Body))
		{
			return false;
		}

		// 면이 위를 봄(걸을 수 있는 기울기) = 상대 머리, 등 같은 곳
		//  - 동물: 올라서는 것은 캡슐 담당이라 무시
		//  - 물체: 캡슐이 Pawn을 무시하므로 여기서 막는다. 상대 위로 떨어지면 올라선 것으로 처리되어 엔진이 튕겨 낸다. (상대 캡슐 안으로 파고들지 않음)
		if (bSkeletal && Hit.Normal.Z >= GetWalkableFloorZ())
		{
			return false;
		}

		OutTime = Hit.Time;
		if (Hit.bStartPenetrating)
		{
			// 이미 겹쳐 있음: 더 깊이 들어가는 방향이면 막고, 빠져나오거나 옆으로 가면 통과
			if (FVector::DotProduct(Delta, Hit.Normal) >= 0.f)
			{
				return false;
			}
			OutTime = 0.f;
		}

		return true;
	};

	float BlockedTime = 1.f;
	for (const FBodyShape& Shape : Shapes)
	{
		// 막는 닿음이 있으면 그 뒤는 알려 주지 않으므로, 막지 않기로 한 닿음(올라선 캐릭터, 빠져나가는 겹침, 물체 변신 플레이어의 캡슐)이 앞을 막고 있으면
		// 그 컴포넌트를 빼고 다시 쓸어서 뒤에 숨은 캐릭터를 찾는다.
		FComponentQueryParams ShapeParams = Params;
		for (int32 Attempt = 0; Attempt < MaxPawnSweepAttempts; ++Attempt)
		{
			TArray<FHitResult> Hits;
			GetWorld()->SweepMultiByChannel(Hits, Shape.Location, Shape.Location + Delta, Shape.Rotation, Channel, Shape.Shape, ShapeParams, ResponseParams);

			const UPrimitiveComponent* HidingComponent = nullptr;
			for (const FHitResult& Hit : Hits)
			{
				if (Hit.bBlockingHit == false)
				{
					continue;
				}

				float HitTime = 1.f;
				if (GetBlockingTime(Hit, HitTime))
				{
					if (HitTime < BlockedTime)
					{
						BlockedTime = HitTime;
						OutHit = Hit;
					}
				}
				else
				{
					HidingComponent = Hit.GetComponent();
				}
			}

			if (HidingComponent == nullptr)
			{
				break;
			}
			ShapeParams.AddIgnoredComponent(HidingComponent);
		}
	}

	return BlockedTime;
}

bool UNACharacterMovementComponent::IsRidingOrCarrying(const APawn* Other, const UPrimitiveComponent* Body) const
{
	const ACharacter* OtherCharacter = Cast<ACharacter>(Other);
	if (OtherCharacter == nullptr || CharacterOwner == nullptr)
	{
		return false;
	}

	// Other가 내 몸 위에 서 있음 / 내가 Other 위에 서 있음
	// 베이스가 그 몸이어도 발이 그 몸의 윗면보다 한참 아래에 있으면 옆에서 겹친 것이므로 서 있는 것이 아니다.
	const UPrimitiveComponent* MyBase = CharacterOwner->GetMovementBase();
	return (OtherCharacter->GetMovementBase() == Body && IsStandingOnTop(OtherCharacter, Body))
		|| (MyBase != nullptr && MyBase->GetOwner() == Other && IsStandingOnTop(CharacterOwner, MyBase));
}

bool UNACharacterMovementComponent::IsStandingOnTop(const ACharacter* Character, const UPrimitiveComponent* Base)
{
	if (Character == nullptr || Base == nullptr)
	{
		return false;
	}

	// 발이 Base 바운드 높이의 절반보다 위에 있으면 서 있는 것으로 본다.
	// 땅에 서서 옆에 겹친 캐릭터는 발이 바닥 근처라서 걸러지고, 의자 앉는 면처럼 위가 고르지 않은 물체에 올라선 캐릭터는 윗면 높이가 달라도 서 있는 것으로 잡힌다.
	const FBox BaseBox = Base->Bounds.GetBox();
	const float FeetZ = Character->GetActorLocation().Z - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	return FeetZ >= BaseBox.Min.Z + BaseBox.GetSize().Z * 0.5f;
}

float UNACharacterMovementComponent::GetPawnPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터
	FComponentQueryParams Params(SCENE_QUERY_STAT(NAPawnOverlap), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	const ECollisionChannel Channel = Body->GetCollisionObjectType();
	const FCollisionResponseParams ResponseParams(Body->GetCollisionResponseToChannels());

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, CapsuleTransform, false, Shapes); // 캐릭터끼리 충돌과 같은 모양

	// 올라설 수 있는 캐릭터(물체 변신 플레이어)는 물체 몸은 캡슐과 벽 검사가 맡고, 동물 몸은 여기서 본다.
	const bool bSkeletal = Body->IsA<USkeletalMeshComponent>();

	float Depth = 0.f;
	for (const FBodyShape& Shape : Shapes)
	{
		TArray<FOverlapResult> Overlaps;
		GetWorld()->OverlapMultiByChannel(Overlaps, Shape.Location, Shape.Rotation, Channel, Shape.Shape, Params, ResponseParams);

		for (const FOverlapResult& Overlap : Overlaps)
		{
			// 위에 서 있는 캐릭터와 내가 서 있는 캐릭터는 겹쳐도 된다.
			const APawn* OverlappedPawn = Cast<APawn>(Overlap.GetActor());
			if (Overlap.bBlockingHit == false || Overlap.GetComponent() == nullptr || OverlappedPawn == nullptr
				|| (bSkeletal == false && OverlappedPawn->CanBeBaseForCharacter(CharacterOwner)) || IsRidingOrCarrying(OverlappedPawn, Body))
			{
				continue;
			}

			FMTDResult MTD;
			Depth += Overlap.GetComponent()->ComputePenetration(MTD, Shape.Shape, Shape.Location, Shape.Rotation) ? MTD.Distance : 1.f;
		}
	}

	return Depth;
}

void UNACharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	// 지난 이동에서 남은 값이 이번 이동에 섞이지 않게 비운다.
	bBlockedByPawn = false;

	// 튕겨 나는 동안의 무시가 끝났으면 다시 서로 막는다.
	const double Now = GetWorld()->GetTimeSeconds();
	if (const AActor* Ejected = EjectedFromActor.Get(); Ejected != nullptr && Now >= EjectIgnoreEndTime)
	{
		UpdatedPrimitive->IgnoreActorWhenMoving(const_cast<AActor*>(Ejected), false);
		EjectedFromActor.Reset();
	}

	// 진단: 튕긴 직후의 위치, 속도, 상대와의 거리
	if (const AActor* TracedActor = EjectLogActor.Get(); TracedActor != nullptr && Now < EjectLogEndTime && Now >= NextEjectLogTime && CVarCollisionLog.GetValueOnGameThread())
	{
		NextEjectLogTime = Now + 0.1;
		UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: eject trace %s loc=%s vel=%s mode=%d distTo%s=%.1f ignoring=%d"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner),
			   *UpdatedComponent->GetComponentLocation().ToCompactString(), *Velocity.ToCompactString(), static_cast<int32>(MovementMode.GetValue()), *GetNameSafe(TracedActor),
			   FVector::Dist2D(UpdatedComponent->GetComponentLocation(), TracedActor->GetActorLocation()), EjectedFromActor.IsValid());
	}

	// 이동하기 전에, 이미 겹쳐 있는 캐릭터를 캡슐이 무시하도록 정한다. (이동 데이터를 재실행할 때도 이 경로를 지난다)
	UpdateOverlappedPawnIgnores();

	// 이번 이동이 끝난 뒤 결과를 확인할 수 있게 시작 자리를 기억해 둔다. (UpdateCharacterStateAfterMovement)
	TickStartTransform = UpdatedComponent->GetComponentTransform();
	bHasTickStartTransform = true;
}

void UNACharacterMovementComponent::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);

	// 마지막 안전장치: 물체 몸이 이번 이동 전체에서 올라설 수 없는 캐릭터의 몸 안으로 새로 들어갔으면 이동 전 자리로 되돌린다.
	// 이동 하나하나는 MoveUpdatedComponentImpl이 막지만, 턱 오르기처럼 여러 번의 이동이 이어진 결과까지 보장하지는 못한다.
	// 작은 물체가 다른 캐릭터 발 밑으로 파고들 수 있는 길이 어디엔가 남아 있어도 최종 위치에서는 반드시 막는다.
	if (bHasTickStartTransform)
	{
		bHasTickStartTransform = false;

		const UPrimitiveComponent* Body = GetBodyComponent();
		if (Body != nullptr && Body->IsA<USkeletalMeshComponent>() == false)
		{
			const float StartDepth = GetPawnPenetrationDepth(Body, TickStartTransform);
			const float EndDepth = GetPawnPenetrationDepth(Body, UpdatedComponent->GetComponentTransform());

			// 진단: 물체 몸이 올라설 수 없는 캐릭터와 겹쳐 있는 채로 이동을 마쳤다. (0.5초에 한 번)
			const double Now = GetWorld()->GetTimeSeconds();
			if (EndDepth > SafetyOverlapDepth && Now >= NextOverlapLogTime && CVarCollisionLog.GetValueOnGameThread())
			{
				NextOverlapLogTime = Now + 0.5;
				const APawn* Nearest = nullptr;
				float NearestDistance = TNumericLimits<float>::Max();
				for (TActorIterator<APawn> It(GetWorld()); It; ++It)
				{
					const float Distance = FVector::Dist2D(It->GetActorLocation(), UpdatedComponent->GetComponentLocation());
					if (*It != CharacterOwner && Distance < NearestDistance)
					{
						Nearest = *It;
						NearestDistance = Distance;
					}
				}
				UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: OVERLAP %s body overlaps pawns by %.1f (startDepth=%.1f) loc=%s vel=%s nearest=%s dist2D=%.1f nearestLoc=%s"), *DescribeMachine(CharacterOwner),
					   *GetNameSafe(CharacterOwner), EndDepth, StartDepth, *UpdatedComponent->GetComponentLocation().ToCompactString(),
					   *Velocity.ToCompactString(), *GetNameSafe(Nearest), NearestDistance, Nearest ? *Nearest->GetActorLocation().ToCompactString() : TEXT("-"));
			}

			// 이동을 시작할 때 이미 겹쳐 있었으면 되돌리지 않는다. (상대가 변신을 풀어 캡슐이 생긴 경우 등)
			// 되돌리면 공중에서 낙하하다가 겹친 채로 다시 올려져서, 상대 몸 속에 떠 있는 채로 걸린다.
			if (StartDepth <= SafetyOverlapDepth && EndDepth > SafetyOverlapDepth)
			{
				if (CVarCollisionLog.GetValueOnGameThread())
				{
					UE_LOG(LogTemp, Warning, TEXT("[NACol] %s: SAFETY REVERT %s depth=%.1f from=%s to=%s"), *DescribeMachine(CharacterOwner), *GetNameSafe(CharacterOwner), EndDepth,
						   *UpdatedComponent->GetComponentLocation().ToCompactString(), *TickStartTransform.GetLocation().ToCompactString());
				}
				FVector RevertLocation = TickStartTransform.GetLocation();
				if (IsFalling())
				{
					RevertLocation.Z = UpdatedComponent->GetComponentLocation().Z; // 낙하는 계속
				}
				UpdatedComponent->SetWorldLocationAndRotation(RevertLocation, TickStartTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
				Velocity.X = 0.f;
				Velocity.Y = 0.f;
				bBlockedByPawn = true;
			}
		}
	}

	// 다른 캐릭터에 막혀 제자리에 서 있어도, 이동 입력이 있으면 걷기 애니메이션이 재생되도록 원래 가려던 속도를 유지한다.
	// 위치는 그대로라서 실제로는 움직이지 않는다. (애니메이션은 속도로 걷기/서기를 정한다)
	// 막힌 채로 미끄러지는 이동은 실제 속도가 있으므로 건드리지 않는다.
	const bool bPushingAgainstPawn = bBlockedByPawn && IsMovingOnGround() && Acceleration.IsNearlyZero() == false;
	bBlockedByPawn = false;
	if (bPushingAgainstPawn && Velocity.SizeSquared2D() < FMath::Square(BlockedVelocityTolerance))
	{
		Velocity = FVector(IntendedVelocity.X, IntendedVelocity.Y, 0.f);
	}
}

// ============================================================
// 5. 매 틱: 경사 기울이기 + 디버그
// ============================================================

void UNACharacterMovementComponent::UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime)
{
	// 목표: 변신 중이고 땅 위 → 밟은 바닥 기울기 / 그 외(사람 모습, 공중, 다른 캐릭터 위) → 똑바로
	// 다른 캐릭터 위에서는 기울이지 않는다. 밑 캐릭터의 메시가 둥글면 위의 메시가 기울면서 밑 메시에 파고들고, 밑이 움직이거나 기울 때 같이 흔들린다.
	FQuat TargetTilt = FQuat::Identity;
	const bool bOnPawn = Cast<APawn>(CurrentFloor.HitResult.GetActor()) != nullptr;
	if (Body != nullptr && IsMovingOnGround() && CurrentFloor.IsWalkableFloor() && bOnPawn == false)
	{
		// Z축 = 바닥 법선, X축 = 캐릭터 앞 방향인 회전 → 캡슐 기준으로 바꿈
		const FQuat CapsuleRotation = UpdatedComponent->GetComponentQuat();
		TargetTilt = CapsuleRotation.Inverse() * FRotationMatrix::MakeFromZX(CurrentFloor.HitResult.ImpactNormal, CapsuleRotation.GetForwardVector()).ToQuat();
	}

	// 이미 목표 기울기면 아무것도 안 함
	if (SlopeTilt.Equals(TargetTilt))
	{
		return;
	}
	SlopeTilt = FMath::QInterpTo(SlopeTilt, TargetTilt, DeltaTime, SlopeTiltSpeed);

	// 캡슐은 세워 둔 채 메시만 기울임 (CMC는 걷는 동안 캡슐이 똑바로 서 있어야 함)
	// 블루프린트에 설정된 원래 회전 위에 기울기를 얹음
	for (USceneComponent* Component : TArray<USceneComponent*>{CharacterOwner->GetMesh(), Body})
	{
		if (Component != nullptr)
		{
			const USceneComponent* DefaultComponent = CastChecked<USceneComponent>(Component->GetArchetype());
			Component->SetRelativeRotation(SlopeTilt * DefaultComponent->GetRelativeRotation().Quaternion());
		}
	}
}

void UNACharacterMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	// 다른 사람 화면의 캐릭터는 UpdateCharacterStateBeforeMovement를 거치지 않으므로 여기서 정한다.
	if (CharacterOwner != nullptr && CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		UpdateOverlappedPawnIgnores();
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return;
	}

	UPrimitiveComponent* Body = GetBodyComponent();
	UpdateSlopeTilt(Body, DeltaTime);

	//// 디버그: 검사 모양 그리기 (초록: 안 박힘, 빨강: 박힘)
	// if (Body == nullptr || bDebugBodyCollision == false)
	//{
	//	return;
	// }

	// const FTransform CapsuleTransform = UpdatedComponent->GetComponentTransform();
	// const FColor Color = GetPenetrationDepth(Body, CapsuleTransform) > DepthTolerance ? FColor::Red : FColor::Green;

	// TArray<FBodyShape> Shapes;
	// GetBodyShapes(Body, CapsuleTransform, true, Shapes);
	// for (const FBodyShape& Shape : Shapes)
	//{
	//	if (Shape.Shape.IsCapsule())
	//	{
	//		DrawDebugCapsule(GetWorld(), Shape.Location, Shape.Shape.GetCapsuleHalfHeight(), Shape.Shape.GetCapsuleRadius(), Shape.Rotation, Color);
	//	}
	//	else
	//	{
	//		DrawDebugBox(GetWorld(), Shape.Location, Shape.Shape.GetExtent(), Shape.Rotation, Color);
	//	}
	// }
}

// ============================================================
// 위치 고정 (제자리 회전)
// ============================================================

namespace
{
// 위치 고정 상태를 담는 저장된 이동
// 클라이언트는 이동마다 이 상태를 압축 플래그로 서버에 보내고, 서버 보정이 오면 이 이동을 다시 실행한다.
class FSavedMove_NACharacter : public FSavedMove_Character
{
public:
	using Super = FSavedMove_Character;

	FSavedMove_NACharacter()
		: bWantsPositionLock(false)
		, PositionLockTurn(0)
		, bWantsToRun(false)
	{
	}

	virtual void Clear() override
	{
		Super::Clear();
		bWantsPositionLock = false;
		PositionLockTurn = 0;
		bWantsToRun = false;
	}

	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
	{
		Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

		if (const UNACharacterMovementComponent* Movement = Cast<UNACharacterMovementComponent>(C->GetCharacterMovement()))
		{
			bWantsPositionLock = Movement->bWantsPositionLock;
			PositionLockTurn = Movement->PositionLockTurn;
			bWantsToRun = Movement->bWantsToRun;
		}
	}

	// 서버로 가는 CompressedFlags
	// 플래그가 다른 이동은 합쳐지지 않고 "중요한 이동"으로 취급된다. (부모의 CanCombineWith, IsImportantMove가 플래그를 비교한다)
	virtual uint8 GetCompressedFlags() const override
	{
		uint8 Result = Super::GetCompressedFlags();

		if (bWantsPositionLock)
		{
			Result |= FSavedMove_Character::FLAG_Custom_0;

			if (PositionLockTurn < 0)
			{
				Result |= FSavedMove_Character::FLAG_Custom_1;
			}
			else if (PositionLockTurn > 0)
			{
				Result |= FSavedMove_Character::FLAG_Custom_2;
			}
		}

		if (bWantsToRun)
		{
			Result |= FSavedMove_Character::FLAG_Custom_3;
		}

		return Result;
	}

	uint8 bWantsPositionLock : 1;
	int8 PositionLockTurn;
	uint8 bWantsToRun : 1;
};

class FNetworkPredictionData_Client_NACharacter : public FNetworkPredictionData_Client_Character
{
public:
	using Super = FNetworkPredictionData_Client_Character;

	explicit FNetworkPredictionData_Client_NACharacter(const UCharacterMovementComponent& ClientMovement)
		: Super(ClientMovement)
	{
	}

	virtual FSavedMovePtr AllocateNewMove() override
	{
		return MakeShared<FSavedMove_NACharacter>();
	}
};
} // namespace

void UNACharacterMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	// 위치 고정 회전 속도는 서버와 클라이언트가 같은 값으로 계산해야 하므로, 모든 머신에서 같은 데이터 에셋 값을 읽는다.
	UGameInstance* GameInstance = IsValid(GetWorld()) ? GetWorld()->GetGameInstance() : nullptr;
	if (IsValid(GameInstance))
	{
		UGameSettingManager* GameSettingManager = GameInstance->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			PositionLockTurnRate = GameSettingManager->GetPositionLockTurnRate();
		}
	}
}

FNetworkPredictionData_Client* UNACharacterMovementComponent::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		UNACharacterMovementComponent* MutableThis = const_cast<UNACharacterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_NACharacter(*this);
	}

	return ClientPredictionData;
}

void UNACharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	// 서버가 이동 데이터에서 위치 고정 상태를 읽는다. 클라이언트가 보정 후 이동을 다시 실행할 때도 이 경로를 지난다.
	bWantsPositionLock = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;

	PositionLockTurn = 0;
	if (bWantsPositionLock)
	{
		if ((Flags & FSavedMove_Character::FLAG_Custom_1) != 0)
		{
			PositionLockTurn = -1;
		}
		else if ((Flags & FSavedMove_Character::FLAG_Custom_2) != 0)
		{
			PositionLockTurn = 1;
		}
	}

	// 달리기도 같은 방식으로 서버가 이동 데이터에서 읽는다.
	bWantsToRun = (Flags & FSavedMove_Character::FLAG_Custom_3) != 0;
}

float UNACharacterMovementComponent::GetMaxSpeed() const
{
	// 달리는 이동은 MaxRunSpeed를 쓴다. (달리는 중 낙하할 때도 달리기 속도를 유지하던 기존 동작과 같게 지상/낙하만 바꾼다)
	// 달리기를 원하지 않는 캐릭터(AI 동물, 걷는 중)는 부모와 같다.
	if (bWantsToRun && !IsCrouching() && (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking || MovementMode == MOVE_Falling))
	{
		return MaxRunSpeed;
	}

	return Super::GetMaxSpeed();
}

bool UNACharacterMovementComponent::ShouldCorrectRotation() const
{
	// 위치 고정 중에는 서버의 위치 보정에 회전도 포함한다. (기본값은 항상 false라서 위치만 보정된다)
	return bWantsPositionLock;
}

void UNACharacterMovementComponent::ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds)
{
	// 이 캐릭터를 조종하는 머신: 로컬 플레이어의 의사를 이번 이동의 상태로 정한다.
	// bWantsPositionLock은 서버 보정 후 이동을 다시 실행할 때 덮어써지므로, 매 이동마다 의사(bPositionLockIntent)에서 다시 정한다.
	bWantsPositionLock = bPositionLockIntent;
	bWantsToRun = bRunIntent; // 달리기도 같은 이유로 매 이동마다 의사에서 다시 정한다.

	// 회전 입력은 -1, 0, 1로 줄인다. (이동 데이터의 플래그로 보내기 때문)
	constexpr float TurnInputDeadZone = 0.1f;
	PositionLockTurn = 0;
	if (bWantsPositionLock)
	{
		if (PendingPositionLockTurn > TurnInputDeadZone)
		{
			PositionLockTurn = 1;
		}
		else if (PendingPositionLockTurn < -TurnInputDeadZone)
		{
			PositionLockTurn = -1;
		}
	}
	PendingPositionLockTurn = 0.f;

	// 위치 고정 중에는 이동 입력을 쓰지 않는다. (회전만 한다)
	Super::ControlledCharacterMove(bWantsPositionLock ? FVector::ZeroVector : InputVector, DeltaSeconds);
}

void UNACharacterMovementComponent::PhysicsRotation(float DeltaTime)
{
	if (bWantsPositionLock == false)
	{
		Super::PhysicsRotation(DeltaTime);
		return;
	}

	// 위치 고정: 입력 방향으로 고정 속도로 회전한다. 이동 방향을 바라보는 회전은 쓰지 않는다.
	// MoveUpdatedComponent를 거치므로 변신 메시가 벽에 박히는 회전은 서버와 클라이언트 모두에서 막힌다.
	if (HasValidData() == false || PositionLockTurn == 0)
	{
		return;
	}

	FRotator NewRotation = UpdatedComponent->GetComponentRotation();
	NewRotation.Yaw += PositionLockTurn * PositionLockTurnRate * DeltaTime;
	MoveUpdatedComponent(FVector::ZeroVector, NewRotation, false);
}

void UNACharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	// 위치 고정 중 지상에서는 제자리에 선다. (시작하는 순간 남아 있던 속도도 바로 없어진다)
	if (bWantsPositionLock && IsMovingOnGround())
	{
		Velocity = FVector::ZeroVector;
		return;
	}

	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);

	// 이동하기 전의 속도를 기억해 둔다. 다른 캐릭터에 막혀 속도가 0이 되어도 걷기 애니메이션을 유지하는 데 쓴다.
	IntendedVelocity = Velocity;
}
