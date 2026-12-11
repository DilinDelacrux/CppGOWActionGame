#pragma once

#include "Components/ScrollBox.h"
#include "UIv3CurveScrollBox.generated.h"

UENUM(BlueprintType)
enum class EUIv3ScrollCurve : uint8
{
	Straight,
	CircularArc UMETA(DisplayName = "Circular Arc"),
	Parabola
};

/** Vertical ScrollBox whose children follow a curve across the viewport. */
UCLASS(meta = (DisplayName = "UIv3 Curve Scroll Box"))
class LDCOMMONUI_API UUIv3CurveScrollBox : public UScrollBox
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve")
	EUIv3ScrollCurve CurveShape = EUIv3ScrollCurve::CircularArc;

	/** Radius at the center, in layout units. Larger values produce a flatter bend. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve", meta = (ClampMin = "1.0", EditCondition = "CurveShape != EUIv3ScrollCurve::Straight"))
	float BendRadius = 600.0f;

	/** The top and bottom of the path bend left when checked, right otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Curve", meta = (EditCondition = "CurveShape != EUIv3ScrollCurve::Straight"))
	bool bBendLeft = false;

	/** True during the OnUserScrolled callback for mouse wheel input. */
	UFUNCTION(BlueprintPure, Category = "Scroll")
	bool IsHandlingMouseWheel() const;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void SynchronizeProperties() override;
	virtual void OnSlotAdded(UPanelSlot* InSlot) override;
	virtual void OnSlotRemoved(UPanelSlot* InSlot) override;

private:
	void WrapSlateSlot(int32 SlotIndex);
};
