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

	// XRayBlurEffect를 붙일 메시의 본/소켓 이름. 눈 위치에 소켓을 만들어 지정하면 오프셋을 맞출 필요가 없다.
	// 메시에 없는 이름이면 교수 위치에서 재생한다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	FName XRayEffectAttachName = TEXT("Head");

	// XRayEffectAttachName 기준 상대 위치. 본의 축 방향을 따른다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	FVector XRayEffectOffset = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic")
	TObjectPtr<USoundBase> XRayCastSound;

private:
	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
