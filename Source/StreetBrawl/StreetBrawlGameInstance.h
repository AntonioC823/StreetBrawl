#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "StreetBrawlGameInstance.generated.h"

class UUserWidget;

UCLASS()
class STREETBRAWL_API UStreetBrawlGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString SelectedStage;

	UPROPERTY(EditDefaultsOnly, Category = "Loading Screen")
	TSubclassOf<UUserWidget> LoadingWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "Loading Screen")
	float MinimumLoadingScreenTime = 1.0f;

private:	
	void BeginLoadingScreen(const FString& MapName);
	void EndLoadingScreen(UWorld* LoadedWorld);
};