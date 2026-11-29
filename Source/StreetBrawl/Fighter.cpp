#include "Fighter.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"

// AFighter is declared in Fighter.h, with its implementation split across several files:
//   Fighter.cpp         - Character initialization, hitbox/hurtbox setup, and state resets.
//   FighterInput.cpp    - Player input configuration and action bindings.
//   FighterMovement.cpp - Controls all player movement and facing.
//   FighterCombat.cpp   - Attacks, hitbox management, and hit detection.
//   FighterHealth.cpp   - Damage handling, health management, and knockouts.


AFighter::AFighter()
{
    PrimaryActorTick.bCanEverTick = true;

    // Keep facing separate from movement.
    bUseControllerRotationYaw = false;
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->bUseControllerDesiredRotation = false;
    GetCharacterMovement()->MaxWalkSpeed = ForwardWalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = 0.0f;
    GetCharacterMovement()->JumpZVelocity = 750.0f;
    GetCharacterMovement()->GravityScale = 1.5f;
	GetCharacterMovement()->AirControl = 0.0f;

    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;

    // Allow movement into and out of the background.
    GetCharacterMovement()->SetPlaneConstraintEnabled(false);

	// No standing on people's heads
	GetCapsuleComponent()->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
	GetCapsuleComponent()->CanCharacterStepUpOn = ECB_No;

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

// Round reset
void AFighter::ResetMovementState()
{
	// Clear held horizontal input
	bHorizontalInputHeld = false;

	CancelSidestep();

	// Clear sidestep timing and input state
	GetWorldTimerManager().ClearTimer(SidestepTimerHandle);

	LastSidestepTime = -1000.0f;
	bSidestepAllowedForPress = false;

	// Return to the idle movement state
	CurrentMovementState = EFighterMovementState::Idle;

	StopJumping();
	UnCrouch();
	GetCharacterMovement()->StopMovementImmediately();
	bHitOpponentTop = false;
	bHitOpponentSide = false;
	bPushingAgainstOpponent = false;
	bAirVelocityLocked = false;
	HeadSlideSign = 0.0f;
	LockedAirVelocity = FVector::ZeroVector;
	SetBlockedByOpponent(true);

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Stop(0.2f);
	}

	// Reset attack state
	bIsAttacking = false;
	bHasHitOpponent = false;
	CurrentAttack = EAttackType::None;

	// Reset block state
	bIsBlocking = false;

	// Reset reaction state
	bIsReactingToHit = false;

	AttackElapsedTime = 0.0f;
	AttackDuration = 0.0f;

	// Disable any active attack hitboxes
	DisableAttackHitbox();
}
