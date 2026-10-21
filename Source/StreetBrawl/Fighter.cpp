#include "Fighter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Components/BoxComponent.h"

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

    // Create the attack hitbox
	AttackHitbox = CreateDefaultSubobject<UBoxComponent>(TEXT("AttackHitbox"));
	AttackHitbox->SetupAttachment(GetMesh());
	AttackHitbox->SetBoxExtent(FVector(20.0f, 20.0f, 20.0f));
	AttackHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AttackHitbox->SetCollisionObjectType(ECC_WorldDynamic);
	AttackHitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	AttackHitbox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	AttackHitbox->SetGenerateOverlapEvents(true);
}

void AFighter::BeginPlay()
{
    Super::BeginPlay();

    // Bind attack hitbox overlap event
	AttackHitbox->OnComponentBeginOverlap.AddDynamic(
		this,
		&AFighter::OnAttackHitboxOverlap);

    CurrentHealth = MaxHealth;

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
	if (!IsValid(Opponent.Get()))
	{
		return;
	}

	const float OpponentXOffset =
		Opponent->GetActorLocation().X - GetActorLocation().X;

	if (FMath::Abs(OpponentXOffset) < 10.0f)
	{
		return;
	}

	const float TargetYaw =
		OpponentXOffset > 0.0f ? 0.0f : 180.0f;

	SetActorRotation(FRotator(0.0f, TargetYaw, 0.0f));
}

// Movement
void AFighter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    FaceOpponent();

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

        if (LeftPunchAction)
        {
            EnhancedInput->BindAction(
                LeftPunchAction,
                ETriggerEvent::Started,
                this,
                &AFighter::LeftPunch
            );
        }

        if (RightPunchAction)
        {
            EnhancedInput->BindAction(
                RightPunchAction,
                ETriggerEvent::Started,
                this,
                &AFighter::RightPunch
            );
        }

        if (LeftKickAction)
        {
            EnhancedInput->BindAction(
                LeftKickAction,
                ETriggerEvent::Started,
                this,
                &AFighter::LeftKick
            );
        }

        if (RightKickAction)
        {
            EnhancedInput->BindAction(
                RightKickAction,
                ETriggerEvent::Started,
                this,
                &AFighter::RightKick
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
void AFighter::LeftPunch()
{
	if (bIsAttacking)
	{
		return;
	}

	bIsAttacking = true;

	EnableAttackHitbox();

    GetWorldTimerManager().SetTimer(
		AttackHitboxTimerHandle,
		this,
		&AFighter::DisableAttackHitbox,
		0.2f,
		false);

    UE_LOG(LogTemp, Log, TEXT("Left Punch"));
}

void AFighter::RightPunch()
{
	if (bIsAttacking)
	{
		return;
	}

	bIsAttacking = true;

	EnableAttackHitbox();

	GetWorldTimerManager().SetTimer(
		AttackHitboxTimerHandle,
		this,
		&AFighter::DisableAttackHitbox,
		0.2f,
		false);

    UE_LOG(LogTemp, Log, TEXT("Right Punch"));
}

void AFighter::LeftKick()
{
	if (bIsAttacking)
	{
		return;
	}

	bIsAttacking = true;

	EnableAttackHitbox();

	GetWorldTimerManager().SetTimer(
		AttackHitboxTimerHandle,
		this,
		&AFighter::DisableAttackHitbox,
		0.2f,
		false);

    UE_LOG(LogTemp, Log, TEXT("Left Kick"));
}

void AFighter::RightKick()
{
	if (bIsAttacking)
	{
		return;
	}

	bIsAttacking = true;

	EnableAttackHitbox();

	GetWorldTimerManager().SetTimer(
		AttackHitboxTimerHandle,
		this,
		&AFighter::DisableAttackHitbox,
		0.2f,
		false);

    UE_LOG(LogTemp, Log, TEXT("Right Kick"));
}

void AFighter::EnableAttackHitbox()
{
	bHasHitOpponent = false;

	AttackHitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
}

void AFighter::DisableAttackHitbox()
{
	bIsAttacking = false;

	AttackHitbox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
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

    bHasHitOpponent = true;

	UE_LOG(LogTemp, Log, TEXT("Attack hit another fighter!"));
}
