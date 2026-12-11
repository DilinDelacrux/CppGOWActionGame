#pragma once

#include "Blueprint/UserWidget.h"
#include "Components/SlateWrapperTypes.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Text/TextLayout.h"
#include "Styling/SlateBrush.h"
#include "Styling/SlateTypes.h"
#include "Widgets/SOverlay.h"
#include "UIv3ScrollDropdown.generated.h"

class SBox;
class SButton;
class SImage;
class SMenuAnchor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FUIv3DropdownSelectionChanged, int32, Index, FText, Label);

UCLASS(Blueprintable, meta = (DisplayName = "UIv3 Scroll Dropdown"))
class LDCOMMONUI_API UUIv3ScrollDropdown : public UUserWidget
{
	GENERATED_BODY()

public:
	UUIv3ScrollDropdown(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dropdown")
	TArray<FText> Options;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dropdown", meta = (ClampMin = "-1"))
	int32 SelectedIndex = 0;

	UPROPERTY(BlueprintAssignable, Category = "Dropdown")
	FUIv3DropdownSelectionChanged OnSelectionChanged;

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void SetOptions(const TArray<FText>& InOptions, int32 InSelectedIndex = 0);

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void AddOption(const FText& Option);

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void ClearOptions();

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void SetOptionAtIndex(int32 Index, const FText& Option);

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void SetSelectedIndex(int32 Index);

	UFUNCTION(BlueprintCallable, Category = "Dropdown")
	void SetSelectedOption(const FText& Option);

	UFUNCTION(BlueprintPure, Category = "Dropdown")
	FText GetSelectedOption() const;

	UFUNCTION(BlueprintPure, Category = "Dropdown")
	int32 FindOptionIndex(const FText& Option) const;

	UFUNCTION(BlueprintPure, Category = "Dropdown")
	int32 GetOptionCount() const;

	UFUNCTION(BlueprintPure, Category = "Dropdown")
	FText GetOptionAtIndex(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Dropdown")
	bool IsMenuOpen() const;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text")
	FSlateFontInfo Font;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text")
	TEnumAsByte<ETextJustify::Type> Alignment = ETextJustify::Center;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text")
	FMargin TextPadding = FMargin(8.0f, 0.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text", meta = (InlineEditConditionToggle))
	bool bOverrideExpandedTextPadding = false;

	// 仅控制展开时触发按钮的文字留边；未勾选时与常规状态共用 TextPadding。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Text", meta = (EditCondition = "bOverrideExpandedTextPadding"))
	FMargin ExpandedTextPadding = FMargin(8.0f, 0.0f);

	// 0 沿用触发器字号，字体资产和字形仍由 Font 指定。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Item Text", meta = (ClampMin = "0"))
	float ItemFontSize = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Item Text", meta = (InlineEditConditionToggle))
	bool bOverrideItemTextPadding = false;

	// 仅控制展开后的文字留边。选中底板由 ActiveBrushPadding 控制。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Item Text", meta = (EditCondition = "bOverrideItemTextPadding"))
	FMargin ItemTextPadding = FMargin(8.0f, 0.0f);

	// 菜单项文字的最大可见宽度，使用 DPI 缩放前的 UI 像素。0 沿用整行可用宽度。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Item Text", meta = (ClampMin = "0", DisplayName = "Item Text Clip Width (px)"))
	float ItemTextClipWidth = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text")
	FSlateColor TextColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Text")
	FSlateColor ActiveTextColor = FLinearColor(0.01f, 0.85f, 0.65f);

	// 箭头是触发按钮里的装饰层，位置和留边独立于文字。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Arrow")
	TEnumAsByte<EHorizontalAlignment> ArrowAlignment = HAlign_Right;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Arrow")
	FMargin ArrowPadding = FMargin(0.0f, 0.0f, 8.0f, 0.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Arrow", meta = (InlineEditConditionToggle))
	bool bOverrideExpandedArrowPadding = false;

	// 仅控制展开时下拉箭头的留边；未勾选时与常规状态共用 ArrowPadding。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Arrow", meta = (EditCondition = "bOverrideExpandedArrowPadding"))
	FMargin ExpandedArrowPadding = FMargin(0.0f, 0.0f, 8.0f, 0.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Layout", meta = (ClampMin = "1"))
	float TriggerMinHeight = 28.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Layout", meta = (ClampMin = "1"))
	float RowMinHeight = 28.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Layout")
	FMargin MenuPadding = FMargin(4.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Layout")
	FMargin ActiveBrushPadding = FMargin(0.0f, 2.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Scrollbar", meta = (ClampMin = "1"))
	float ScrollbarWidth = 5.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Scrollbar", meta = (ClampMin = "0"))
	float ScrollbarEndInset = 5.0f;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Scrollbar")
	FMargin ScrollbarPadding = FMargin(4.0f, 0.0f, 2.0f, 0.0f);

	UPROPERTY(EditAnywhere, Category = "Dropdown|Scrollbar")
	FSlateBrush TrackBrush;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Scrollbar")
	FScrollBarStyle ScrollbarStyle;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush TriggerBrush;

	// 下拉箭头图标：常规、鼠标悬浮、激活（展开）三态；悬浮/激活态为 NoDrawType 时自动回退到 ArrowBrush。
	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush ArrowBrush;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush HoveredArrowBrush;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush ActiveArrowBrush;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush PanelBrush;

	UPROPERTY(EditAnywhere, Category = "Dropdown|Brush")
	FSlateBrush ActiveBrush;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	TSharedRef<SWidget> BuildMenu();
	TSharedRef<SWidget> BuildRow(int32 Index, float RowHeight, const FSlateFontInfo& RowFont, const FMargin& RowTextPadding);
	FMargin GetTriggerTextPadding() const;
	FMargin GetTriggerArrowPadding() const;
	FMargin GetMenuRowTextPadding() const;
	const FSlateBrush* GetCurrentArrowBrush() const;
	float GetScrollbarGutter() const;
	static float GetTextHeight(const FSlateFontInfo& InFont, const FMargin& InTextPadding);
	FText GetSelectedLabel() const;
	void RefreshTriggerVisuals();
	void ApplyOptionStateChange(int32 PreviousIndex, const FText& PreviousLabel);
	void HandleTriggerHovered();
	void HandleTriggerUnhovered();
	void HandleMenuOpenChanged(bool bIsOpen);
	FReply ToggleMenu();
	FReply ChooseOption(int32 Index);

	static constexpr int32 VisibleRows = 4;
	TSharedPtr<SBox> RootBox;
	TSharedPtr<SBox> TriggerTextBox;
	TSharedPtr<SImage> ArrowImage;
	TSharedPtr<SMenuAnchor> MenuAnchor;
	SOverlay::FOverlaySlot* ArrowSlot = nullptr;
	TWeakPtr<SButton> FirstRowButton;
	bool bMenuOpen = false;
	bool bTriggerHovered = false;
};
