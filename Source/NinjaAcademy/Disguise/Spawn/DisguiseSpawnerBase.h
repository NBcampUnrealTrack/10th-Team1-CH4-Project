// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DisguiseSpawnerBase.generated.h"

class UBoxComponent;
struct FDisguiseSpawnRow;

UCLASS()
class NINJAACADEMY_API ADisguiseSpawnerBase : public AActor
{
	GENERATED_BODY()
	
public:	
	ADisguiseSpawnerBase();

protected:
	virtual void BeginPlay() override;

public:
	UFUNCTION()
	TArray<FString> GetAvailableSpawnRowName() const;

	void StartSpawn();

public:
	void SpawnDisguiseActor();

	virtual bool IsValidSpawnClass(UClass* SpawnClass);
	virtual FTransform FindRandomTransform();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Spawn")
	TObjectPtr<UBillboardComponent> BillboardComp;

	UPROPERTY(VisibleAnywhere, Category = "Handle")
	TObjectPtr<UBoxComponent> SpawnArea;

	UPROPERTY(EditAnywhere, Category = "Handle")
	TObjectPtr<UDataTable> SpawnDataTable;

	UPROPERTY(EditAnywhere, Category = "Handle", meta = (GetOptions = "GetAvailableSpawnRowName"))
	TArray<FName> SelectedSpawnRowNames;
};
