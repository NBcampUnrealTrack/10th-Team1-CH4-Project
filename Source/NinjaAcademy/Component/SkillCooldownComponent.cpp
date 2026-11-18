// Copyright OneBee Studios. All rights reserved.

#include "Component/SkillCooldownComponent.h"

#include "Core/NAServerTime.h"
#include "GameFramework/Pawn.h"
#include "Manager/PlayerEventManager.h"
#include "Net/UnrealNetwork.h"

USkillCooldownComponent::USkillCooldownComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	// 쿨타임 복제와 ClientResyncCooldown RPC를 쓰므로 복제하도록 한다.
	SetIsReplicatedByDefault(true);
}

void USkillCooldownComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 쿨타임은 스킬을 쓰는 플레이어의 UI에만 필요하다.
	DOREPLIFETIME_CONDITION(ThisClass, Cooldowns, COND_OwnerOnly);
}

bool USkillCooldownComponent::TryStartCooldown(ESkillType Skill, float Duration)
{
	if (HasOwnerAuthority() == false)
	{
		return false;
	}

	if (IsOnCooldown(Skill) == true)
	{
		RejectPrediction(Skill);
		return false;
	}

	StartCooldown(Skill, Duration);
	return true;
}

void USkillCooldownComponent::StartCooldown(ESkillType Skill, float Duration)
{
	if (HasOwnerAuthority() == false || Skill == ESkillType::None)
	{
		return;
	}

	const float ClampedDuration = FMath::Max(Duration, 0.f);

	FSkillCooldownEntry& Cooldown = FindOrAddCooldown(Skill);
	Cooldown.EndServerTime = GetServerTime() + ClampedDuration;
	Cooldown.Duration = ClampedDuration;

	// 다음 갱신 틱을 기다리지 않고 바로 복제
	GetOwner()->ForceNetUpdate();

	// 리슨 서버 호스트는 OnRep이 불리지 않으므로 직접 알린다. (원격 플레이어의 캐릭터면 아무것도 하지 않음)
	NotifyLocalUI(Skill, Cooldown.EndServerTime, Cooldown.Duration);
}

void USkillCooldownComponent::ResetCooldown(ESkillType Skill)
{
	if (HasOwnerAuthority() == false)
	{
		return;
	}

	FSkillCooldownEntry* Cooldown = Cooldowns.FindByPredicate(
		[Skill](const FSkillCooldownEntry& Entry) { return Entry.Skill == Skill; });
	if (Cooldown == nullptr)
	{
		return;
	}

	Cooldown->EndServerTime = 0.0;
	Cooldown->Duration = 0.f;

	GetOwner()->ForceNetUpdate();

	NotifyLocalUI(Skill, 0.0, 0.f);
}

void USkillCooldownComponent::RejectPrediction(ESkillType Skill)
{
	if (HasOwnerAuthority() == false)
	{
		return;
	}

	const FSkillCooldownEntry* Cooldown = FindCooldown(Skill);
	ClientResyncCooldown(
		Skill,
		Cooldown != nullptr ? Cooldown->EndServerTime : 0.0,
		Cooldown != nullptr ? Cooldown->Duration : 0.f);
}

void USkillCooldownComponent::PredictCooldown(ESkillType Skill, float Duration)
{
	// 서버는 예측하지 않고 바로 판정한다.
	if (HasOwnerAuthority() == true || Skill == ESkillType::None)
	{
		return;
	}

	// 이 캐릭터를 조종하는 클라이언트에서만 예측한다.
	const APawn* OwnerPawn = GetOwner<APawn>();
	if (IsValid(OwnerPawn) == false || OwnerPawn->IsLocallyControlled() == false)
	{
		return;
	}

	const float ClampedDuration = FMath::Max(Duration, 0.f);

	FSkillCooldownEntry& Predicted = PredictedCooldowns.FindOrAdd(Skill);
	Predicted.Skill = Skill;
	Predicted.EndServerTime = GetServerTime() + ClampedDuration;
	Predicted.Duration = ClampedDuration;

	NotifyLocalUI(Skill, Predicted.EndServerTime, Predicted.Duration);
}

