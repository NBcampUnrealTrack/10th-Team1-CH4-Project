// Copyright OneBee Studios. All rights reserved.

#include "Character/NACharacterMovementComponent.h"

#include "DrawDebugHelpers.h"

#include "Character/NAPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Pawn.h"
#include "Manager/GameSettingManager.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

namespace
{
// 다른 캐릭터에 막혔을 때 맞닿지 않고 이만큼(cm) 떨어져 멈춤 (맞닿은 채로 서면 매 틱 닿음 판정이 흔들림)
// 서로 밀 때 걷기 애니메이션으로 팔다리 모양이 매 틱 몇 mm씩 바뀌므로, 그 흔들림에 닿았다 떨어졌다 하며 떨리지 않도록 조금 넉넉히 둔다.
constexpr float PawnBlockGap = 0.5f;
} // namespace

// ============================================================
// 1. 이동 / 회전 검사 (CMC의 모든 이동과 회전이 여기를 거침)
// ============================================================

bool UNACharacterMovementComponent::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
															 FHitResult* OutHit, ETeleportType Teleport)
{
	const UPrimitiveComponent* Body = GetBodyComponent();
	const FTransform OldTransform = UpdatedComponent->GetComponentTransform();

	// 검사 안 하는 경우: 순간이동 / Sweep 없이 강제로 옮김 / 다른 사람 화면의 캐릭터(서버가 이미 검사함)
	const bool bCheckBody = CharacterOwner != nullptr && Teleport == ETeleportType::None && (bSweep || Delta.IsNearlyZero()) && CharacterOwner->GetLocalRole() != ROLE_SimulatedProxy;

	// 0) 캐릭터끼리: 캡슐은 다른 캐릭터를 무시하므로, 메시 모양으로 먼저 닿는 곳까지만 이동하도록 줄인다.
	//    줄인 이동은 "그 지점에서 막혔다"는 닿음 정보와 함께 CMC에 돌려주므로, 벽에 막힌 것처럼 미끄러지거나 제자리에 선다.
	FVector MoveDelta = Delta;
	float PawnTime = 1.f; // 요청한 이동 중 어디까지 갈 수 있는가 (0~1)
	FHitResult PawnHit;
	const APawn* UnclimbablePawn = nullptr; // 이번 이동이 위에 떨어져 멈춘, 올라설 수 없는 캐릭터
	if (bCheckBody && Delta.IsNearlyZero() == false)
	{
		const UPrimitiveComponent* PawnBody = GetPawnBodyComponent(Body);
		if (PawnBody != nullptr)
		{
			PawnTime = SweepBodyAgainstPawns(PawnBody, Delta, PawnHit);
		}

		// 낙하 중이면: 다른 캐릭터의 메시 위에 닿는지도 본다. (올라설 수 있으면 착지, 올라설 수 없으면 튕겨 냄)
		if (IsFalling() && Delta.Z < 0.f)
		{
			FHitResult LandingHit;
			const APawn* LandingUnclimbablePawn = nullptr;
			const float LandingTime = SweepLanding(Delta, LandingHit, LandingUnclimbablePawn);
			if (LandingTime < PawnTime)
			{
				PawnTime = LandingTime;
				PawnHit = LandingHit;
				UnclimbablePawn = LandingUnclimbablePawn;
			}
		}

		if (PawnTime < 1.f)
		{
			PawnTime = static_cast<float>(FMath::Max(0.0, PawnTime - PawnBlockGap / Delta.Size())); // 살짝 떨어져서 멈춤
			MoveDelta = Delta * PawnTime;
		}
	}

	// 1) 캡슐로 이동/회전 (캡슐은 다른 캐릭터를 무시하므로 월드만 막는다)
	const bool bMoved = Super::MoveUpdatedComponentImpl(MoveDelta, NewRotation, bSweep, OutHit, Teleport);

	// 줄인 이동의 닿음 정보를, 요청한 이동 기준으로 CMC에 돌려줌
	if (PawnTime < 1.f && OutHit != nullptr)
	{
		if (OutHit->bBlockingHit)
		{
			OutHit->Time *= PawnTime; // 월드가 더 먼저 막음
		}
		else if (UnclimbablePawn != nullptr)
		{
			// 올라설 수 없는 캐릭터 위: 막혔다고 알리면 CMC가 그 위를 바닥으로 착지시키므로 알리지 않고, 닿은 자리에서 멈추기만 한다.
			// 이동이 끝난 뒤(UpdateCharacterStateAfterMovement) 그 캐릭터에서 튕겨 낸다.
			UnclimbablePawnLandedOn = UnclimbablePawn;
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

	// 변신 메시(벽 검사: 동물, AI, 물체)가 없거나 검사 안 하는 이동이면 끝
	if (Body == nullptr || bCheckBody == false)
	{
		return bMoved;
	}

	// 2) 메시가 벽에 박혔나? 박혔으면 이동 전과 비교
	//    안 박힘 / 살짝 닿음 / 전보다 덜 박힘(빠져나오는 중) → 통과
	const float NewDepth = GetPenetrationDepth(Body, UpdatedComponent->GetComponentTransform());
	if (NewDepth <= DepthTolerance || NewDepth <= GetPenetrationDepth(Body, OldTransform) + 0.01f)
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

	// CMC에 "이동 방향으로 막혔다"고 알려줌 → 그 방향으로 더 밀지 않음
	if (OutHit != nullptr && Delta.IsNearlyZero() == false)
	{
		*OutHit = FHitResult(0.f);
		OutHit->bBlockingHit = true;
		OutHit->Normal = OutHit->ImpactNormal = -Delta.GetSafeNormal();
		OutHit->Location = OutHit->ImpactPoint = OutHit->TraceStart = OldTransform.GetLocation();
		OutHit->TraceEnd = OldTransform.GetLocation() + Delta;
	}

	return false;
}

UPrimitiveComponent* UNACharacterMovementComponent::GetBodyComponent() const
{
	if (CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return nullptr;
	}

	// 플레이어: 변신 상태에 따라 캐릭터가 알려줌 (학생 모습이면 nullptr) / AI 동물: 자기 SkeletalMesh
	const ANAPlayerCharacter* Player = Cast<ANAPlayerCharacter>(CharacterOwner);
	UPrimitiveComponent* Body = Player ? Player->GetDisguiseBodyComponent() : CharacterOwner->GetMesh();

	// 메시 콜리전을 꺼두면(NoCollision) 검사 안 함
	return (Body != nullptr && Body->IsCollisionEnabled()) ? Body : nullptr;
}

// ============================================================
// 2. 검사 모양
// ============================================================

void UNACharacterMovementComponent::GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, bool bExcludeLowShapes, TArray<FBodyShape>& OutShapes) const
{
	// 메시는 캡슐에 붙어 있음 → 메시 상대 Transform × 캡슐 Transform = 메시 월드 Transform
	// (이동 전/후 위치를 검사해야 해서 지금 메시 위치 대신 직접 계산)
	const FTransform MeshTransform = Body->GetRelativeTransform() * CapsuleTransform;

	// 물체: 메시를 감싸는 상자 하나, IgnoreBodyHeight만큼 올려서
	const USkeletalMeshComponent* SkeletalMesh = Cast<USkeletalMeshComponent>(Body);
	if (SkeletalMesh == nullptr)
	{
		const FBox LocalBox = Body->CalcBounds(FTransform(FQuat::Identity, FVector::ZeroVector, MeshTransform.GetScale3D())).GetBox();
		const FVector Location = MeshTransform.GetLocation() + FVector(0.f, 0.f, IgnoreBodyHeight) + MeshTransform.GetRotation().RotateVector(LocalBox.GetCenter());
		OutShapes.Add({FCollisionShape::MakeBox(LocalBox.GetExtent()), Location, MeshTransform.GetRotation()});
		return;
	}

	// 동물: Physics Asset의 캡슐들
	const UPhysicsAsset* PhysicsAsset = SkeletalMesh->GetPhysicsAsset();
	if (PhysicsAsset == nullptr)
	{
		return;
	}

	// 벽 검사: 발바닥 + IgnoreBodyHeight 보다 아래로 내려오는 캡슐(다리)은 제외 (턱, 계단은 캡슐이 넘으므로)
	// 캐릭터끼리 충돌: 제외하지 않음 (작은 동물은 몸 전체가 이 높이 안에 있어서, 제외하면 모양이 하나도 안 남아 아무에게도 막히지 않는다)
	const float IgnoreBelowZ = bExcludeLowShapes
		? CapsuleTransform.GetLocation().Z - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + IgnoreBodyHeight
		: TNumericLimits<float>::Lowest();

	for (const USkeletalBodySetup* BodySetup : PhysicsAsset->SkeletalBodySetups)
	{
		const int32 BoneIndex = BodySetup ? SkeletalMesh->GetBoneIndex(BodySetup->BoneName) : INDEX_NONE;
		if (BoneIndex == INDEX_NONE || BodySetup->CollisionReponse == EBodyCollisionResponse::BodyCollision_Disabled)
		{
			continue;
		}

		// 지금 애니메이션 포즈에서 이 본의 월드 Transform
		const FTransform BoneTransform = SkeletalMesh->GetBoneTransform(BoneIndex, MeshTransform);
		const float Scale = BoneTransform.GetScale3D().GetAbsMax();

		for (const FKSphylElem& Capsule : BodySetup->AggGeom.SphylElems)
		{
			// Physics Asset 캡슐은 본 기준으로 저장돼 있음 → 본 Transform으로 월드에 옮김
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
	}
}

// ============================================================
// 3. 박힌 깊이
// ============================================================

float UNACharacterMovementComponent::GetPenetrationDepth(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터
	FComponentQueryParams Params(SCENE_QUERY_STAT(NABodyCollision), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	const ECollisionChannel Channel = Body->GetCollisionObjectType(); // 무엇에 막히는지는 메시 Collision 설정을 따름

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, CapsuleTransform, true, Shapes); // 벽 검사: 다리는 제외

	float Depth = 0.f;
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

			// 메시(동물/AI)가 다른 캐릭터에 닿은 것은 여기서 막지 않음 (위 이동 전 검사가 처리)
			// 여기서 이동을 되돌리면 서로 밀 때 떨리고, 상대 위에 올라서는 것도 방해한다. (물체 변신 상자 검사는 그대로)
			const APawn* OverlappedPawn = Cast<APawn>(Overlap.GetActor());
			if (Body->IsA<USkeletalMeshComponent>() && OverlappedPawn != nullptr)
			{
				continue;
			}

			const ACharacter* OverlappedCharacter = Cast<ACharacter>(OverlappedPawn);
			if (OverlappedCharacter != nullptr)
			{
				// 다른 캐릭터의 캡슐은 충돌 대상이 아님 (캐릭터끼리는 캡슐이 아니라 메시로만 부딪힘)
				if (Overlap.GetComponent() == OverlappedCharacter->GetCapsuleComponent())
				{
					continue;
				}

				// 이 몸 위에 서 있는 캐릭터는 막지 않음 (물체로 변신했을 때, 위에 올라선 플레이어 때문에 이동/회전이 계속 되돌려져서 덜덜 떨리지 않게)
				// 몸이 움직이면 올라선 캐릭터는 무브먼트 베이스로 같이 실려 간다.
				if (OverlappedCharacter->GetMovementBase() == Body)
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
		}
	}

	return Depth;
}

// ============================================================
// 4. 캐릭터끼리 충돌 (캡슐은 Pawn을 무시 → 메시 모양으로 서로 막음 / 올라서기)
// ============================================================

const UPrimitiveComponent* UNACharacterMovementComponent::GetPawnBodyComponent(const UPrimitiveComponent* DisguiseBody) const
{
	// 동물 변신 / AI: 변신 메시(= 자기 스켈레탈 메시). 물체 변신(스태틱 메시)은 벽 검사에서 따로 하므로 여기서는 제외
	if (DisguiseBody != nullptr)
	{
		return DisguiseBody->IsA<USkeletalMeshComponent>() ? DisguiseBody : nullptr;
	}

	// 학생, 교수 모습: 자기 스켈레탈 메시 (메시 콜리전이 꺼져 있으면 검사 안 함: 준비 시간, 물체 변신 중)
	const UPrimitiveComponent* Mesh = CharacterOwner ? CharacterOwner->GetMesh() : nullptr;
	return (Mesh != nullptr && Mesh->IsCollisionEnabled()) ? Mesh : nullptr;
}

float UNACharacterMovementComponent::SweepBodyAgainstPawns(const UPrimitiveComponent* Body, const FVector& Delta, FHitResult& OutHit) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터
	FComponentQueryParams Params(SCENE_QUERY_STAT(NAPawnSweep), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	const ECollisionChannel Channel = Body->GetCollisionObjectType(); // 무엇에 막히는지는 메시 Collision 설정을 따름
	const FCollisionResponseParams ResponseParams(Body->GetCollisionResponseToChannels());

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, UpdatedComponent->GetComponentTransform(), false, Shapes); // 캐릭터끼리 충돌: 모든 캡슐을 씀 (낮은 캡슐도 제외하지 않음)

	float BlockedTime = 1.f;
	for (const FBodyShape& Shape : Shapes)
	{
		TArray<FHitResult> Hits;
		GetWorld()->SweepMultiByChannel(Hits, Shape.Location, Shape.Location + Delta, Shape.Rotation, Channel, Shape.Shape, Params, ResponseParams);

		for (const FHitResult& Hit : Hits)
		{
			// 캐릭터만 (벽은 캡슐과 위의 벽 검사가 담당)
			if (Hit.bBlockingHit == false || Cast<APawn>(Hit.GetActor()) == nullptr)
			{
				continue;
			}

			// 면이 위를 봄(걸을 수 있는 기울기) = 상대 머리, 등 같은 곳 → 올라서는 것은 캡슐 담당이라 무시
			if (Hit.Normal.Z >= GetWalkableFloorZ())
			{
				continue;
			}

			float HitTime = Hit.Time;
			if (Hit.bStartPenetrating)
			{
				// 이미 겹쳐 있음: 더 깊이 들어가는 방향이면 막고, 빠져나오거나 옆으로 가면 통과
				if (FVector::DotProduct(Delta, Hit.Normal) >= 0.f)
				{
					continue;
				}
				HitTime = 0.f;
			}

			if (HitTime < BlockedTime)
			{
				BlockedTime = HitTime;
				OutHit = Hit;
			}
		}
	}

	return BlockedTime;
}

