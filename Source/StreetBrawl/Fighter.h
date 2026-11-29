#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "Fighter.generated.h"

class UInputAction;
class UInputMappingContext;
class UBoxComponent;
class UAnimMontage;
class UEnhancedInputComponent;
struct FInputActionValue;

// Struct to handle assigning controls to individual players
USTRUCT(BlueprintType)
struct FFighterInputActions
{
	GENERATED_BODY()

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> UpPressAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> DownPressAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> LightPunchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> HeavyPunchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> LightKickAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> HeavyKickAction;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputAction> BlockAction;
};


UCLASS()
class STREETBRAWL_API AFighter : public ACharacter
{
    GENERATED_BODY()

public:
    AFighter();

    virtual void Tick(float DeltaTime) override;

    virtual void SetupPlayerInputComponent(
        UInputComponent* PlayerInputComponent) override;

    // Stats
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Fighter|Stats")
    float MaxHealth = 100.0f;

    UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly,
        Category = "Fighter|Stats")
    float CurrentHealth = 100.0f;

    UPROPERTY(EditInstanceOnly, BlueprintReadWrite, 
        Category = "Fighter|Combat", meta = (ExposeOnSpawn = "true"))
	TObjectPtr<AFighter> Opponent = nullptr;

    void FaceOpponent();
    void CancelSidestep();

	void ResetMovementState();

	// Game Logic: Damage
	void ReceiveDamage(float DamageAmount);
	void ResetHealth();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Combat|Damage")
	float LightPunchDamage = 5.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Combat|Damage")
	float HeavyPunchDamage = 10.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Combat|Damage")
	float LightKickDamage = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Combat|Damage")
	float HeavyKickDamage = 15.0f;

protected:
    virtual void BeginPlay() override;
	virtual void Landed(const FHitResult& Hit) override;

	// Attack hitboxes
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hitboxes")
	TArray<TObjectPtr<UBoxComponent>> Hitboxes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hitboxes")
	TObjectPtr<UBoxComponent> LeftHandHitbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hitboxes")
	TObjectPtr<UBoxComponent> RightHandHitbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hitboxes")
	TObjectPtr<UBoxComponent> LeftFootHitbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hitboxes")
	TObjectPtr<UBoxComponent> RightFootHitbox;

    // Body hurtboxes
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TArray<TObjectPtr<UBoxComponent>> Hurtboxes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> HeadHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> ChestHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> AbdomenHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftUpperArmHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightUpperArmHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftForearmHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightForearmHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftHandHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightHandHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftThighHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightThighHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftCalfHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightCalfHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> LeftFootHurtbox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat|Hurtboxes")
	TObjectPtr<UBoxComponent> RightFootHurtbox;

	// Combat animations
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> LightPunchAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> HeavyPunchAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> LightKickAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> HeavyKickAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> BlockAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> HitReactBodyAnimation;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fighter|Animations")
	TObjectPtr<UAnimMontage> HitReactFaceAnimation;

    // Input settings - routes actions to struct
    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
    FFighterInputActions InputActions;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	FFighterInputActions Player2KeyboardActions;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputMappingContext> Player1KeyboardMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputMappingContext> Player2KeyboardMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputMappingContext> GamepadMappingContext;

	// Same layout as GamepadMappingContext but using the Player 2 actions (IA_P2_*).
	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
	TObjectPtr<UInputMappingContext> Player2GamepadMappingContext;

    // Movement settings
    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
    float HoldThreshold = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float CrouchTapWindow = 0.125f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
    float DoubleTapWindow = 0.25f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
    float SidestepDuration = 0.18f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SidewalkInwardStrength = 0.2f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
    float MinSidewalkDistance = 125.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float HeadSlideOffSpeed = 400.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float JumpHorizontalSpeed = 450.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float ForwardWalkSpeed = 450.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float BackwardWalkSpeed = 380.0f;

	// A tap sidestep's speed.
	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float SidestepSpeed = 450.0f;

	// The speed while sidewalking (direction held)
	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float SidewalkSpeed = 300.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement", meta = (ClampMin = "0.0"))
	float MaxOpponentDistance = 800.0f;

private:
    // Input and movement state
    enum class EVerticalDirection : uint8
    {
        Up,
        Down
    };

    enum class EFighterMovementState : uint8
    {
        Idle,
        PendingTapOrHold,
        Sidestepping,
        Sidewalking,
        Jumping,
        Crouching
    };

	EFighterMovementState CurrentMovementState = EFighterMovementState::Idle;

	EVerticalDirection ActiveVerticalDirection = EVerticalDirection::Up;
	EVerticalDirection LastSidestepDirection = EVerticalDirection::Up;

	float VerticalPressTime = 0.0f;
	float LastSidestepTime = -1000.0f;

	FTimerHandle SidestepTimerHandle;

	bool bHorizontalInputHeld = false;
	bool bSidestepAllowedForPress = false;

	// Horizontal velocity chosen at takeoff, kept until landing.
	FVector LockedAirVelocity = FVector::ZeroVector;
	bool bAirVelocityLocked = false;
	bool bBlockedByOpponent = true;
	float HeadSlideSign = 0.0f;

	// Damage type
	enum class EAttackType : uint8
	{
		None,
		LightPunch,
		HeavyPunch,
		LightKick,
		HeavyKick
	};

	EAttackType CurrentAttack = EAttackType::None;

	bool bHasHitOpponent = false;
	bool bIsAttacking = false;
	bool bIsBlocking = false;
	bool bIsReactingToHit = false;

	float AttackElapsedTime = 0.0f;
	float AttackDuration = 0.0f;

    // Movement helpers
    FVector GetHorizontalOpponentOffset() const;
    bool IsFacingOpponent() const;
	void SlideOffOpponentHead();
	void KeepWithinMaxDistance();
	void StopMovement();
	float GetTapWindow(EVerticalDirection Direction) const;

	// Called when movement is blocked; records whether we hit the top of the
	// opponent's head or their side. Handled in SlideOffOpponentHead.
	virtual void MoveBlockedBy(const FHitResult& Impact) override;

	bool bHitOpponentTop = false;
	bool bHitOpponentSide = false;

	// Need to track this to know to keep jump momentum for close upward jumps.
	bool bPushingAgainstOpponent = false;

	FVector GetCameraRight() const;
	void CommitJump();
	void LockJumpMomentum();
	void SetBlockedByOpponent(bool bBlocked);

    // Input handlers
	void BindFighterActions(UEnhancedInputComponent* EnhancedInput,
		const FFighterInputActions& Actions, AFighter* TargetFighter);
    void Move(const FInputActionValue& Value);
    void OnHorizontalPressed();
    void OnMoveReleased();
    void StartJump();
    void EndJump();
    void OnUpPressed();
    void OnUpReleased();
    void OnDownPressed();
    void OnDownReleased();

    void HandleVerticalPressed(EVerticalDirection InputDirection);
    void HandleVerticalReleased(EVerticalDirection InputDirection);

    void StartSidestep(float CurrentTime);
    void FinishSidestep();

    // Attacks
    void LightPunch();
    void HeavyPunch();
    void LightKick();
    void HeavyKick();

	// Blocking
	void StartBlock();
	void EndBlock();

	UFUNCTION(BlueprintCallable, Category = "Fighter|Combat")
	void HoldBlock();

	// Hit reactions
	void PlayHitReaction(bool bHitFace);
	void OnHitReactionEnded(UAnimMontage* Montage, bool bInterrupted);

    // Combat collision
	void EnableAttackHitbox(UBoxComponent* Hitbox);
	void DisableAttackHitbox();

	UFUNCTION()
	void OnAttackHitboxOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);
};
