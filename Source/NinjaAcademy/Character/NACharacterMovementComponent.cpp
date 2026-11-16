// Copyright OneBee Studios. All rights reserved.

#include "Character/NACharacterMovementComponent.h"
#include "Character/NAPlayerCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"

// ============================================================
// 이동 / 회전 (CMC의 이동과 Orient Rotation To Movement 회전이 모두 여기를 거침)
// ============================================================

bool UNACharacterMovementComponent::MoveUpdatedComponentImpl(const FVector& Delta, const FQuat& NewRotation, bool bSweep,
	FHitResult* OutHit, ETeleportType Teleport)
{
	const UPrimitiveComponent* Body = GetBodyComponent();

	// 검사 안 하는 경우 → 원래 동작
	//  - 변신 메시 없음 / 순간이동 / Sweep 없이 위치를 강제로 옮기는 경우
	if (Body == nullptr || Teleport != ETeleportType::None || (bSweep == false && Delta.IsNearlyZero() == false)
		|| CharacterOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);
	}

	const FTransform OldTransform = UpdatedComponent->GetComponentTransform();

	// 위치도 회전도 안 바뀜 → 검사할 필요 없음
	if (Delta.IsNearlyZero() && NewRotation.Equals(OldTransform.GetRotation()))
	{
		return Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);
	}

	// 1. 캡슐로 원래대로 이동/회전
	const bool bMoved = Super::MoveUpdatedComponentImpl(Delta, NewRotation, bSweep, OutHit, Teleport);

	// 2. 메시가 더 박히지 않았으면 끝
	if (IsBodyMoveBlocked(Body, OldTransform, UpdatedComponent->GetComponentTransform()) == false)
	{
		return bMoved;
	}

	// 3. 박혔으면 취소 (원래 위치/회전으로 되돌림)
	Super::MoveUpdatedComponentImpl(OldTransform.GetLocation() - UpdatedComponent->GetComponentLocation(), OldTransform.GetRotation(), false);

	// 공중이면 낙하는 계속 (머리가 벽에 닿은 채 공중에 걸리지 않게)
	if (IsFalling() && FMath::IsNearlyZero(Delta.Z) == false)
	{
		return Super::MoveUpdatedComponentImpl(FVector(0.f, 0.f, Delta.Z), OldTransform.GetRotation(), bSweep, OutHit, Teleport);
	}

	// CMC에 "막혔다"고 알려줌 → 그 방향으로 더 밀지 않음
	if (OutHit != nullptr && Delta.IsNearlyZero() == false)
	{
		const FVector OldLocation = OldTransform.GetLocation();

		*OutHit = FHitResult(0.f);
		OutHit->bBlockingHit = true;
		OutHit->Normal = -Delta.GetSafeNormal();
		OutHit->ImpactNormal = OutHit->Normal;
		OutHit->Location = OldLocation;
		OutHit->ImpactPoint = OldLocation;
		OutHit->TraceStart = OldLocation;
		OutHit->TraceEnd = OldLocation + Delta;
	}

	return false;
}

// ============================================================
// 검사
// ============================================================

UPrimitiveComponent* UNACharacterMovementComponent::GetBodyComponent() const
{
	if (CharacterOwner == nullptr || UpdatedComponent == nullptr)
	{
		return nullptr;
	}

	// 플레이어: 변신 상태에 따라 캐릭터가 알려줌 (학생 모습이면 nullptr)
	// AI 동물: 자기 SkeletalMesh
	const ANAPlayerCharacter* Player = Cast<ANAPlayerCharacter>(CharacterOwner);
	UPrimitiveComponent* Body = Player ? Player->GetDisguiseBodyComponent() : CharacterOwner->GetMesh();

	// 메시 콜리전을 꺼두면(NoCollision) 변신 메시로 취급 안 함
	return (Body != nullptr && Body->IsCollisionEnabled()) ? Body : nullptr;
}

// ============================================================
// 경사면에 맞춰 기울이기
// ============================================================

