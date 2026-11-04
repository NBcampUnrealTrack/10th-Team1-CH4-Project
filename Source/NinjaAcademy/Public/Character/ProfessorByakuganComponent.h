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
	void ActivateHighlight();

	UFUNCTION(BlueprintCallable)
	void DeactivateHighlight();

protected:
	virtual void BeginPlay() override;

private:
	TArray<AActor*> HighlightedActors;

};
