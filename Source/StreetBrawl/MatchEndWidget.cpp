#include "MatchEndWidget.h"
#include "FightGameMode.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

// Runs once when the widget is created. Good place to hook up button events.
void UMatchEndWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	RematchInnerButton = Cast<UButton>(RematchButton->GetWidgetFromName(TEXT("MenuBtn")));
	CharacterSelectInnerButton = Cast<UButton>(CharacterSelectButton->GetWidgetFromName(TEXT("MenuBtn")));
	MainMenuInnerButton = Cast<UButton>(MainMenuButton->GetWidgetFromName(TEXT("MenuBtn")));

	if (!RematchInnerButton || !CharacterSelectInnerButton || !MainMenuInnerButton)
	{
		UE_LOG(LogTemp, Error, TEXT("MatchEndWidget: couldn't find 'MenuBtn' inside the menu buttons."));
		return;
	}

	RematchInnerButton->OnClicked.AddDynamic(this, &UMatchEndWidget::HandleRematchClicked);
	CharacterSelectInnerButton->OnClicked.AddDynamic(this, &UMatchEndWidget::HandleCharacterSelectClicked);
	MainMenuInnerButton->OnClicked.AddDynamic(this, &UMatchEndWidget::HandleMainMenuClicked);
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
	APlayerController* PC = GetOwningPlayer();
	if (PC && RematchInnerButton)
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(RematchInnerButton->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

		PC->SetInputMode(InputMode);
		PC->bShowMouseCursor = true;
	}

	if (RematchInnerButton)
	{
		RematchInnerButton->SetKeyboardFocus();
	}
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

void UMatchEndWidget::HandleMainMenuClicked()
{
	DisableButtons();

	if (AFightGameMode* GameMode = GetWorld()->GetAuthGameMode<AFightGameMode>())
	{
		GameMode->ReturnToMainMenu();
	}
}

// Prevents a double press from starting two level loads
void UMatchEndWidget::DisableButtons()
{
	RematchInnerButton->SetIsEnabled(false);
	CharacterSelectInnerButton->SetIsEnabled(false);
	MainMenuInnerButton->SetIsEnabled(false);
}
