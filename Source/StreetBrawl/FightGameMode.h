// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "FightGameMode.generated.h"


class AFighter;
class AFightCam;
class UMatchEndWidget;
class UFightHUDWidget;

UENUM(BlueprintType)
enum class EMatchResult : uint8
{
	None UMETA(DisplayName = "None"),
	Player1 UMETA(DisplayName = "Player 1"),
	Player2 UMETA(DisplayName = "Player 2"),
	Draw UMETA(DisplayName = "Draw")
};


UCLASS()
class STREETBRAWL_API AFightGameMode : public AGameModeBase
{
	GENERATED_BODY()
	

public:
	AFightGameMode();

	virtual void Tick(float DeltaTime) override;

	// Fighters
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Logic|Fighters")
	TObjectPtr<AFighter> Player1 = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Game Logic|Fighters")
	TObjectPtr<AFighter> Player2 = nullptr;

	void RegisterFighters(AFighter* Fighter1, AFighter* Fighter2);
	void AdjustFighterPositions(float DeltaTime);

	// Round settings
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 RoundDuration = 99;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 CurrentRound = 1;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 RemainingTime = 99;

	// Round wins
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 Player1Wins = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 Player2Wins = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Game Logic|Rounds")
	int32 WinsRequired = 2;

	// Round management
	void StartRound();
	void BeginFight();
	void HideAnnouncement();
	void EndRound();
	void UpdateRoundTimer();
	bool IsRoundActive() const;

	// Match management
	void EndMatch();
	void OnFighterKnockedOut();

	// Who won the match
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Game Logic|Match")
	EMatchResult MatchResult = EMatchResult::None;

	// Text for the end screen
	UFUNCTION(BlueprintPure, Category = "Game Logic|Match")
	FText GetMatchResultText() const;

	UFUNCTION(BlueprintCallable, Category = "Game Logic|Match")
	void RestartMatch();

	UFUNCTION(BlueprintCallable, Category = "Game Logic|Match")
	void ReturnToCharacterSelect();

	UFUNCTION(BlueprintCallable, Category = "Game Logic|Match")
	void ReturnToMainMenu();




protected:
	virtual void BeginPlay() override;

	// Fighter spawning
	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	TSubclassOf<AFighter> Player1FighterClass;

	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	TSubclassOf<AFighter> Player2FighterClass;

	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	TSubclassOf<AFightCam> FightCamClass;

	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	FName Player1StartTag = TEXT("P1");

	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	FName Player2StartTag = TEXT("P2");

	UPROPERTY(EditDefaultsOnly, Category = "Fight|Spawning")
	FName CameraTag = TEXT("Cam");

	// Round state
	FTimerHandle RoundTimerHandle;
	bool bRoundActive = false;
	bool bRoundEndPending = false;
	FTimerHandle NextRoundTimerHandle;

	 // Round start announcer
	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Rounds")
	float ReadyDuration = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Rounds")
	float FightTextDuration = 1.0f;

	FTimerHandle BeginFightTimerHandle;
	FTimerHandle AnnouncementTimerHandle;

	// Fight HUD
	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|HUD")
	TSubclassOf<UFightHUDWidget> FightHUDWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UFightHUDWidget> FightHUDWidget;

	// End-of-match screen
	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Match")
	TSubclassOf<UMatchEndWidget> MatchEndWidgetClass;

	// Seconds to wait after the final KO before showing the screen
	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Match")
	float MatchEndScreenDelay = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Match")
	FName CharacterSelectLevel = TEXT("/Game/UI/CharacterSelect");

	// The title screen level, which also holds the main menu
	UPROPERTY(EditDefaultsOnly, Category = "Game Logic|Match")
	FName MainMenuLevel = TEXT("/Game/UI/TitleScreen");

	UPROPERTY(Transient)
	TObjectPtr<UMatchEndWidget> MatchEndWidget;

	FTimerHandle MatchEndScreenTimerHandle;

	void ShowMatchEndScreen();

	// Fighter separation
	float InitialFighterDistance = 0.0f;
	bool bFightersAdjusting = false;
	float FighterSeparationSpeed = 0.0f;

private:
	AActor* FindActorWithTag(FName Tag) const;
};
