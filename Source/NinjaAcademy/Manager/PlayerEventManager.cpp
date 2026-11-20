// Copyright OneBee Studios. All rights reserved.

#include "Manager/PlayerEventManager.h"

#include "Core/NAServerTime.h"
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

void UPlayerEventManager::NotifySkillCooldownStarted(ESkillType Skill, double EndServerTime, float Duration)
{
	FSkillCooldownState& State = SkillCooldowns.FindOrAdd(Skill);
	State.EndServerTime = EndServerTime;
	State.Duration = Duration;

	OnSkillCooldownStarted.Broadcast(Skill, EndServerTime, Duration);
}

void UPlayerEventManager::NotifySkillCooldownReset(ESkillType Skill)
{
	SkillCooldowns.Remove(Skill);

	OnSkillCooldownReset.Broadcast(Skill);
}

bool UPlayerEventManager::GetSkillCooldown(ESkillType Skill, double& OutEndServerTime, float& OutDuration) const
{
	const FSkillCooldownState* State = SkillCooldowns.Find(Skill);
	if (State == nullptr ||                      // 실행된 적 없음
		State->EndServerTime <= GetServerTime()) // 쿨타임 종료
	{
		// 쿨타임 중이 아님
		return false;
	}

	// 반환할 값 설정
	OutEndServerTime = State->EndServerTime;
	OutDuration = State->Duration;

	// 쿨타임 중임
	return true;
}

void UPlayerEventManager::PlayerControllerChanged(APlayerController* NewPlayerController)
{
	Super::PlayerControllerChanged(NewPlayerController);

	// 폰 변경 이벤트를 새 컨트롤러에서 받도록 다시 구독
	if (APlayerController* OldPlayerController = BoundPlayerController.Get())
	{
		OldPlayerController->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}

	BoundPlayerController = NewPlayerController;

	if (IsValid(NewPlayerController))
	{
		NewPlayerController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::HandlePossessedPawnChanged);
	}

	// 맵이 변경되면 월드 시간이 초기화되므로 이전 쿨타임 정보 제거 (위젯도 새로 만들어지므로 알리지 않음)
	ResetSkillCooldowns(false);
}

void UPlayerEventManager::HandlePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	if (OldPawn == NewPawn)
	{
		return;
	}

	// HUD의 스킬 슬롯은 폰이 바뀌어도 남아 있을 수 있으므로 위젯에도 알린다.
	// 새 폰에 진행 중인 쿨타임이 생기면 그 폰의 USkillCooldownComponent가 다시 알린다.
	ResetSkillCooldowns(true);
}

void UPlayerEventManager::ResetSkillCooldowns(bool bBroadcast)
{
	TArray<ESkillType> Skills;
	SkillCooldowns.GetKeys(Skills);

	SkillCooldowns.Reset();

	if (bBroadcast)
	{
		for (const ESkillType Skill : Skills)
		{
			OnSkillCooldownReset.Broadcast(Skill);
		}
	}
}

double UPlayerEventManager::GetServerTime() const
{
	if (const ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		return NAServerTime::GetServerWorldTime(LocalPlayer->GetWorld());
	}

	return 0.0;
}

void UPlayerEventManager::ToggleKeyGuide()
{
	bIsKeyGuideExpanded = !bIsKeyGuideExpanded;

	OnKeyGuideToggled.Broadcast(bIsKeyGuideExpanded);
}

void UPlayerEventManager::NotifyProfessorHitStudent()
{
	OnProfessorHitStudent.Broadcast();
}
