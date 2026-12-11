#include "UIv3ScrollDropdown.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SMenuAnchor.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBar.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace {
void SetTextureBrush(FSlateBrush &Brush, UTexture2D *Texture, FVector2D Size,
                     FMargin Margin) {
  Brush.SetResourceObject(Texture);
  Brush.SetImageSize(Size);
  // 有九宫格留边的素材按 Box 拉伸，保留边框和圆角。
  Brush.Margin = Margin;
  Brush.DrawAs = Margin == FMargin(0.0f) ? ESlateBrushDrawType::Image
                                         : ESlateBrushDrawType::Box;
}

const FButtonStyle &GetTransparentButtonStyle() {
  return FCoreStyle::Get().GetWidgetStyle<FButtonStyle>("NoBorder");
}

const FScrollBoxStyle &GetNoShadowScrollBoxStyle() {
  static const FScrollBoxStyle Style = [] {
    FScrollBoxStyle Result;
    // 默认 FScrollBoxStyle("ScrollBox") 带有上下渐变黑边阴影图和 1px 底部留边，这里全部关掉。
    Result.TopShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
    Result.BottomShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
    Result.LeftShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
    Result.RightShadowBrush.DrawAs = ESlateBrushDrawType::NoDrawType;
    Result.VerticalScrolledContentPadding = FMargin(0.0f);
    Result.HorizontalScrolledContentPadding = FMargin(0.0f);
    return Result;
  }();
  return Style;
}

// 原生 SScrollBox 仅支持触控与右键拖拽，这里补上鼠标左键拖拽与惯性滚动。
class SUIv3DropdownScrollBox : public SScrollBox {
public:
  using FArguments = SScrollBox::FArguments;

  void Construct(const FArguments &InArgs) { SScrollBox::Construct(InArgs); }

  virtual FReply OnPreviewMouseButtonDown(
      const FGeometry &MyGeometry, const FPointerEvent &MouseEvent) override {
    if (!MouseEvent.IsTouchEvent() &&
        MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton) {
      StopLeftDragInertia();
      EndInertialScrolling();
      LeftPressScreenPos = MouseEvent.GetScreenSpacePosition();
      LastDragScreenPos = LeftPressScreenPos;
      bLeftDragPending = true;
      bDraggingWithLeftButton = false;
    }
    return SScrollBox::OnPreviewMouseButtonDown(MyGeometry, MouseEvent);
  }

  virtual FReply OnMouseMove(const FGeometry &MyGeometry,
                             const FPointerEvent &MouseEvent) override {
    if (MouseEvent.IsTouchEvent()) {
      return SScrollBox::OnMouseMove(MyGeometry, MouseEvent);
    }

    if (bLeftDragPending &&
        !MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton)) {
      bLeftDragPending = false;
      bDraggingWithLeftButton = false;
    }

    if (bLeftDragPending &&
        (bDraggingWithLeftButton ||
         FSlateApplication::Get().HasTraveledFarEnoughToTriggerDrag(
             MouseEvent, LeftPressScreenPos, GetOrientation()))) {
      if (bDraggingWithLeftButton || GetScrollOffsetOfEnd() > 0.0f) {
        if (!bDraggingWithLeftButton) {
          bDraggingWithLeftButton = true;
          StopLeftDragInertia();
          EndInertialScrolling();
          bAnimateScroll = false;
          // 从越过阈值后的位置起步，避免把判定前的位移算成初始高速。
          LastDragScreenPos = MouseEvent.GetScreenSpacePosition();
        } else {
          const FVector2D CurrentScreenPos = MouseEvent.GetScreenSpacePosition();
          const float ScreenDelta =
              GetOrientation() == Orient_Vertical
                  ? (CurrentScreenPos.Y - LastDragScreenPos.Y)
                  : (CurrentScreenPos.X - LastDragScreenPos.X);
          LastDragScreenPos = CurrentScreenPos;
          const float Scale =
              MyGeometry.Scale != 0.0f ? MyGeometry.Scale : 1.0f;
          ApplyScrollDelta(-ScreenDelta / Scale);
          InertialScrollManager.AddScrollSample(
              -ScreenDelta, FSlateApplication::Get().GetCurrentTime());
        }

        return HasMouseCapture() ? FReply::Handled()
                                 : FReply::Handled().CaptureMouse(AsShared());
      }
    }

