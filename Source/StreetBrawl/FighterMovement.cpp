#include "Fighter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include "InputActionValue.h"

#include "FightGameMode.h"


// Facing
FVector AFighter::GetHorizontalOpponentOffset() const
{
    if (!IsValid(Opponent.Get()))
    {
        return FVector::ZeroVector;
    }

    FVector Offset =
        Opponent->GetActorLocation() - GetActorLocation();

    Offset.Z = 0.0f;

    return Offset;
}

bool AFighter::IsFacingOpponent() const
{
    const FVector DirectionToOpponent =
        GetHorizontalOpponentOffset().GetSafeNormal();

    if (DirectionToOpponent.IsNearlyZero())
    {
        return false;
    }

    const FVector ForwardDirection =
        GetActorForwardVector().GetSafeNormal2D();

    // Check whether the opponent is in front.
    return FVector::DotProduct(
        ForwardDirection,
        DirectionToOpponent
    ) > 0.2f;
}

void AFighter::FaceOpponent()
{

	// Don't turn while attacking or airborne.
	if (bIsAttacking || !GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	const FVector OpponentOffset = GetHorizontalOpponentOffset();

	if (OpponentOffset.SizeSquared() < 100.0f)
	{
		return;
	}

	const float TargetYaw = OpponentOffset.Rotation().Yaw;

	SetActorRotation(FRotator(0.0f, TargetYaw, 0.0f));
}

// Movement
void AFighter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    FaceOpponent();

	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	// Update the current attack.
	if (bIsAttacking)
	{
		AttackElapsedTime += DeltaTime;

		// End the attack when its duration is reached.
		if (AttackElapsedTime >= AttackDuration)
		{
			AttackElapsedTime = 0.0f;
			bIsAttacking = false;
			CurrentAttack = EAttackType::None;

			DisableAttackHitbox();
		}
		else
		{
			return;
		}
	}

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    // A quick tap can sidestep; a hold jumps or crouches.
    if (CurrentMovementState == EFighterMovementState::PendingTapOrHold &&
        CurrentTime - VerticalPressTime >= HoldThreshold)
    {
        LastSidestepTime = -1000.0f;

        if (ActiveVerticalDirection == EVerticalDirection::Up)
        {
            CurrentMovementState = EFighterMovementState::Jumping;
            Jump();
        }
        else
        {
            CurrentMovementState = EFighterMovementState::Crouching;
            Crouch();

			GetCharacterMovement()->StopMovementImmediately();
        }
    }

    const bool bIsSidesteppingOrSidewalking =
        CurrentMovementState == EFighterMovementState::Sidestepping ||
        CurrentMovementState == EFighterMovementState::Sidewalking;

    if (!bIsSidesteppingOrSidewalking)
    {
        return;
    }

    if (bHorizontalInputHeld ||
        !GetCharacterMovement()->IsMovingOnGround() ||
        !IsFacingOpponent())
    {
        CancelSidestep();
        return;
    }

    const FVector OpponentOffset = GetHorizontalOpponentOffset();

    if (OpponentOffset.IsNearlyZero())
    {
        CancelSidestep();
        return;
    }

    const FVector DirectionToOpponent = OpponentOffset.GetSafeNormal();

	/*
	* The below code isn't needed anymore since we auto face the opponent on every tick.
	* Might be useful in the future though if we implement the back turned state.
	* 
    const FRotator TargetRotation(
        0.0f,
        DirectionToOpponent.Rotation().Yaw,
        0.0f
    );

    SetActorRotation(FMath::RInterpTo(
        GetActorRotation(),
        TargetRotation,
        DeltaTime,
        12.0f
    ));

	*/

	// Get the camera's direction.
	APlayerController* CameraController =
		GetWorld()->GetFirstPlayerController();

	if (!CameraController)
	{
		CancelSidestep();
		return;
	}

	FVector CameraLocation;
	FRotator CameraRotation;

	CameraController->GetPlayerViewPoint(CameraLocation, CameraRotation);

	// Ignore camera pitch so the direction stays horizontal.
	const FVector DirectionToBackground =
		FRotator(0.0f, CameraRotation.Yaw, 0.0f).Vector();

	// The cross product gives a direction perpendicular to the opponent,
	// allowing the fighter to move around them instead of toward them.
	FVector OrbitDirection =
		FVector::CrossProduct(DirectionToOpponent, FVector::UpVector);

	// The dot product checks whether the orbit direction points toward
	// the background. A negative result means it points toward the foreground.
	if (FVector::DotProduct(OrbitDirection, DirectionToBackground) < 0.0f)
	{
		OrbitDirection *= -1.0f;
	}

	// Down should always go to foreground.
	if (ActiveVerticalDirection == EVerticalDirection::Down)
	{
		OrbitDirection *= -1.0f;
	}

	FVector MoveDirection = OrbitDirection;

    if (CurrentMovementState == EFighterMovementState::Sidewalking)
    {
        const float OpponentDistance = OpponentOffset.Size();

        // Move inward less when close to the opponent.
        const float ApproachFactor = FMath::Clamp(
            (OpponentDistance - MinSidewalkDistance) / 75.0f, 0.0f, 1.0f
        );

		// Add movement toward the opponent, scaled by the inward strength
		// and how far apart the fighters are.
        MoveDirection += DirectionToOpponent * SidewalkInwardStrength * ApproachFactor;
    }

    AddMovementInput(MoveDirection.GetSafeNormal(), 1.0f);
}

