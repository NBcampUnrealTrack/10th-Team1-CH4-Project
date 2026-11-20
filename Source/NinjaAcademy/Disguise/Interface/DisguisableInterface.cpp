// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Interface/DisguisableInterface.h"

#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "GameFramework/Character.h"

// 콘솔에 NA.Disguise.Debug 1 → 변신 자리 찾을 때 상자를 그림 (초록 = 찾은 자리, 빨강 = 실패 시 지금 자리)
static TAutoConsoleVariable<bool> CVarDisguiseDebug(TEXT("NA.Disguise.Debug"), false, TEXT("변신 자리 찾기 상자 그리기"));

bool IDisguisableInterface::FindFreeLocation(const AActor* Player, const FBox& MeshBox, const FQuat& MeshRelativeRotation, FVector& OutLocation, FRotator& OutRotation)
{
	const ACharacter* Character = Cast<ACharacter>(Player);
	UWorld* World = Character ? Character->GetWorld() : nullptr;
	if (World == nullptr)
	{
		return false;
	}

	constexpr float FloorGap = 5.f;      // 바닥에 닿은 걸 겹침으로 안 보게 상자를 이만큼 띄움
	constexpr float Step = 10.f;         // 이 간격으로 바깥쪽으로 넓혀 가며 확인
	constexpr float MaxDistance = 100.f; // 이보다 멀리는 안 옮김 (순간이동처럼 안 보이게, 여기까지 없으면 너무 좁은 곳)
	constexpr int32 Directions = 16;     // 한 바퀴를 몇 방향으로 나눠 볼지 (16 → 22.5도마다)
	constexpr float Turns[] = { 0.f, 45.f, -45.f, 90.f, -90.f, 135.f, -135.f, 180.f }; // 지금 회전부터, 적게 도는 순서로

	const FVector Start = Character->GetActorLocation();
	const FVector Feet(Start.X, Start.Y, Start.Z - Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + FloorGap);
	const FCollisionShape Box = FCollisionShape::MakeBox(MeshBox.GetExtent());
	FCollisionQueryParams Params(SCENE_QUERY_STAT(DisguiseLocation), false, Player);
	// 준비 시간에 서로 무시하는 캐릭터(교수↔학생)는 겹침으로 보지 않는다.
	Params.AddIgnoredActors(Character->GetCapsuleComponent()->GetMoveIgnoreActors());
	const bool bDebug = CVarDisguiseDebug.GetValueOnGameThread();

	// 회전마다: 제자리 → 10 → 20 → … → 100cm, 거리마다 16방향 (지금 회전으로 어디든 들어가면 안 돌림)
	for (const float Turn : Turns)
	{
		const FRotator ActorRotation(0.f, Player->GetActorRotation().Yaw + Turn, 0.f);
		const FQuat MeshRotation = ActorRotation.Quaternion() * MeshRelativeRotation; // 변신 후 메시의 월드 회전
		const FVector BoxOffset = MeshRotation.RotateVector(MeshBox.GetCenter());     // 메시 피벗(발바닥) → 상자 중심

		for (float Distance = 0.f; Distance <= MaxDistance; Distance += Step)
		{
			const int32 Count = Distance > 0.f ? Directions : 1;
			for (int32 Index = 0; Index < Count; ++Index)
			{
				// 수평 방향 (길이 1) × 거리 = 지금 위치에서 그 방향으로 Distance만큼 떨어진 곳
				const FVector Direction = FRotator(0.f, 360.f * Index / Count, 0.f).Vector();
				const FVector Offset = Direction * Distance;

				// 벽 너머로는 안 옮김
				if (Distance > 0.f && World->LineTraceTestByObjectType(Start, Start + Offset, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
				{
					continue;
				}

				// 변신 후 메시를 감싸는 상자가 벽/물체/동물/플레이어와 겹치는지
				if (World->OverlapBlockingTestByChannel(Feet + Offset + BoxOffset, MeshRotation, ECC_Pawn, Box, Params) == false)
				{
					if (bDebug)
					{
						DrawDebugBox(World, Feet + Offset + BoxOffset, Box.GetExtent(), MeshRotation, FColor::Green, false, 3.f);
					}

					OutLocation = Start + Offset;
					OutRotation = ActorRotation;
					return true;
				}
			}
		}
	}

	if (bDebug)
	{
		const FQuat MeshRotation = Player->GetActorQuat() * MeshRelativeRotation;
		DrawDebugBox(World, Feet + MeshRotation.RotateVector(MeshBox.GetCenter()), Box.GetExtent(), MeshRotation, FColor::Red, false, 3.f);
	}

	return false;
}
