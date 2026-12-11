#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "PlatformAdaption.generated.h"

UENUM(BlueprintType)
enum class ELDPlatformType : uint8
{
	PC       UMETA(DisplayName = "PC"),
	IOS      UMETA(DisplayName = "iOS"),
	Android  UMETA(DisplayName = "Android"),
	VR       UMETA(DisplayName = "VR"),
	Unknown  UMETA(DisplayName = "Unknown")
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnLDPlatformOverrideChanged, ELDPlatformType);

/**
 * 编辑器平台预览配置，替代原主模块的平台覆盖设置。
 */
UCLASS(Config = EditorPerProjectUserSettings, defaultconfig, meta = (DisplayName = "Platform Adaption"))
class LDCOMMONUI_API ULDPlatformAdaptionSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }
	virtual FName GetSectionName() const override { return TEXT("LDPlatformAdaption"); }

	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Platform")
	ELDPlatformType CurrentOverridePlatform = ELDPlatformType::PC;

	static ULDPlatformAdaptionSettings* Get() { return GetMutableDefault<ULDPlatformAdaptionSettings>(); }

	static FOnLDPlatformOverrideChanged OnPlatformOverrideChanged;
};

/**
 * 平台判断蓝图函数库：编辑器下读取编辑器预览覆盖平台，打包运行期按实际编译平台返回。
 */
UCLASS()
class LDCOMMONUI_API ULDPlatformAdaptionLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "LDCommonUI|PlatformAdaption")
	static ELDPlatformType GetCurrentPlatform();

	UFUNCTION(BlueprintPure, Category = "LDCommonUI|PlatformAdaption")
	static bool IsPCPlatform();

	UFUNCTION(BlueprintPure, Category = "LDCommonUI|PlatformAdaption")
	static bool IsMobilePlatform();
};
