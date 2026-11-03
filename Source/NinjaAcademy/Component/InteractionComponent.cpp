// Copyright OneBee Studios. All rights reserved.

#include "Component/InteractionComponent.h"

#include "Camera/CameraComponent.h"
#include "Character/NAPlayerCharacter.h"

UInteractionComponent::UInteractionComponent()
	: InteractionDistance(300.f)
	, InteractiveActor(nullptr)
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FindinteractiveActor();
}

void UInteractionComponent::FindinteractiveActor()
{
	InteractiveActor = CheckInteractiveActor();

	if (!IsValid(InteractiveActor))
	{
		return;
	}

	// debug message. change it to use an outline.
	GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Yellow, TEXT("Actor Name : %s"), *InteractiveActor->GetName());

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

	DrawDebugLine(GetWorld(), TraceStart, TraceEnd, FColor::Red, false, 1.0f, 0, 1.0f);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility);
	if (bHit)
	{
		AActor* Result = HitResult.GetActor();

		// check whether the result actor is disguisable or not

		return Result; // change after
	}

	return nullptr;
}
