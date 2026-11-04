// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FightGameMode.generated.h"


class AFighter;
class AFightCam;

UCLASS()
class STREETBRAWL_API AFightGameMode : public AGameModeBase
{
	GENERATED_BODY()
	

public:
	AFightGameMode();

protected:
	virtual void BeginPlay() override;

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

private:
	AActor* FindActorWithTag(FName Tag) const;


};
