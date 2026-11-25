// Fill out your copyright notice in the Description page of Project Settings.


#include "FightGameMode.h"
#include "Fighter.h"
#include "FightCam.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "StreetBrawlGameInstance.h"
#include "MatchEndWidget.h"
#include "FightHUDWidget.h"
#include "Blueprint/UserWidget.h"


AFightGameMode::AFightGameMode()
{
	DefaultPawnClass = nullptr;

	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;
}

void AFightGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bFightersAdjusting)
	{
		AdjustFighterPositions(DeltaTime);
	}
}

// Helper function to return first actor found with given actor tag
AActor* AFightGameMode::FindActorWithTag(FName Tag) const
{
	TArray<AActor*> ArrayOfActors;
	UGameplayStatics::GetAllActorsWithTag(this, Tag, ArrayOfActors);

	if (ArrayOfActors.IsEmpty())
	{
		UE_LOG(LogTemp, Warning, TEXT("Actor %s is not found."), *Tag.ToString());
		return nullptr;
	}
	else
	{
		return ArrayOfActors[0];
	}

}


void AFightGameMode::BeginPlay()
{
	// Call the parent's BeginPlay
	Super::BeginPlay();

	// Use the fighters chosen on character select
	if (UStreetBrawlGameInstance* GI = GetGameInstance<UStreetBrawlGameInstance>())
	{
		if (GI->SelectedP1Fighter)
		{
			Player1FighterClass = GI->SelectedP1Fighter;
		}
		if (GI->SelectedP2Fighter)
		{
			Player2FighterClass = GI->SelectedP2Fighter;
		}
	}

	// Turn off automatic split-screen
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->SetForceDisableSplitscreen(true);
	}

	// Get Player 1 and Player 2 controls
	APlayerController* Player1Controller = UGameplayStatics::GetPlayerController(this, 0);
	APlayerController* Player2Controller = UGameplayStatics::GetPlayerController(this, 1);

	if (!Player2Controller)
	{
		Player2Controller = UGameplayStatics::CreatePlayer(this, 1, true);
	}

	// Stop if something is missing
	if (!Player1Controller || !Player2Controller || !Player1FighterClass || !Player2FighterClass || !FightCamClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("FightGameMode: Missing Player 1, Player 2, or FightCam class."));
		return;
	}

	// Find spawn locations by tag
	AActor* Player1Start = FindActorWithTag(Player1StartTag);
	AActor* Player2Start = FindActorWithTag(Player2StartTag);
	AActor* CameraStart = FindActorWithTag(CameraTag);

	if (!Player1Start || !Player2Start || !CameraStart)
	{
		UE_LOG(LogTemp, Warning, TEXT("Missing a spawn location"));
		return;
	}

	// Spawn actors and set opponents
	AFighter* Fighter1 = GetWorld()->SpawnActorDeferred<AFighter>(
		Player1FighterClass, 
		Player1Start->GetActorTransform());

	AFighter* Fighter2 = GetWorld()->SpawnActorDeferred<AFighter>(
		Player2FighterClass,
		Player2Start->GetActorTransform());

	if (!Fighter1 || !Fighter2)
	{
		UE_LOG(LogTemp, Warning, TEXT("Unable to spawn Fighter."));
		return;
	}

	Fighter1->Opponent = Fighter2;
	Fighter2->Opponent = Fighter1;

	Fighter1->FinishSpawning(Player1Start->GetActorTransform());
	Fighter2->FinishSpawning(Player2Start->GetActorTransform());

	// Spawn le Camera... action!

	AFightCam* FightCam = GetWorld()->SpawnActorDeferred<AFightCam>(
		FightCamClass, 
		CameraStart->GetActorTransform());

	if (!FightCam)
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot spawn camera."));
		return;
	}

	FightCam->Player1 = Fighter1;
	FightCam->Player2 = Fighter2;

	FightCam->FinishSpawning(CameraStart->GetActorTransform());


	//Possess fighters and set view targets for cam
	Player1Controller->Possess(Fighter1);
	Player2Controller->Possess(Fighter2);

	Player1Controller->SetViewTarget(FightCam);
	Player2Controller->SetViewTarget(FightCam);

	// Set game-only input mode to hide the mouse
	Player1Controller->SetInputMode(FInputModeGameOnly());
	Player1Controller->bShowMouseCursor = false;

	// Create and display the fight HUD
	if (FightHUDWidgetClass)
	{
		FightHUDWidget = CreateWidget<UFightHUDWidget>(Player1Controller, FightHUDWidgetClass);

		if (FightHUDWidget)
		{
			FightHUDWidget->AddToViewport();
		}
	}

	// Register both fighters and start the match
	RegisterFighters(Fighter1, Fighter2);
}

