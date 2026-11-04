// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"

#include "Components/ActorComponent.h"

#include "InteractionComponent.generated.h"

class IHighlightable;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class NINJAACADEMY_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	FORCEINLINE AActor* GetInteractiveActor() const { return InteractiveActor; };

private:
	void FindinteractiveActor();
	AActor* CheckInteractiveActor();

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "InteractionComponent|Value")
	float InteractionDistance;

private:
	AActor* InteractiveActor;

	TScriptInterface<IHighlightable> CurrentFocusActor;
	TScriptInterface<IHighlightable> LastFocusActor;
};
