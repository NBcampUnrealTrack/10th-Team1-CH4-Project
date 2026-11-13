// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProfessorByakuganComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UProfessorByakuganComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProfessorByakuganComponent();

	UFUNCTION(BlueprintCallable)
	void ActivateActorXRay();

	UFUNCTION(BlueprintCallable)
	void DeactivateActorXRay();

	void ActivateByakuganSkill();

private:
	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
