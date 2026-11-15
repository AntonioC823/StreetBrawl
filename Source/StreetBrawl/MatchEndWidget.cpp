#include "MatchEndWidget.h"
#include "FightGameMode.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

// Runs once when the widget is created. Good place to hook up button events.
void UMatchEndWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RematchButton->OnClicked.AddDynamic(this, &UMatchEndWidget::HandleRematchClicked);
	CharacterSelectButton->OnClicked.AddDynamic(this, &UMatchEndWidget::HandleCharacterSelectClicked);
}

// Runs each time the widget is added to the screen
void UMatchEndWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// Fill in the winner text from the GameMode
	if (AFightGameMode* GameMode = GetWorld()->GetAuthGameMode<AFightGameMode>())
	{
		VictorText->SetText(GameMode->GetMatchResultText());
	}

	// Switch Player 1 from "game" input to "UI" input, and put focus on Rematch
	// so the D-pad/arrow keys + A/Enter work without a mouse
	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(RematchButton->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	RematchButton->SetKeyboardFocus();
}

void UMatchEndWidget::HandleRematchClicked()
{
	DisableButtons();

	if (AFightGameMode* GameMode = GetWorld()->GetAuthGameMode<AFightGameMode>())
	{
		GameMode->RestartMatch();
	}
}

void UMatchEndWidget::HandleCharacterSelectClicked()
{
	DisableButtons();

	if (AFightGameMode* GameMode = GetWorld()->GetAuthGameMode<AFightGameMode>())
	{
		GameMode->ReturnToCharacterSelect();
	}
}

// Prevents a double press from starting two level loads
void UMatchEndWidget::DisableButtons()
{
	RematchButton->SetIsEnabled(false);
	CharacterSelectButton->SetIsEnabled(false);
}
