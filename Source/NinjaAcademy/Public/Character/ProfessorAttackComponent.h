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

	// TODO: 테스트 끝나면 BlueprintCallable 지우기
	UFUNCTION(Server, Reliable, BlueprintCallable)
	void ServerTryAttack(FVector_NetQuantize CamLocation, FVector_NetQuantizeNormal CamDirection);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastDrawLine(const FVector& Start, const FVector& End) const;

	UFUNCTION(BlueprintCallable)
	void Fire();

	UFUNCTION(BlueprintCallable)
	FORCEINLINE float GetAttackRange() const { return AttackRange; }

	UFUNCTION(BlueprintCallable)
	void SetAttackRange(const float InAttackRange);

	void DoShot(const FVector& CamLocation, const FVector& CamDirection) const;

private:
	UPROPERTY()
	TObjectPtr<ACharacter> OwnerCharacter;

	UPROPERTY()
	TObjectPtr<AController> OwnerController;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, meta = (AllowPrivateAccess = "true", ClampMin = "0.0"))
	float AttackRange = 1000.f;
};