float UNACharacterMovementComponent::SweepLanding(const FVector& Delta, FHitResult& OutHit, const APawn*& OutUnclimbablePawn) const
{
	FComponentQueryParams Params(SCENE_QUERY_STAT(NALandingSweep), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());

	// 캡슐은 Pawn을 무시하지만, 착지 검사에서만 Pawn을 막는 것으로 취급해서 캐릭터의 메시에 닿게 한다.
	FCollisionResponseParams ResponseParams(UpdatedPrimitive->GetCollisionResponseToChannels());
	ResponseParams.CollisionResponse.SetResponse(ECC_Pawn, ECR_Block);

	const FVector Start = UpdatedComponent->GetComponentLocation();
	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByChannel(Hits, Start, Start + Delta, UpdatedComponent->GetComponentQuat(), UpdatedComponent->GetCollisionObjectType(),
									GetPawnCapsuleCollisionShape(SHRINK_None), Params, ResponseParams);

	for (const FHitResult& Hit : Hits)
	{
		if (Hit.bBlockingHit == false)
		{
			continue;
		}

		// 월드가 먼저 막거나, 이미 겹쳐 있거나, 위를 보는 면이 아니면 착지 없음 (평소 이동이 처리)
		const APawn* HitPawn = Cast<APawn>(Hit.GetActor());
		if (HitPawn == nullptr || Hit.bStartPenetrating || IsWalkable(Hit) == false)
		{
			return 1.f;
		}

		// 올라설 수 없는 캐릭터(동물, 학생/교수 모습): 캡슐이 다른 캐릭터를 무시해서 그냥 두면 이 캐릭터를 통과해 버린다.
		// 닿은 자리에서 멈추고, 호출한 쪽이 그 캐릭터에서 튕겨 내도록 알려 준다.
		if (HitPawn->CanBeBaseForCharacter(CharacterOwner) == false)
		{
			OutUnclimbablePawn = HitPawn;
		}

		OutHit = Hit;
		return Hit.Time;
	}

	return 1.f;
}

