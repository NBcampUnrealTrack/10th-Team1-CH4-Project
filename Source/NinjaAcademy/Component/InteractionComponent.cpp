// Copyright OneBee Studios. All rights reserved.

#include "Component/InteractionComponent.h"

#include "Camera/CameraComponent.h"
#include "Character/Highlightable.h"
#include "Character/NAPlayerCharacter.h"
#include "Disguise/Interface/DisguisableInterface.h"

UInteractionComponent::UInteractionComponent()
	: InteractionDistance(600.f)
	, InteractiveActor(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false; // 기본은 꺼두고, 로컬 플레이어일 때만 켜기. 안그러면 다른 플레이어의 캐릭터에서도 틱이 돈다.
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* PrevFocus = CurrentFocusActor.Get(); // 레벨 전환등의 이유로 파괴되면 nullptr.
	FindinteractiveActor();
	AActor* NewFocus = CurrentFocusActor.Get();

	/**
	 * case 1: CurrentFocusActor == nullptr && LastFocusActor == nullptr => 아무것도 안 함.
	 * case 2: CurrentFocusActor == nullptr && LastFocusActor != nullptr => LastFocusActor 하이라이트 해제.
	 * case 3: CurrentFocusActor != nullptr && LastFocusActor == nullptr => CurrentFocusActor 하이라이트.
	 * case 4: 둘 다 valid && CurrentFocusActor != LastFocusActor => LastFocusActor 하이라이트 해제, CurrentFocusActor 하이라이트.
	 * case 5: 둘 다 valid && CurrentFocusActor == LastFocusActor => 아무것도 안 함.
	 */
	if (PrevFocus == NewFocus) // case 1, 5
	{
		return;
	}

	if (IHighlightable* Prev = Cast<IHighlightable>(PrevFocus))
	{
		Prev->UnHighlightActor();
	}
	if (IHighlightable* New = Cast<IHighlightable>(NewFocus))
	{
		New->HighlightActor();
	}
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IHighlightable* Focus = Cast<IHighlightable>(CurrentFocusActor.Get()))
	{
		Focus->UnHighlightActor();
	}
	InteractiveActor.Reset();
	CurrentFocusActor.Reset();

	Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::FindinteractiveActor()
{
	AActor* TracedActor = CheckInteractiveActor();
	/** TracedActor:
	 * case 1: 플레이어가 허공을 바라보는 경우: nullptr 반환
	 * case 2: 상호작용 불가능한 액터 반환
	 * case 3: 상호작용 가능한 액터 반환
	 */

	InteractiveActor = nullptr;
	CurrentFocusActor = nullptr;

	// case 1, 2
	if (IsValid(TracedActor) == false||
		TracedActor->GetClass()->ImplementsInterface(UDisguisableInterface::StaticClass()) == false)
	{
		return;
	}

	InteractiveActor = TracedActor;
	if (TracedActor->GetClass()->ImplementsInterface(UHighlightable::StaticClass()) == true)
	{
		CurrentFocusActor = TracedActor;
	}

	// if the owner is a student, activate disguise button
}

AActor* UInteractionComponent::CheckInteractiveActor()
{
	if (!IsValid(GetOwner()))
	{
		return nullptr;
	}

	ANAPlayerCharacter* Player = Cast<ANAPlayerCharacter>(GetOwner());
	if (!IsValid(Player))
	{
		return nullptr;
	}

	UCameraComponent* Camera = Player->GetCameraComponent();
	if (!IsValid(Camera))
	{
		return nullptr;
	}

	FVector PlayerViewLocation = Camera->GetComponentLocation() + Camera->GetForwardVector();
	FRotator PlayerViewRotation = Camera->GetComponentRotation();
	FVector ShootDirection = PlayerViewRotation.Vector();

	FVector TraceStart = PlayerViewLocation;
	FVector TraceEnd = TraceStart + ShootDirection * InteractionDistance;

	FHitResult HitResult;

	// DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Red, false, 1.0f, 0, 1.0f);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility);
	if (bHit)
	{
		AActor* Result = HitResult.GetActor();

		// if (Result->StaticClass()->ImplementsInterface(UDisguisableInterface::StaticClass()))
		{
			return Result;
		}
	}

	return nullptr;
}
