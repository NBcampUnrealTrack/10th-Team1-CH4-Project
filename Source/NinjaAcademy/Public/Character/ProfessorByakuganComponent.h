// Copyright OneBee Studios. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ProfessorByakuganComponent.generated.h"

class UMaterialParameterCollection;
class UNiagaraSystem;
class USoundBase;

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class NINJAACADEMY_API UProfessorByakuganComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UProfessorByakuganComponent();

	// 흑백 연출이 진행되는 동안에만 틱이 켜진다.
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable)
	void ActivateActorXRay();

	UFUNCTION(BlueprintCallable)
	void DeactivateActorXRay();

	void ActivateByakuganSkill();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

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

	// 백안 윤곽선이 유지되는 시간(초).
	UPROPERTY(EditDefaultsOnly, Category = "XRay", meta = (ClampMin = "0.1"))
	float XRayDuration = 1.0f;

	// 스킬을 쓰는 동안 스킬을 쓴 교수의 화면을 흑백으로 만든다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic|Grayscale")
	TObjectPtr<UMaterialParameterCollection> GrayscaleParameterCollection;

	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic|Grayscale")
	FName GrayscaleParameterName = TEXT("GrayAmount");

	// 흑백이 되는 데 걸리는 시간(초)
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic|Grayscale", meta = (ClampMin = "0"))
	float GrayscaleFadeInTime = 0.1f;

	// 원래 색으로 돌아오는 데 걸리는 시간(초). XRayDuration이 끝나는 순간 완전히 돌아온다.
	UPROPERTY(EditDefaultsOnly, Category = "Cosmetic|Grayscale", meta = (ClampMin = "0"))
	float GrayscaleFadeOutTime = 0.3f;

private:
	// 흑백 연출을 시작한다. 틱을 켜서 매 프레임 값을 올렸다 내린다.
	void StartGrayscale();

	// 흑백 연출을 끝내고 화면을 원래 색으로 되돌린다. 틱도 끈다.
	void StopGrayscale();

	void SetGrayAmount(float Amount);

	// 흑백 연출을 시작하고 지난 시간(초)
	float GrayscaleElapsed = 0.f;

	// XRayBlurEffect를 교수 몸(눈 쪽)에 붙여 재생한다. 이 머신에서만 보이는 이펙트이므로, 다른 머신에는 Multicast로 알려야 한다.
	void SpawnXRayEffect() const;

	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

};
