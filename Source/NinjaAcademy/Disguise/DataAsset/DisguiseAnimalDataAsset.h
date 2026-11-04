// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Disguise/DataAsset/DisguiseDataAsset.h"
#include "DisguiseAnimalDataAsset.generated.h"

UCLASS()
class NINJAACADEMY_API UDisguiseAnimalDataAsset : public UDisguiseDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<USkeletalMesh> Mesh;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TSubclassOf<UAnimInstance> AnimClass;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<UAnimMontage> CryMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<UAnimMontage> EatMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	TObjectPtr<USoundBase> CrySound;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float CollisionHeight;

	UPROPERTY(EditDefaultsOnly, Category = "Disguise")
	float CollisionRadius;
};