// Stop existing movement when on the ground
void AFighter::StopMovement()
{
	CancelSidestep();

	// Cancel an unfinished tap or hold input.
	if (CurrentMovementState == EFighterMovementState::PendingTapOrHold)
	{
		CurrentMovementState = EFighterMovementState::Idle;
		bSidestepAllowedForPress = false;
	}
	
	// ============================================================================
	// TODO: REMOVE THIS WHEN CROUCHING ATTACKS ARE IMPLEMENTED
	// ============================================================================
	if (CurrentMovementState == EFighterMovementState::Crouching)
	{
		UnCrouch();
		CurrentMovementState = EFighterMovementState::Idle;
	}

	// Stop grounded movement only
	if (GetCharacterMovement()->IsMovingOnGround())
	{
		GetCharacterMovement()->StopMovementImmediately();
	}
}

// Horizontal movement
void AFighter::Move(const FInputActionValue& Value)
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking)
	{
		return;
	}
    const FVector2D InputDirection = Value.Get<FVector2D>();

    if (FMath::IsNearlyZero(InputDirection.X))
    {
        return;
    }

    APlayerController* PlayerController =
		Cast<APlayerController>(GetController());

    if (!PlayerController)
    {
        return;
    }

    FVector CameraLocation;
    FRotator CameraRotation;

    PlayerController->GetPlayerViewPoint(
        CameraLocation,
        CameraRotation
    );

    // Movement needs to be based on the camera's direction.
    const FVector CameraRight =
        FRotator(0.0f, CameraRotation.Yaw, 0.0f)
        .RotateVector(FVector::RightVector);

    AddMovementInput(CameraRight, InputDirection.X);
}

void AFighter::OnHorizontalPressed()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

    bHorizontalInputHeld = true;

    if (CurrentMovementState == EFighterMovementState::PendingTapOrHold)
    {
        bSidestepAllowedForPress = false;
    }

    if (CurrentMovementState == EFighterMovementState::Sidestepping ||
        CurrentMovementState == EFighterMovementState::Sidewalking)
    {
        CancelSidestep();

        // Stop sidestep momentum before normal movement.
        if (GetCharacterMovement()->IsMovingOnGround())
        {
            GetCharacterMovement()->StopMovementImmediately();
        }
    }
}

void AFighter::OnMoveReleased()
{
    bHorizontalInputHeld = false;
}

// Jump input
void AFighter::StartJump()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking)
	{
		return;
	}

    if (CurrentMovementState == EFighterMovementState::Sidestepping ||
        CurrentMovementState == EFighterMovementState::Sidewalking)
    {
        return;
    }

    Jump();
}

void AFighter::EndJump()
{
    StopJumping();
}

// Vertical input
void AFighter::OnUpPressed()
{
    HandleVerticalPressed(EVerticalDirection::Up);
}

void AFighter::OnUpReleased()
{
    HandleVerticalReleased(EVerticalDirection::Up);
}

