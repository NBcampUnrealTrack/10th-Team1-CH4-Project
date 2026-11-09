// Copyright OneBee Studios. All rights reserved.


#include "Disguise/Spawn/DisguiseSpawnerBase.h"
#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "Disguise/DataAsset/DisguiseSpawnRow.h"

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

	for (int32 i = 0; i < SelectedSpawnRowNames.Num(); ++i)
	{
		const FDisguiseSpawnRow* SpawnRow = SpawnDataTable->FindRow<FDisguiseSpawnRow>(SelectedSpawnRowNames[i], TEXT("SpawnDisguisable"));

		if (SpawnRow->ActorClass.IsNull())
		{
			return;
		}

		// 비동기로드 구현후 아래코드로 변경
		// UClass* SpawnClass = SpawnRow->ActorClass.Get();

		// 지금은 테스트용 LoadSync
		UClass* SpawnClass = SpawnRow->ActorClass.LoadSynchronous();

		if (IsValidSpawnClass(SpawnClass) == false)
		{
			return;
		}

		int32 SpawnCount = FMath::RandRange(SpawnRow->MinSpawnCount, SpawnRow->MaxSpawnCount);

		for (int32 j = 0; j < SpawnCount; ++j)
		{
			FTransform RandomTransform = FindRandomTransform();
			GetWorld()->SpawnActor<AActor>(SpawnClass, RandomTransform);
		}
	}
}

bool ADisguiseSpawnerBase::IsValidSpawnClass(UClass* SpawnClass)
{
	return false;
}
FTransform ADisguiseSpawnerBase::FindRandomTransform()
{
	return FTransform();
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






