#include "Fighter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Components/BoxComponent.h"
#include "Animation/AnimMontage.h"

#include "FightGameMode.h"
#include "StreetBrawlSettings.h"

AFighter::AFighter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Keep facing separate from movement.
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;
    GetCharacterMovement()->MaxWalkSpeed = 450.0f;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 0.0f;
    GetCharacterMovement()->JumpZVelocity = 750.0f;
    GetCharacterMovement()->GravityScale = 1.5f;
    GetCharacterMovement()->AirControl = 0.5f;

    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

    // Allow movement into and out of the background.
    GetCharacterMovement()->SetPlaneConstraintEnabled(false);

    // Helper for creating attack hitboxes attached to skeletal bones
	auto CreateHitbox = [this](const FName ComponentName, const FName BoneName, const FVector& BoxExtent)
	{
		UBoxComponent* Hitbox =
			CreateDefaultSubobject<UBoxComponent>(ComponentName);

		Hitbox->SetupAttachment(GetMesh(), BoneName);
		Hitbox->SetBoxExtent(BoxExtent);
		Hitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Hitbox->SetCollisionObjectType(ECC_WorldDynamic);
		Hitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
		Hitbox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
		Hitbox->SetGenerateOverlapEvents(true);

		return Hitbox;
	};

	// Hands
	LeftHandHitbox = CreateHitbox(TEXT("LeftHandHitbox"), TEXT("hand_l"), FVector(7.0f, 6.0f, 8.0f));
	RightHandHitbox = CreateHitbox(TEXT("RightHandHitbox"), TEXT("hand_r"), FVector(7.0f, 6.0f, 8.0f));

	// Feet
	LeftFootHitbox = CreateHitbox(TEXT("LeftFootHitbox"), TEXT("foot_l"), FVector(6.0f, 12.0f, 6.0f));
	RightFootHitbox = CreateHitbox(TEXT("RightFootHitbox"), TEXT("foot_r"), FVector(6.0f, 12.0f, 6.0f));

    // Helper for creating hurtboxes attached to skeletal bones
	auto CreateHurtbox = [this](const FName ComponentName, const FName BoneName, const FVector& BoxExtent)
	{
		UBoxComponent* Hurtbox = CreateDefaultSubobject<UBoxComponent>(ComponentName);

		Hurtbox->SetupAttachment(GetMesh(), BoneName);
		Hurtbox->SetBoxExtent(BoxExtent);
		Hurtbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Hurtbox->SetCollisionObjectType(ECC_WorldDynamic);
		Hurtbox->SetCollisionResponseToAllChannels(ECR_Ignore);
		Hurtbox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
		Hurtbox->SetGenerateOverlapEvents(true);

		return Hurtbox;
	};

	// Head
	HeadHurtbox = CreateHurtbox(TEXT("HeadHurtbox"), TEXT("head"), FVector(12.0f, 12.0f, 12.0f));

	// Chest
	ChestHurtbox = CreateHurtbox(TEXT("ChestHurtbox"), TEXT("spine_03"), FVector(20.0f, 15.0f, 20.0f));

	// Abdomen
	AbdomenHurtbox = CreateHurtbox(TEXT("AbdomenHurtbox"), TEXT("spine_01"), FVector(18.0f, 15.0f, 15.0f));

	// Upper arms
	LeftUpperArmHurtbox = CreateHurtbox(TEXT("LeftUpperArmHurtbox"), TEXT("upperarm_l"), FVector(16.0f, 8.0f, 8.0f));
	RightUpperArmHurtbox = CreateHurtbox(TEXT("RightUpperArmHurtbox"), TEXT("upperarm_r"), FVector(16.0f, 8.0f, 8.0f));

	// Forearms
	LeftForearmHurtbox = CreateHurtbox(TEXT("LeftForearmHurtbox"), TEXT("lowerarm_l"), FVector(14.0f, 7.0f, 7.0f));
	RightForearmHurtbox = CreateHurtbox(TEXT("RightForearmHurtbox"), TEXT("lowerarm_r"), FVector(14.0f, 7.0f, 7.0f));

	// Hands
	LeftHandHurtbox = CreateHurtbox(TEXT("LeftHandHurtbox"), TEXT("hand_l"), FVector(7.0f, 6.0f, 8.0f));
	RightHandHurtbox = CreateHurtbox(TEXT("RightHandHurtbox"), TEXT("hand_r"), FVector(7.0f, 6.0f, 8.0f));

	// Thighs
	LeftThighHurtbox = CreateHurtbox(TEXT("LeftThighHurtbox"), TEXT("thigh_l"), FVector(20.0f, 11.0f, 11.0f));
	RightThighHurtbox = CreateHurtbox(TEXT("RightThighHurtbox"), TEXT("thigh_r"), FVector(20.0f, 11.0f, 11.0f));

	// Lower legs
	LeftCalfHurtbox = CreateHurtbox(TEXT("LeftCalfHurtbox"), TEXT("calf_l"), FVector(18.0f, 8.0f, 8.0f));
	RightCalfHurtbox = CreateHurtbox(TEXT("RightCalfHurtbox"), TEXT("calf_r"), FVector(18.0f, 8.0f, 8.0f));

	// Feet
	LeftFootHurtbox = CreateHurtbox(TEXT("LeftFootHurtbox"), TEXT("foot_l"), FVector(6.0f, 12.0f, 6.0f));
	RightFootHurtbox = CreateHurtbox(TEXT("RightFootHurtbox"), TEXT("foot_r"), FVector(6.0f, 12.0f, 6.0f));
}

