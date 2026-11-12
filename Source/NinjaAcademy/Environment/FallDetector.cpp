// Copyright OneBee Studios. All rights reserved.


#include "Environment/FallDetector.h"
#include "Components/BoxComponent.h"
#include "Character/NAPlayerCharacter.h"

AFallDetector::AFallDetector()
{
	PrimaryActorTick.bCanEverTick = false;

	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComponent"));
	SetRootComponent(BoxComponent);

	BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxComponent->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	BoxComponent->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	BoxComponent->SetGenerateOverlapEvents(true);
}

void AFallDetector::BeginPlay()
{
	Super::BeginPlay();

	BoxComponent->OnComponentBeginOverlap.AddDynamic(this, &AFallDetector::OnFallBeginOverlap);
}

void AFallDetector::OnFallBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Other && Other != this)
	{
		ANAPlayerCharacter* Player = Cast<ANAPlayerCharacter>(Other);
		if (Player == nullptr)
		{
			return;
		}

		Player->ReturnToStartPoint();
	}
}



