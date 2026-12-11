#include "UIv3CurveScrollBox.h"

#include "Components/PanelSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Layout/ArrangedChildren.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"

namespace
{
// Extend along the tangent beyond this angle so the scroll path stays monotonic.
constexpr float MaxTangentAngle = UE_PI / 6.0f;

class SCurveScrollBox : public SScrollBox
{
public:
	bool IsHandlingMouseWheel() const { return bHandlingMouseWheel; }

	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		const TGuardValue<bool> HandlingWheel(bHandlingMouseWheel, true);
		return SScrollBox::OnMouseWheel(Geometry, Event);
	}

	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		// 点击仍交给子按钮。超过 Slate 的拖动阈值以后才捕获鼠标。
		if (!Event.IsTouchEvent() && Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			LeftPressPosition = Event.GetScreenSpacePosition();
		}
		return SScrollBox::OnPreviewMouseButtonDown(Geometry, Event);
	}

	virtual FReply OnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (Event.IsTouchEvent())
		{
			return SScrollBox::OnMouseMove(Geometry, Event);
		}
		if (!Event.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			LeftPressPosition.Reset();
		}
		if (!LeftPressPosition.IsSet() || (!bDraggingWithLeftButton &&
			!FSlateApplication::Get().HasTraveledFarEnoughToTriggerDrag(Event, LeftPressPosition.GetValue(), GetOrientation())))
		{
			return SScrollBox::OnMouseMove(Geometry, Event);
		}

		const float EndOffset = GetScrollOffsetOfEnd();
		if (!bDraggingWithLeftButton && EndOffset <= 0.0f)
		{
			return SScrollBox::OnMouseMove(Geometry, Event);
		}
		if (!bDraggingWithLeftButton)
		{
			EndInertialScrolling();
			bAnimateScroll = false;
			bDraggingWithLeftButton = true;
		}
		const FVector2f Position = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
		const FVector2f PreviousPosition = Geometry.AbsoluteToLocal(Event.GetLastScreenSpacePosition());
		const FVector2f Delta = Position - PreviousPosition;
		const float ScrollDelta = GetOrientation() == Orient_Vertical ? Delta.Y : Delta.X;
		const float Offset = FMath::Clamp(GetScrollOffset() - ScrollDelta, 0.0f, EndOffset);
		SetScrollOffset(Offset);
		OnUserScrolled.ExecuteIfBound(Offset);
		return HasMouseCapture() ? FReply::Handled() : FReply::Handled().CaptureMouse(AsShared());
	}

	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
	{
		if (!Event.IsTouchEvent() && Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			LeftPressPosition.Reset();
			if (bDraggingWithLeftButton)
			{
				bDraggingWithLeftButton = false;
				return FReply::Handled().ReleaseMouseCapture();
			}
		}
		return SScrollBox::OnMouseButtonUp(Geometry, Event);
	}

	virtual void OnMouseCaptureLost(const FCaptureLostEvent& Event) override
	{
		LeftPressPosition.Reset();
		bDraggingWithLeftButton = false;
		SScrollBox::OnMouseCaptureLost(Event);
	}

private:
	TOptional<FVector2f> LeftPressPosition;
	bool bDraggingWithLeftButton = false;
	bool bHandlingMouseWheel = false;
};

float GetParabolaLengthRatio(float Slope)
{
	const float Hypotenuse = FMath::Sqrt(1.0f + FMath::Square(Slope));
	return 0.5f * (Slope * Hypotenuse + FMath::Loge(Slope + Hypotenuse));
}

