// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FallDetector.generated.h"

class UBoxComponent;

UCLASS()
class NINJAACADEMY_API AFallDetector : public AActor
{
	GENERATED_BODY()
	
public:	
	AFallDetector();

protected:
	virtual void BeginPlay() override;

protected:
	UFUNCTION()
	void OnFallBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

protected:
	UPROPERTY(EditAnywhere, Category = "Box")
	TObjectPtr<UBoxComponent> BoxComponent;
};
