#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "TimerManager.h"
#include "Fighter.generated.h"

class UInputAction;
class UInputMappingContext;
class UBoxComponent;
struct FInputActionValue;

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
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fighter|Combat")
	TObjectPtr<UBoxComponent> AttackHitbox;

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
    TObjectPtr<UInputAction> LeftPunchAction;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
    TObjectPtr<UInputAction> RightPunchAction;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
    TObjectPtr<UInputAction> LeftKickAction;

    UPROPERTY(EditDefaultsOnly, Category = "Fighter|Input")
    TObjectPtr<UInputAction> RightKickAction;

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
	FTimerHandle AttackHitboxTimerHandle;

    bool bHorizontalInputHeld = false;
    bool bSidestepAllowedForPress = false;

	bool bHasHitOpponent = false;
	bool bIsAttacking = false;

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
    void LeftPunch();
    void RightPunch();
    void LeftKick();
    void RightKick();

    // Combat collision
	void EnableAttackHitbox();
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
