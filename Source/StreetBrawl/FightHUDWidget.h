#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FightHUDWidget.generated.h"

/**
 * 
 */

class UProgressBar;
class UTextBlock;
class UImage;

UCLASS()
class STREETBRAWL_API UFightHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowAnnouncement(const FText& Text);
	void HideAnnouncement();

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	void UpdateRoundIndicator(UImage* Indicator, bool bWon);

	// Player health bars
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> Player1HealthBar;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> Player2HealthBar;

	// Round timer
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> TimerText;

	// Current round
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> RoundText;

	// Round victory indicators
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Player1Round1;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Player1Round2;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Player2Round1;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> Player2Round2;

	// Round start text
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AnnouncerText;
};
