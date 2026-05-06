#include "SMeshyBridgeWidget.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Framework/Application/SlateApplication.h"
#include "DesktopPlatformModule.h"
#include "IDesktopPlatform.h"
#include "AssetToolsModule.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

#define LOCTEXT_NAMESPACE "SMeshyBridgeWidget"

// ============================================================
//  Construct
// ============================================================
void SMeshyBridgeWidget::Construct(const FArguments& InArgs)
{
	HandlerTripoSR = MakeShareable(new FTripoSRHandler());
	HandlerTripo3D = MakeShareable(new FTripo3DHandler());
	HandlerMeshy   = MakeShareable(new FMeshyHandler());

	TSharedRef<SProgressBar> ProgRef = SNew(SProgressBar)
		.Percent(0.f).Visibility(EVisibility::Collapsed);
	ProgressBarWidget = ProgRef;

	TSharedRef<STextBlock> StatusRef = SNew(STextBlock)
		.Text(FText::FromString(TEXT("Select a backend tab, enter your API key, then pick an image.")))
		.AutoWrapText(true)
		.ColorAndOpacity(FSlateColor(FLinearColor(0.8f, 0.8f, 0.8f)));
	StatusTextBlock = StatusRef;

	TSharedRef<STextBlock> PathRef = SNew(STextBlock)
		.Text(LOCTEXT("NoImg", "No image selected"))
		.ColorAndOpacity(FSlateColor(FLinearColor(0.5f, 0.5f, 0.5f)));
	ImagePathText = PathRef;

	PanelTripoSR = BuildPanelTripoSR();
	PanelTripo3D = BuildPanelTripo3D();
	PanelMeshy   = BuildPanelMeshy();

	TSharedRef<SBox> ContentRef = SNew(SBox)[ PanelTripoSR.ToSharedRef() ];
	ContentBox = ContentRef;

	ChildSlot
	[
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)

			// Title
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 14, 12, 4)
			[
				SNew(STextBlock)
				.Text(LOCTEXT("Title", "3D Bridge  -  Photo to 3D for Unreal Engine"))
				.Font(FCoreStyle::GetDefaultFontStyle("Bold", 15))
			]

			// Tab buttons
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 6, 12, 0)
			[
				SNew(SHorizontalBox)

				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 3, 0)
				[
					SNew(SButton)
					.OnClicked_Lambda([this]() { return OnSelectMode(EBridgeMode::TripoSR); })
					.ButtonColorAndOpacity(this, &SMeshyBridgeWidget::GetTabColor, EBridgeMode::TripoSR)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("TabTripoSR", "TripoSR"))
						.ColorAndOpacity(this, &SMeshyBridgeWidget::GetTabTextColor, EBridgeMode::TripoSR)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 3, 0)
				[
					SNew(SButton)
					.OnClicked_Lambda([this]() { return OnSelectMode(EBridgeMode::Tripo3D); })
					.ButtonColorAndOpacity(this, &SMeshyBridgeWidget::GetTabColor, EBridgeMode::Tripo3D)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("TabTripo3D", "Tripo3D"))
						.ColorAndOpacity(this, &SMeshyBridgeWidget::GetTabTextColor, EBridgeMode::Tripo3D)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					]
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SButton)
					.OnClicked_Lambda([this]() { return OnSelectMode(EBridgeMode::Meshy); })
					.ButtonColorAndOpacity(this, &SMeshyBridgeWidget::GetTabColor, EBridgeMode::Meshy)
					[
						SNew(STextBlock)
						.Text(LOCTEXT("TabMeshy", "Meshy AI"))
						.ColorAndOpacity(this, &SMeshyBridgeWidget::GetTabTextColor, EBridgeMode::Meshy)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					]
				]
			]

			+ SVerticalBox::Slot().AutoHeight().Padding(12, 4) [ SNew(SSeparator) ]

			// Swappable panel
			+ SVerticalBox::Slot().AutoHeight()
			[ ContentRef ]

			+ SVerticalBox::Slot().AutoHeight().Padding(12, 4) [ SNew(SSeparator) ]

			// Image select (shared)
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 6)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 8, 0)
				[
					SNew(SButton)
					.Text(LOCTEXT("SelImg", "Select Image"))
					.OnClicked(this, &SMeshyBridgeWidget::OnSelectImageClicked)
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
				[ PathRef ]
			]

			// Generate button (shared)
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 6)
			[
				SNew(SButton)
				.HAlign(HAlign_Center)
				.IsEnabled(this, &SMeshyBridgeWidget::IsGenerateEnabled)
				.OnClicked(this, &SMeshyBridgeWidget::OnGenerateClicked)
				.ButtonColorAndOpacity(this, &SMeshyBridgeWidget::GetGenerateBtnColor)
				[
					SNew(SBox).MinDesiredWidth(250).HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(this, &SMeshyBridgeWidget::GetGenerateBtnText)
						.Font(FCoreStyle::GetDefaultFontStyle("Bold", 12))
						.Justification(ETextJustify::Center)
					]
				]
			]

			// Progress bar (shared)
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 2)
			[ ProgRef ]

			// Status (shared)
			+ SVerticalBox::Slot().AutoHeight().Padding(12, 6, 12, 14)
			[ StatusRef ]
		]
	];
}

