#include "PlatformAdaption.h"

FOnUIv3PlatformOverrideChanged UUIv3PlatformAdaptionSettings::OnPlatformOverrideChanged;

EUIv3PlatformType UUIv3PlatformAdaptionLibrary::GetCurrentPlatform()
{
#if WITH_EDITOR
	if (const UUIv3PlatformAdaptionSettings* Settings = UUIv3PlatformAdaptionSettings::Get())
	{
		return Settings->CurrentOverridePlatform;
	}
#endif

#if PLATFORM_IOS
	return EUIv3PlatformType::IOS;
#elif PLATFORM_ANDROID
	return EUIv3PlatformType::Android;
#elif PLATFORM_WINDOWS || PLATFORM_MAC || PLATFORM_LINUX
	return EUIv3PlatformType::PC;
#else
	return EUIv3PlatformType::Unknown;
#endif
}

bool UUIv3PlatformAdaptionLibrary::IsPCPlatform()
{
	return GetCurrentPlatform() == EUIv3PlatformType::PC;
}

bool UUIv3PlatformAdaptionLibrary::IsMobilePlatform()
{
	const EUIv3PlatformType Platform = GetCurrentPlatform();
	return Platform == EUIv3PlatformType::IOS || Platform == EUIv3PlatformType::Android;
}
