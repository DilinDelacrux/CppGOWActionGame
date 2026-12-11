#include "UIv3Dropdown.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

TSharedRef<SWidget> UUIv3Dropdown::RebuildWidget()
{
	FComboBoxStyle Style = GetWidgetStyle();
	Style.MenuRowPadding = FMargin(8.0f, 0.0f);
	SetWidgetStyle(Style);
	SetMaxListHeight(GetRowHeight() * VisibleRows);
	return Super::RebuildWidget();
}

TSharedRef<SWidget> UUIv3Dropdown::HandleGenerateWidget(TSharedPtr<FString> Item) const
{
	ETextJustify::Type Justification = bCenterText ? ETextJustify::Center : ETextJustify::Left;
	switch (Alignment)
	{
	case EUIv3DropdownAlignment::Left:
		Justification = ETextJustify::Left;
		break;
	case EUIv3DropdownAlignment::Center:
		Justification = ETextJustify::Center;
		break;
	case EUIv3DropdownAlignment::Right:
		Justification = ETextJustify::Right;
		break;
	case EUIv3DropdownAlignment::UseCenterText:
		break;
	}

	return SNew(SBox)
		// Let the anchor determine the popup width, even for long labels.
		.WidthOverride(1.0f)
		.MinDesiredHeight(GetRowHeight())
		.Padding(TextPadding)
		.VAlign(VAlign_Center)
		.Clipping(EWidgetClipping::ClipToBounds)
		[
			SNew(STextBlock)
			.Text(Item.IsValid() ? FText::FromString(*Item) : FText::GetEmpty())
			.Font(GetFont())
			.Justification(Justification)
			.OverflowPolicy(ETextOverflowPolicy::Ellipsis)
		];
}

float UUIv3Dropdown::GetRowHeight() const
{
	const FSlateRenderer* Renderer = FSlateApplication::IsInitialized()
		? FSlateApplication::Get().GetRenderer()
		: nullptr;
	if (!Renderer)
	{
		return MinRowHeight;
	}

	const float TextHeight = Renderer->GetFontMeasureService()->GetMaxCharacterHeight(GetFont());
	return FMath::Max(MinRowHeight, TextHeight + 4.0f + TextPadding.Top + TextPadding.Bottom);
}
