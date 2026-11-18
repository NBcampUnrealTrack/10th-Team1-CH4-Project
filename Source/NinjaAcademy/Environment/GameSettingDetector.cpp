// Copyright OneBee Studios. All rights reserved.

#include "Environment/GameSettingDetector.h"

#include "Components/BoxComponent.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UI/NAUIManagerSubsystem.h"

AGameSettingDetector::AGameSettingDetector()
{
	PrimaryActorTick.bCanEverTick = false;

	BoxComponent = CreateDefaultSubobject<UBoxComponent>(TEXT("BoxComponent"));
	SetRootComponent(BoxComponent);

	BoxComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BoxComponent->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
	BoxComponent->SetCollisionResponseToChannel(ECollisionChannel::ECC_Pawn, ECollisionResponse::ECR_Overlap);
	BoxComponent->SetGenerateOverlapEvents(true);
}

void AGameSettingDetector::BeginPlay()
{
	Super::BeginPlay();

	BoxComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnDetectorBeginOverlap);
	BoxComponent->OnComponentEndOverlap.AddDynamic(this, &ThisClass::OnDetectorEndOverlap);
}

UNAUIManagerSubsystem* AGameSettingDetector::GetLocalUIManager(AActor* Other) const
{
	// 다른 사람 캐릭터가 들어온 건 무시 (UI는 내 화면에만)
	const APawn* Pawn = Cast<APawn>(Other);
	if (Pawn == nullptr || Pawn->IsLocallyControlled() == false)
	{
		return nullptr;
	}

	const APlayerController* PlayerController = Pawn->GetController<APlayerController>();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	return LocalPlayer ? LocalPlayer->GetSubsystem<UNAUIManagerSubsystem>() : nullptr;
}

void AGameSettingDetector::OnDetectorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (UNAUIManagerSubsystem* UIManager = GetLocalUIManager(Other))
	{
		// 리슨 서버: 방장 컴퓨터 = NM_ListenServer, 다른 사람 컴퓨터 = NM_Client
		const bool bIsHost = GetNetMode() != NM_Client;
		UIManager->ShowGameSetting(bIsHost);
	}
}

void AGameSettingDetector::OnDetectorEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* Other, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (UNAUIManagerSubsystem* UIManager = GetLocalUIManager(Other))
	{
		UIManager->HideGameSetting();
	}
}
