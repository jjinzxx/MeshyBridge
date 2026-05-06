#include "MeshyBridgeModule.h"
#include "SMeshyBridgeWidget.h"
#include "Framework/Docking/TabManager.h"
#include "Widgets/Docking/SDockTab.h"
#include "Styling/AppStyle.h"

#define LOCTEXT_NAMESPACE "FMeshyBridgeModule"

static const FName MeshyBridgeTabName("MeshyBridge");

void FMeshyBridgeModule::StartupModule()
{
	// RegisterNomadTabSpawner 은 자동으로 Window 메뉴에 한 번만 등록됩니다.
	// 수동 메뉴 등록(RegisterMenus)을 제거하여 중복 항목을 방지합니다.
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		MeshyBridgeTabName,
		FOnSpawnTab::CreateRaw(this, &FMeshyBridgeModule::OnSpawnPluginTab))
		.SetDisplayName(LOCTEXT("TabTitle", "Meshy Bridge"))
		.SetTooltipText(LOCTEXT("TabTooltip", "Photo to 3D model using Meshy AI"))
		.SetIcon(FSlateIcon(FAppStyle::GetAppStyleSetName(), "LevelEditor.GameSettings.Small"));
}

void FMeshyBridgeModule::ShutdownModule()
{
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(MeshyBridgeTabName);
}

TSharedRef<SDockTab> FMeshyBridgeModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SMeshyBridgeWidget)
		];
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FMeshyBridgeModule, MeshyBridge)
