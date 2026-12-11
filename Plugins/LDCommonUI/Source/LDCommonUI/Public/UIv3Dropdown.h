#pragma once

#include "Components/ComboBoxString.h"
#include "UIv3Dropdown.generated.h"

UENUM(BlueprintType)
enum class EUIv3DropdownAlignment : uint8
{
	UseCenterText UMETA(DisplayName = "Use Center Text"),
	Left,
	Center,
	Right
};

UCLASS(meta = (DisplayName = "UIv3 Dropdown"))
class LDCOMMONUI_API UUIv3Dropdown : public UComboBoxString
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UIv3", meta = (DesignerRebuild))
	FMargin TextPadding = FMargin(0.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UIv3", meta = (DesignerRebuild))
	EUIv3DropdownAlignment Alignment = EUIv3DropdownAlignment::UseCenterText;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UIv3", meta = (DesignerRebuild, EditCondition = "Alignment == EUIv3DropdownAlignment::UseCenterText", EditConditionHides))
	bool bCenterText = false;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual TSharedRef<SWidget> HandleGenerateWidget(TSharedPtr<FString> Item) const override;

private:
	float GetRowHeight() const;

	static constexpr float MinRowHeight = 28.0f;
	static constexpr int32 VisibleRows = 4;
};
