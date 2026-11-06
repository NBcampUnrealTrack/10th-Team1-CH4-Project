// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "InteractionComponent.generated.h"

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	FORCEINLINE AActor* GetInteractiveActor() const { return InteractiveActor.Get(); }

private:
	void FindinteractiveActor();
	AActor* CheckInteractiveActor();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InteractionComponent|Value")
	float InteractionDistance;

private:
	TWeakObjectPtr<AActor> InteractiveActor;
	TWeakObjectPtr<AActor> CurrentFocusActor;
};