bool UNACharacterMovementComponent::FloorSweepTest(FHitResult& OutHit, const FVector& Start, const FVector& End, ECollisionChannel TraceChannel,
												   const FCollisionShape& CollisionShape, const FCollisionQueryParams& Params, const FCollisionResponseParams& ResponseParam) const
{
	// 1) 평소 바닥 (월드)
	bool bBlocking = Super::FloorSweepTest(OutHit, Start, End, TraceChannel, CollisionShape, Params, ResponseParam);

	// 2) 올라설 수 있는 캐릭터(변신한 플레이어, AI)의 메시도 바닥으로 인정
	//    캡슐은 Pawn을 무시하므로, 바닥 검사에서만 Pawn을 막는 것으로 취급한다.
	FCollisionResponseParams PawnResponse = ResponseParam;
	PawnResponse.CollisionResponse.SetResponse(ECC_Pawn, ECR_Block);

	TArray<FHitResult> Hits;
	GetWorld()->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, TraceChannel, CollisionShape, Params, PawnResponse);

	for (const FHitResult& Hit : Hits)
	{
		if (Hit.bBlockingHit == false)
		{
			continue;
		}

		// 가장 가까운 막는 것이 올라설 수 있는 캐릭터이고, 월드 바닥보다 가까우면 그걸 바닥으로 씀
		const APawn* HitPawn = Cast<APawn>(Hit.GetActor());
		if (HitPawn != nullptr && HitPawn->CanBeBaseForCharacter(CharacterOwner) && (bBlocking == false || Hit.Time < OutHit.Time))
		{
			OutHit = Hit;
			bBlocking = true;
		}
		break;
	}

	return bBlocking;
}