bool USkillCooldownComponent::IsOnCooldown(ESkillType Skill) const
{
	const double Now = GetServerTime();
	const FSkillCooldownEntry* Cooldown = FindCooldown(Skill);

	// 서버: 원격 클라이언트의 캐릭터는 시간 오차만큼 일찍 끝난 것으로 본다.
	// 리슨 서버 호스트가 조종하는 캐릭터는 오차가 없으므로 여유 시간을 적용하지 않는다. (적용하면 호스트만 더 빨리 쓸 수 있음)
	if (HasOwnerAuthority() == true)
	{
		const APawn* OwnerPawn = GetOwner<APawn>();
		const bool bIsHostControlled = IsValid(OwnerPawn) && OwnerPawn->IsLocallyControlled();
		const double Tolerance = bIsHostControlled ? 0.0 : ServerTolerance;

		return Cooldown != nullptr && Now < Cooldown->EndServerTime - Tolerance;
	}

	// 소유 클라이언트: 서버 기록 또는 예측 중 하나라도 진행 중이면 쿨타임 중
	if (Cooldown != nullptr && Now < Cooldown->EndServerTime)
	{
		return true;
	}

	const FSkillCooldownEntry* Predicted = PredictedCooldowns.Find(Skill);
	return Predicted != nullptr && Now < Predicted->EndServerTime;
}

void USkillCooldownComponent::OnRep_Cooldowns(const TArray<FSkillCooldownEntry>& OldCooldowns)
{
	for (const FSkillCooldownEntry& Cooldown : Cooldowns)
	{
		const FSkillCooldownEntry* OldCooldown = OldCooldowns.FindByPredicate(
			[&Cooldown](const FSkillCooldownEntry& Entry) { return Entry.Skill == Cooldown.Skill; });

		// 바뀌지 않은 스킬은 건너뛴다.
		if (OldCooldown != nullptr &&
			OldCooldown->EndServerTime == Cooldown.EndServerTime &&
			OldCooldown->Duration == Cooldown.Duration)
		{
			continue;
		}

		// 서버 값이 도착했으므로 이 스킬의 예측은 버린다.
		PredictedCooldowns.Remove(Cooldown.Skill);

		NotifyLocalUI(Cooldown.Skill, Cooldown.EndServerTime, Cooldown.Duration);
	}
}

void USkillCooldownComponent::ClientResyncCooldown_Implementation(ESkillType Skill, double EndServerTime, float Duration)
{
	PredictedCooldowns.Remove(Skill);

	// RPC와 프로퍼티 복제는 도착 순서가 보장되지 않으므로, 이미 더 최신 값이 복제되어 있다면 그 값을 쓴다.
	if (const FSkillCooldownEntry* Cooldown = FindCooldown(Skill))
	{
		if (Cooldown->EndServerTime > EndServerTime)
		{
			EndServerTime = Cooldown->EndServerTime;
			Duration = Cooldown->Duration;
		}
	}

	NotifyLocalUI(Skill, EndServerTime, Duration);
}

const FSkillCooldownEntry* USkillCooldownComponent::FindCooldown(ESkillType Skill) const
{
	return Cooldowns.FindByPredicate(
		[Skill](const FSkillCooldownEntry& Entry) { return Entry.Skill == Skill; });
}

FSkillCooldownEntry& USkillCooldownComponent::FindOrAddCooldown(ESkillType Skill)
{
	if (FSkillCooldownEntry* Cooldown = Cooldowns.FindByPredicate(
			[Skill](const FSkillCooldownEntry& Entry) { return Entry.Skill == Skill; }))
	{
		return *Cooldown;
	}

	FSkillCooldownEntry& NewCooldown = Cooldowns.AddDefaulted_GetRef();
	NewCooldown.Skill = Skill;
	return NewCooldown;
}

void USkillCooldownComponent::NotifyLocalUI(ESkillType Skill, double EndServerTime, float Duration) const
{
	// 이 기기에서 조종하는 캐릭터일 때만 반환된다. (리슨 서버의 원격 플레이어 캐릭터는 nullptr)
	UPlayerEventManager* PlayerEventManager = UPlayerEventManager::Get(GetOwner());
	if (IsValid(PlayerEventManager) == false)
	{
		return;
	}

	if (EndServerTime > GetServerTime())
	{
		PlayerEventManager->NotifySkillCooldownStarted(Skill, EndServerTime, Duration);
	}
	else
	{
		PlayerEventManager->NotifySkillCooldownReset(Skill);
	}
}

bool USkillCooldownComponent::HasOwnerAuthority() const
{
	const AActor* Owner = GetOwner();
	return IsValid(Owner) && Owner->HasAuthority();
}

double USkillCooldownComponent::GetServerTime() const
{
	return NAServerTime::GetServerWorldTime(this);
}