    return SScrollBox::OnMouseMove(MyGeometry, MouseEvent);
  }

  virtual FReply OnMouseButtonUp(const FGeometry &MyGeometry,
                                 const FPointerEvent &MouseEvent) override {
    if (!MouseEvent.IsTouchEvent() &&
        MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton) {
      const bool bWasDragging = bDraggingWithLeftButton;
      bLeftDragPending = false;
      bDraggingWithLeftButton = false;
      if (bWasDragging) {
        StartLeftDragInertia();
        return FReply::Handled().ReleaseMouseCapture();
      }
    }

    return SScrollBox::OnMouseButtonUp(MyGeometry, MouseEvent);
  }

  virtual FReply OnMouseWheel(const FGeometry &MyGeometry,
                              const FPointerEvent &MouseEvent) override {
    StopLeftDragInertia();
    return SScrollBox::OnMouseWheel(MyGeometry, MouseEvent);
  }

  virtual void OnMouseCaptureLost(
      const FCaptureLostEvent &CaptureLostEvent) override {
    bLeftDragPending = false;
    bDraggingWithLeftButton = false;
    SScrollBox::OnMouseCaptureLost(CaptureLostEvent);
  }

private:
  bool ApplyScrollDelta(float LocalDelta) {
    const float CurrentOffset = GetScrollOffset();
    const float MaxOffset = GetScrollOffsetOfEnd();
    const float ClampedOffset =
        FMath::Clamp(CurrentOffset + LocalDelta, 0.0f, MaxOffset);
    if (FMath::IsNearlyEqual(ClampedOffset, CurrentOffset)) {
      return false;
    }
    bAnimateScroll = false;
    SetScrollOffset(ClampedOffset);
    OnUserScrolled.ExecuteIfBound(ClampedOffset);
    return true;
  }

  void StartLeftDragInertia() {
    if (FMath::IsNearlyZero(InertialScrollManager.GetScrollVelocity(), 1.0f)) {
      InertialScrollManager.ClearScrollVelocity();
      return;
    }
    if (!InertiaTimerHandle.IsValid()) {
      InertiaTimerHandle = RegisterActiveTimer(
          0.0f, FWidgetActiveTimerDelegate::CreateSP(
                    this, &SUIv3DropdownScrollBox::TickLeftDragInertia));
    }
  }

  void StopLeftDragInertia() {
    if (InertiaTimerHandle.IsValid()) {
      UnRegisterActiveTimer(InertiaTimerHandle.Pin().ToSharedRef());
      InertiaTimerHandle.Reset();
    }
    InertialScrollManager.ClearScrollVelocity();
  }

  EActiveTimerReturnType TickLeftDragInertia(double InCurrentTime,
                                             float InDeltaTime) {
    if (bLeftDragPending || bDraggingWithLeftButton || bIsScrolling) {
      InertiaTimerHandle.Reset();
      return EActiveTimerReturnType::Stop;
    }

    InertialScrollManager.UpdateScrollVelocity(InDeltaTime);
    const float GeometryScale = GetTickSpaceGeometry().Scale;
    const float Scale = GeometryScale != 0.0f ? GeometryScale : 1.0f;
    const float ScrollVelocityLocal =
        InertialScrollManager.GetScrollVelocity() / Scale;
    if (FMath::IsNearlyZero(ScrollVelocityLocal, 1.0f) ||
        !ApplyScrollDelta(ScrollVelocityLocal * InDeltaTime)) {
      InertialScrollManager.ClearScrollVelocity();
      InertiaTimerHandle.Reset();
      return EActiveTimerReturnType::Stop;
    }

    return EActiveTimerReturnType::Continue;
  }

  FVector2D LeftPressScreenPos = FVector2D::ZeroVector;
  FVector2D LastDragScreenPos = FVector2D::ZeroVector;
  bool bLeftDragPending = false;
  bool bDraggingWithLeftButton = false;
  TWeakPtr<FActiveTimerHandle> InertiaTimerHandle;
};
} // namespace

