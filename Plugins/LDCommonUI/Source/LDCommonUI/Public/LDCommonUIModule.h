#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

#if WITH_EDITOR
class FSlateStyleSet;
class FMenuBuilder;
#endif

class FLDCommonUIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
#if WITH_EDITOR
	void RegisterMenuExtensions();
	void GeneratePlatformMenu(FMenuBuilder& MenuBuilder);

	TSharedPtr<FSlateStyleSet> StyleSet;
#endif
};