void UNACharacterMovementComponent::UpdateSlopeTilt(UPrimitiveComponent* Body, float DeltaTime)
{
	// 목표 기울기: 변신 중이고 걸을 수 있는 바닥 위 → 땅 기울기 / 그 외(학생 모습, 공중) → 똑바로
	FQuat TargetTilt = FQuat::Identity;
	FrontGround = nullptr;
	RearGround = nullptr;

	if (Body != nullptr && IsMovingOnGround() && CurrentFloor.IsWalkableFloor())
	{
		const FQuat CapsuleRotation = UpdatedComponent->GetComponentQuat();
		const FVector FloorNormal = CurrentFloor.HitResult.ImpactNormal;

		// 발밑에서 몸 앞쪽 끝까지 (캡슐이 밟은 바닥면을 따라)
		const FVector Feet = UpdatedComponent->GetComponentLocation() - FVector(0.f, 0.f, CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		const FVector ToFront = FRotationMatrix::MakeFromZX(FloorNormal, CapsuleRotation.GetForwardVector()).GetUnitAxis(EAxis::X) * Body->Bounds.SphereRadius;

		// 몸 앞/뒤 끝 아래의 땅을 선으로 찾음 (캡슐이 올라설 수 있는 높이까지만 땅으로 인정)
		// 못 찾으면 밟은 바닥이 그대로 이어진다고 봄
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NABodyGround), false, CharacterOwner);
		Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());

		auto FindGround = [&](const FVector& Point, TWeakObjectPtr<UPrimitiveComponent>& OutGround)
		{
			FHitResult Hit;
			const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Point + FVector(0.f, 0.f, MaxStepHeight),
				Point - FVector(0.f, 0.f, ToFront.Size()), UpdatedPrimitive->GetCollisionObjectType(), Params);
			if (bHit == false || Hit.bStartPenetrating || Hit.ImpactNormal.Z < GetWalkableFloorZ())
			{
				return Point;
			}

			OutGround = Hit.GetComponent();
			return FVector(Hit.ImpactPoint);
		};

		const FVector Front = FindGround(Feet + ToFront, FrontGround);
		const FVector Rear = FindGround(Feet - ToFront, RearGround);

		// MakeFromXZ: X축 = 뒤쪽 땅 → 앞쪽 땅 방향, Z축 = 바닥 법선
		// → 경사가 시작되거나 끝나는 곳에서도 앞뒤 땅을 따라 부드럽게 기울어짐
		TargetTilt = CapsuleRotation.Inverse() * FRotationMatrix::MakeFromXZ(Front - Rear, FloorNormal).ToQuat();
	}

	const bool bWasTilted = SlopeTilt.IsIdentity() == false;
	SlopeTilt = FMath::QInterpTo(SlopeTilt, TargetTilt, DeltaTime, SlopeTiltSpeed);

	// 학생 모습이고 이미 똑바로 서 있으면 메시를 건드리지 않음
	if (Body == nullptr && bWasTilted == false)
	{
		return;
	}

	// 캡슐은 세워 둔 채 메시만 기울임 (CMC는 걷는 동안 캡슐이 똑바로 서 있어야 함)
	// 메시의 원래 상대 회전(블루프린트 기본값) 위에 기울기를 얹음
	// 메시 검사는 메시의 상대 회전을 쓰므로 검사 모양도 같이 기울어짐
	for (USceneComponent* Component : TArray<USceneComponent*>{ CharacterOwner->GetMesh(), Body })
	{
		if (Component != nullptr)
		{
			const USceneComponent* DefaultComponent = CastChecked<USceneComponent>(Component->GetArchetype());
			Component->SetRelativeRotation(SlopeTilt * DefaultComponent->GetRelativeRotation().Quaternion());
		}
	}
}

bool UNACharacterMovementComponent::IsBodyMoveBlocked(const UPrimitiveComponent* Body, const FTransform& OldCapsule, const FTransform& NewCapsule) const
{
	// 1. 이동 후 위치에서 벽에 박힌 게 없으면 통과 (벽 근처가 아니면 항상 여기서 끝)
	TMap<UPrimitiveComponent*, float> NewDepths;
	GetPenetrations(Body, NewCapsule, NewDepths);
	if (NewDepths.IsEmpty())
	{
		return false;
	}

	// 2. 박힌 게 있으면 이동 전과 비교
	TMap<UPrimitiveComponent*, float> OldDepths;
	GetPenetrations(Body, OldCapsule, OldDepths);

	for (const TPair<UPrimitiveComponent*, float>& Pair : NewDepths)
	{
		// 살짝 닿은 정도(DepthTolerance)는 허용
		// 그보다 깊으면 "전보다 더 깊어질 때만" 막음 → 이미 박힌 상태에서 빠져나오는 이동은 통과
		const float OldDepth = OldDepths.FindRef(Pair.Key);
		if (Pair.Value <= DepthTolerance || Pair.Value <= OldDepth + 0.01f)
		{
			continue;
		}

		/*if (bDebugBodyCollision)
		{
			UE_LOG(LogTemp, Warning, TEXT("[BodyCollision][%s] %s 막힘: %s (%s) 깊이 %.1f -> %.1f"),
				CharacterOwner->HasAuthority() ? TEXT("Server") : TEXT("Client"), *GetNameSafe(CharacterOwner),
				*GetNameSafe(Pair.Key->GetOwner()), *Pair.Key->GetName(), OldDepth, Pair.Value);
		}*/

		return true;
	}

	return false;
}

