// Copyright OneBee Studios. All rights reserved.


#include "Character/ProfessorAttackComponent.h"

#include "GameFramework/Character.h" // TODO: 교수 캐릭터로 교체
#include "Kismet/KismetSystemLibrary.h"


UProfessorAttackComponent::UProfessorAttackComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

}

void UProfessorAttackComponent::ServerAttack_Implementation()
{
	// OwnerCharacter에서 시작해 카메라가 바라보는 방향으로 line trace 수행
	FVector Start = OwnerCharacter->GetActorLocation();
	FVector End = Start + (OwnerCharacter->GetControlRotation().Vector() * 1000.0f);

	FHitResult HitResult;
	TArray<AActor*> IgnoredActors;
	IgnoredActors.Add(OwnerCharacter);

	bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, Start, End, ECC_Visibility, FCollisionQueryParams(NAME_None, false, OwnerCharacter));
	if (bHit)
	{
		// Hit된 Actor가 있으면 Multicast로 라인 그리기
		MulticastDrawLine(Start, HitResult.Location);
	}
	else
	{
		// Hit되지 않으면 End까지 라인 그리기
		MulticastDrawLine(Start, End);
	}
}

void UProfessorAttackComponent::MulticastDrawLine_Implementation(const FVector& Start, const FVector& End) const
{
	UKismetSystemLibrary::DrawDebugLine(this, Start, End, FLinearColor::Red, 1.0f, 5.0f);
}

void UProfessorAttackComponent::BeginPlay()
{
	Super::BeginPlay();

	// TODO: 교수 캐릭터로 교체
	OwnerCharacter = Cast<ACharacter>(GetOwner());
	OwnerController = OwnerCharacter ? OwnerCharacter->GetController() : nullptr;
}

