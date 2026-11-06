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

	LastFocusActor = CurrentFocusActor;
	FindinteractiveActor();

	/**
	 * case 1: CurrentFocusActor == nullptr && LastFocusActor == nullptr => 아무것도 안 함.
	 * case 2: CurrentFocusActor == nullptr && LastFocusActor != nullptr => LastFocusActor 하이라이트 해제.
	 * case 3: CurrentFocusActor != nullptr && LastFocusActor == nullptr => CurrentFocusActor 하이라이트.
	 * case 4: 둘 다 valid && CurrentFocusActor != LastFocusActor => LastFocusActor 하이라이트 해제, CurrentFocusActor 하이라이트.
	 * case 5: 둘 다 valid && CurrentFocusActor == LastFocusActor => 아무것도 안 함.
	 */
	if (CurrentFocusActor == nullptr && LastFocusActor != nullptr) // case 2
	{
		LastFocusActor->UnHighlightActor();
	}
	else if (CurrentFocusActor != nullptr && LastFocusActor == nullptr) // case 3
	{
		CurrentFocusActor->HighlightActor();
	}
	else if (CurrentFocusActor != nullptr && LastFocusActor != nullptr && CurrentFocusActor != LastFocusActor) // case 4
	{
		LastFocusActor->UnHighlightActor();
		CurrentFocusActor->HighlightActor();
	}
}

void UInteractionComponent::FindinteractiveActor()
{
	/**
	 * case 1: nullptr 반환
	 * case 2: 하이라이트 불가능한 액터 반환
	 * case 3: 하이라이트 가능한 액터 반환
	 */
	AActor* TracedActor = CheckInteractiveActor();

	if (!IsValid(TracedActor))
	{
		// case 1
		CurrentFocusActor = nullptr;
		InteractiveActor = nullptr;
		return;
	}

	// debug message. change it to use an outline.
	// GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, *InteractiveActor->GetName());
	if (TracedActor->GetClass()->ImplementsInterface(UDisguisableInterface::StaticClass()) == false)
	{
		// case 2
		CurrentFocusActor = nullptr;
		InteractiveActor = nullptr;
		return;
	}
	// case 3
	if (TracedActor->GetClass()->ImplementsInterface(UHighlightable::StaticClass()) == true)
	{
		CurrentFocusActor = TracedActor;
	}
	InteractiveActor = TracedActor;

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
