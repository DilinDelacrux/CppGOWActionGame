#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlatformAdaption.generated.h"

UENUM(BlueprintType)
enum class EUIv3PlatformType : uint8
{
	PC       UMETA(DisplayName = "PC"),
	IOS      UMETA(DisplayName = "iOS"),
	Android  UMETA(DisplayName = "Android"),
	VR       UMETA(DisplayName = "VR"),
	Unknown  UMETA(DisplayName = "Unknown")
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnUIv3PlatformOverrideChanged, EUIv3PlatformType);

/**
 * 编辑器平台预览配置，替代原主模块的平台覆盖设置。
 */
UCLASS(Config = EditorPerProjectUserSettings, defaultconfig, meta = (DisplayName = "Platform Adaption"))
class UIV3_API UUIv3PlatformAdaptionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
	virtual FName GetSectionName() const override { return TEXT("UIv3PlatformAdaption"); }

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Platform")
	EUIv3PlatformType CurrentOverridePlatform = EUIv3PlatformType::PC;

	static UUIv3PlatformAdaptionSettings* Get() { return GetMutableDefault<UUIv3PlatformAdaptionSettings>(); }

	static FOnUIv3PlatformOverrideChanged OnPlatformOverrideChanged;
};

/**
 * 平台判断蓝图函数库：编辑器下读取编辑器预览覆盖平台，打包运行期按实际编译平台返回。
 */
UCLASS()
class UIV3_API UUIv3PlatformAdaptionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "UIv3|PlatformAdaption")
	static EUIv3PlatformType GetCurrentPlatform();

	UFUNCTION(BlueprintPure, Category = "UIv3|PlatformAdaption")
	static bool IsPCPlatform();

	UFUNCTION(BlueprintPure, Category = "UIv3|PlatformAdaption")
	static bool IsMobilePlatform();
};
