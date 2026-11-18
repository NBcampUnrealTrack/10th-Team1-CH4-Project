// Copyright OneBee Studios. All rights reserved.

#include "Actor/TrainingDummySpawner.h"

#include "Actor/TrainingDummy.h"
#include "Components/ArrowComponent.h"

ATrainingDummySpawner::ATrainingDummySpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	Arrow = CreateDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	SetRootComponent(Arrow);
}

void ATrainingDummySpawner::BeginPlay()
{
	Super::BeginPlay();

	// 생성은 서버만 (허수아비가 리플리케이트돼서 클라이언트에도 보임)
	if (HasAuthority() == true)
	{
		SpawnDummy();
	}
}

void ATrainingDummySpawner::SpawnDummy()
{
	if (DummyClass == nullptr)
	{
		return;
	}

	// 그 자리에 플레이어가 서 있어도 세움 (안 그러면 그 자리를 비켜줄 때까지 안 생김)
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	ATrainingDummy* Dummy = GetWorld()->SpawnActor<ATrainingDummy>(DummyClass, GetActorTransform(), SpawnParams);
	if (Dummy)
	{
		Dummy->OnDestroyed.AddDynamic(this, &ATrainingDummySpawner::HandleDummyDestroyed);
	}
}

void ATrainingDummySpawner::HandleDummyDestroyed(AActor* DestroyedActor)
{
	// 맵이 끝나서 같이 사라지는 중이면 다시 안 세움
	if (IsActorBeingDestroyed() || GetWorld() == nullptr || GetWorld()->bIsTearingDown)
	{
		return;
	}

	const float Delay = FMath::FRandRange(MinRespawnDelay, FMath::Max(MinRespawnDelay, MaxRespawnDelay));
	GetWorldTimerManager().SetTimer(RespawnTimer, this, &ATrainingDummySpawner::SpawnDummy, FMath::Max(Delay, 0.01f), false);
}
