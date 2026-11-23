// Copyright OneBee Studios. All rights reserved.

#include "Character/ProfessorByakuganComponent.h"

#include "NinjaAcademy.h"

#include "Character/ProfessorCharacter.h"
#include "Character/XRay.h"
#include "Component/SkillCooldownComponent.h"
#include "Core/NAGameState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/NAPlayerController.h"
#include "Core/NAPlayerState.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Manager/GameSettingManager.h"
#include "Materials/MaterialParameterCollection.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

UProfessorByakuganComponent::UProfessorByakuganComponent()
{
	SetIsReplicatedByDefault(true);

	// 흑백 연출이 진행되는 동안에만 틱을 켠다.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UProfessorByakuganComponent::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(GetWorld()) && IsValid(GetWorld()->GetGameInstance()))
	{
		UGameSettingManager* GameSettingManager = GetWorld()->GetGameInstance()->GetSubsystem<UGameSettingManager>();
		if (IsValid(GameSettingManager))
		{
			SkillCooldown = GameSettingManager->GetProfessorSkillCooldown();
		}
	}
}

void UProfessorByakuganComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 연출 도중 폰이 사라져도(탈락, 레벨 이동 등) 화면이 흑백으로 남지 않게 한다.
	if (IsComponentTickEnabled())
	{
		StopGrayscale();
	}

	Super::EndPlay(EndPlayReason);
}

void UProfessorByakuganComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	GrayscaleElapsed += DeltaTime;
	if (GrayscaleElapsed >= XRayDuration)
	{
		StopGrayscale();
		return;
	}

	// 흑백이 되는 구간 → 완전한 흑백 유지 → 원래 색으로 돌아오는 구간. 돌아오는 구간은 XRayDuration에 끝난다.
	const float FadeOutStart = FMath::Max(GrayscaleFadeInTime, XRayDuration - GrayscaleFadeOutTime);

	float Amount = 1.f;
	if (GrayscaleElapsed < GrayscaleFadeInTime)
	{
		Amount = GrayscaleElapsed / GrayscaleFadeInTime;
	}
	else if (GrayscaleElapsed >= FadeOutStart)
	{
		Amount = 1.f - (GrayscaleElapsed - FadeOutStart) / (XRayDuration - FadeOutStart);
	}

	SetGrayAmount(Amount);
}

void UProfessorByakuganComponent::StartGrayscale()
{
	if (!IsValid(GrayscaleParameterCollection))
	{
		return;
	}

	GrayscaleElapsed = 0.f;
	SetComponentTickEnabled(true);
}

void UProfessorByakuganComponent::StopGrayscale()
{
	SetGrayAmount(0.f);
	SetComponentTickEnabled(false);
}

void UProfessorByakuganComponent::SetGrayAmount(const float Amount)
{
	// 월드마다 따로 있는 값이라, 이 머신의 화면(스킬을 쓴 로컬 플레이어)에만 적용된다.
	UKismetMaterialLibrary::SetScalarParameterValue(this, GrayscaleParameterCollection, GrayscaleParameterName, Amount);
}

