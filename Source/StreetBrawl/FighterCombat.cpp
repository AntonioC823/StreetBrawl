#include "Fighter.h"

#include "Components/BoxComponent.h"
#include "Animation/AnimMontage.h"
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