// ============================================================
//  Panel builders
// ============================================================
TSharedRef<SWidget> SMeshyBridgeWidget::BuildPanelTripoSR()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(12, 8, 12, 2)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("TripoSRDesc", "Open-source TripoSR via fal.ai  |  ~$0.07/generation  |  Free preview credits on sign-up"))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.45f, 0.85f, 0.45f)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[ SNew(STextBlock).Text(LOCTEXT("SRKey", "fal.ai Key:")) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox).IsPassword(true)
				.HintText(LOCTEXT("SRKeyHint", "Get free key: fal.ai/dashboard/keys"))
				.OnTextChanged_Lambda([this](const FText& T)
				{ TripoSRKey = T.ToString(); HandlerTripoSR->SetAPIKey(TripoSRKey); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,4,0)
			[
				SNew(SCheckBox).IsChecked(ECheckBoxState::Checked)
				.OnCheckStateChanged_Lambda([this](ECheckBoxState S)
				{ bRemoveBG = (S == ECheckBoxState::Checked); })
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,16,0)
			[ SNew(STextBlock).Text(LOCTEXT("RemBG", "Remove Background")) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,6,0)
			[ SNew(STextBlock).Text(LOCTEXT("ResLbl", "Mesh Res:")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("R128","128 (Fast)"))
				.OnClicked_Lambda([this]() { MCRes = 128; return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("R256","256 (Default)"))
				.OnClicked_Lambda([this]() { MCRes = 256; return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("R512","512 (High)"))
				.OnClicked_Lambda([this]() { MCRes = 512; return FReply::Handled(); })
			]
		];
}

TSharedRef<SWidget> SMeshyBridgeWidget::BuildPanelTripo3D()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(12, 8, 12, 2)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("T3DDesc", "Tripo3D native API  |  Free tier with daily generations  |  No credit card required"))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.45f, 0.75f, 1.0f)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[ SNew(STextBlock).Text(LOCTEXT("T3DKey", "Tripo3D Key:")) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox).IsPassword(true)
				.HintText(LOCTEXT("T3DKeyHint", "Get free key: platform.tripo3d.ai/api-keys"))
				.OnTextChanged_Lambda([this](const FText& T)
				{ Tripo3DKey = T.ToString(); HandlerTripo3D->SetAPIKey(Tripo3DKey); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 2, 12, 8)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("T3DNote", "Note: Free tier generates publicly licensed models. Upgrade for commercial use."))
			.ColorAndOpacity(FSlateColor(FLinearColor(0.6f, 0.6f, 0.6f)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
			.AutoWrapText(true)
		];
}

TSharedRef<SWidget> SMeshyBridgeWidget::BuildPanelMeshy()
{
	return SNew(SVerticalBox)

		+ SVerticalBox::Slot().AutoHeight().Padding(12, 8, 12, 2)
		[
			SNew(STextBlock)
			.Text(LOCTEXT("MeshyDesc", "Meshy AI  |  Pro plan required ($20/month+)  |  High quality textures & multiple art styles"))
			.ColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.75f, 0.3f)))
			.Font(FCoreStyle::GetDefaultFontStyle("Regular", 9))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[ SNew(STextBlock).Text(LOCTEXT("MKey", "Meshy Key:")) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox).IsPassword(true)
				.HintText(LOCTEXT("MKeyHint", "msy_xxxxxxxxxxxxxxxxxxxx  (Pro plan required)"))
				.OnTextChanged_Lambda([this](const FText& T)
				{ MeshyKey = T.ToString(); HandlerMeshy->SetAPIKey(MeshyKey); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[ SNew(STextBlock).Text(LOCTEXT("StyleLbl", "Art Style:")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("SRealistic","Realistic"))
				.OnClicked_Lambda([this]() { MeshyStyle = TEXT("realistic"); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("SCartoon","Cartoon"))
				.OnClicked_Lambda([this]() { MeshyStyle = TEXT("cartoon"); return FReply::Handled(); })
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(2)
			[
				SNew(SButton).Text(LOCTEXT("SLowPoly","Low Poly"))
				.OnClicked_Lambda([this]() { MeshyStyle = TEXT("low-poly"); return FReply::Handled(); })
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(12, 4)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,8,0)
			[ SNew(STextBlock).Text(LOCTEXT("NegLbl", "Negative:")) ]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SEditableTextBox)
				.HintText(LOCTEXT("NegHint", "e.g. low quality, blurry  (optional)"))
				.OnTextChanged_Lambda([this](const FText& T) { MeshyNegProm = T.ToString(); })
			]
		];
}

