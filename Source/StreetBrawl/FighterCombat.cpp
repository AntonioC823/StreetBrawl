#include "Fighter.h"

#include "Components/BoxComponent.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimInstance.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

#include "FightGameMode.h"


// Attacks
void AFighter::LightPunch()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || bIsBlocking || bIsReactingToHit || !LightPunchAnimation)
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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit || !HeavyPunchAnimation)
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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit || !LightKickAnimation)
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

	if (bIsAttacking || bIsBlocking || bIsReactingToHit || !HeavyKickAnimation)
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

// Blocking
void AFighter::StartBlock()
{
	AFightGameMode* GameMode = Cast<AFightGameMode>(GetWorld()->GetAuthGameMode());

	if (GameMode && !GameMode->IsRoundActive())
	{
		return;
	}

	if (bIsAttacking || bIsBlocking || bIsReactingToHit || !BlockAnimation || !GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}

	StopMovement();

	bIsBlocking = true;

	if (PlayAnimMontage(BlockAnimation) <= 0.0f)
	{
		bIsBlocking = false;
	}
}

void AFighter::EndBlock()
{
	if (!bIsBlocking)
	{
		return;
	}

	bIsBlocking = false;

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Resume(BlockAnimation);
	}
}

void AFighter::HoldBlock()
{
	if (!bIsBlocking)
	{
		return;
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		AnimInstance->Montage_Pause(BlockAnimation);
	}
}

// Hit reactions
void AFighter::PlayHitReaction(bool bHitFace)
{
	if (bIsBlocking || CurrentHealth <= 0.0f)
	{
		return;
	}

	UAnimMontage* HitReactionAnimation = bHitFace ? HitReactFaceAnimation.Get() : HitReactBodyAnimation.Get();

	if (!HitReactionAnimation)
	{
		return;
	}

	StopMovement();

	// Interrupt the fighter's current attack.
	bIsAttacking = false;
	CurrentAttack = EAttackType::None;
	AttackElapsedTime = 0.0f;
	AttackDuration = 0.0f;

	DisableAttackHitbox();

	bIsReactingToHit = PlayAnimMontage(HitReactionAnimation) > 0.0f;

	if (bIsReactingToHit)
	{
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			FOnMontageEnded EndDelegate;
			EndDelegate.BindUObject(this, &AFighter::OnHitReactionEnded);

			AnimInstance->Montage_SetEndDelegate(EndDelegate, HitReactionAnimation);
		}
	}
}

void AFighter::OnHitReactionEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bIsReactingToHit = false;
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

	// Play the hit reaction based on the affected hurtbox.
	const bool bHitFace = OtherComp == HitFighter->HeadHurtbox.Get();

	HitFighter->PlayHitReaction(bHitFace);

	UE_LOG(LogTemp, Log, TEXT("Attack hit another fighter!"));
}