UUIv3ScrollDropdown::UUIv3ScrollDropdown(
    const FObjectInitializer &ObjectInitializer)
    : Super(ObjectInitializer) {
  static ConstructorHelpers::FObjectFinder<UTexture2D> Trigger(
      TEXT("/LDCommonUI/Resource/UIv3/Dropdowns/Triggers/"
           "T_UI3_Dropdown_Trigger_Centered"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowNormal(TEXT(
      "/LDCommonUI/Resource/UIv3/Dropdowns/Arrows/T_UI3_Dropdown_ArrowDown_Normal"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowHovered(
      TEXT("/LDCommonUI/Resource/UIv3/Dropdowns/Arrows/T_UI3_Dropdown_ArrowDown"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowActive(
      TEXT("/LDCommonUI/Resource/UIv3/Dropdowns/Arrows/T_UI3_Dropdown_ArrowUp"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> Panel(TEXT(
      "/LDCommonUI/Resource/UIv3/Dropdowns/Panels/T_UI3_Dropdown_Menu_Centered"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> Active(
      TEXT("/LDCommonUI/Resource/UIv3/Dropdowns/Selection/"
           "T_UI3_Dropdown_Item_Centered_Selected"));
  static ConstructorHelpers::FObjectFinder<UTexture2D> Track(
      TEXT("/LDCommonUI/Resource/UIv3/Scrollbar/Track/T_UI3_ScrollBar_Track_A"));
  SetTextureBrush(TriggerBrush, Trigger.Object, FVector2D(154, 26),
                  FMargin(0.08f, 0.25f));
  SetTextureBrush(ArrowBrush, ArrowNormal.Object, FVector2D(30, 30),
                  FMargin(0));
  SetTextureBrush(HoveredArrowBrush, ArrowHovered.Object, FVector2D(30, 30),
                  FMargin(0));
  SetTextureBrush(ActiveArrowBrush, ArrowActive.Object, FVector2D(30, 30),
                  FMargin(0));
  SetTextureBrush(PanelBrush, Panel.Object, FVector2D(154, 92),
                  FMargin(0.08f, 0.14f));
  SetTextureBrush(ActiveBrush, Active.Object, FVector2D(146, 28),
                  FMargin(0.08f, 0.25f));
  SetTextureBrush(TrackBrush, Track.Object, FVector2D(5, 308),
                  FMargin(0, 0.01f));

  Font = FCoreStyle::GetDefaultFontStyle("Regular", 15);
  // 竖向滑块很窄，固定圆角避免长滑块的两端被过大的圆角削掉。
  const FSlateBrush Thumb =
      FSlateRoundedBoxBrush(FLinearColor(0.10f, 0.38f, 0.35f), 2.0f);
  const FSlateBrush ActiveThumb =
      FSlateRoundedBoxBrush(FLinearColor(0.01f, 0.85f, 0.65f), 2.0f);
  ScrollbarStyle.NormalThumbImage = Thumb;
  ScrollbarStyle.HoveredThumbImage = ActiveThumb;
  ScrollbarStyle.DraggedThumbImage = ActiveThumb;
  ScrollbarStyle.VerticalBackgroundImage.DrawAs =
      ESlateBrushDrawType::NoDrawType;
  ScrollbarStyle.VerticalTopSlotImage.DrawAs = ESlateBrushDrawType::NoDrawType;
  ScrollbarStyle.VerticalBottomSlotImage.DrawAs =
      ESlateBrushDrawType::NoDrawType;
}

TSharedRef<SWidget> UUIv3ScrollDropdown::RebuildWidget() {
  return SAssignNew(RootBox, SBox);
}

void UUIv3ScrollDropdown::SynchronizeProperties() {
  Super::SynchronizeProperties();
  if (!RootBox) {
    return;
  }

  if (MenuAnchor) {
    // Designer 更新属性时会重建触发器，先关闭旧的弹层。
    MenuAnchor->SetIsOpen(false);
  }
  bMenuOpen = false;
  bTriggerHovered = false;
  ArrowSlot = nullptr;
  TriggerTextBox.Reset();
  ArrowImage.Reset();

  RootBox->SetContent(
      SAssignNew(MenuAnchor, SMenuAnchor)
          .Placement(MenuPlacement_ComboBox)
          // 当前窗口的托管弹层会应用 ShowMenuBackground，只留下 PanelBrush。
          .Method(EPopupMethod::UseCurrentWindow)
          .ShowMenuBackground(false)
          .OnGetMenuContent_UObject(this, &UUIv3ScrollDropdown::BuildMenu)
          .OnMenuOpenChanged_UObject(
              this, &UUIv3ScrollDropdown::HandleMenuOpenChanged)
              [SNew(SBox)
                   .MinDesiredWidth(TriggerBrush.GetImageSize().X)
                   .MinDesiredHeight(FMath::Max(
                       TriggerMinHeight, GetTextHeight(Font, TextPadding)))
                       [SNew(SButton)
                            .ButtonStyle(&GetTransparentButtonStyle())
                            .ContentPadding(0)
                            // 与 SComboButton 一致在按下时触发，避免 MouseUp
                            // 在下一帧触发时被 MenuAnchor 误判为重新打开。
                            .ClickMethod(EButtonClickMethod::MouseDown)
                            .TouchMethod(EButtonTouchMethod::Down)
                            .OnHovered_UObject(
                                this,
                                &UUIv3ScrollDropdown::HandleTriggerHovered)
                            .OnUnhovered_UObject(
                                this,
                                &UUIv3ScrollDropdown::HandleTriggerUnhovered)
                            .OnClicked_UObject(this,
                                               &UUIv3ScrollDropdown::ToggleMenu)
                                [SNew(SOverlay) +
                                 SOverlay::Slot()[SNew(SImage).Image(
                                     &TriggerBrush)] +
                                 SOverlay::Slot().VAlign(VAlign_Center)
                                     [SAssignNew(TriggerTextBox, SBox)
                                          .Padding(GetTriggerTextPadding())
                                              [SNew(STextBlock)
                                                   .Text_UObject(
                                                       this,
                                                       &UUIv3ScrollDropdown::
                                                           GetSelectedLabel)
                                                   .Font(Font)
                                                   .Justification(Alignment)
                                                   .ColorAndOpacity(TextColor)
                                                   .OverflowPolicy(
                                                       ETextOverflowPolicy::
                                                           Ellipsis)
                                                   .Clipping(
                                                       EWidgetClipping::
                                                           ClipToBounds)]] +
                                 SOverlay::Slot()[
                                     // 箭头层占用已有空间，但不参与触发器的期望尺寸计算。
                                     SNew(SBox)
                                         .WidthOverride(0)
                                         .HeightOverride(0)
                                         .Visibility(
                                             EVisibility::HitTestInvisible)
                                             [SNew(SOverlay) +
                                              SOverlay::Slot()
                                                  .HAlign(ArrowAlignment ==
                                                                  HAlign_Fill
                                                              ? HAlign_Right
                                                              : ArrowAlignment
                                                                    .GetValue())
                                                  .VAlign(VAlign_Center)
                                                  .Padding(
                                                      GetTriggerArrowPadding())
                                                  .Expose(ArrowSlot)
                                                      [SAssignNew(ArrowImage,
                                                                  SImage)
                                                           .Image(
                                                               GetCurrentArrowBrush())]]]]]]);
}

TSharedRef<SWidget> UUIv3ScrollDropdown::BuildMenu() {
  FSlateFontInfo RowFont = Font;
  if (ItemFontSize > 0.0f) {
    RowFont.Size = ItemFontSize;
  }
  const FMargin RowTextPadding = GetMenuRowTextPadding();
  // 行高按菜单项自己的字号和留边计算，弹层仍最多显示四行。
  const float RowHeight =
      FMath::Max(RowMinHeight, GetTextHeight(RowFont, RowTextPadding));
  const bool bNeedsScrollbar = Options.Num() > VisibleRows;
  TSharedPtr<SScrollBar> Scrollbar;
  if (bNeedsScrollbar) {
    // 滑块上下内缩，独立绘制的全长轨道仍能露出两端箭头。
    Scrollbar = SNew(SScrollBar)
                    .Style(&ScrollbarStyle)
                    .Thickness(FVector2D(ScrollbarWidth))
                    .Padding(FMargin(0, ScrollbarEndInset))
                    .HideWhenNotInUse(false);
  }

  const TSharedRef<SUIv3DropdownScrollBox> ScrollBox =
      SNew(SUIv3DropdownScrollBox)
          .Style(&GetNoShadowScrollBoxStyle())
          .ExternalScrollbar(Scrollbar)
          .ScrollBarVisibility(bNeedsScrollbar ? EVisibility::Visible
                                               : EVisibility::Collapsed)
          .EnableTouchScrolling(true)
          .AllowOverscroll(EAllowOverscroll::No)
          .ScrollWhenFocusChanges(EScrollWhenFocusChanges::InstantScroll)
          .Clipping(EWidgetClipping::ClipToBounds);
  for (int32 Index = 0; Index < Options.Num(); ++Index) {
    ScrollBox->AddSlot()[BuildRow(Index, RowHeight, RowFont, RowTextPadding)];
  }

  const TSharedRef<SHorizontalBox> MenuContent =
      SNew(SHorizontalBox) + SHorizontalBox::Slot().FillWidth(1)[ScrollBox];
  if (Scrollbar) {
    MenuContent->AddSlot().AutoWidth().Padding(
        ScrollbarPadding)[SNew(SBox).WidthOverride(
        ScrollbarWidth)[SNew(SOverlay) +
                        SOverlay::Slot()
                            [SNew(SImage)
                                 .Image(&TrackBrush)
                                 .Visibility(EVisibility::HitTestInvisible)] +
                        SOverlay::Slot()[Scrollbar.ToSharedRef()]]];
  }

  return SNew(SBox)
      // 打开时读取触发器的实际宽度，列表和外框共用这个宽度。
      .WidthOverride(
          MenuAnchor->GetCachedGeometry()
              .GetLocalSize()
              .X)[SNew(SBorder)
                      .BorderImage(&PanelBrush)
                      .Padding(MenuPadding)[SNew(SBox).HeightOverride(
                          FMath::Min(Options.Num(), VisibleRows) *
                          RowHeight)[MenuContent]]];
}

TSharedRef<SWidget>
UUIv3ScrollDropdown::BuildRow(int32 Index, float RowHeight,
                              const FSlateFontInfo &RowFont,
                              const FMargin &RowTextPadding) {
  const bool bSelected = Index == SelectedIndex;
  const TSharedRef<SButton> Button =
      SNew(SButton)
          .ButtonStyle(&GetTransparentButtonStyle())
          .ClickMethod(EButtonClickMethod::PreciseClick)
          .TouchMethod(EButtonTouchMethod::PreciseTap)
          .ContentPadding(0)
          .OnClicked_UObject(this, &UUIv3ScrollDropdown::ChooseOption, Index);
  if (Index == 0) {
    FirstRowButton = Button;
  }

  const bool bLimitTextWidth = ItemTextClipWidth > 0.0f;
  EHorizontalAlignment TextBoxAlignment = HAlign_Fill;
  if (bLimitTextWidth) {
    // 裁剪框跟随文字对齐方式；父槽会将它限制在留边后的可用宽度内。
    switch (Alignment.GetValue()) {
    case ETextJustify::Center:
      TextBoxAlignment = HAlign_Center;
      break;
    case ETextJustify::Right:
      TextBoxAlignment = HAlign_Right;
      break;
    default:
      TextBoxAlignment = HAlign_Left;
      break;
    }
  }

  Button->SetContent(
      SNew(SOverlay)
      // 高亮底板单独留边，整行按钮依然可以点击。
      +
      SOverlay::Slot().Padding(ActiveBrushPadding)
          [SNew(SImage)
               .Image(&ActiveBrush)
               .ColorAndOpacity(FLinearColor(1, 1, 1, bSelected ? 1.0f : 0.45f))
               .Visibility_Lambda(
                   [WeakButton = TWeakPtr<SButton>(Button), bSelected] {
                     const TSharedPtr<SButton> RowButton = WeakButton.Pin();
                     // 首行可以接收初始键盘焦点，但选中底板只响应选中或鼠标悬停。
                     return bSelected || (RowButton && RowButton->IsHovered())
                                ? EVisibility::HitTestInvisible
                                : EVisibility::Collapsed;
                   })] +
      SOverlay::Slot()
          .HAlign(TextBoxAlignment)
          .VAlign(VAlign_Center)
          .Padding(RowTextPadding)
              [SNew(SBox).WidthOverride(bLimitTextWidth
                                            ? FOptionalSize(ItemTextClipWidth)
                                            : FOptionalSize())
                   [SNew(STextBlock)
                        .Text(Options[Index])
                        .Font(RowFont)
                        .Justification(Alignment)
                        .ColorAndOpacity(bSelected ? ActiveTextColor
                                                   : TextColor)
                        .OverflowPolicy(ETextOverflowPolicy::Ellipsis)
                        .Clipping(EWidgetClipping::ClipToBounds)]]);

  return SNew(SBox).HeightOverride(RowHeight)[Button];
}

FMargin UUIv3ScrollDropdown::GetTriggerTextPadding() const {
  // 默认展开与常规状态共用 TextPadding；勾选覆盖后展开态使用
  // ExpandedTextPadding，再补齐弹层外框和滚动条的占位。
  FMargin TriggerTextPadding = (bMenuOpen && bOverrideExpandedTextPadding)
                                   ? ExpandedTextPadding
                                   : TextPadding;
  if (Alignment == ETextJustify::Center) {
    TriggerTextPadding.Left += GetScrollbarGutter();
  }
  TriggerTextPadding.Left += MenuPadding.Left;
  TriggerTextPadding.Right += MenuPadding.Right + GetScrollbarGutter();
  return TriggerTextPadding;
}

FMargin UUIv3ScrollDropdown::GetTriggerArrowPadding() const {
  return (bMenuOpen && bOverrideExpandedArrowPadding) ? ExpandedArrowPadding
                                                      : ArrowPadding;
}

const FSlateBrush *UUIv3ScrollDropdown::GetCurrentArrowBrush() const {
  if (bMenuOpen) {
    return ActiveArrowBrush.DrawAs != ESlateBrushDrawType::NoDrawType
               ? &ActiveArrowBrush
               : &ArrowBrush;
  }
  if (bTriggerHovered) {
    return HoveredArrowBrush.DrawAs != ESlateBrushDrawType::NoDrawType
               ? &HoveredArrowBrush
               : &ArrowBrush;
  }
  return &ArrowBrush;
}

FMargin UUIv3ScrollDropdown::GetMenuRowTextPadding() const {
  FMargin RowTextPadding =
      bOverrideItemTextPadding ? ItemTextPadding : TextPadding;
  if (Alignment == ETextJustify::Center) {
    // 居中时在左侧补上同等宽度，抵消右侧滚动条造成的偏移。
    RowTextPadding.Left += GetScrollbarGutter();
  }
  return RowTextPadding;
}

float UUIv3ScrollDropdown::GetScrollbarGutter() const {
  return Options.Num() > VisibleRows
             ? ScrollbarWidth + ScrollbarPadding.Left + ScrollbarPadding.Right
             : 0.0f;
}

float UUIv3ScrollDropdown::GetTextHeight(const FSlateFontInfo &InFont,
                                         const FMargin &InTextPadding) {
  const FSlateRenderer *Renderer = FSlateApplication::IsInitialized()
                                       ? FSlateApplication::Get().GetRenderer()
                                       : nullptr;
  const float FontHeight =
      Renderer
          ? Renderer->GetFontMeasureService()->GetMaxCharacterHeight(InFont)
          : 0.0f;
  return FontHeight + InTextPadding.Top + InTextPadding.Bottom + 4.0f;
}

FText UUIv3ScrollDropdown::GetSelectedLabel() const {
  return Options.IsValidIndex(SelectedIndex) ? Options[SelectedIndex]
                                             : FText::GetEmpty();
}

void UUIv3ScrollDropdown::RefreshTriggerVisuals() {
  if (ArrowImage) {
    ArrowImage->SetImage(GetCurrentArrowBrush());
  }
  if (TriggerTextBox) {
    TriggerTextBox->SetPadding(GetTriggerTextPadding());
  }
  if (ArrowSlot) {
    ArrowSlot->SetPadding(GetTriggerArrowPadding());
  }
}

void UUIv3ScrollDropdown::HandleTriggerHovered() {
  bTriggerHovered = true;
  RefreshTriggerVisuals();
}

void UUIv3ScrollDropdown::HandleTriggerUnhovered() {
  bTriggerHovered = false;
  RefreshTriggerVisuals();
}

void UUIv3ScrollDropdown::HandleMenuOpenChanged(bool bIsOpen) {
  bMenuOpen = bIsOpen;
  RefreshTriggerVisuals();
}

FReply UUIv3ScrollDropdown::ToggleMenu() {
  if (!Options.IsEmpty()) {
    MenuAnchor->SetIsOpen(MenuAnchor->ShouldOpenDueToClick());
    if (MenuAnchor->IsOpen()) {
      if (const TSharedPtr<SButton> FirstRow = FirstRowButton.Pin()) {
        return FReply::Handled().SetUserFocus(FirstRow.ToSharedRef());
      }
    }
  }
  return FReply::Handled();
}

FReply UUIv3ScrollDropdown::ChooseOption(int32 Index) {
  SetSelectedIndex(Index);
  return FReply::Handled();
}

void UUIv3ScrollDropdown::SetOptions(const TArray<FText> &InOptions,
                                     int32 InSelectedIndex) {
  const int32 PreviousIndex = SelectedIndex;
  const FText PreviousLabel = GetSelectedLabel();
  Options = InOptions;
  SelectedIndex =
      Options.IsValidIndex(InSelectedIndex) ? InSelectedIndex : INDEX_NONE;
  ApplyOptionStateChange(PreviousIndex, PreviousLabel);
}

void UUIv3ScrollDropdown::AddOption(const FText &Option) {
  Options.Add(Option);
  if (MenuAnchor) {
    MenuAnchor->SetIsOpen(false);
  }
  // 选项数量跨过 VisibleRows 阈值时，需要刷新触发器右侧滚动条占位留边。
  RefreshTriggerVisuals();
}

void UUIv3ScrollDropdown::ClearOptions() {
  const int32 PreviousIndex = SelectedIndex;
  const FText PreviousLabel = GetSelectedLabel();
  Options.Reset();
  SelectedIndex = INDEX_NONE;
  ApplyOptionStateChange(PreviousIndex, PreviousLabel);
}

void UUIv3ScrollDropdown::SetOptionAtIndex(int32 Index, const FText &Option) {
  if (!Options.IsValidIndex(Index)) {
    return;
  }
  Options[Index] = Option;
  if (MenuAnchor) {
    MenuAnchor->SetIsOpen(false);
  }
  RefreshTriggerVisuals();
}

void UUIv3ScrollDropdown::SetSelectedIndex(int32 Index) {
  if (MenuAnchor) {
    MenuAnchor->SetIsOpen(false);
  }
  const int32 NewIndex = Options.IsValidIndex(Index) ? Index : INDEX_NONE;
  if (SelectedIndex != NewIndex) {
    SelectedIndex = NewIndex;
    OnSelectionChanged.Broadcast(SelectedIndex, GetSelectedLabel());
  }
}

void UUIv3ScrollDropdown::SetSelectedOption(const FText &Option) {
  SetSelectedIndex(FindOptionIndex(Option));
}

FText UUIv3ScrollDropdown::GetSelectedOption() const {
  return GetSelectedLabel();
}

int32 UUIv3ScrollDropdown::FindOptionIndex(const FText &Option) const {
  for (int32 Index = 0; Index < Options.Num(); ++Index) {
    if (Options[Index].EqualTo(Option)) {
      return Index;
    }
  }
  return INDEX_NONE;
}

int32 UUIv3ScrollDropdown::GetOptionCount() const { return Options.Num(); }

FText UUIv3ScrollDropdown::GetOptionAtIndex(int32 Index) const {
  return Options.IsValidIndex(Index) ? Options[Index] : FText::GetEmpty();
}

bool UUIv3ScrollDropdown::IsMenuOpen() const {
  return MenuAnchor ? MenuAnchor->IsOpen() : false;
}

void UUIv3ScrollDropdown::ApplyOptionStateChange(int32 PreviousIndex,
                                                 const FText &PreviousLabel) {
  if (MenuAnchor) {
    MenuAnchor->SetIsOpen(false);
  }
  RefreshTriggerVisuals();
  const FText CurrentLabel = GetSelectedLabel();
  if (PreviousIndex != SelectedIndex || !PreviousLabel.EqualTo(CurrentLabel)) {
    OnSelectionChanged.Broadcast(SelectedIndex, CurrentLabel);
  }
}

void UUIv3ScrollDropdown::ReleaseSlateResources(bool bReleaseChildren) {
  if (MenuAnchor) {
    MenuAnchor->SetIsOpen(false);
  }
  bMenuOpen = false;
  bTriggerHovered = false;
  ArrowSlot = nullptr;
  TriggerTextBox.Reset();
  ArrowImage.Reset();
  MenuAnchor.Reset();
  RootBox.Reset();
  FirstRowButton.Reset();
  Super::ReleaseSlateResources(bReleaseChildren);
}
