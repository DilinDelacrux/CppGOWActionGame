// Copyright © 上海寅生信息科技有限公司 All Rights Reserved.

#include "UIv3TextBlock.h"
#include "PlatformAdaption.h"

#include "Widgets/Text/STextBlock.h"

void UUIv3TextBlock::SetPCOverrideTextSize(float InSize)
{
	PCOverrideTextSize = FMath::Max(0.0f, InSize);
	if (MyTextBlock.IsValid())
	{
		SynchronizeProperties();
	}
}

void UUIv3TextBlock::SetColorAndOpacityOverride(FLinearColor InColor)
{
	bOverrideColorAndOpacity = true;
	ColorAndOpacityOverride = InColor;
	if (MyTextBlock.IsValid())
	{
		MyTextBlock->SetColorAndOpacity(FSlateColor(ColorAndOpacityOverride));
	}
}

void UUIv3TextBlock::SetFontSizeOverride(float InSize)
{
	FontSizeOverride = FMath::Max(0.0f, InSize);
	if (MyTextBlock.IsValid())
	{
		SynchronizeProperties();
	}
}

void UUIv3TextBlock::SetLetterSpacingOverride(int32 InLetterSpacing)
{
	bOverrideLetterSpacing = true;
	LetterSpacingOverride = InLetterSpacing;
	if (MyTextBlock.IsValid())
	{
		SynchronizeProperties();
	}
}

void UUIv3TextBlock::SetLineHeightPercentageOverride(float InLineHeightPercentage)
{
	bOverrideLineHeightPercentage = true;
	LineHeightPercentageOverride = FMath::Max(0.0f, InLineHeightPercentage);
	SetLineHeightPercentage(LineHeightPercentageOverride);
}

void UUIv3TextBlock::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	ApplyFontOverrides();
	if (bOverrideColorAndOpacity && MyTextBlock.IsValid())
	{
		MyTextBlock->SetColorAndOpacity(FSlateColor(ColorAndOpacityOverride));
	}
	// UCommonTextBlock::SynchronizeProperties 会用 Style 的行高覆盖基类字段，需在此重新应用覆盖值
	if (bOverrideLineHeightPercentage)
	{
		SetLineHeightPercentage(FMath::Max(0.0f, LineHeightPercentageOverride));
	}
}

void UUIv3TextBlock::OnFontChanged()
{
	Super::OnFontChanged();
	ApplyFontOverrides();
}

void UUIv3TextBlock::ApplyFontOverrides()
{
	if (!MyTextBlock.IsValid())
	{
		return;
	}

	FSlateFontInfo RenderFont = GetFont();
	bool bModified = false;

	const float OverrideSize = PCOverrideTextSize > 0.0f && IsPCPlatform()
		? PCOverrideTextSize
		: FontSizeOverride * 3.0f * 72.0f / 96.0f;
	if (OverrideSize > 0.0f)
	{
		RenderFont.Size = OverrideSize;
		bModified = true;
	}

	if (bOverrideLetterSpacing)
	{
		RenderFont.LetterSpacing = LetterSpacingOverride;
		bModified = true;
	}

	if (bModified)
	{
		MyTextBlock->SetFont(RenderFont);
	}
}

bool UUIv3TextBlock::IsPCPlatform() const
{
	return UUIv3PlatformAdaptionLibrary::IsPCPlatform();
}