void AFightGameMode::RegisterFighters(AFighter* Fighter1, AFighter* Fighter2)
{
	if (!IsValid(Fighter1) || !IsValid(Fighter2) || Fighter1 == Fighter2)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to register fighters!"));
		return;
	}

	Player1 = Fighter1;
	Player2 = Fighter2;

	// Reset match state
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	GetWorldTimerManager().ClearTimer(NextRoundTimerHandle);

	bRoundActive = false;
	bRoundEndPending = false;
	bFightersAdjusting = false;

	CurrentRound = 1;
	Player1Wins = 0;
	Player2Wins = 0;
	RemainingTime = RoundDuration;

	InitialFighterDistance = FVector::Dist2D(Player1->GetActorLocation(), Player2->GetActorLocation());

	UE_LOG(LogTemp, Log, TEXT("Initial fighter distance: %.2f"), InitialFighterDistance);

	UE_LOG(LogTemp, Log, TEXT("Fighters registered: %s vs %s"), *Player1->GetName(), *Player2->GetName());

	StartRound();
}

void AFightGameMode::AdjustFighterPositions(float DeltaTime)
{
	if (!IsValid(Player1) || !IsValid(Player2))
	{
		return;
	}

	if (bRoundActive)
	{
		bFightersAdjusting = false;
		return;
	}

	// Get both fighters' current positions
	const FVector Player1Location = Player1->GetActorLocation();
	const FVector Player2Location = Player2->GetActorLocation();

	// Calculate their current distance apart
	const float CurrentDistance = FVector::Dist2D(Player1Location, Player2Location);

	// Stop when the fighters reach their starting distance.
	if (FMath::Abs(CurrentDistance - InitialFighterDistance) <= 1.0f)
	{
		bFightersAdjusting = false;

		Player1->GetCharacterMovement()->StopMovementImmediately();
		Player2->GetCharacterMovement()->StopMovementImmediately();

		return;
	}

	FVector AdjustmentDirection = Player2Location - Player1Location;
	AdjustmentDirection.Z = 0.0f;

	if (!AdjustmentDirection.Normalize())
	{
		// Use Player 1's facing direction if both fighters overlap.
		AdjustmentDirection = Player1->GetActorForwardVector();
		AdjustmentDirection.Z = 0.0f;

		if (!AdjustmentDirection.Normalize())
		{
			AdjustmentDirection = FVector::ForwardVector;
		}
	}

	// Move both fighters toward or away from each other.
	// Set the fighters' walking speed while adjusting fighter position.
	const float SeparationWalkSpeed = 200.0f;

	Player1->GetCharacterMovement()->MaxWalkSpeed = SeparationWalkSpeed;
	Player2->GetCharacterMovement()->MaxWalkSpeed = SeparationWalkSpeed;

	// Determine whether fighters should approach or retreat.
	const float DirectionMultiplier = CurrentDistance < InitialFighterDistance ? -1.0f : 1.0f;

	Player1->AddMovementInput(AdjustmentDirection * DirectionMultiplier, 1.0f);

	Player2->AddMovementInput(-AdjustmentDirection * DirectionMultiplier, 1.0f);
}

void AFightGameMode::StartRound()
{
	bFightersAdjusting = false;

	if (!IsValid(Player1) || !IsValid(Player2))
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot start round: Fighters not registered!"));
		return;
	}

	// Restore normal walking speed for both fighters.
	Player1->GetCharacterMovement()->MaxWalkSpeed = 450.0f;
	Player2->GetCharacterMovement()->MaxWalkSpeed = 450.0f;

	// Stop any remaining movement from the round transition.
	Player1->GetCharacterMovement()->StopMovementImmediately();
	Player2->GetCharacterMovement()->StopMovementImmediately();

	// Reset both fighters' health
	Player1->ResetHealth();
	Player2->ResetHealth();

	// Reset the round timer (round stays inactive until "Fight!")
	RemainingTime = RoundDuration;
	bRoundEndPending = false;

	if (FightHUDWidget)
	{
		FightHUDWidget->ShowAnnouncement(FText::FromString(TEXT("Ready?")));
	}

	GetWorldTimerManager().SetTimer(BeginFightTimerHandle, this, &AFightGameMode::BeginFight, ReadyDuration, false);

	UE_LOG(LogTemp, Log, TEXT("Round %d: Ready?"), CurrentRound);
}

void AFightGameMode::BeginFight()
{
	bRoundActive = true;

	GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &AFightGameMode::UpdateRoundTimer, 1.0f, true);

	if (FightHUDWidget)
	{
		FightHUDWidget->ShowAnnouncement(FText::FromString(TEXT("Fight!")));
	}

	GetWorldTimerManager().SetTimer(AnnouncementTimerHandle, this, &AFightGameMode::HideAnnouncement, FightTextDuration, false);

	UE_LOG(LogTemp, Log, TEXT("Round %d started! Time: %d"), CurrentRound, RemainingTime);
}

void AFightGameMode::HideAnnouncement()
{
	if (FightHUDWidget)
	{
		FightHUDWidget->HideAnnouncement();
	}
}