// ============================================================
// 4-1. 움직이는 플레이어 위에서 떨어뜨리기
// ============================================================

bool UNACharacterMovementComponent::GetKnockOffVelocity(FVector& OutLaunchVelocity) const
{
	if (bKnockOffFromMovingPlayer == false || CharacterOwner == nullptr || IsMovingOnGround() == false)
	{
		return false;
	}

	// 밟고 있는 것이 다른 플레이어인가 (변신한 플레이어는 메시/스태틱 메시가 바닥이 되고, 둘 다 주인은 그 플레이어)
	const UPrimitiveComponent* Base = CharacterOwner->GetMovementBase();
	const ANAPlayerCharacter* BasePlayer = Base != nullptr ? Cast<ANAPlayerCharacter>(Base->GetOwner()) : nullptr;
	if (BasePlayer == nullptr || BasePlayer == CharacterOwner)
	{
		return false;
	}

	// 밑 플레이어가 움직이고 있는가. 속도만 보므로 제자리 회전(위치 고정)은 움직임으로 치지 않는다.
	const FVector BaseVelocity = BasePlayer->GetVelocity();
	if (BaseVelocity.SizeSquared() <= FMath::Square(KnockOffBaseSpeed))
	{
		return false;
	}

	// 밑이 움직이는 반대 방향으로 민다. (발판이 빠져나가면 뒤로 밀려나는 것처럼)
	// 밑이 위아래로만 움직이면 방향이 없으므로 밑 플레이어 중심에서 바깥쪽으로, 그것도 안 되면 내 뒤쪽으로 민다.
	FVector PushDirection = -BaseVelocity.GetSafeNormal2D();
	if (PushDirection.IsNearlyZero())
	{
		PushDirection = (CharacterOwner->GetActorLocation() - BasePlayer->GetActorLocation()).GetSafeNormal2D();
	}
	if (PushDirection.IsNearlyZero())
	{
		PushDirection = -CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	}

	OutLaunchVelocity = PushDirection * KnockOffPushSpeed + FVector(0.f, 0.f, KnockOffHopSpeed);
	return true;
}