void AFighter::OnDownPressed()
{
    HandleVerticalPressed(EVerticalDirection::Down);
}

void AFighter::OnDownReleased()
{
    HandleVerticalReleased(EVerticalDirection::Down);
}

void AFighter::HandleVerticalPressed(EVerticalDirection InputDirection)
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking)
	{
		return;
	}

    if (!GetCharacterMovement()->IsMovingOnGround())
    {
        return;
    }

    if (CurrentMovementState != EFighterMovementState::Idle &&
        CurrentMovementState != EFighterMovementState::Sidestepping)
    {
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    const bool bCanSidestep =
        IsFacingOpponent() && !bHorizontalInputHeld;

    // A second tap in the same direction starts sidewalking.
    const bool bSecondTap =
        InputDirection == LastSidestepDirection &&
        CurrentTime - LastSidestepTime <= DoubleTapWindow;

    if (CurrentMovementState == EFighterMovementState::Sidestepping)
    {
        if (!bSecondTap || !bCanSidestep)
        {
            return;
        }

        GetWorldTimerManager().ClearTimer(SidestepTimerHandle);

        ActiveVerticalDirection = InputDirection;
        CurrentMovementState = EFighterMovementState::Sidewalking;

        LastSidestepTime = -1000.0f;
        return;
    }

    ActiveVerticalDirection = InputDirection;
    VerticalPressTime = CurrentTime;
    bSidestepAllowedForPress = bCanSidestep;

    if (bSecondTap && bCanSidestep)
    {
        CurrentMovementState = EFighterMovementState::Sidewalking;
        LastSidestepTime = -1000.0f;
    }
    else
    {
        CurrentMovementState = EFighterMovementState::PendingTapOrHold;
        LastSidestepTime = -1000.0f;
    }
}

void AFighter::HandleVerticalReleased(EVerticalDirection InputDirection)
{
    if (InputDirection != ActiveVerticalDirection)
    {
        return;
    }

    const float CurrentTime = GetWorld()->GetTimeSeconds();

    switch (CurrentMovementState)
    {
    case EFighterMovementState::PendingTapOrHold:
    {
        const float HeldTime = CurrentTime - VerticalPressTime;
		AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

        if (HeldTime < HoldThreshold &&
            bSidestepAllowedForPress &&
            !bHorizontalInputHeld &&
            IsFacingOpponent() &&
            GetCharacterMovement()->IsMovingOnGround() &&
			(!GameMode || GameMode->IsRoundActive()))
        {
            StartSidestep(CurrentTime);
        }
        else
        {
            CurrentMovementState = EFighterMovementState::Idle;
        }

        break;
    }

    case EFighterMovementState::Jumping:
        StopJumping();
        CurrentMovementState = EFighterMovementState::Idle;
        break;

    case EFighterMovementState::Crouching:
        UnCrouch();
        CurrentMovementState = EFighterMovementState::Idle;
        break;

    case EFighterMovementState::Sidewalking:
        CurrentMovementState = EFighterMovementState::Idle;
        break;

    default:
        break;
    }

    bSidestepAllowedForPress = false;
}

// Sidestep timing
void AFighter::StartSidestep(float CurrentTime)
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

    CurrentMovementState = EFighterMovementState::Sidestepping;

    LastSidestepTime = CurrentTime;
    LastSidestepDirection = ActiveVerticalDirection;

    GetWorldTimerManager().SetTimer(
        SidestepTimerHandle,
        this,
        &AFighter::FinishSidestep,
        SidestepDuration,
        false
    );
}

void AFighter::FinishSidestep()
{
    if (CurrentMovementState == EFighterMovementState::Sidestepping)
    {
        CurrentMovementState = EFighterMovementState::Idle;
    }
}

void AFighter::CancelSidestep()
{
    if (CurrentMovementState != EFighterMovementState::Sidestepping &&
        CurrentMovementState != EFighterMovementState::Sidewalking)
    {
        return;
    }

    GetWorldTimerManager().ClearTimer(SidestepTimerHandle);

    CurrentMovementState = EFighterMovementState::Idle;
    LastSidestepTime = -1000.0f;
    bSidestepAllowedForPress = false;
}
