// Copyright OneBee Studios. All rights reserved.

#include "Manager/PlayerEventManager.h"

#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"

namespace
{
// Context 액터와 연결된 PlayerController를 찾아 반환한다.
// Pawn, PlayerController, PlayerState 및 소유한 액터를 지원
const APlayerController* FindPlayerController(const AActor* Context)
{
	for (const AActor* Current = Context; Current != nullptr; Current = Current->GetOwner())
	{
		// 컨트롤러 자신
		if (const APlayerController* PlayerController = Cast<APlayerController>(Current))
		{
			return PlayerController;
		}

		// 폰: 빙의 중인 컨트롤러 (possess가 아닌 상태면 nullptr)
		if (const APawn* Pawn = Cast<APawn>(Current))
		{
			return Cast<APlayerController>(Pawn->GetController());
		}

		// 플레이어 스테이트: 소유 컨트롤러
		if (const APlayerState* PlayerState = Cast<APlayerState>(Current))
		{
			return PlayerState->GetPlayerController();
		}
	}

	return nullptr;
}
} // namespace

UPlayerEventManager* UPlayerEventManager::Get(const AActor* Context)
{
	const APlayerController* PlayerController = FindPlayerController(Context);

	if (IsValid(PlayerController) == false)
	{
		return nullptr;
	}

	// 이 기기에서 조종하는 컨트롤러만 허용 (리슨 서버의 원격 플레이어, AI 제외)
	if (PlayerController->IsLocalController() == false)
	{
		return nullptr;
	}

	const ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (IsValid(LocalPlayer) == false)
	{
		return nullptr;
	}

	return LocalPlayer->GetSubsystem<UPlayerEventManager>();
}

void UPlayerEventManager::NotifySkillCooldownStarted(ESkillType Skill, float Duration)
{
	FSkillCooldownState& State = SkillCooldowns.FindOrAdd(Skill);
	State.EndTime = GetWorldTime() + Duration;
	State.Duration = Duration;

	OnSkillCooldownStarted.Broadcast(Skill, Duration);
}

void UPlayerEventManager::NotifySkillCooldownReset(ESkillType Skill)
{
	SkillCooldowns.Remove(Skill);

	OnSkillCooldownReset.Broadcast(Skill);
}

bool UPlayerEventManager::GetSkillCooldown(ESkillType Skill, double& OutEndTime, float& OutDuration) const
{
	const FSkillCooldownState* State = SkillCooldowns.Find(Skill);
	if (State == nullptr ||               // 실행된 적 없음
		State->EndTime <= GetWorldTime()) // 쿨타임 종료
	{
		// 쿨타임 중이 아님
		return false;
	}

	// 반환할 값 설정
	OutEndTime = State->EndTime;
	OutDuration = State->Duration;

	// 쿨타임 중임
	return true;
}

void UPlayerEventManager::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);

	// 맵이 변경되면 월드 시간이 초기화되므로 이전 쿨타임 정보 제거
	SkillCooldowns.Reset();
}

double UPlayerEventManager::GetWorldTime() const
{
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (const UWorld* World = LocalPlayer->GetWorld())
		{
			return World->GetTimeSeconds();
		}
	}

	return 0.0;
}

void UPlayerEventManager::ToggleKeyGuide()
{
	bIsKeyGuideExpanded = !bIsKeyGuideExpanded;

	OnKeyGuideToggled.Broadcast(bIsKeyGuideExpanded);
}