// ============================================================
//  Tab switching
// ============================================================
FReply SMeshyBridgeWidget::OnSelectMode(EBridgeMode Mode)
{
	if (bIsProcessing) return FReply::Handled();
	CurrentMode = Mode;
	if (ContentBox.IsValid())
	{
		switch (Mode)
		{
		case EBridgeMode::TripoSR: ContentBox->SetContent(PanelTripoSR.ToSharedRef()); break;
		case EBridgeMode::Tripo3D: ContentBox->SetContent(PanelTripo3D.ToSharedRef()); break;
		case EBridgeMode::Meshy:   ContentBox->SetContent(PanelMeshy.ToSharedRef());   break;
		}
	}
	const TCHAR* Names[] = { TEXT("TripoSR"), TEXT("Tripo3D"), TEXT("Meshy AI") };
	UpdateStatus(FString::Printf(TEXT("Switched to %s. Enter your API key and select an image."),
		Names[(int32)Mode]));
	return FReply::Handled();
}

FSlateColor SMeshyBridgeWidget::GetTabColor(EBridgeMode Mode) const
{
	if (CurrentMode != Mode) return FSlateColor(FLinearColor(0.18f, 0.18f, 0.18f));
	switch (Mode)
	{
	case EBridgeMode::TripoSR: return FSlateColor(FLinearColor(0.10f, 0.42f, 0.18f));
	case EBridgeMode::Tripo3D: return FSlateColor(FLinearColor(0.12f, 0.32f, 0.60f));
	default:                   return FSlateColor(FLinearColor(0.52f, 0.30f, 0.05f));
	}
}

FSlateColor SMeshyBridgeWidget::GetTabTextColor(EBridgeMode Mode) const
{
	return (CurrentMode == Mode)
		? FSlateColor(FLinearColor::White)
		: FSlateColor(FLinearColor(0.55f, 0.55f, 0.55f));
}

// ============================================================
//  Shared handlers
// ============================================================
FReply SMeshyBridgeWidget::OnSelectImageClicked()
{
	IDesktopPlatform* DP = FDesktopPlatformModule::Get();
	if (!DP) return FReply::Handled();

	TArray<FString> Files;
	bool bOK = DP->OpenFileDialog(
		FSlateApplication::Get().FindBestParentWindowHandleForDialogs(nullptr),
		TEXT("Select Image for 3D Generation"),
		FPaths::GetProjectFilePath(), TEXT(""),
		TEXT("Image Files (*.jpg;*.jpeg;*.png)|*.jpg;*.jpeg;*.png"),
		EFileDialogFlags::None, Files);

	if (bOK && Files.Num() > 0)
	{
		SelectedImagePath = Files[0];
		if (ImagePathText.IsValid())
			ImagePathText->SetText(FText::FromString(FPaths::GetCleanFilename(SelectedImagePath)));
		UpdateStatus(TEXT("Image selected. Click Generate to start."));
	}
	return FReply::Handled();
}

FReply SMeshyBridgeWidget::OnGenerateClicked()
{
	if (bIsProcessing) return FReply::Handled();
	if (SelectedImagePath.IsEmpty()) { UpdateStatus(TEXT("Please select an image first.")); return FReply::Handled(); }

	auto OnC = FOn3DComplete::CreateSP(this,  &SMeshyBridgeWidget::OnTaskComplete);
	auto OnF = FOn3DFailed::CreateSP(this,    &SMeshyBridgeWidget::OnTaskFailed);
	auto OnP = FOn3DProgress::CreateSP(this,  &SMeshyBridgeWidget::OnTaskProgress);

	switch (CurrentMode)
	{
	case EBridgeMode::TripoSR:
		if (TripoSRKey.IsEmpty()) { UpdateStatus(TEXT("Enter your fal.ai API key.")); return FReply::Handled(); }
		HandlerTripoSR->SetAPIKey(TripoSRKey);
		HandlerTripoSR->Generate(SelectedImagePath, bRemoveBG, MCRes, OnC, OnF, OnP);
		break;
	case EBridgeMode::Tripo3D:
		if (Tripo3DKey.IsEmpty()) { UpdateStatus(TEXT("Enter your Tripo3D API key.")); return FReply::Handled(); }
		HandlerTripo3D->SetAPIKey(Tripo3DKey);
		HandlerTripo3D->Generate(SelectedImagePath, OnC, OnF, OnP);
		break;
	case EBridgeMode::Meshy:
		if (MeshyKey.IsEmpty()) { UpdateStatus(TEXT("Enter your Meshy API key.")); return FReply::Handled(); }
		HandlerMeshy->SetAPIKey(MeshyKey);
		HandlerMeshy->Generate(SelectedImagePath, MeshyStyle, MeshyNegProm, OnC, OnF, OnP);
		break;
	}

	bIsProcessing = true;
	if (ProgressBarWidget.IsValid()) ProgressBarWidget->SetVisibility(EVisibility::Visible);
	UpdateStatus(TEXT("Starting..."), 2);
	return FReply::Handled();
}