void UNACharacterMovementComponent::GetPenetrations(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform,
	TMap<UPrimitiveComponent*, float>& OutDepths) const
{
	// 무시: 자기 자신 / 캡슐이 무시 중인 액터 / 땅(캡슐이 밟은 바닥 + 몸 앞뒤 끝 아래의 땅)
	// 땅은 캡슐이 담당하므로 메시가 살짝 겹쳐도 막지 않음 → 경사 시작/끝에서 걸리지 않음
	FComponentQueryParams Params(SCENE_QUERY_STAT(NABodyCollision), CharacterOwner);
	Params.AddIgnoredActors(UpdatedPrimitive->GetMoveIgnoreActors());
	for (const UPrimitiveComponent* Ground : { CurrentFloor.HitResult.GetComponent(), FrontGround.Get(), RearGround.Get() })
	{
		if (Ground != nullptr)
		{
			Params.AddIgnoredComponent(Ground);
		}
	}

	// 무엇에 막히는지는 메시의 Collision 설정을 따름
	const ECollisionChannel Channel = Body->GetCollisionObjectType();
	TArray<FOverlapResult> Overlaps;

	// 물체: StaticMesh의 Simple Collision 모양 그대로 엔진이 검사
	// 턱, 계단, 경사 시작 부분은 캡슐이 넘어가므로 IgnoreBodyHeight만큼 들어 올린 위치에서 검사
	if (Body->IsA<USkeletalMeshComponent>() == false)
	{
		const FTransform MeshTransform = Body->GetRelativeTransform() * CapsuleTransform;
		GetWorld()->ComponentOverlapMultiByChannel(Overlaps, Body, MeshTransform.GetLocation() + FVector(0.f, 0.f, IgnoreBodyHeight),
			MeshTransform.GetRotation(), Channel, Params);

		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (Overlap.bBlockingHit && Overlap.GetComponent() != nullptr)
			{
				// 깊이는 알 수 없으므로 "박혔다"만 표시 (큰 고정값 → 새로 닿으면 막히고, 원래 닿아 있던 건 통과)
				OutDepths.Add(Overlap.GetComponent(), 1000.f);
			}
		}
		return;
	}

	// 동물: Physics Asset 캡슐마다 검사하고 박힌 깊이를 더함
	const FCollisionResponseParams ResponseParams(Body->GetCollisionResponseToChannels());

	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, CapsuleTransform, Shapes);

	for (const FBodyShape& BodyShape : Shapes)
	{
		GetWorld()->OverlapMultiByChannel(Overlaps, BodyShape.Location, BodyShape.Rotation, Channel, BodyShape.Shape, Params, ResponseParams);

		for (const FOverlapResult& Overlap : Overlaps)
		{
			UPrimitiveComponent* OtherComponent = Overlap.GetComponent();
			if (Overlap.bBlockingHit == false || OtherComponent == nullptr)
			{
				continue;
			}

			// MTD = 겹침을 풀려면 이 캡슐을 어느 방향으로 몇 cm 밀어야 하는지
			// 계산이 안 되는 상대는 깊이를 모르니 "박혔다"로만 취급
			float Depth = DepthTolerance + 1.f;
			FMTDResult MTD;
			if (OtherComponent->ComputePenetration(MTD, BodyShape.Shape, BodyShape.Location, BodyShape.Rotation))
			{
				// 위로 밀어내야 풀리는 겹침 = 아직 밟지 않은 경사로 등에 올라타는 중 → 무시
				if (MTD.Direction.Z > 0.7f)
				{
					continue;
				}

				Depth = MTD.Distance;
			}

			OutDepths.FindOrAdd(OtherComponent) += Depth;
		}
	}
}

// ============================================================
// 동물 검사 모양: Physics Asset의 캡슐들 (다리 제외)
// ============================================================

