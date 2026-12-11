#include "PlatformAdaption.h"

FOnLDPlatformOverrideChanged ULDPlatformAdaptionSettings::OnPlatformOverrideChanged;

ELDPlatformType ULDPlatformAdaptionLibrary::GetCurrentPlatform()
{
#if WITH_EDITOR
	if (const ULDPlatformAdaptionSettings* Settings = ULDPlatformAdaptionSettings::Get())
	{
		return Settings->CurrentOverridePlatform;
	}
#endif

#if PLATFORM_IOS
	return ELDPlatformType::IOS;
#elif PLATFORM_ANDROID
	return ELDPlatformType::Android;
#elif PLATFORM_WINDOWS || PLATFORM_MAC || PLATFORM_LINUX
	return ELDPlatformType::PC;
#else
	return ELDPlatformType::Unknown;
#endif
}

bool ULDPlatformAdaptionLibrary::IsPCPlatform()
{
	return GetCurrentPlatform() == ELDPlatformType::PC;
}

bool ULDPlatformAdaptionLibrary::IsMobilePlatform()
{
	const ELDPlatformType Platform = GetCurrentPlatform();
	return Platform == ELDPlatformType::IOS || Platform == ELDPlatformType::Android;
}
