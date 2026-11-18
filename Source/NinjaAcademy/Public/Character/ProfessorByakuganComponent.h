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

	// 지금 백안을 요청할 수 있는지 여부 (게임 단계 + 쿨타임 + 서버 응답 대기 여부)
	// 소유 클라이언트에서 불필요한 요청을 거르는 데 쓴다. 최종 판정은 서버가 한다.
	bool CanUseByakugan() const;

	// 서버에 백안 사용을 요청한다. 서버가 승인하면 ClientRespondByakugan에서 연출과 하이라이트를 실행한다.
	// 이 캐릭터를 조종하는 로컬 플레이어(리슨 서버 호스트 포함)에서만 동작한다.
	void RequestByakugan();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 서버가 게임 단계와 쿨타임을 확인하고, 승인하면 쿨타임을 시작하고 다른 플레이어에게 이펙트를 보여준다.
	// 승인 여부는 ClientRespondByakugan으로 요청한 플레이어에게 알린다.
	UFUNCTION(Server, Reliable)
	void ServerRequestByakugan();

	// 서버의 승인 여부를 요청한 플레이어에게 알린다. 승인되면 이펙트, 사운드, 흑백, 하이라이트를 실행한다.
	UFUNCTION(Client, Reliable)
	void ClientRespondByakugan(bool bAccepted);

	// 스킬을 쓴 플레이어는 ClientRespondByakugan에서 직접 재생하므로, 그 머신에서는 재생하지 않는다.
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

	// 서버가 승인한 백안을 이 머신(스킬을 쓴 로컬 플레이어)에서 실행한다: 이펙트, 사운드, 흑백, 하이라이트
	void PlayByakuganLocally();

	// 백안을 쓸 수 있는 게임 단계인지 (로비, 준비, 플레이)
	bool IsUsablePhase() const;

	// 서버 응답을 기다리는 중인지 여부. 응답이 오지 않아도 ByakuganRequestTimeout이 지나면 다시 요청할 수 있다.
	bool IsRequestPending() const;

	TArray<TWeakObjectPtr<AActor>> HighlightedActors;

	// 백안 쿨타임(초). 서버가 쿨타임을 시작할 때 쓴다.
	float SkillCooldown = 0.f;

	// 서버에 요청을 보낸 로컬 월드 시간. 응답을 기다리지 않을 때는 음수
	double RequestSentTime = -1.0;

	// 서버 응답을 기다리는 최대 시간(초). 응답을 잃어버려도 스킬이 영영 막히지 않도록 하는 안전장치
	static constexpr double ByakuganRequestTimeout = 2.0;
};
