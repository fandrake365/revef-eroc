#include "TitleScreenWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "RevefErocSaveGame.h"
#include "Styling/SlateBrush.h"

TSharedRef<SWidget> UTitleScreenWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultWidgetTree();
	}
	return Super::RebuildWidget();
}

void UTitleScreenWidget::BuildDefaultWidgetTree()
{
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	WidgetTree->RootWidget = RootCanvas;

	// Background art
	UImage* BgImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("BackgroundImage"));
	if (UTexture2D* BgTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Assets/T_TitleBackground_Stub.T_TitleBackground_Stub")))
	{
		FSlateBrush BgBrush;
		BgBrush.SetResourceObject(BgTex);
		BgImage->SetBrush(BgBrush);
	}
	else
	{
		BgImage->SetColorAndOpacity(FLinearColor(0.06f, 0.06f, 0.12f, 1.0f));
	}
	if (UCanvasPanelSlot* BgSlot = RootCanvas->AddChildToCanvas(BgImage))
	{
		BgSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BgSlot->SetOffsets(FMargin(0.0f));
	}

	// Dark scrim for readability
	UBorder* Scrim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ScrimOverlay"));
	Scrim->SetBrushColor(FLinearColor(0.03f, 0.03f, 0.07f, 0.28f));
	if (UCanvasPanelSlot* ScrimSlot = RootCanvas->AddChildToCanvas(Scrim))
	{
		ScrimSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ScrimSlot->SetOffsets(FMargin(0.0f));
	}

	// Centered vertical menu
	UVerticalBox* MainBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MainMenuBox"));
	if (UCanvasPanelSlot* MainSlot = RootCanvas->AddChildToCanvas(MainBox))
	{
		MainSlot->SetAnchors(FAnchors(0.5f, 0.48f, 0.5f, 0.48f));
		MainSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		MainSlot->SetAutoSize(true);
	}

	// Title logo (or text fallback)
	if (UTexture2D* LogoTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/UI/Assets/T_TitleLogo_Stub.T_TitleLogo_Stub")))
	{
		UImage* LogoImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("LogoImage"));
		FSlateBrush LogoBrush;
		LogoBrush.SetResourceObject(LogoTex);
		LogoBrush.ImageSize = FVector2D(768.0f, 165.0f);
		LogoImage->SetBrush(LogoBrush);
		if (UVerticalBoxSlot* LogoSlot = MainBox->AddChildToVerticalBox(LogoImage))
		{
			LogoSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 32.0f));
			LogoSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}
	else
	{
		UTextBlock* TitleText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
		TitleText->SetText(FText::FromString(TEXT("REVEF EROC")));
		FSlateFontInfo TitleFont = TitleText->GetFont();
		TitleFont.Size = 56;
		TitleText->SetFont(TitleFont);
		if (UVerticalBoxSlot* TitleSlot = MainBox->AddChildToVerticalBox(TitleText))
		{
			TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 28.0f));
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	// Menu buttons
	BtnNewGame = CreateMenuButton(MainBox, TEXT("Btn_NewGame"), TEXT("NEW GAME"));
	BtnOptions = CreateMenuButton(MainBox, TEXT("Btn_Options"), TEXT("OPTIONS"));
	BtnQuit = CreateMenuButton(MainBox, TEXT("Btn_Quit"), TEXT("QUIT"));

	// Status line (for stub Options feedback / errors)
	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StatusText"));
	StatusText->SetText(FText::GetEmpty());
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.80f, 1.0f, 0.85f)));
	FSlateFontInfo StatusFont = StatusText->GetFont();
	StatusFont.Size = 14;
	StatusText->SetFont(StatusFont);
	if (UVerticalBoxSlot* StatusSlot = MainBox->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(0.0f, 18.0f, 0.0f, 0.0f));
		StatusSlot->SetHorizontalAlignment(HAlign_Center);
	}

	// Bottom-right version tag
	UTextBlock* VersionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("VersionText"));
	VersionText->SetText(FText::FromString(TEXT("v0.1.0-cpp  |  TEMPORARY ASSETS")));
	VersionText->SetColorAndOpacity(FSlateColor(FLinearColor(0.80f, 0.78f, 0.90f, 0.55f)));
	FSlateFontInfo VerFont = VersionText->GetFont();
	VerFont.Size = 13;
	VersionText->SetFont(VerFont);
	if (UCanvasPanelSlot* VerSlot = RootCanvas->AddChildToCanvas(VersionText))
	{
		VerSlot->SetAnchors(FAnchors(1.0f, 1.0f, 1.0f, 1.0f));
		VerSlot->SetAlignment(FVector2D(1.0f, 1.0f));
		VerSlot->SetOffsets(FMargin(-24.0f, -18.0f, 0.0f, 0.0f));
		VerSlot->SetAutoSize(true);
	}
}

