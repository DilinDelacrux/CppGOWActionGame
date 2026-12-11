#include "UIv3Module.h"
#include "PlatformAdaption.h"

#if WITH_EDITOR
#include "Interfaces/IPluginManager.h"
#include "ISettingsModule.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "ToolMenus.h"
#endif

#define LOCTEXT_NAMESPACE "FUIv3Module"

void FUIv3Module::StartupModule()
{
#if WITH_EDITOR
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FUIv3Module::RegisterMenuExtensions));
#endif
}

void FUIv3Module::ShutdownModule()
{
#if WITH_EDITOR
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);

	if (StyleSet.IsValid())
	{
		FSlateStyleRegistry::UnRegisterSlateStyle(*StyleSet);
		StyleSet.Reset();
	}
#endif
}

#if WITH_EDITOR
void FUIv3Module::RegisterMenuExtensions()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	if (!StyleSet.IsValid())
	{
		StyleSet = MakeShareable(new FSlateStyleSet("UIv3Style"));
		if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("UIv3")))
		{
			const FString IconPath = Plugin->GetBaseDir() / TEXT("Resources/T_Editor_SwitchPlatform.png");
			if (FPaths::FileExists(IconPath))
			{
				StyleSet->Set("PlatformAdaptionIcon", new FSlateImageBrush(IconPath, FVector2D(128.0f, 128.0f)));
			}
		}
		FSlateStyleRegistry::RegisterSlateStyle(*StyleSet);
	}

	UToolMenu* ToolbarMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.LevelEditorToolBar.PlayToolBar");
	if (!ToolbarMenu)
	{
		return;
	}

	FToolMenuSection& Section = ToolbarMenu->FindOrAddSection("PluginTools");
	const FSlateIcon Icon = StyleSet->GetOptionalBrush("PlatformAdaptionIcon") != FStyleDefaults::GetNoBrush()
		? FSlateIcon("UIv3Style", "PlatformAdaptionIcon")
		: FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Modes");

	FToolMenuEntry ComboButtonEntry = FToolMenuEntry::InitComboButton(
		"UIv3PlatformAdaptionCombo",
		FUIAction(),
		FNewMenuDelegate::CreateRaw(this, &FUIv3Module::GeneratePlatformMenu),
		LOCTEXT("PlatformCombo_Label", "平台预览"),
		LOCTEXT("PlatformCombo_Tooltip", "切换编辑器 UI 平台预览（PC / iOS / Android / VR）"),
		Icon
	);

	Section.AddEntry(ComboButtonEntry);
}

void FUIv3Module::GeneratePlatformMenu(FMenuBuilder& MenuBuilder)
{
	UUIv3PlatformAdaptionSettings* Settings = UUIv3PlatformAdaptionSettings::Get();
	if (!Settings)
	{
		return;
	}

	auto AddPlatformEntry = [&MenuBuilder, Settings](EUIv3PlatformType TargetPlatform, const FText& Label)
	{
		FUIAction Action(
			FExecuteAction::CreateLambda([Settings, TargetPlatform]()
			{
				Settings->CurrentOverridePlatform = TargetPlatform;
				Settings->SaveConfig();
				UUIv3PlatformAdaptionSettings::OnPlatformOverrideChanged.Broadcast(TargetPlatform);
			}),
			FCanExecuteAction(),
			FIsActionChecked::CreateLambda([Settings, TargetPlatform]()
			{
				return Settings->CurrentOverridePlatform == TargetPlatform;
			})
		);

		MenuBuilder.AddMenuEntry(
			Label,
			FText::GetEmpty(),
			FSlateIcon(),
			Action,
			NAME_None,
			EUserInterfaceActionType::RadioButton
		);
	};

	AddPlatformEntry(EUIv3PlatformType::PC, LOCTEXT("Platform_PC", "PC"));
	AddPlatformEntry(EUIv3PlatformType::IOS, LOCTEXT("Platform_iOS", "iOS"));
	AddPlatformEntry(EUIv3PlatformType::Android, LOCTEXT("Platform_Android", "Android"));
	AddPlatformEntry(EUIv3PlatformType::VR, LOCTEXT("Platform_VR", "VR"));

	MenuBuilder.AddMenuSeparator();
	MenuBuilder.AddMenuEntry(
		LOCTEXT("OpenPlatformSettings_Label", "平台适配设置 (Platform Adaption)"),
		LOCTEXT("OpenPlatformSettings_Tooltip", "打开项目设置中的 UIv3 Platform Adaption 配置"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([]()
		{
			if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
			{
				SettingsModule->ShowViewer("Project", "Plugins", "UIv3PlatformAdaption");
			}
		}))
	);
}
#endif

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FUIv3Module, UIv3)
