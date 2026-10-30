// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProfessorAttackComponent.generated.h"


UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UProfessorAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProfessorAttackComponent();

	virtual void BeginPlay() override;

	UFUNCTION(Server, Reliable, BlueprintCallable)
	void ServerAttack();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastDrawLine(const FVector& Start, const FVector& End) const;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<AController> OwnerController;
};