FVector UNACharacterMovementComponent::GetKnockOffVelocityFrom(const AActor* FromPawn) const
{
	// FromPawn 중심에서 바깥쪽으로 민다. 겹쳐서 방향이 없으면 내 뒤쪽으로 민다. (서버/클라이언트가 같은 값이 나오도록 랜덤을 쓰지 않음)
	FVector PushDirection = (CharacterOwner->GetActorLocation() - FromPawn->GetActorLocation()).GetSafeNormal2D();
	if (PushDirection.IsNearlyZero())
	{
		PushDirection = -CharacterOwner->GetActorForwardVector().GetSafeNormal2D();
	}

	// 튕겨 내는 속도는 움직이는 플레이어 위에서 떨어뜨릴 때와 같은 값을 쓴다. (설정을 못 읽었을 때를 위해 최소값을 둠)
	const float PushSpeed = KnockOffPushSpeed > 0.f ? KnockOffPushSpeed : 350.f;
	const float HopSpeed = KnockOffHopSpeed > 0.f ? KnockOffHopSpeed : 250.f;
	return PushDirection * PushSpeed + FVector(0.f, 0.f, HopSpeed);
}

void UNACharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	// 지난 이동에서 남은 값이 이번 이동에 섞이지 않게 비운다. (올라설 수 없는 캐릭터 위 착지는 이번 이동 중에 다시 정해진다)
	UnclimbablePawnLandedOn.Reset();

	// 이동 직전에 확인하므로, Launch는 바로 이어지는 HandlePendingLaunch에서 이번 이동에 적용된다. (낙하 상태가 되고 바닥 정보는 사라짐)
	// 서버와 이 캐릭터를 조종하는 클라이언트가 각자 같은 검사를 하므로, 다시 올라서도 밑이 움직이는 동안은 또 튕겨 난다.
	FVector LaunchVelocity;
	if (GetKnockOffVelocity(LaunchVelocity))
	{
		Launch(LaunchVelocity);
	}
}