void UProfessorByakuganComponent::ActivateActorXRay()
{
	/**
	 * 정상적인 스킬 사용 상황에서는 DeactivateActorXRay()를 호출할 필요가 없음.
	 * debug/dev 빌드에서 사용하는 백안 On/Off 기능을 위해 DeactivateActorXRay()를 호출.
	 */
#if (UE_BUILD_DEBUG || UE_BUILD_DEVELOPMENT)
	DeactivateActorXRay();
#endif

	if (!IsValid(GetWorld()))
	{
		return;
	}

	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (!IsValid(NAGameState))
	{
		return;
	}

	// TODO: 추후 확실하게 필요 없어지면 삭제
	// 서버 승인을 거치는 경로(PlayByakuganLocally)는 준비 단계 요청이 거부되어 여기까지 오지 않는다.
	// 다만 서버를 거치지 않는 디버그 입력(AProfessorCharacter::ActivateXRay)은 지금 이 확인으로만 준비 단계 하이라이트가 막힌다.
	if (NAGameState->GetGamePhase() == EGamePhase::Preparation)
	{
		return;
	}

	// 오너와 컨트롤러는 캐싱하지 않고 사용할 때마다 얻는다. 빙의 전이거나 다른 머신의 캐릭터면 컨트롤러가 없을 수 있다.
	const AProfessorCharacter* ProfessorCharacter = GetOwner<AProfessorCharacter>();
	const ANAPlayerController* OwnerController = IsValid(ProfessorCharacter) ? ProfessorCharacter->GetController<ANAPlayerController>() : nullptr;
	if (!IsValid(OwnerController) || OwnerController->IsLocalController() == false)
	{
		return;
	}
	HighlightedActors.Reset();

	ULocalPlayer* LP = OwnerController->GetLocalPlayer();
	if (!LP || !LP->ViewportClient || !LP->ViewportClient->Viewport)
	{
		return;
	}

	FSceneViewFamilyContext ViewFamily(FSceneViewFamily::ConstructionValues(
										   LP->ViewportClient->Viewport,
										   GetWorld()->Scene,
										   LP->ViewportClient->EngineShowFlags)
										   .SetRealtimeUpdate(true));

	FVector ViewLocation;
	FRotator ViewRotation;
	FSceneView* View = LP->CalcSceneView(&ViewFamily, ViewLocation, ViewRotation, LP->ViewportClient->Viewport);
	if (!View)
	{
		return;
	}

	TArray<AActor*> Candidates;
	UGameplayStatics::GetAllActorsWithInterface(GetWorld(), UXRay::StaticClass(), Candidates);

	for (AActor* Candidate : Candidates)
	{
		// 혹시 모르니 자기 자신은 제외
		if (Candidate == ProfessorCharacter)
		{
			continue;
		}

		IXRay* Target = Cast<IXRay>(Candidate);
		if (!Target)
		{
			continue;
		}

		const FBox Box = Candidate->GetComponentsBoundingBox();
		if (!Box.IsValid)
		{
			continue;
		}

		if (View->ViewFrustum.IntersectBox(Box.GetCenter(), Box.GetExtent()))
		{
			Target->ActivateXRay();
			HighlightedActors.Add(Candidate);
		}
	}
}

void UProfessorByakuganComponent::DeactivateActorXRay()
{
	if (HighlightedActors.Num() == 0)
	{
		return;
	}

	for (const TWeakObjectPtr<AActor>& Target : HighlightedActors)
	{
		if (Target.IsValid() == false)
		{
			continue;
		}

		if (AActor* Actor = Target.Get())
		{
			IXRay* XRayActor = Cast<IXRay>(Actor);
			XRayActor->DeactivateXRay();
		}
	}
	HighlightedActors.Reset();
}

void UProfessorByakuganComponent::SpawnXRayEffect() const
{
	const ACharacter* Owner = GetOwner<ACharacter>();
	if (!IsValid(Owner) || !IsValid(XRayBlurEffect))
	{
		return;
	}

	USkeletalMeshComponent* Mesh = Owner->GetMesh();
	if (IsValid(Mesh) && Mesh->DoesSocketExist(XRayEffectAttachName))
	{
		// 눈 쪽 본/소켓에 붙여서, 이펙트가 재생되는 동안 머리를 따라다니게 한다.
		UNiagaraFunctionLibrary::SpawnSystemAttached(
			XRayBlurEffect, Mesh, XRayEffectAttachName, XRayEffectOffset, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);
	}
	else
	{
		// 붙일 본/소켓이 없으면 교수 위치에서 재생한다.
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, XRayBlurEffect, Owner->GetActorLocation(), Owner->GetActorRotation());
	}
}

bool UProfessorByakuganComponent::CanUseByakugan() const
{
	if (IsUsablePhase() == false || IsRequestPending() == true)
	{
		return false;
	}

	const ANAPlayerCharacter* OwnerCharacter = GetOwner<ANAPlayerCharacter>();
	const USkillCooldownComponent* SkillCooldownComponent = IsValid(OwnerCharacter) ? OwnerCharacter->GetSkillCooldownComponent() : nullptr;
	if (!IsValid(SkillCooldownComponent))
	{
		return false;
	}

	return SkillCooldownComponent->IsOnCooldown(ESkillType::XRay) == false;
}

void UProfessorByakuganComponent::RequestByakugan()
{
	const APawn* OwnerPawn = GetOwner<APawn>();
	if (!IsValid(OwnerPawn) || OwnerPawn->IsLocallyControlled() == false || !IsValid(GetWorld()))
	{
		return;
	}

	// 응답을 받을 때까지 다시 요청하지 않는다. (입력이 누르는 동안 계속 들어오므로)
	// 리슨 서버 호스트는 아래 호출 안에서 바로 응답을 받으므로, 반드시 요청보다 먼저 기록한다.
	RequestSentTime = GetWorld()->GetTimeSeconds();

	// 리슨 서버 호스트도 같은 검증을 거치도록 항상 서버 함수로 요청한다. (서버에서 호출하면 RPC 없이 바로 실행됨)
	ServerRequestByakugan();
}