UButton* UTitleScreenWidget::CreateMenuButton(UVerticalBox* ParentBox, const FString& Name, const FString& Label)
{
	USizeBox* SizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), *FString::Printf(TEXT("SizeBox_%s"), *Name));
	SizeBox->SetWidthOverride(280.0f);
	SizeBox->SetHeightOverride(52.0f);
	if (UVerticalBoxSlot* SbSlot = ParentBox->AddChildToVerticalBox(SizeBox))
	{
		SbSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 8.0f));
		SbSlot->SetHorizontalAlignment(HAlign_Center);
	}

	UButton* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), *Name);
	FButtonStyle Style = Button->GetStyle();
	auto ConfigureBrush = [](FSlateBrush& Brush, const FLinearColor& Color)
	{
		Brush.DrawAs = ESlateBrushDrawType::RoundedBox;
		Brush.TintColor = FSlateColor(Color);
		Brush.OutlineSettings.CornerRadii = FVector4(6.0f, 6.0f, 6.0f, 6.0f);
		Brush.OutlineSettings.RoundingType = ESlateBrushRoundingType::FixedRadius;
		Brush.OutlineSettings.Width = 1.5f;
		Brush.OutlineSettings.Color = FSlateColor(FLinearColor(0.76f, 0.70f, 0.94f, 0.55f));
	};
	ConfigureBrush(Style.Normal, FLinearColor(0.11f, 0.10f, 0.20f, 0.82f));
	ConfigureBrush(Style.Hovered, FLinearColor(0.24f, 0.20f, 0.40f, 0.92f));
	ConfigureBrush(Style.Pressed, FLinearColor(0.16f, 0.13f, 0.28f, 0.98f));
	Button->SetStyle(Style);
	SizeBox->AddChild(Button);

	UTextBlock* BtnText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), *FString::Printf(TEXT("Txt_%s"), *Name));
	BtnText->SetText(FText::FromString(Label));
	BtnText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.93f, 1.0f, 1.0f)));
	FSlateFontInfo FontInfo = BtnText->GetFont();
	FontInfo.Size = 20;
	BtnText->SetFont(FontInfo);
	Button->AddChild(BtnText);

	return Button;
}

void UTitleScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (BtnNewGame)
	{
		BtnNewGame->OnClicked.RemoveDynamic(this, &UTitleScreenWidget::HandleNewGameClicked);
		BtnNewGame->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleNewGameClicked);
	}
	if (BtnOptions)
	{
		BtnOptions->OnClicked.RemoveDynamic(this, &UTitleScreenWidget::HandleOptionsClicked);
		BtnOptions->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleOptionsClicked);
	}
	if (BtnQuit)
	{
		BtnQuit->OnClicked.RemoveDynamic(this, &UTitleScreenWidget::HandleQuitClicked);
		BtnQuit->OnClicked.AddDynamic(this, &UTitleScreenWidget::HandleQuitClicked);
	}
}

void UTitleScreenWidget::HandleNewGameClicked()
{
	URevefErocSaveGame* SaveObj = URevefErocSaveGame::InitializeNewSave(
		DefaultSaveSlot,
		URevefErocSaveGame::DefaultUserIndex,
		GameplayMapName.ToString()
	);

	if (!SaveObj && StatusText)
	{
		StatusText->SetText(FText::FromString(TEXT("Failed to initialize save file.")));
		return;
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->bShowMouseCursor = false;
	}

	RemoveFromParent();
	UGameplayStatics::OpenLevel(this, GameplayMapName);
}

void UTitleScreenWidget::HandleOptionsClicked()
{
	UE_LOG(LogTemp, Log, TEXT("[RevefEroc] Options clicked (stub)."));
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(TEXT("Options screen is not implemented yet.")));
	}
}

void UTitleScreenWidget::HandleQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}
