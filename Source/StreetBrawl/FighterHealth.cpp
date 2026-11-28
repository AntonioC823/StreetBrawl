#include "Fighter.h"

#include "Engine/World.h"

#include "FightGameMode.h"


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

	// Reduce incoming damage by 90% while blocking.
	if (bIsBlocking)
	{
		DamageAmount *= 0.1f;
	}

	CurrentHealth = FMath::Clamp(CurrentHealth - DamageAmount, 0.0f, MaxHealth);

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
}
