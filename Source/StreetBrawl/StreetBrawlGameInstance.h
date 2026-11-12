#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "StreetBrawlGameInstance.generated.h"

class UUserWidget;
class USoundClass;
class USoundMix;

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

	// Sound classes the options menu's Music/SFX sliders control. Leave empty until audio is added.
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TObjectPtr<USoundClass> MusicSoundClass;

	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TObjectPtr<USoundClass> SFXSoundClass;

	// Sound mix used to apply the Music/SFX volumes.
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TObjectPtr<USoundMix> VolumeSoundMix;

private:	
	void BeginLoadingScreen(const FString& MapName);
	void EndLoadingScreen(UWorld* LoadedWorld);
};