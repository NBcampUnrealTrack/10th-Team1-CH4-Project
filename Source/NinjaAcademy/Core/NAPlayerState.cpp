// Copyright OneBee Studios. All rights reserved.

#include "Core/NAPlayerState.h"

#include "Net/UnrealNetwork.h"

ANAPlayerState::ANAPlayerState()
{
	bReplicates = true;
}

void ANAPlayerState::BeginPlay()
{
	Super::BeginPlay();
}

void ANAPlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void ANAPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, bIsReady);
}
