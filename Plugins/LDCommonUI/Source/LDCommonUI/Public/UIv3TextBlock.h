// Copyright © 上海寅生信息科技有限公司 All Rights Reserved.

#pragma once

#include "CommonTextBlock.h"
#include "UIv3TextBlock.generated.h"

UCLASS(HideCategories = (Mobile), meta = (DisplayName = "UIv3 TextBlock"))
class LDCOMMONUI_API UUIv3TextBlock : public UCommonTextBlock
{
	GENERATED_BODY()

public:
	/** Absolute font size for PC. Zero keeps the Common Text font size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetPCOverrideTextSize, Category = "UIv3", meta = (DisplayName = "PC Override Text Size", ClampMin = "0.0"))
	float PCOverrideTextSize = 0.0f;

	UFUNCTION(BlueprintSetter, Category = "UIv3", meta = (DisplayName = "Set PC Override Text Size"))
	void SetPCOverrideTextSize(float InSize);

	UPROPERTY(EditAnywhere, Category = "UIv3", meta = (InlineEditConditionToggle))
	bool bOverrideColorAndOpacity = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetColorAndOpacityOverride, Category = "UIv3", meta = (EditCondition = "bOverrideColorAndOpacity"))
	FLinearColor ColorAndOpacityOverride = FLinearColor::White;

	UFUNCTION(BlueprintSetter, Category = "UIv3")
	void SetColorAndOpacityOverride(FLinearColor InColor);

	/** UI design font size (converted via * 3 * 72 / 96 to Slate size). Zero uses the Style size. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetFontSizeOverride, Category = "UIv3", meta = (ClampMin = "0.0"))
	float FontSizeOverride = 0.0f;

	UFUNCTION(BlueprintSetter, Category = "UIv3")
	void SetFontSizeOverride(float InSize);

	UPROPERTY(EditAnywhere, Category = "UIv3", meta = (InlineEditConditionToggle))
	bool bOverrideLetterSpacing = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetLetterSpacingOverride, Category = "UIv3", meta = (EditCondition = "bOverrideLetterSpacing"))
	int32 LetterSpacingOverride = 0;

	UFUNCTION(BlueprintSetter, Category = "UIv3")
	void SetLetterSpacingOverride(int32 InLetterSpacing);

	UPROPERTY(EditAnywhere, Category = "UIv3", meta = (InlineEditConditionToggle))
	bool bOverrideLineHeightPercentage = false;

	/** Line height multiplier overriding CommonTextStyle (e.g. 1.0 = default, 1.5 = looser spacing). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter = SetLineHeightPercentageOverride, Category = "UIv3", meta = (EditCondition = "bOverrideLineHeightPercentage", ClampMin = "0.0"))
	float LineHeightPercentageOverride = 1.0f;

	UFUNCTION(BlueprintSetter, Category = "UIv3")
	void SetLineHeightPercentageOverride(float InLineHeightPercentage);

protected:
	virtual void SynchronizeProperties() override;
	virtual void OnFontChanged() override;

private:
	void ApplyFontOverrides();
	bool IsPCPlatform() const;
};
