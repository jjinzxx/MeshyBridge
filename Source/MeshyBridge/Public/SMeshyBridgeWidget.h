#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "BridgeDelegates.h"
#include "TripoSRHandler.h"
#include "Tripo3DHandler.h"
#include "MeshyHandler.h"

enum class EBridgeMode : uint8 { TripoSR, Tripo3D, Meshy };

class MESHYBRIDGE_API SMeshyBridgeWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SMeshyBridgeWidget) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	// ---- Mode ----
	EBridgeMode CurrentMode = EBridgeMode::TripoSR;

	// ---- Shared state ----
	FString SelectedImagePath;
	FString StatusText;
	bool    bIsProcessing = false;

	// ---- TripoSR (fal.ai) state ----
	FString TripoSRKey;
	bool    bRemoveBG   = true;
	int32   MCRes       = 256;

	// ---- Tripo3D state ----
	FString Tripo3DKey;

	// ---- Meshy state ----
	FString MeshyKey;
	FString MeshyStyle   = TEXT("realistic");
	FString MeshyNegProm;

	// ---- Widget refs ----
	TSharedPtr<SProgressBar>     ProgressBarWidget;
	TSharedPtr<STextBlock>       StatusTextBlock;
	TSharedPtr<STextBlock>       ImagePathText;
	TSharedPtr<SBox>             ContentBox;
	TSharedPtr<SWidget>          PanelTripoSR;
	TSharedPtr<SWidget>          PanelTripo3D;
	TSharedPtr<SWidget>          PanelMeshy;

	// ---- API Handlers ----
	TSharedPtr<FTripoSRHandler>  HandlerTripoSR;
	TSharedPtr<FTripo3DHandler>  HandlerTripo3D;
	TSharedPtr<FMeshyHandler>    HandlerMeshy;

	// ---- Panel builders ----
	TSharedRef<SWidget> BuildPanelTripoSR();
	TSharedRef<SWidget> BuildPanelTripo3D();
	TSharedRef<SWidget> BuildPanelMeshy();

	// ---- Tab helpers ----
	FReply      OnSelectMode(EBridgeMode Mode);
	FSlateColor GetTabColor(EBridgeMode Mode) const;
	FSlateColor GetTabTextColor(EBridgeMode Mode) const;

	// ---- Shared actions ----
	FReply OnSelectImageClicked();
	FReply OnGenerateClicked();

	// ---- Task callbacks ----
	void OnTaskComplete(const FString& DownloadURL);
	void OnTaskFailed(const FString& ErrorMessage);
	void OnTaskProgress(const FString& Status, int32 Progress);

	// ---- Helpers ----
	void        UpdateStatus(const FString& Msg, int32 Progress = -1);
	void        ImportGLB(const FString& FilePath);
	FString     GetSaveDir() const;
	FSlateColor GetGenerateBtnColor() const;
	FText       GetGenerateBtnText() const;
	bool        IsGenerateEnabled() const;
};
