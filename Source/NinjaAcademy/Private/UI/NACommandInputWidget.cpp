// Copyright OneBee Studios. All rights reserved.


#include "UI/NACommandInputWidget.h"

#include "Components/TextBlock.h"
#include "NinjaAcademy.h"

void UNACommandInputWidget::SetCommandSequence(
	const TArray<EMiniGameCommand>& Commands)
{
	UTextBlock* const KeyLabel[] =
		{
			TXT_CommandKey_0.Get(),
			TXT_CommandKey_1.Get(),
			TXT_CommandKey_2.Get(),
			TXT_CommandKey_3.Get(),
			TXT_CommandKey_4.Get()};

	for (int32 KeyIndex = 0; KeyIndex < UE_ARRAY_COUNT(KeyLabel); ++KeyIndex)
	{
		// 이번 커맨드에 해당하는 키가 없는 칸은 빈 텍스트로 덮어씀
		FText KeyText;

		if (Commands.IsValidIndex(KeyIndex))
		{
			switch (Commands[KeyIndex])
			{
			case EMiniGameCommand::ArrowUp:
				KeyText = FText::AsCultureInvariant(TEXT("\u2191"));
				break;
			case EMiniGameCommand::ArrowDown:
				KeyText = FText::AsCultureInvariant(TEXT("\u2193"));
				break;
			case EMiniGameCommand::ArrowLeft:
				KeyText = FText::AsCultureInvariant(TEXT("\u2190"));
				break;
			case EMiniGameCommand::ArrowRight:
				KeyText = FText::AsCultureInvariant(TEXT("\u2192"));
				break;
			}
		}

		KeyLabel[KeyIndex]->SetText(KeyText);
	}
}