void AFighter::BeginPlay()
{
    Super::BeginPlay();

    // Initialize attack hitboxes.
	Hitboxes = {
		LeftHandHitbox,
		RightHandHitbox,
		LeftFootHitbox,
		RightFootHitbox
    };

    // Initialize hurtboxes
	Hurtboxes = {
		HeadHurtbox,
		ChestHurtbox,
		AbdomenHurtbox,
		LeftUpperArmHurtbox,
		RightUpperArmHurtbox,
		LeftForearmHurtbox,
		RightForearmHurtbox,
		LeftHandHurtbox,
		RightHandHurtbox,
		LeftThighHurtbox,
		RightThighHurtbox,
		LeftCalfHurtbox,
		RightCalfHurtbox,
		LeftFootHurtbox,
		RightFootHurtbox
    };

    // Bind overlap events for all attack hitboxes
	for (UBoxComponent* Hitbox : Hitboxes)
	{
		if (Hitbox)
		{
			Hitbox->OnComponentBeginOverlap.AddDynamic(this, &AFighter::OnAttackHitboxOverlap);
		}
	}

    FaceOpponent();

}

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

// Input setup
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

	if (GamepadMappingContext)
	{
		InputSubsystem->AddMappingContext(Settings ? Settings->GetRemappedContext(GamepadMappingContext) : GamepadMappingContext.Get(), 0);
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

// Attacks
void AFighter::LightPunch()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || !LightPunchAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;
	StopMovement();

	CurrentAttack = EAttackType::LightPunch;

	AttackElapsedTime = 0.0f;
	AttackDuration = LightPunchAnimation->GetPlayLength();

	// Play the light punch animation.
	PlayAnimMontage(LightPunchAnimation);

	EnableAttackHitbox(LeftHandHitbox);
	EnableAttackHitbox(RightHandHitbox);

    UE_LOG(LogTemp, Log, TEXT("Light Punch"));
}

void AFighter::HeavyPunch()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || !HeavyPunchAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;
	StopMovement();

	CurrentAttack = EAttackType::HeavyPunch;

	AttackElapsedTime = 0.0f;
	AttackDuration = HeavyPunchAnimation->GetPlayLength();

	// Play the heavy punch animation.
	PlayAnimMontage(HeavyPunchAnimation);

	EnableAttackHitbox(LeftHandHitbox);
	EnableAttackHitbox(RightHandHitbox);

    UE_LOG(LogTemp, Log, TEXT("Heavy Punch"));
}

void AFighter::LightKick()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || !LightKickAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;
	StopMovement();

	CurrentAttack = EAttackType::LightKick;

	AttackElapsedTime = 0.0f;
	AttackDuration = LightKickAnimation->GetPlayLength();

	// Play the light kick animation.
	PlayAnimMontage(LightKickAnimation);

	EnableAttackHitbox(LeftFootHitbox);
	EnableAttackHitbox(RightFootHitbox);

    UE_LOG(LogTemp, Log, TEXT("Light Kick"));
}