void UNACharacterMovementComponent::UpdateCharacterStateAfterMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateAfterMovement(DeltaSeconds);

	// 이번 이동에서 올라설 수 없는 캐릭터(동물, 학생/교수 모습) 위에 떨어졌으면, 그 위에 서지 못하게 튕겨 낸다.
	// 이동마다 정하고 바로 쓰므로 다음 이동으로 넘어가지 않는다. (서버와 이 캐릭터를 조종하는 클라이언트가 같은 이동에서 같은 검사를 함)
	const APawn* LandedOnPawn = UnclimbablePawnLandedOn.Get();
	UnclimbablePawnLandedOn.Reset();
	if (LandedOnPawn == nullptr || CharacterOwner == nullptr || IsFalling() == false)
	{
		return;
	}

	Velocity = GetKnockOffVelocityFrom(LandedOnPawn);
}

// ============================================================
// 5. 매 틱: 경사 기울이기 + 디버그
// ============================================================

void UNACharacterMovementComponent::UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime)
{
	// 목표: 변신 중이고 땅 위 → 밟은 바닥 기울기 / 그 외(학생 모습, 공중) → 똑바로
	FQuat TargetTilt = FQuat::Identity;
	if (Body != nullptr && IsMovingOnGround() && CurrentFloor.IsWalkableFloor())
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

	if (IsValid(GetWorld()) && IsValid(GetWorld()->GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			bKnockOffFromMovingPlayer = GameSettingManager->IsKnockOffFromMovingPlayer();
			KnockOffBaseSpeed = GameSettingManager->GetKnockOffBaseSpeed();
			KnockOffPushSpeed = GameSettingManager->GetKnockOffPushSpeed();
			KnockOffHopSpeed = GameSettingManager->GetKnockOffHopSpeed();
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
}
