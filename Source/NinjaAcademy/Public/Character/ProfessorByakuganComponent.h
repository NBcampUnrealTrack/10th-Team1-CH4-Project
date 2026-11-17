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
	// 스킬을 쓴 클라이언트가 서버에 이펙트 재생을 요청한다. 서버가 모든 머신에 Multicast로 알린다.
	UFUNCTION(Server, Unreliable)
	void ServerPlayXRayEffect();

	// 스킬을 쓴 플레이어는 ActivateByakuganSkill에서 이미 재생했으므로, 그 머신에서는 재생하지 않는다.
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayXRayEffect();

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
	// XRayBlurEffect를 교수 몸(눈 쪽)에 붙여 재생한다. 이 머신에서만 보이는 이펙트이므로, 다른 머신에는 Multicast로 알려야 한다.
	void SpawnXRayEffect() const;

	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