// ============================================================
//  Task callbacks
// ============================================================
void SMeshyBridgeWidget::OnTaskComplete(const FString& DownloadURL)
{
	UpdateStatus(TEXT("Downloading GLB..."), 93);

	const TCHAR* Prefix[] = { TEXT("TripoSR"), TEXT("Tripo3D"), TEXT("Meshy") };
	FString SavePath = GetSaveDir() / FString::Printf(TEXT("%s_%s.glb"),
		Prefix[(int32)CurrentMode], *FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S")));

	auto OnDone = FOn3DComplete::CreateLambda([this](const FString& FilePath)
	{
		UpdateStatus(FString::Printf(TEXT("Importing %s..."), *FPaths::GetCleanFilename(FilePath)), 98);
		ImportGLB(FilePath);
		bIsProcessing = false;
		UpdateStatus(TEXT("Done! Check Content Browser under /Game/MeshyBridge/"), 100);
	});
	auto OnFail = FOn3DFailed::CreateSP(this, &SMeshyBridgeWidget::OnTaskFailed);

	switch (CurrentMode)
	{
	case EBridgeMode::TripoSR: HandlerTripoSR->Download(DownloadURL, SavePath, OnDone, OnFail); break;
	case EBridgeMode::Tripo3D: HandlerTripo3D->Download(DownloadURL, SavePath, OnDone, OnFail); break;
	case EBridgeMode::Meshy:   HandlerMeshy->Download  (DownloadURL, SavePath, OnDone, OnFail); break;
	}
}

void SMeshyBridgeWidget::OnTaskFailed(const FString& Msg)
{
	bIsProcessing = false;
	if (ProgressBarWidget.IsValid()) ProgressBarWidget->SetVisibility(EVisibility::Collapsed);
	UpdateStatus(FString::Printf(TEXT("Error: %s"), *Msg), 0);
	UE_LOG(LogTemp, Error, TEXT("3DBridge: %s"), *Msg);
}

void SMeshyBridgeWidget::OnTaskProgress(const FString& Status, int32 Progress)
{
	UpdateStatus(Status, Progress);
}

// ============================================================
//  Helpers
// ============================================================
void SMeshyBridgeWidget::UpdateStatus(const FString& Msg, int32 Progress)
{
	StatusText = Msg;
	if (StatusTextBlock.IsValid()) StatusTextBlock->SetText(FText::FromString(Msg));
	if (Progress >= 0 && ProgressBarWidget.IsValid())
		ProgressBarWidget->SetPercent(FMath::Clamp(Progress / 100.f, 0.f, 1.f));
}

FString SMeshyBridgeWidget::GetSaveDir() const
{
	FString Dir = FPaths::ProjectContentDir() / TEXT("MeshyBridge");
	IFileManager::Get().MakeDirectory(*Dir, true);
	return Dir;
}

void SMeshyBridgeWidget::ImportGLB(const FString& FilePath)
{
	FAssetToolsModule& ATM = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools");
	TArray<FString> Files; Files.Add(FilePath);
	ATM.Get().ImportAssets(Files, TEXT("/Game/MeshyBridge"));
}

FSlateColor SMeshyBridgeWidget::GetGenerateBtnColor() const
{
	if (bIsProcessing) return FSlateColor(FLinearColor(0.25f, 0.25f, 0.25f));
	switch (CurrentMode)
	{
	case EBridgeMode::TripoSR: return FSlateColor(FLinearColor(0.10f, 0.52f, 0.22f));
	case EBridgeMode::Tripo3D: return FSlateColor(FLinearColor(0.12f, 0.35f, 0.65f));
	default:                   return FSlateColor(FLinearColor(0.60f, 0.32f, 0.06f));
	}
}

FText SMeshyBridgeWidget::GetGenerateBtnText() const
{
	if (bIsProcessing) return LOCTEXT("Generating", "Generating...");
	switch (CurrentMode)
	{
	case EBridgeMode::TripoSR: return LOCTEXT("GenSR",  "Generate 3D  TripoSR");
	case EBridgeMode::Tripo3D: return LOCTEXT("GenT3D", "Generate 3D  Tripo3D");
	default:                   return LOCTEXT("GenM",   "Generate 3D  Meshy AI");
	}
}

bool SMeshyBridgeWidget::IsGenerateEnabled() const
{
	return !bIsProcessing && !SelectedImagePath.IsEmpty();
}

#undef LOCTEXT_NAMESPACE