FVector2f GetCurvePosition(EUIv3ScrollCurve Shape, float Distance, float Radius)
{
	const float PathRatio = Distance / Radius;
	const float MaxSlope = FMath::Tan(MaxTangentAngle);
	if (Shape == EUIv3ScrollCurve::Parabola)
	{
		const float EndRatio = GetParabolaLengthRatio(MaxSlope);
		const float CurveRatio = FMath::Min(PathRatio, EndRatio);
		// Invert arc length to make the original slot spacing a distance along the curve.
		float Slope = FMath::Min(CurveRatio, MaxSlope);
		for (int32 Iteration = 0; Iteration < 4; ++Iteration)
		{
			Slope -= (GetParabolaLengthRatio(Slope) - CurveRatio) / FMath::Sqrt(1.0f + FMath::Square(Slope));
		}
		const float TailLength = FMath::Max(Distance - Radius * EndRatio, 0.0f);
		return FVector2f(
			0.5f * Radius * FMath::Square(Slope) + TailLength * FMath::Sin(MaxTangentAngle),
			Radius * Slope + TailLength * FMath::Cos(MaxTangentAngle));
	}

	const float Angle = FMath::Min(PathRatio, MaxTangentAngle);
	const float TailLength = FMath::Max(Distance - Radius * MaxTangentAngle, 0.0f);
	return FVector2f(
		2.0f * Radius * FMath::Square(FMath::Sin(Angle * 0.5f)) + TailLength * FMath::Sin(Angle),
		Radius * FMath::Sin(Angle) + TailLength * FMath::Cos(Angle));
}

class SCurveScrollSlot : public SBox
{
public:
	void Construct(const FArguments& InArgs, TWeakObjectPtr<UUIv3CurveScrollBox> InOwner, TWeakPtr<SScrollBox> InViewport)
	{
		Owner = InOwner;
		Viewport = InViewport;
		SBox::Construct(InArgs);
	}

	virtual void OnArrangeChildren(const FGeometry& AllottedGeometry, FArrangedChildren& ArrangedChildren) const override
	{
		const UUIv3CurveScrollBox* ScrollBox = Owner.Get();
		const TSharedPtr<SScrollBox> ViewportWidget = Viewport.Pin();
		if (ScrollBox && ViewportWidget && ScrollBox->GetOrientation() == Orient_Vertical
			&& ScrollBox->CurveShape != EUIv3ScrollCurve::Straight)
		{
			const FGeometry& ViewportGeometry = ViewportWidget->GetPaintSpaceGeometry();
			const float HalfHeight = static_cast<float>(ViewportGeometry.GetLocalSize().Y * 0.5);
			if (HalfHeight > UE_SMALL_NUMBER)
			{
				const FVector2f ItemCenter(0.0f, static_cast<float>(AllottedGeometry.GetLocalSize().Y * 0.5));
				const FVector2f AbsoluteCenter = TransformPoint(AllottedGeometry.GetAccumulatedLayoutTransform(), ItemCenter);
				const FSlateLayoutTransform ViewportTransform = ViewportGeometry.GetAccumulatedLayoutTransform();
				const FVector2f CenterInViewport = TransformPoint(Inverse(ViewportTransform), AbsoluteCenter);
				const float Distance = CenterInViewport.Y - HalfHeight;
				const FVector2f CurvePosition = GetCurvePosition(
					ScrollBox->CurveShape, FMath::Abs(Distance), FMath::Max(ScrollBox->BendRadius, 1.0f));
				const FVector2f CurveOffset(
					ScrollBox->bBendLeft ? -CurvePosition.X : CurvePosition.X,
					FMath::Sign(Distance) * CurvePosition.Y - Distance);
				const float ViewportToSlotScale = ViewportTransform.GetScale() / AllottedGeometry.GetAccumulatedLayoutTransform().GetScale();
				// Arrange the real child at the drawn position so its hit area follows it.
				const FGeometry CurvedGeometry = AllottedGeometry.MakeChild(
					AllottedGeometry.GetLocalSize(), FSlateLayoutTransform(CurveOffset * ViewportToSlotScale));
				SBox::OnArrangeChildren(CurvedGeometry, ArrangedChildren);
				return;
			}
		}

		SBox::OnArrangeChildren(AllottedGeometry, ArrangedChildren);
	}

private:
	TWeakObjectPtr<UUIv3CurveScrollBox> Owner;
	TWeakPtr<SScrollBox> Viewport;
};
}

