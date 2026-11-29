#include "Fighter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

#include "InputActionValue.h"

#include "FightGameMode.h"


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
    const FVector DirectionToOpponent = GetHorizontalOpponentOffset().GetSafeNormal();

    if (DirectionToOpponent.IsNearlyZero())
    {
        return false;
    }

    const FVector ForwardDirection = GetActorForwardVector().GetSafeNormal2D();

    // Check whether the opponent is in front.
    return FVector::DotProduct(ForwardDirection, DirectionToOpponent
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

void AFighter::SetBlockedByOpponent(bool bBlocked)
{
	if (bBlockedByOpponent == bBlocked || !IsValid(Opponent.Get()))
	{
		return;
	}

	GetCapsuleComponent()->IgnoreActorWhenMoving(Opponent.Get(), !bBlocked);
	bBlockedByOpponent = bBlocked;
}

// Helper that returns the proper time for down and up presses.
// Down: Returns CrouchTapWindow, the longest Down can be held and still count as a sidestep tap.
// Up: Returns HoldThreshold, which is the amount of time Up must be held to start a jump.
float AFighter::GetTapWindow(EVerticalDirection Direction) const
{
	return Direction == EVerticalDirection::Down ? CrouchTapWindow : HoldThreshold;
}

void AFighter::SlideOffOpponentHead()
{
	if (!IsValid(Opponent.Get()))
	{
		return;
	}

	const UCapsuleComponent* PlayerCapsule = GetCapsuleComponent();
	const UCapsuleComponent* OpponentCapsule = Opponent->GetCapsuleComponent();

	if (!PlayerCapsule || !OpponentCapsule)
	{
		return;
	}

	// How far above the top of the head still counts as touching it.
	constexpr float HeadContactTolerance = 10.0f;

	// How many frames ahead we predict our position, so we react before contact.
	constexpr float LookAheadFrames = 1.5f;

	const float PlayerFeetZ = GetActorLocation().Z - PlayerCapsule->GetScaledCapsuleHalfHeight();

	const float OpponentHeadZ =
		Opponent->GetActorLocation().Z + OpponentCapsule->GetScaledCapsuleHalfHeight();

	const float OpponentRadius = OpponentCapsule->GetScaledCapsuleRadius();

	const FVector OpponentOffset = GetHorizontalOpponentOffset();

	const float CombinedRadius =
		PlayerCapsule->GetScaledCapsuleRadius() + OpponentRadius;

	// Once we've cleared their capsule sideways, they block us again.
	if (OpponentOffset.Size() >= CombinedRadius)
	{
		SetBlockedByOpponent(true);
	}

	// Where we will be LookAheadFrames frames from now, if we are moving toward them.
	const float Distance = OpponentOffset.Size();
	const bool bApproaching = FVector::DotProduct(LockedAirVelocity, OpponentOffset) > 0.0f;
	const float StepDistance = LockedAirVelocity.Size() * GetWorld()->GetDeltaSeconds();
	const float NextDistance =
		FMath::Max(Distance - (bApproaching ? StepDistance * LookAheadFrames : 0.0f), 0.0f);

	// Our feet LookAheadFrames frames from now, so we judge where the contact will happen.
	const float PredictedFeetZ =
		PlayerFeetZ + GetCharacterMovement()->Velocity.Z * GetWorld()->GetDeltaSeconds() * LookAheadFrames;

	// Vertical gap between the centers of the two rounded ends when they just touch
	// at this horizontal distance.
	const float DomeGap = FMath::Sqrt(
		FMath::Max(0.0f, FMath::Square(CombinedRadius) - FMath::Square(NextDistance)));

	// Both capsules have rounded ends, so resting on the head's dome puts our feet
	// up to two radii below its top.
	const bool bFeetAtHeadHeight =
		PlayerFeetZ >= OpponentHeadZ - 2.0f * OpponentRadius &&
		PlayerFeetZ <= OpponentHeadZ + HeadContactTolerance;

	// Slide over the head before touching it, so there is no bounce. The top half
	// of the dome is within about 0.87 of the combined radius horizontally.
	// We start a frame or two early, so we don't step onto the dome and slide down it.
	// A real top hit also counts, as a fallback.
	const bool bAlreadyOver = Distance < CombinedRadius * 0.85f;
	const bool bAboutToReachTop =
		NextDistance < CombinedRadius * 0.85f &&
		PredictedFeetZ >= OpponentHeadZ - CombinedRadius + DomeGap;
	const bool bMidSlide = !bBlockedByOpponent && Distance < CombinedRadius;

	const bool bOverHead =
		(bFeetAtHeadHeight && (bAlreadyOver || bAboutToReachTop || bMidSlide)) ||
		bHitOpponentTop;
	bHitOpponentTop = false;

	// Stop the forward momentum when we're about to make contact landing from a jump.
	// This mitigates a stall from waiting for actual contact.
	if (!bOverHead &&
		bAirVelocityLocked &&
		GetCharacterMovement()->IsFalling() &&
		bApproaching &&
		Distance >= CombinedRadius * 0.85f &&
		NextDistance < CombinedRadius &&
		PredictedFeetZ <= OpponentHeadZ - CombinedRadius + DomeGap)
	{
		bHitOpponentSide = true;
	}

	bPushingAgainstOpponent = false;

	if (bHitOpponentSide)
	{
		bHitOpponentSide = false;

		// If we also hit the head this tick, skip this. Clearing the jump momentum
		// would make the head slide pick the wrong direction.
		if (!bOverHead)
		{
			FVector& Velocity = GetCharacterMovement()->Velocity;
			Velocity.X = 0.0f;
			Velocity.Y = 0.0f;

			if (Velocity.Z > 0.0f)
			{
				// Still rising: keep the momentum and go over once the feet clear the head.
				bPushingAgainstOpponent = true;
			}
			else
			{
				// Falling and blocked: we can't get over any more, so drop.
				LockedAirVelocity = FVector::ZeroVector;
				bAirVelocityLocked = false;
			}
		}
	}

	if (!bOverHead)
	{
		return;
	}

	const FVector CameraRight = GetCameraRight();
	const float JumpSide = FVector::DotProduct(LockedAirVelocity, CameraRight);

	// Pick the side to slide off to once per fall, so it can't flip mid-slide.
	if (HeadSlideSign == 0.0f)
	{
		const float SideOffset = FVector::DotProduct(-OpponentOffset, CameraRight);

		if (!FMath::IsNearlyZero(JumpSide, 1.0f))
		{
			// Carry on the way the jump was going.
			HeadSlideSign = FMath::Sign(JumpSide);
		}
		else if (FMath::Abs(SideOffset) > 1.0f)
		{
			// Neutral jump: slide off the side we're on.
			HeadSlideSign = FMath::Sign(SideOffset);
		}
		else
		{
			// Dead center with no momentum: go past them.
			HeadSlideSign = FMath::Sign(
				FVector::DotProduct(GetActorForwardVector(), CameraRight));
		}

		if (HeadSlideSign == 0.0f)
		{
			HeadSlideSign = 1.0f;
		}
	}

	// Never slower than the jump already was.
	const float SlideSpeed =
		FMath::Max(HeadSlideOffSpeed, JumpSide * HeadSlideSign);

	LockedAirVelocity = CameraRight * HeadSlideSign * SlideSpeed;
	bAirVelocityLocked = true;

	SetBlockedByOpponent(false);
}

void AFighter::KeepWithinMaxDistance()
{
	if (!IsValid(Opponent.Get()))
	{
		return;
	}

	const FVector OpponentOffset = GetHorizontalOpponentOffset();
	const float Distance = OpponentOffset.Size();

	if (Distance <= MaxOpponentDistance)
	{
		return;
	}

	const FVector ToOpponent = OpponentOffset / Distance;

	// Step back toward the opponent, onto the limit.
	AddActorWorldOffset(ToOpponent * (Distance - MaxOpponentDistance), true);

	// Stop pushing outward, so we don't fight the limit every frame.
	FVector& Velocity = GetCharacterMovement()->Velocity;
	const float AwaySpeed = -FVector::DotProduct(Velocity, ToOpponent);

	if (AwaySpeed > 0.0f)
	{
		Velocity += ToOpponent * AwaySpeed;
	}
}

// Called by the character movement while moving, so only record what we hit.
// SlideOffOpponentHead acts on it on the next Tick.
void AFighter::MoveBlockedBy(const FHitResult& Impact)
{
	Super::MoveBlockedBy(Impact);

	if (!GetCharacterMovement()->IsFalling() ||
		!IsValid(Opponent.Get()) ||
		Impact.GetActor() != Opponent.Get())
	{
		return;
	}

	// A surface normal Z of 0.5 or more is the top half of the head dome.
	if (Impact.ImpactNormal.Z >= 0.5f)
	{
		bHitOpponentTop = true;
	}
	else
	{
		bHitOpponentSide = true;
	}
}

FVector AFighter::GetCameraRight() const
{
	const APlayerController* PlayerController =
		Cast<APlayerController>(GetController());

	if (!PlayerController)
	{
		PlayerController = GetWorld()->GetFirstPlayerController();
	}

	if (!PlayerController)
	{
		return FVector::RightVector;
	}

	FVector CameraLocation;
	FRotator CameraRotation;
	PlayerController->GetPlayerViewPoint(CameraLocation, CameraRotation);

	return FRotator(0.0f, CameraRotation.Yaw, 0.0f)
		.RotateVector(FVector::RightVector);
}

// Lock the jump's horizontal direction at takeoff.
void AFighter::CommitJump()
{
	if (!GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	const FVector CameraRight = GetCameraRight();

	// Only left/right input counts, so the jump stays on one axis.
	const float HeldInput = FVector::DotProduct(
		GetLastMovementInputVector() + GetPendingMovementInputVector(),
		CameraRight);

	const float Direction =
		FMath::Abs(HeldInput) > 0.1f ? FMath::Sign(HeldInput) : 0.0f;

	LockedAirVelocity = CameraRight * Direction * JumpHorizontalSpeed;
	bAirVelocityLocked = true;
}

// Keep the committed velocity every tick, even when the opponent blocks it,
// so a forward jump hugs them until it clears.
void AFighter::LockJumpMomentum()
{
	if (!bAirVelocityLocked || !GetCharacterMovement()->IsFalling())
	{
		return;
	}

	FVector& Velocity = GetCharacterMovement()->Velocity;

	// Held against the opponent: stand still sideways, but keep the momentum.
	if (bPushingAgainstOpponent)
	{
		Velocity.X = 0.0f;
		Velocity.Y = 0.0f;
		return;
	}

	Velocity.X = LockedAirVelocity.X;
	Velocity.Y = LockedAirVelocity.Y;
}

void AFighter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	bHitOpponentTop = false;
	bHitOpponentSide = false;
	bPushingAgainstOpponent = false;

	bAirVelocityLocked = false;
	HeadSlideSign = 0.0f;
	LockedAirVelocity = FVector::ZeroVector;
	SetBlockedByOpponent(true);
}

void AFighter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    FaceOpponent();
	SlideOffOpponentHead();
	LockJumpMomentum();
	KeepWithinMaxDistance();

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
	const float TapWindow = GetTapWindow(ActiveVerticalDirection);
   
	// Down crouches instantly, but will cancel out with a sidestep if tapped. 
	// Up must be held for HoldThreshold seconds to jump.
	if (CurrentMovementState == EFighterMovementState::PendingTapOrHold &&
		CurrentTime - VerticalPressTime >= TapWindow)
    {
        LastSidestepTime = -1000.0f;


        if (ActiveVerticalDirection == EVerticalDirection::Up)
        {
            CurrentMovementState = EFighterMovementState::Jumping;
			CommitJump();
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

    // A held sidestep (sidewalking) is slower than a tap.
    GetCharacterMovement()->MaxWalkSpeed =
        CurrentMovementState == EFighterMovementState::Sidewalking ? SidewalkSpeed : SidestepSpeed;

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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit)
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

    // Walking toward the opponent is faster than walking away.
    const FVector InputWorldDirection = CameraRight * InputDirection.X;

    const bool bWalkingToward =
        FVector::DotProduct(InputWorldDirection, GetHorizontalOpponentOffset()) >= 0.0f;

    GetCharacterMovement()->MaxWalkSpeed =
        bWalkingToward ? ForwardWalkSpeed : BackwardWalkSpeed;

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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit)
	{
		return;
	}

    if (CurrentMovementState == EFighterMovementState::Sidestepping ||
        CurrentMovementState == EFighterMovementState::Sidewalking)
    {
        return;
    }

	CommitJump();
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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit)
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
		const float TapWindow = GetTapWindow(InputDirection);
		AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

		if (InputDirection == EVerticalDirection::Down)
		{
			UnCrouch();
		}

        if (HeldTime < TapWindow &&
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
