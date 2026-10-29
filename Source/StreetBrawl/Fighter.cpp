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

AFighter::AFighter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Keep facing separate from movement.
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;
    GetCharacterMovement()->MaxWalkSpeed = 450.0f;
    GetCharacterMovement()->JumpZVelocity = 750.0f;
    GetCharacterMovement()->GravityScale = 1.5f;
    GetCharacterMovement()->AirControl = 0.5f;

    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

    // Allow movement into and out of the background.
    GetCharacterMovement()->SetPlaneConstraintEnabled(false);

    // Helper for creating attack hitboxes attached to skeletal bones
	auto CreateHitbox = [this](const FName ComponentName,
							const FName BoneName,
							const FVector& BoxExtent)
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

	// Update the current attack.
	if (bIsAttacking)
	{
		AttackElapsedTime += DeltaTime;

		// End the attack when its duration is reached.
		if (AttackElapsedTime >= AttackDuration)
		{
			AttackElapsedTime = 0.0f;
			bIsAttacking = false;

			DisableAttackHitbox();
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

    const float OrbitDirectionSign =
        ActiveVerticalDirection == EVerticalDirection::Up ? 1.0f : -1.0f;

    // A cross product gives a direction around the opponent.
    const FVector OrbitDirection =
        FVector::CrossProduct(
            DirectionToOpponent,
            FVector::UpVector
        ) * OrbitDirectionSign;

    FVector MoveDirection = OrbitDirection;

    if (CurrentMovementState == EFighterMovementState::Sidewalking)
    {
        const float OpponentDistance = OpponentOffset.Size();

        // Move inward less when close to the opponent.
        const float ApproachFactor = FMath::Clamp(
            (OpponentDistance - MinSidewalkDistance) / 75.0f,
            0.0f,
            1.0f
        );
        MoveDirection +=
            DirectionToOpponent *
            SidewalkInwardStrength *
            ApproachFactor;
    }

    AddMovementInput(MoveDirection.GetSafeNormal(), 1.0f);
}

// Input setup
void AFighter::SetupPlayerInputComponent(
    UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    if (APlayerController* PlayerController =
        Cast<APlayerController>(GetController()))
    {
        if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
        {
            if (auto* InputSubsystem =
                ULocalPlayer::GetSubsystem<
                UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
            {
                if (MappingContext)
                {
                    InputSubsystem->AddMappingContext(MappingContext, 0);
                }
            }
        }
    }

    if (UEnhancedInputComponent* EnhancedInput =
        Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        if (MoveAction)
        {
            EnhancedInput->BindAction(
                MoveAction,
                ETriggerEvent::Started,
                this,
                &AFighter::OnHorizontalPressed
            );

            EnhancedInput->BindAction(
                MoveAction,
                ETriggerEvent::Triggered,
                this,
                &AFighter::Move
            );

            EnhancedInput->BindAction(
                MoveAction,
                ETriggerEvent::Completed,
                this,
                &AFighter::OnMoveReleased
            );

            EnhancedInput->BindAction(
                MoveAction,
                ETriggerEvent::Canceled,
                this,
                &AFighter::OnMoveReleased
            );
        }

        if (JumpAction)
        {
            EnhancedInput->BindAction(
                JumpAction,
                ETriggerEvent::Started,
                this,
                &AFighter::StartJump
            );

            EnhancedInput->BindAction(
                JumpAction,
                ETriggerEvent::Completed,
                this,
                &AFighter::EndJump
            );

            EnhancedInput->BindAction(
                JumpAction,
                ETriggerEvent::Canceled,
                this,
                &AFighter::EndJump
            );
        }

        if (UpPressAction)
        {
            EnhancedInput->BindAction(
                UpPressAction,
                ETriggerEvent::Started,
                this,
                &AFighter::OnUpPressed
            );

            EnhancedInput->BindAction(
                UpPressAction,
                ETriggerEvent::Completed,
                this,
                &AFighter::OnUpReleased
            );

            EnhancedInput->BindAction(
                UpPressAction,
                ETriggerEvent::Canceled,
                this,
                &AFighter::OnUpReleased
            );
        }

        if (DownPressAction)
        {
            EnhancedInput->BindAction(
                DownPressAction,
                ETriggerEvent::Started,
                this,
                &AFighter::OnDownPressed
            );

            EnhancedInput->BindAction(
                DownPressAction,
                ETriggerEvent::Completed,
                this,
                &AFighter::OnDownReleased
            );

            EnhancedInput->BindAction(
                DownPressAction,
                ETriggerEvent::Canceled,
                this,
                &AFighter::OnDownReleased
            );
        }

        if (LightPunchAction)
        {
            EnhancedInput->BindAction(
				LightPunchAction,
                ETriggerEvent::Started,
                this,
                &AFighter::LightPunch
            );
        }

        if (HeavyPunchAction)
        {
            EnhancedInput->BindAction(
				HeavyPunchAction,
                ETriggerEvent::Started,
                this,
                &AFighter::HeavyPunch
            );
        }

        if (LightKickAction)
        {
            EnhancedInput->BindAction(
				LightKickAction,
                ETriggerEvent::Started,
                this,
                &AFighter::LightKick
            );
        }

        if (HeavyKickAction)
        {
            EnhancedInput->BindAction(
				HeavyKickAction,
                ETriggerEvent::Started,
                this,
                &AFighter::HeavyKick
            );
        }
    }
}

// Horizontal movement
void AFighter::Move(const FInputActionValue& Value)
{
    const FVector2D InputDirection = Value.Get<FVector2D>();

    if (FMath::IsNearlyZero(InputDirection.X))
    {
        return;
    }

    APlayerController* PlayerController =
        GetWorld()->GetFirstPlayerController();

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

        if (HeldTime < HoldThreshold &&
            bSidestepAllowedForPress &&
            !bHorizontalInputHeld &&
            IsFacingOpponent() &&
            GetCharacterMovement()->IsMovingOnGround())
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
	if (bIsAttacking || !LightPunchAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;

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
	if (bIsAttacking || !HeavyPunchAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;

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
	if (bIsAttacking || !LightKickAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;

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
	if (bIsAttacking || !HeavyKickAnimation)
	{
		return;
	}

	bIsAttacking = true;
	bHasHitOpponent = false;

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

    bHasHitOpponent = true;

	UE_LOG(LogTemp, Log, TEXT("Attack hit another fighter!"));
}
