#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "Fighter.generated.h"

class UInputAction;
class UInputMappingContext;
class UBoxComponent;
class UAnimMontage;
struct FInputActionValue;

// Struct to handle assigning controls to individual players
USTRUCT(BlueprintType);
struct FFighterInputActions
{
	GENERATED_BODY();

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

protected:
    virtual void BeginPlay() override;

    // Combat collision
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

    // Input settings
    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
    TObjectPtr<UInputMappingContext> MappingContext;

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

    // Movement settings
    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement",
        meta = (ClampMin = "0.0"))
    float HoldThreshold = 0.15f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement",
        meta = (ClampMin = "0.0"))
    float DoubleTapWindow = 0.25f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement",
        meta = (ClampMin = "0.0"))
    float SidestepDuration = 0.18f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement",
        meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float SidewalkInwardStrength = 0.2f;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Movement",
        meta = (ClampMin = "0.0"))
    float MinSidewalkDistance = 125.0f;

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

	bool bHasHitOpponent = false;
	bool bIsAttacking = false;

	float AttackElapsedTime = 0.0f;
	float AttackDuration = 0.0f;

    // Movement helpers
    FVector GetHorizontalOpponentOffset() const;
    bool IsFacingOpponent() const;

    // Input handlers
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