void AFightGameMode::EndRound()
{
	if (!bRoundActive)
	{
		return;
	}

	bRoundActive = false;

	if (!IsValid(Player1) || !IsValid(Player2))
	{
		return;
	}

	// Stop the round timer
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);

	Player1->ResetMovementState();
	Player2->ResetMovementState();

	const float Health1 = Player1->CurrentHealth;
	const float Health2 = Player2->CurrentHealth;

	if (Health1 > Health2)
	{
		Player1Wins++;

		UE_LOG(LogTemp, Log, TEXT("Player 1 wins Round %d!"), CurrentRound);
	}
	else if (Health2 > Health1)
	{
		Player2Wins++;

		UE_LOG(LogTemp, Log, TEXT("Player 2 wins Round %d!"), CurrentRound);
	}
	else
	{
		// Draw: both players receive a round win
		Player1Wins++;
		Player2Wins++;

		UE_LOG(LogTemp, Log, TEXT("Round %d is a draw!"), CurrentRound);
	}

	UE_LOG(LogTemp, Log, TEXT("Score: Player 1: %d | Player 2: %d"), Player1Wins, Player2Wins);

	if (Player1Wins >= WinsRequired || Player2Wins >= WinsRequired)
	{
		EndMatch();
		return;
	}

	const float CurrentDistance = FVector::Dist2D(Player1->GetActorLocation(), Player2->GetActorLocation());

	const float RemainingDistance = FMath::Abs(InitialFighterDistance - CurrentDistance);

	bFightersAdjusting = RemainingDistance > 1.0f;

	CurrentRound++;

	// Add 5 second delay between rounds
	GetWorldTimerManager().SetTimer(NextRoundTimerHandle, this, &AFightGameMode::StartRound, 5.0f, false);
}

void AFightGameMode::UpdateRoundTimer()
{
	if (RemainingTime > 0)
	{
		RemainingTime--;

		UE_LOG(LogTemp, Log, TEXT("Time Remaining: %d"), RemainingTime);
	}

	if (RemainingTime <= 0)
	{
		GetWorldTimerManager().ClearTimer(RoundTimerHandle);

		UE_LOG(LogTemp, Log, TEXT("Time's up!"));

		EndRound();
	}
}

bool AFightGameMode::IsRoundActive() const
{
	return bRoundActive;
}

void AFightGameMode::EndMatch()
{
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);

	if (Player1Wins >= WinsRequired && Player2Wins >= WinsRequired)
	{
		MatchResult = EMatchResult::Draw;
		UE_LOG(LogTemp, Log, TEXT("Match ended in a draw!"));
	}
	else if (Player1Wins >= WinsRequired)
	{
		MatchResult = EMatchResult::Player1;
		UE_LOG(LogTemp, Log, TEXT("Player 1 wins the match!"));
	}
	else if (Player2Wins >= WinsRequired)
	{
		MatchResult = EMatchResult::Player2;
		UE_LOG(LogTemp, Log, TEXT("Player 2 wins the match!"));
	}

	UE_LOG(LogTemp, Log, TEXT("Final Score: Player 1: %d | Player 2: %d"), Player1Wins, Player2Wins);

	// slight pause before displaying the end-of-round screen
	GetWorldTimerManager().SetTimer(MatchEndScreenTimerHandle, this, &AFightGameMode::ShowMatchEndScreen, MatchEndScreenDelay, false);
}

void AFightGameMode::OnFighterKnockedOut()
{
	if (!bRoundActive || bRoundEndPending)
	{
		return;
	}

	if (!IsValid(Player1) || !IsValid(Player2))
	{
		return;
	}

	// Prevent scheduling the round end multiple times
	bRoundEndPending = true;

	// Defer the round result until the next game tick.
	// Allows the detection of a double knockout
	GetWorldTimerManager().SetTimerForNextTick(this, &AFightGameMode::EndRound);
}

FText AFightGameMode::GetMatchResultText() const
{
	switch (MatchResult)
	{
	case EMatchResult::Player1: return FText::FromString(TEXT("Player A Wins!"));
	case EMatchResult::Player2: return FText::FromString(TEXT("Player B Wins!"));
	case EMatchResult::Draw: return FText::FromString(TEXT("Draw!"));
	default: return FText::GetEmpty();
	}
}

void AFightGameMode::ShowMatchEndScreen()
{
	APlayerController* Player1Controller = UGameplayStatics::GetPlayerController(this, 0);

	if (!Player1Controller || !MatchEndWidgetClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("FightGameMode: Can't show match end screen (missing controller or MatchEndWidgetClass)."));
		return;
	}

	// Owned by Player 1, so Player 1's keyboard/gamepad drives the menu
	MatchEndWidget = CreateWidget<UMatchEndWidget>(Player1Controller, MatchEndWidgetClass);

	if (MatchEndWidget)
	{
		MatchEndWidget->AddToViewport(10);
	}
}

void AFightGameMode::RestartMatch()
{
	// The package name of the current map, e.g. "/Game/Stages/StageA".
	// In the editor (PIE) it gets a "UEDPIE_0_" prefix, which RemovePIEPrefix strips.
	const FString CurrentLevel = UWorld::RemovePIEPrefix(GetWorld()->GetPackage()->GetName());

	UGameplayStatics::OpenLevel(this, FName(*CurrentLevel));
}

void AFightGameMode::ReturnToCharacterSelect()
{
	UGameplayStatics::OpenLevel(this, CharacterSelectLevel);
}

void AFightGameMode::ReturnToMainMenu()
{
	UGameplayStatics::OpenLevel(this, MainMenuLevel);
}