TSharedRef<SWidget> UUIv3CurveScrollBox::RebuildWidget()
{
	// 沿用 UScrollBox 的配置和回调，只替换负责处理输入的 Slate 控件。
	MyScrollBox = SNew(SCurveScrollBox)
		.Style(&GetWidgetStyle())
		.ScrollBarStyle(&GetWidgetBarStyle())
		.Orientation(GetOrientation())
		.ConsumeMouseWheel(GetConsumeMouseWheel())
		.NavigationDestination(GetNavigationDestination())
		.NavigationScrollPadding(GetNavigationScrollPadding())
		.ScrollWhenFocusChanges(GetScrollWhenFocusChanges())
		.BackPadScrolling(IsBackPadScrolling())
		.FrontPadScrolling(IsFrontPadScrolling())
		.AnimateWheelScrolling(IsAnimateWheelScrolling())
		.ScrollAnimationInterpSpeed(GetScrollAnimationInterpolationSpeed())
		.WheelScrollMultiplier(GetWheelScrollMultiplier())
		.EnableTouchScrolling(GetIsTouchScrollingEnabled())
		.ConsumePointerInput(GetConsumePointerInput())
		.OnUserScrolled(BIND_UOBJECT_DELEGATE(FOnUserScrolled, SlateHandleUserScrolled))
		.OnScrollBarVisibilityChanged(BIND_UOBJECT_DELEGATE(FOnScrollBarVisibilityChanged, SlateHandleScrollBarVisibilityChanged))
		.OnFocusReceived(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusReceived, SlateHandleFocusReceived))
		.OnFocusLost(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusLost, SlateHandleFocusLost))
		.OnFocusChanging(BIND_UOBJECT_DELEGATE(FOnScrollBoxFocusChanging, SlateHandleFocusChanging));
	for (UPanelSlot* PanelSlot : Slots)
	{
		if (PanelSlot)
		{
			PanelSlot->Parent = this;
			OnSlotAdded(PanelSlot);
		}
	}
	return MyScrollBox.ToSharedRef();
}

bool UUIv3CurveScrollBox::IsHandlingMouseWheel() const
{
	return MyScrollBox.IsValid() && StaticCastSharedPtr<SCurveScrollBox>(MyScrollBox)->IsHandlingMouseWheel();
}

void UUIv3CurveScrollBox::SynchronizeProperties()
{
	Super::SynchronizeProperties();
	if (MyScrollBox.IsValid())
	{
		MyScrollBox->Invalidate(EInvalidateWidgetReason::Layout);
	}
}

void UUIv3CurveScrollBox::OnSlotAdded(UPanelSlot* InSlot)
{
	Super::OnSlotAdded(InSlot);
	if (MyScrollBox.IsValid())
	{
		WrapSlateSlot(MyScrollBox->NumSlots() - 1);
	}
}

void UUIv3CurveScrollBox::OnSlotRemoved(UPanelSlot* InSlot)
{
	if (MyScrollBox.IsValid() && InSlot->Content)
	{
		const TSharedPtr<SWidget> Child = InSlot->Content->GetCachedWidget();
		const TSharedPtr<SWidget> Wrapper = Child ? Child->GetParentWidget() : nullptr;
		if (Wrapper)
		{
			MyScrollBox->RemoveSlot(Wrapper.ToSharedRef());
			return;
		}
	}
	Super::OnSlotRemoved(InSlot);
}

void UUIv3CurveScrollBox::WrapSlateSlot(int32 SlotIndex)
{
	SScrollBox::FSlot& SlateSlot = MyScrollBox->GetSlot(SlotIndex);
	const TSharedPtr<SWidget> Child = SlateSlot.DetachWidget();
	if (Child)
	{
		SlateSlot.AttachWidget(
			SNew(SCurveScrollSlot, TWeakObjectPtr<UUIv3CurveScrollBox>(this), TWeakPtr<SScrollBox>(MyScrollBox))
			.Visibility_Lambda([WeakChild = TWeakPtr<SWidget>(Child)]
			{
				const TSharedPtr<SWidget> Item = WeakChild.Pin();
				const EVisibility Visibility = Item ? Item->GetVisibility() : EVisibility::Collapsed;
				return Visibility.IsVisible() ? EVisibility::SelfHitTestInvisible : Visibility;
			})
			[
				Child.ToSharedRef()
			]);
	}
}