void UNACharacterMovementComponent::GetBodyShapes(const UPrimitiveComponent* Body, const FTransform& CapsuleTransform, TArray<FBodyShape>& OutShapes) const
{
	const USkeletalMeshComponent* SkeletalMesh = Cast<USkeletalMeshComponent>(Body);
	const UPhysicsAsset* PhysicsAsset = SkeletalMesh ? SkeletalMesh->GetPhysicsAsset() : nullptr;
	if (PhysicsAsset == nullptr)
	{
		return;
	}

	// 메시는 캡슐에 붙어 있으므로 "메시 상대 위치 × 캡슐 위치"가 메시 월드 위치
	// (이동 도중에는 메시 월드 위치가 아직 갱신 전이라 직접 계산)
	const FTransform MeshTransform = Body->GetRelativeTransform() * CapsuleTransform;

	// 이 높이보다 아래로 내려오는 캡슐(다리)은 제외 → 턱, 계단, 경사 시작 부분은 캡슐이 넘어가는 영역
	const float IgnoreBelowZ = CapsuleTransform.GetLocation().Z - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + IgnoreBodyHeight;

	for (const USkeletalBodySetup* BodySetup : PhysicsAsset->SkeletalBodySetups)
	{
		// 본이 없거나, Physics Asset 에디터에서 Collision Response를 Disabled로 한 바디는 제외
		const int32 BoneIndex = BodySetup ? SkeletalMesh->GetBoneIndex(BodySetup->BoneName) : INDEX_NONE;
		if (BoneIndex == INDEX_NONE || BodySetup->CollisionReponse == EBodyCollisionResponse::BodyCollision_Disabled)
		{
			continue;
		}

		const FTransform BoneTransform = SkeletalMesh->GetBoneTransform(BoneIndex, MeshTransform);
		const float Scale = BoneTransform.GetScale3D().GetAbsMax();

		for (const FKSphylElem& Capsule : BodySetup->AggGeom.SphylElems)
		{
			const float Radius = Capsule.Radius * Scale;
			const float HalfLength = Capsule.Length * 0.5f * Scale; // 양 끝 반구를 뺀 원통 부분의 절반 길이
			const FVector Location = BoneTransform.TransformPosition(Capsule.Center);
			const FQuat Rotation = BoneTransform.GetRotation() * Capsule.Rotation.Quaternion();

			// 캡슐의 가장 낮은 점 = 누워 있으면 중심에서 반지름만큼, 서 있으면 절반 길이 + 반지름만큼 아래
			const float BottomZ = Location.Z - (HalfLength * FMath::Abs(Rotation.GetAxisZ().Z) + Radius);
			if (BottomZ >= IgnoreBelowZ)
			{
				OutShapes.Add({ FCollisionShape::MakeCapsule(Radius, HalfLength + Radius), Location, Rotation });
			}
		}
	}
}

// ============================================================
// 매 틱: 경사 기울이기 + 디버그
// ============================================================

void UNACharacterMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UPrimitiveComponent* Body = GetBodyComponent();
	if (CharacterOwner != nullptr && UpdatedComponent != nullptr)
	{
		UpdateSlopeTilt(Body, DeltaTime);
	}

	if (Body == nullptr || bDebugBodyCollision == false)
	{
		return;
	}

	// 디버그: 지금 벽에 박혀 있으면 빨강, 아니면 초록
	const FTransform CapsuleTransform = UpdatedComponent->GetComponentTransform();
	TMap<UPrimitiveComponent*, float> Depths;
	GetPenetrations(Body, CapsuleTransform, Depths);
	const FColor Color = Depths.IsEmpty() ? FColor::Green : FColor::Red;

	// 동물: 검사하는 캡슐들을 그림
	// 물체: 검사 모양은 메시의 Simple Collision 그대로라서(콘솔 show Collision) 점 하나로 상태만 표시
	TArray<FBodyShape> Shapes;
	GetBodyShapes(Body, CapsuleTransform, Shapes);
	for (const FBodyShape& BodyShape : Shapes)
	{
		DrawDebugCapsule(GetWorld(), BodyShape.Location, BodyShape.Shape.GetCapsuleHalfHeight(), BodyShape.Shape.GetCapsuleRadius(), BodyShape.Rotation, Color);
	}
	if (Shapes.IsEmpty())
	{
		DrawDebugPoint(GetWorld(), Body->Bounds.Origin, 20.f, Color);
	}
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
	{
	}

	virtual void Clear() override
	{
		Super::Clear();
		bWantsPositionLock = false;
		PositionLockTurn = 0;
	}

	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override
	{
		Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

		if (const UNACharacterMovementComponent* Movement = Cast<UNACharacterMovementComponent>(C->GetCharacterMovement()))
		{
			bWantsPositionLock = Movement->bWantsPositionLock;
			PositionLockTurn = Movement->PositionLockTurn;
		}
	}

	// 서버로 가는 압축 플래그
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

		return Result;
	}

	uint8 bWantsPositionLock : 1;
	int8 PositionLockTurn;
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
}

void UNACharacterMovementComponent::ControlledCharacterMove(const FVector& InputVector, float DeltaSeconds)
{
	// 이 캐릭터를 조종하는 머신: 로컬 플레이어의 의사를 이번 이동의 상태로 정한다.
	// bWantsPositionLock은 서버 보정 후 이동을 다시 실행할 때 덮어써지므로, 매 이동마다 의사(bPositionLockIntent)에서 다시 정한다.
	bWantsPositionLock = bPositionLockIntent;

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
