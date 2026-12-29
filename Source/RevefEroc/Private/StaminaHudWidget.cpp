#include "StaminaHudWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "FirstPersonPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"

TSharedRef<SWidget> UStaminaHudWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
		WidgetTree->RootWidget = RootCanvas;

		UVerticalBox* Container = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("StaminaBox"));
		if (UCanvasPanelSlot* BoxSlot = RootCanvas->AddChildToCanvas(Container))
		{
			BoxSlot->SetAnchors(FAnchors(1.0f, 1.0f, 1.0f, 1.0f));
			BoxSlot->SetAlignment(FVector2D(1.0f, 1.0f));
			BoxSlot->SetOffsets(FMargin(-28.0f, -24.0f, 0.0f, 0.0f));
			BoxSlot->SetAutoSize(true);
		}

		StaminaText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("StaminaText"));
		StaminaText->SetText(FText::FromString(TEXT("STAMINA: 15.0s")));
		StaminaText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.95f, 1.0f, 0.95f)));
		FSlateFontInfo FontInfo = StaminaText->GetFont();
		FontInfo.Size = 18;
		StaminaText->SetFont(FontInfo);
		if (UVerticalBoxSlot* TextSlot = Container->AddChildToVerticalBox(StaminaText))
		{
			TextSlot->SetHorizontalAlignment(HAlign_Right);
			TextSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		}

		USizeBox* BarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("StaminaBarSize"));
		BarSize->SetWidthOverride(220.0f);
		BarSize->SetHeightOverride(14.0f);
		Container->AddChildToVerticalBox(BarSize);

		StaminaBar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("StaminaBar"));
		StaminaBar->SetPercent(1.0f);
		StaminaBar->SetFillColorAndOpacity(FLinearColor(0.35f, 0.85f, 0.55f, 1.0f));
		BarSize->AddChild(StaminaBar);
	}

	return Super::RebuildWidget();
}

void UStaminaHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	AFirstPersonPlayerCharacter* PlayerChar = Cast<AFirstPersonPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (!PlayerChar)
	{
		return;
	}

	const float Current = PlayerChar->GetCurrentStamina();
	const float Max = FMath::Max(0.1f, PlayerChar->MaxStamina);
	const float Norm = PlayerChar->GetStaminaNormalized();
	const bool bExhausted = PlayerChar->IsStaminaExhausted();

	if (StaminaText)
	{
		const FString Label = bExhausted
			? FString::Printf(TEXT("STAMINA: %.1fs / %.0fs (REGEN)"), Current, Max)
			: FString::Printf(TEXT("STAMINA: %.1fs / %.0fs"), Current, Max);
		StaminaText->SetText(FText::FromString(Label));
	}

	if (StaminaBar)
	{
		StaminaBar->SetPercent(Norm);
		const FLinearColor Color = bExhausted
			? FLinearColor(0.95f, 0.30f, 0.25f, 1.0f)
			: FMath::Lerp(FLinearColor(0.95f, 0.72f, 0.25f, 1.0f), FLinearColor(0.35f, 0.85f, 0.55f, 1.0f), Norm);
		StaminaBar->SetFillColorAndOpacity(Color);
	}
}