void AFighter::HeavyKick()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || !HeavyKickAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;
	StopMovement();

	CurrentAttack = EAttackType::HeavyKick;

	AttackElapsedTime = 0.0f;
	AttackDuration = HeavyKickAnimation->GetPlayLength();

	// Play the heavy kick animation.
	PlayAnimMontage(HeavyKickAnimation);

	EnableAttackHitbox(LeftFootHitbox);
	EnableAttackHitbox(RightFootHitbox);

    UE_LOG(LogTemp, Log, TEXT("Heavy Kick"));
}

void AFighter::EnableAttackHitbox(UBoxComponent* Hitbox)
{
	if (!Hitbox)
	{
		return;
	}

	Hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AFighter::DisableAttackHitbox()
{
	for (UBoxComponent* Hitbox : Hitboxes)
	{
		if (Hitbox)
		{
			Hitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void AFighter::OnAttackHitboxOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!IsValid(OtherActor) || OtherActor == this || bHasHitOpponent)
	{
		return;
	}

	AFighter* HitFighter = Cast<AFighter>(OtherActor);

	if (!HitFighter)
	{
		return;
	}

    // Only register hits against the opponent's hurtboxes.
	if (!OtherComp)
	{
		return;
	}

	bool bHitHurtbox = false;

	for (UBoxComponent* Hurtbox : HitFighter->Hurtboxes)
	{
		if (Hurtbox == OtherComp)
		{
			bHitHurtbox = true;
			break;
		}
	}

	if (!bHitHurtbox)
	{
		return;
	}

	float DamageAmount = 0.0f;

	switch (CurrentAttack)
	{
	case EAttackType::LightPunch:
		DamageAmount = LightPunchDamage;
		break;
	case EAttackType::HeavyPunch:
		DamageAmount = HeavyPunchDamage;
		break;
	case EAttackType::LightKick:
		DamageAmount = LightKickDamage;
		break;
	case EAttackType::HeavyKick:
		DamageAmount = HeavyKickDamage;
		break;
	default:
		return;
	}
	
	bHasHitOpponent = true;

	HitFighter->ReceiveDamage(DamageAmount);

	UE_LOG(LogTemp, Log, TEXT("Attack hit another fighter!"));
}

void AFighter::ResetMovementState()
{
	// Clear held horizontal input
	bHorizontalInputHeld = false;

	// Cancel any active sidestep or sidewalk
	CancelSidestep();

	// Clear sidestep timing and input state
	GetWorldTimerManager().ClearTimer(SidestepTimerHandle);

	LastSidestepTime = -1000.0f;
	bSidestepAllowedForPress = false;

	// Return to the idle movement state
	CurrentMovementState = EFighterMovementState::Idle;

	// Clear any remaining jump input
	StopJumping();

	// Return the fighter to a standing position
	UnCrouch();

	// Stop any remaining movement
	GetCharacterMovement()->StopMovementImmediately();

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Stop(0.2f);
	}

	// Reset attack state
	bIsAttacking = false;
	bHasHitOpponent = false;
	CurrentAttack = EAttackType::None;

	AttackElapsedTime = 0.0f;
	AttackDuration = 0.0f;

	// Disable any active attack hitboxes
	DisableAttackHitbox();
}

void AFighter::ReceiveDamage(float DamageAmount)
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (DamageAmount <= 0.0f || CurrentHealth <= 0.0f)
	{
		return;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

	UE_LOG(LogTemp, Log, TEXT("%s took %.1f damage. Health: %.1f / %.1f"), *GetName(), DamageAmount, CurrentHealth, MaxHealth);

	if (CurrentHealth <= 0.0f)
	{
		if (GameMode)
		{
			GameMode->OnFighterKnockedOut();
		}
	}
}

void AFighter::ResetHealth()
{
	CurrentHealth = MaxHealth;

	UE_LOG(LogTemp, Log, TEXT("%s health reset to %.1f / %.1f"), *GetName(), CurrentHealth, MaxHealth);
}
