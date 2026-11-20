// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "Disguise/DataAsset/DisguiseSpawnRow.h"
#include "Disguise/Interface/DisguisableInterface.h"
#include "GameFramework/Pawn.h"

ADisguiseSpawnerBase::ADisguiseSpawnerBase()
{
 	PrimaryActorTick.bCanEverTick = false;

	BillboardComp = CreateDefaultSubobject<UBillboardComponent>(TEXT("RootBiilboard"));
	SetRootComponent(BillboardComp);

	SpawnArea = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComponent"));
	SpawnArea->SetupAttachment(BillboardComp);
}

void ADisguiseSpawnerBase::BeginPlay()
{
	Super::BeginPlay();

}

void ADisguiseSpawnerBase::StartSpawn()
{
	if (HasAuthority() == false)
	{
		return;
	}

	SpawnDisguiseActor();
}

void ADisguiseSpawnerBase::SpawnDisguiseActor()
{
	if (IsValid(SpawnDataTable) == false)
	{
		return;
	}

	SpawnedBoxes.Reset();

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	for (int32 i = 0; i < SelectedSpawnRowNames.Num(); ++i)
	{
		const FDisguiseSpawnRow* SpawnRow = SpawnDataTable->FindRow<FDisguiseSpawnRow>(SelectedSpawnRowNames[i], TEXT("SpawnDisguisable"));

		if (SpawnRow == nullptr || SpawnRow->ActorClass.IsNull())
		{
			continue;
		}

		// 비동기로드 구현후 아래코드로 변경
		// UClass* SpawnClass = SpawnRow->ActorClass.Get();

		// 지금은 테스트용 LoadSync
		UClass* SpawnClass = SpawnRow->ActorClass.LoadSynchronous();

		if (IsValidSpawnClass(SpawnClass) == false)
		{
			continue;
		}

		const FBox LocalBounds = GetLocalBounds(SpawnClass);
		if (LocalBounds.IsValid == false)
		{
			UE_LOG(LogTemp, Warning, TEXT("[%s] %s 의 Mesh Bounds를 가져올 수 없음"), *GetName(), *SpawnClass->GetName());
			continue;
		}

		const int32 SpawnCount = FMath::RandRange(SpawnRow->MinSpawnCount, FMath::Max(SpawnRow->MinSpawnCount, SpawnRow->MaxSpawnCount));

		for (int32 j = 0; j < SpawnCount; ++j)
		{
			FTransform SpawnTransform;
			if (FindSpawnTransform(LocalBounds, SpawnTransform) == false)
			{
				UE_LOG(LogTemp, Warning, TEXT("[%s] %s 스폰 위치를 찾지 못함"), *GetName(), *SpawnClass->GetName());
				continue;
			}

			GetWorld()->SpawnActor<AActor>(SpawnClass, SpawnTransform, SpawnParams);
		}
	}
}

bool ADisguiseSpawnerBase::FindSpawnTransform(const FBox& LocalBounds, FTransform& OutTransform)
{
	const FBox AreaBox = SpawnArea->Bounds.GetBox();

	// 박스 바닥면과 1층 바닥이 딱 붙어 있어도 맞도록 트레이스를 조금 더 아래까지 쏨
	constexpr float TraceExtraDepth = 50.f;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	for (int32 Try = 0; Try < MaxTryCount; ++Try)
	{
		// XY뿐 아니라 시작 높이도 랜덤 -> 시작점 바로 아래 바닥(1층/계단/2층)에 떨어짐
		const FVector Start(
			FMath::FRandRange(AreaBox.Min.X, AreaBox.Max.X),
			FMath::FRandRange(AreaBox.Min.Y, AreaBox.Max.Y),
			FMath::FRandRange(AreaBox.Min.Z, AreaBox.Max.Z));
		const FVector End(Start.X, Start.Y, AreaBox.Min.Z - TraceExtraDepth);

		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params) == false)
		{
			continue;
		}

		// 플레이어/동물/다른 변신 대상 위에는 올리지 않음
		const AActor* HitActor = Hit.GetActor();
		if (HitActor != nullptr && (HitActor->IsA<APawn>() || HitActor->Implements<UDisguisableInterface>()))
		{
			continue;
		}

		if (IsValidGroundLocation(Hit.ImpactPoint) == false)
		{
			continue;
		}

		// 똑바로 세우고 Yaw만 랜덤
		const FRotator Rotation(0.f, FMath::FRandRange(0.f, 360.f), 0.f);

		// Bounds 아랫면이 바닥에 딱 닿도록 피벗 높이 보정
		const FVector Location = Hit.ImpactPoint + FVector(0.f, 0.f, -LocalBounds.Min.Z);
		const FTransform Candidate(Rotation, Location);

		// 벽, 기둥, 가구 등 맵에 원래 있던 물체와 겹치면 제외
		if (IsOverlappingWorld(LocalBounds, Candidate))
		{
			continue;
		}

		const FBox WorldBox = LocalBounds.TransformBy(Candidate);
		if (IsOverlappingSpawned(WorldBox.ExpandBy(SpawnGap)))
		{
			continue;
		}

		SpawnedBoxes.Add(WorldBox);
		OutTransform = Candidate;
		return true;
	}

	return false;
}

bool ADisguiseSpawnerBase::IsOverlappingWorld(const FBox& LocalBounds, const FTransform& Candidate) const
{
	// 바닥과 맞닿는 건 겹침이 아니므로 박스 아랫면을 FloorTolerance만큼 올려서 검사
	FBox TestBox = LocalBounds;
	TestBox.Min.Z += FloorTolerance;
	if (TestBox.Min.Z >= TestBox.Max.Z)
	{
		return false;
	}

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	// 회전까지 반영한 실제 방향의 박스로 검사 (벽, 바닥 위 물체, 플레이어, 동물 등 Pawn을 막는 모든 것)
	return GetWorld()->OverlapBlockingTestByChannel(
		Candidate.TransformPosition(TestBox.GetCenter()),
		Candidate.GetRotation(),
		ECC_Pawn,
		FCollisionShape::MakeBox(TestBox.GetExtent() * Candidate.GetScale3D().GetAbs()),
		Params);
}

bool ADisguiseSpawnerBase::IsOverlappingSpawned(const FBox& WorldBox) const
{
	for (const FBox& SpawnedBox : SpawnedBoxes)
	{
		if (WorldBox.Intersect(SpawnedBox))
		{
			return true;
		}
	}

	return false;
}

bool ADisguiseSpawnerBase::IsValidSpawnClass(UClass* SpawnClass)
{
	return false;
}

FBox ADisguiseSpawnerBase::GetLocalBounds(UClass* SpawnClass) const
{
	return FBox(ForceInit);
}

bool ADisguiseSpawnerBase::IsValidGroundLocation(const FVector& GroundLocation) const
{
	return true;
}

TArray<FString> ADisguiseSpawnerBase::GetAvailableSpawnRowName() const
{
	TArray<FString> Options;

	if (IsValid(SpawnDataTable) == false)
	{
		return Options;
	}

	const TArray<FName> RowNames = SpawnDataTable->GetRowNames();

	for (const FName& Row : RowNames)
	{
		Options.Add(Row.ToString());
	}

	return Options;
}
