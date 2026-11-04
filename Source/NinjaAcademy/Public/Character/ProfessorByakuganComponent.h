// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProfessorByakuganComponent.generated.h"


class ANAPlayerController;
class AProfessorCharacter;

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
	virtual void BeginPlay() override;

private:
	UPROPERTY()
	TObjectPtr<AProfessorCharacter> ProfessorCharacter;

	UPROPERTY()
	TObjectPtr<ANAPlayerController> OwnerController;

	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
