// Fill out your copyright notice in the Description page of Project Settings.


#include "FightGameMode.h"
#include "Fighter.h"
#include "FightCam.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"


AFightGameMode::AFightGameMode()
{
	DefaultPawnClass = nullptr;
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

}