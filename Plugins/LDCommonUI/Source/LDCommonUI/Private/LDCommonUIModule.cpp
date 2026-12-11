#include "LDCommonUIModule.h"
#include "PlatformAdaption.h"

#if WITH_EDITOR
#include "Interfaces/IPluginManager.h"
#include "ISettingsModule.h"
#include "Styling/SlateStyle.h"
#include "Styling/SlateStyleRegistry.h"
#include "ToolMenus.h"
#endif

#define LOCTEXT_NAMESPACE "FLDCommonUIModule"

void FLDCommonUIModule::StartupModule()
{
#if WITH_EDITOR
	UToolMenus::RegisterStartupCallback(FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FLDCommonUIModule::RegisterMenuExtensions));
#endif
}

void FLDCommonUIModule::ShutdownModule()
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
void FLDCommonUIModule::RegisterMenuExtensions()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	if (!StyleSet.IsValid())
	{
		StyleSet = MakeShareable(new FSlateStyleSet("LDCommonUIStyle"));
		if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("LDCommonUI")))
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
		? FSlateIcon("LDCommonUIStyle", "PlatformAdaptionIcon")
		: FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.Tabs.Modes");

	FToolMenuEntry ComboButtonEntry = FToolMenuEntry::InitComboButton(
		"LDPlatformAdaptionCombo",
		FUIAction(),
		FNewMenuDelegate::CreateRaw(this, &FLDCommonUIModule::GeneratePlatformMenu),
		LOCTEXT("PlatformCombo_Label", "平台预览"),
		LOCTEXT("PlatformCombo_Tooltip", "切换编辑器 UI 平台预览（PC / iOS / Android / VR）"),
		Icon
	);

	Section.AddEntry(ComboButtonEntry);
}

void FLDCommonUIModule::GeneratePlatformMenu(FMenuBuilder& MenuBuilder)
{
	ULDPlatformAdaptionSettings* Settings = ULDPlatformAdaptionSettings::Get();
	if (!Settings)
	{
		return;
	}

	auto AddPlatformEntry = [&MenuBuilder, Settings](ELDPlatformType TargetPlatform, const FText& Label)
	{
		FUIAction Action(
			FExecuteAction::CreateLambda([Settings, TargetPlatform]()
			{
				Settings->CurrentOverridePlatform = TargetPlatform;
				Settings->SaveConfig();
				ULDPlatformAdaptionSettings::OnPlatformOverrideChanged.Broadcast(TargetPlatform);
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

	AddPlatformEntry(ELDPlatformType::PC, LOCTEXT("Platform_PC", "PC"));
	AddPlatformEntry(ELDPlatformType::IOS, LOCTEXT("Platform_iOS", "iOS"));
	AddPlatformEntry(ELDPlatformType::Android, LOCTEXT("Platform_Android", "Android"));
	AddPlatformEntry(ELDPlatformType::VR, LOCTEXT("Platform_VR", "VR"));

	MenuBuilder.AddMenuSeparator();
	MenuBuilder.AddMenuEntry(
		LOCTEXT("OpenPlatformSettings_Label", "平台适配设置 (Platform Adaption)"),
		LOCTEXT("OpenPlatformSettings_Tooltip", "打开项目设置中的 LDCommonUI Platform Adaption 配置"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([]()
		{
			if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
			{
				SettingsModule->ShowViewer("Project", "Plugins", "LDPlatformAdaption");
			}
		}))
	);
}
#endif

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FLDCommonUIModule, LDCommonUI)