void UProfessorByakuganComponent::ServerRequestByakugan_Implementation()
{
	const AProfessorCharacter* Professor = GetOwner<AProfessorCharacter>();
	USkillCooldownComponent* SkillCooldownComponent = IsValid(Professor) ? Professor->GetSkillCooldownComponent() : nullptr;

	// 사용할 수 없는 단계이거나 쿨타임 중이면 거부
	if (!IsValid(SkillCooldownComponent) ||
		IsUsablePhase() == false ||
		SkillCooldownComponent->IsOnCooldown(ESkillType::XRay) == true)
	{
		ClientRespondByakugan(false);
		return;
	}

	// 쿨타임 시작 (요청한 플레이어의 쿨타임 UI는 복제된 쿨타임으로 갱신됨)
	SkillCooldownComponent->StartCooldown(ESkillType::XRay, SkillCooldown);

	// 다른 플레이어에게 이펙트를 보여준다.
	MulticastPlayXRayEffect();

	// 다른 플레이어에게 백안 사용을 알린다. 학생 하이라이트가 실제로 동작하는 로비와 플레이 단계에서만 알린다.
	// TODO: 추후 확실하게 필요 없어지면 단계 확인 삭제
	// 준비 단계 요청은 위에서 거부하므로(IsUsablePhase) 지금은 항상 로비나 플레이 단계다.
	ANAGameState* NAGameState = GetWorld()->GetGameState<ANAGameState>();
	if (IsValid(NAGameState) &&
		(NAGameState->GetGamePhase() == EGamePhase::Lobby || NAGameState->GetGamePhase() == EGamePhase::Play))
	{
		NAGameState->MulticastByakuganUsed(Professor->GetPlayerState<ANAPlayerState>());
	}

	// 요청한 플레이어는 승인 응답을 받으면 이펙트와 하이라이트를 실행한다.
	ClientRespondByakugan(true);
}

void UProfessorByakuganComponent::ClientRespondByakugan_Implementation(bool bAccepted)
{
	RequestSentTime = -1.0;

	if (bAccepted == false)
	{
		return;
	}

	// 응답이 도착하기 전에 조종 권한을 잃은 경우(레벨 이동 등)에는 실행하지 않는다.
	const APawn* OwnerPawn = GetOwner<APawn>();
	if (!IsValid(OwnerPawn) || OwnerPawn->IsLocallyControlled() == false)
	{
		return;
	}

	PlayByakuganLocally();
}

void UProfessorByakuganComponent::MulticastPlayXRayEffect_Implementation()
{
	// 스킬을 쓴 플레이어는 ClientRespondByakugan에서 직접 재생한다.
	const ACharacter* Owner = GetOwner<ACharacter>();
	if (!IsValid(Owner) || Owner->IsLocallyControlled())
	{
		return;
	}

	SpawnXRayEffect();
}

bool UProfessorByakuganComponent::IsUsablePhase() const
{
	const UWorld* World = GetWorld();
	const ANAGameState* NAGameState = IsValid(World) ? World->GetGameState<ANAGameState>() : nullptr;

	// 로비(연습)와 플레이 단계에만 쓸 수 있다.
	return IsValid(NAGameState) && NAGameState->IsSkillUsablePhase(ESkillType::XRay);
}

bool UProfessorByakuganComponent::IsRequestPending() const
{
	const UWorld* World = GetWorld();
	if (RequestSentTime < 0.0 || !IsValid(World))
	{
		return false;
	}

	return World->GetTimeSeconds() - RequestSentTime < ByakuganRequestTimeout;
}

void UProfessorByakuganComponent::PlayByakuganLocally()
{
	// 이 머신에서만 보이는 이펙트. 다른 플레이어에게는 서버가 MulticastPlayXRayEffect로 알린다.
	SpawnXRayEffect();

	// 사운드는 스킬을 쓴 플레이어에게만 들린다.
	if (IsValid(XRayCastSound))
	{
		UGameplayStatics::PlaySound2D(this, XRayCastSound);
	}

	// 스킬을 쓴 교수의 화면만 흑백이 된다. (이 함수는 스킬을 쓴 로컬 플레이어에서만 호출된다)
	StartGrayscale();

	ActivateActorXRay();

	FTimerHandle ByakuganDurationTimer;
	GetWorld()->GetTimerManager().SetTimer(ByakuganDurationTimer, this, &UProfessorByakuganComponent::DeactivateActorXRay, XRayDuration, false);
}
