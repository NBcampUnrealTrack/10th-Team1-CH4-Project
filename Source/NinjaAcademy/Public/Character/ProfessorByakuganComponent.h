// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProfessorByakuganComponent.generated.h"

class UNiagaraSystem;
class USoundBase;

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

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<UNiagaraSystem> XRayBlurEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> XRayCastSound;

private:
	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
