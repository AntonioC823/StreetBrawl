#include "Fighter.h"

#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"

#include "Engine/World.h"

#include "StreetBrawlGameInstance.h"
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
	
	const int32 PlayerIdx = LocalPlayer->GetLocalPlayerIndex();
	InputSubsystem->ClearAllMappings();

	// Which device each player picked on the character select screen (defaults to keyboard).
	const UStreetBrawlGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance<UStreetBrawlGameInstance>() : nullptr;
	const bool bP1UsesGamepad = GameInstance && GameInstance->bPlayer1UsesGamepad;
	const bool bP2UsesGamepad = GameInstance && GameInstance->bPlayer2UsesGamepad;

	// Use copies of the mapping contexts with the player's rebinds from the options menu applied.
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	auto AddContext = [&](UInputMappingContext* Context)
	{
		if (Context)
		{
			InputSubsystem->AddMappingContext(Settings ? Settings->GetRemappedContext(Context) : Context, 0);
		}
	};

	// Local player 0 receives the keyboard and the first gamepad; local player 1 receives the second gamepad.
	// Player 1's actions (IA_*) and Player 2's actions (IA_P2_*) are separate sets, so each player's
	// chosen device only needs the matching mapping context.
	if (PlayerIdx == 0)
	{
		AddContext(bP1UsesGamepad ? GamepadMappingContext.Get() : Player1KeyboardMappingContext.Get());

		if (!bP2UsesGamepad)
		{
			AddContext(Player2KeyboardMappingContext.Get());
		}
		else if (!bP1UsesGamepad)
		{
			// Only one gamepad is needed: it is the first one, which belongs to local player 0.
			AddContext(Player2GamepadMappingContext.Get());
		}
		// Both players on gamepads: Player 2's pad is the second controller, handled by local player 1.
	}
	else if (bP1UsesGamepad && bP2UsesGamepad)
	{
		AddContext(Player2GamepadMappingContext.Get());
	}

	UE_LOG(LogTemp, Log, TEXT("Fighter input: %s on local player %d (P1 gamepad=%d, P2 gamepad=%d)"),
		*GetName(), PlayerIdx, bP1UsesGamepad ? 1 : 0, bP2UsesGamepad ? 1 : 0);

    if (UEnhancedInputComponent* EnhancedInput =
        Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
		if (PlayerIdx == 0)
		{
			BindFighterActions(EnhancedInput, InputActions, this);
			BindFighterActions(EnhancedInput, Player2KeyboardActions, Opponent);
		}
		else
		{
			// Local player 1's pad drives its own fighter through Player 2's action set.
			BindFighterActions(EnhancedInput, Player2KeyboardActions, this);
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
