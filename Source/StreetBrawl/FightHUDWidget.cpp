
#include "FightHUDWidget.h"
#include "FightGameMode.h"
#include "Fighter.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"

void UFightHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	AFightGameMode* GameMode = GetWorld()->GetAuthGameMode<AFightGameMode>();

	if (!GameMode)
	{
		return;
	}

	// Update Player 1 health bar
	if (GameMode->Player1 && Player1HealthBar)
	{
		const float HealthPercent = GameMode->Player1->CurrentHealth / GameMode->Player1->MaxHealth;

		Player1HealthBar->SetPercent(FMath::Clamp(HealthPercent, 0.0f, 1.0f));
	}

	// Update Player 2 health bar
	if (GameMode->Player2 && Player2HealthBar)
	{
		const float HealthPercent = GameMode->Player2->CurrentHealth / GameMode->Player2->MaxHealth;

		Player2HealthBar->SetPercent(FMath::Clamp(HealthPercent, 0.0f, 1.0f));
	}

	// Update round timer
	if (TimerText)
	{
		TimerText->SetText(FText::AsNumber(GameMode->RemainingTime));
	}

	// Update current round
	if (RoundText)
	{
		RoundText->SetText(FText::Format(FText::FromString(TEXT("ROUND {0}")), FText::AsNumber(GameMode->CurrentRound)));
	}

	// Update Player 1 round indicators
	UpdateRoundIndicator(Player1Round1, GameMode->Player1Wins >= 1);
	UpdateRoundIndicator(Player1Round2, GameMode->Player1Wins >= 2);

	// Update Player 2 round indicators
	UpdateRoundIndicator(Player2Round1, GameMode->Player2Wins >= 1);
	UpdateRoundIndicator(Player2Round2, GameMode->Player2Wins >= 2);
}

void UFightHUDWidget::UpdateRoundIndicator(UImage* Indicator, bool bWon)
{
	if (!Indicator)
	{
		return;
	}

	UMaterialInstanceDynamic* DynamicMaterial = Indicator->GetDynamicMaterial();

	if (DynamicMaterial)
	{
		DynamicMaterial->SetScalarParameterValue(TEXT("IsWon"), bWon ? 1.0f : 0.0f);
	}
}

void UFightHUDWidget::ShowAnnouncement(const FText& Text)
{
	if (AnnouncerText)
	{
		AnnouncerText->SetText(Text);
		AnnouncerText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void UFightHUDWidget::HideAnnouncement()
{
	if (AnnouncerText)
	{
		AnnouncerText->SetVisibility(ESlateVisibility::Collapsed);
	}
}