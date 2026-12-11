#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UIv3Interface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UUIv3RedDotInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * UIv3 红点宿主接口：由需要显示红点的控件（按钮、页签、图标等）实现。
 * 驱动方只通过该接口下发数量，无需关心宿主控件的具体类型。
 */
class LDCOMMONUI_API IUIv3RedDotInterface
{
	GENERATED_BODY()

public:
	/** 更新红点数量（Count > 0 显示，<= 0 隐藏）。 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UIv3|RedDot")
	void SetRedDotCount(int32 Count);
};

UINTERFACE(MinimalAPI, Blueprintable)
class UUIv3OpenParamInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * UIv3 页面/弹窗打开参数接口：由需要接收启动参数（如默认子页签 ID）的 Page 或 Modal 实现。
 * 管理器会在实例化后、入栈/激活（OnActivated）前及栈顶同类复用时调用 SetOpenParam。
 */
class LDCOMMONUI_API IUIv3OpenParamInterface
{
	GENERATED_BODY()

public:
	/** 接收本次打开或复用时传入的启动参数；空字符串表示未指定参数/使用默认状态。 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "UIv3|Page")
	void SetOpenParam(const FString& OpenParam);
};
