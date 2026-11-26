#include "Fighter.h"

#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

#include "StreetBrawlSettings.h"


void AFighter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController)
	{
		return;
	}
	
	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();
	if (!LocalPlayer)
	{
		return;
	}

	auto* InputSubsystem =
                ULocalPlayer::GetSubsystem<
                UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	
	if (!InputSubsystem)
	{
		return;
	}
	
	const bool bIsPlayer1 = LocalPlayer->GetLocalPlayerIndex() == 0;
	InputSubsystem->ClearAllMappings();

	// Use copies of the mapping contexts with the player's rebinds from the options menu applied.
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();

	// Each local player has their own gamepad, so each gets their own gamepad rebinds.
	if (GamepadMappingContext)
	{
		InputSubsystem->AddMappingContext(Settings ? Settings->GetRemappedContext(GamepadMappingContext, LocalPlayer->GetLocalPlayerIndex()) : GamepadMappingContext.Get(), 0);
	}

	if (bIsPlayer1)
	{
		if (Player1KeyboardMappingContext)
		{
			InputSubsystem->AddMappingContext(Settings ? Settings->GetRemappedContext(Player1KeyboardMappingContext) : Player1KeyboardMappingContext.Get(), 0);
		}

		if (Player2KeyboardMappingContext)
		{
			InputSubsystem->AddMappingContext(Settings ? Settings->GetRemappedContext(Player2KeyboardMappingContext) : Player2KeyboardMappingContext.Get(), 0);
		}
	}

    if (UEnhancedInputComponent* EnhancedInput =
        Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
		BindFighterActions(EnhancedInput, InputActions, this);
		if (bIsPlayer1)
		{
			BindFighterActions(EnhancedInput, Player2KeyboardActions, Opponent);
		}
    }
}

// Player action bindings for 2 players
void AFighter::BindFighterActions(UEnhancedInputComponent* EnhancedInput,
    const FFighterInputActions& Actions,
    AFighter* TargetFighter)
{
	if (!EnhancedInput || !TargetFighter)
    {
		return;
    }
    
    if (Actions.MoveAction)
	{
		EnhancedInput->BindAction(
			Actions.MoveAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::OnHorizontalPressed);

		EnhancedInput->BindAction(
			Actions.MoveAction,
			ETriggerEvent::Triggered,
			TargetFighter,
			&AFighter::Move);

		EnhancedInput->BindAction(
			Actions.MoveAction,
			ETriggerEvent::Completed,
			TargetFighter,
			&AFighter::OnMoveReleased);

		EnhancedInput->BindAction(
			Actions.MoveAction,
			ETriggerEvent::Canceled,
			TargetFighter,
			&AFighter::OnMoveReleased);
	}

	if (Actions.JumpAction)
	{
		EnhancedInput->BindAction(
			Actions.JumpAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::StartJump);

		EnhancedInput->BindAction(
			Actions.JumpAction,
			ETriggerEvent::Completed,
			TargetFighter,
			&AFighter::EndJump);

		EnhancedInput->BindAction(
			Actions.JumpAction,
			ETriggerEvent::Canceled,
			TargetFighter,
			&AFighter::EndJump);
	}

	if (Actions.UpPressAction)
	{
		EnhancedInput->BindAction(
			Actions.UpPressAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::OnUpPressed);

		EnhancedInput->BindAction(
			Actions.UpPressAction,
			ETriggerEvent::Completed,
			TargetFighter,
			&AFighter::OnUpReleased);

		EnhancedInput->BindAction(
			Actions.UpPressAction,
			ETriggerEvent::Canceled,
			TargetFighter,
			&AFighter::OnUpReleased);
	}

	if (Actions.DownPressAction)
	{
		EnhancedInput->BindAction(
			Actions.DownPressAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::OnDownPressed);

		EnhancedInput->BindAction(
			Actions.DownPressAction,
			ETriggerEvent::Completed,
			TargetFighter,
			&AFighter::OnDownReleased);

		EnhancedInput->BindAction(
			Actions.DownPressAction,
			ETriggerEvent::Canceled,
			TargetFighter,
			&AFighter::OnDownReleased);
	}

	if (Actions.LightPunchAction)
	{
		EnhancedInput->BindAction(
			Actions.LightPunchAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::LightPunch);
	}

	if (Actions.HeavyPunchAction)
	{
		EnhancedInput->BindAction(
			Actions.HeavyPunchAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::HeavyPunch);
	}

	if (Actions.LightKickAction)
	{
		EnhancedInput->BindAction(
			Actions.LightKickAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::LightKick);
	}

	if (Actions.HeavyKickAction)
	{
		EnhancedInput->BindAction(
			Actions.HeavyKickAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::HeavyKick);
	}

	if (Actions.BlockAction)
	{
		EnhancedInput->BindAction(
			Actions.BlockAction,
			ETriggerEvent::Started,
			TargetFighter,
			&AFighter::StartBlock);

		EnhancedInput->BindAction(
			Actions.BlockAction,
			ETriggerEvent::Completed,
			TargetFighter,
			&AFighter::EndBlock);

		EnhancedInput->BindAction(
			Actions.BlockAction,
			ETriggerEvent::Canceled,
			TargetFighter,
			&AFighter::EndBlock);
	}
}
