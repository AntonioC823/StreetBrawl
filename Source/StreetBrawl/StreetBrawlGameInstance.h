#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "StreetBrawlGameInstance.generated.h"

class UUserWidget;
class USoundClass;
class USoundMix;
class AFighter;
class IInputProcessor;

UCLASS()
class STREETBRAWL_API UStreetBrawlGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	// Back navigation (Esc / gamepad B). Stage Select goes back to Character Select; Character Select
	// goes back to the main menu once there is no character pick left for its own Back handling to undo.
	UPROPERTY(EditDefaultsOnly, Category = "Menu Navigation")
	FName MainMenuMap = TEXT("/Game/UI/TitleScreen");

	UPROPERTY(EditDefaultsOnly, Category = "Menu Navigation")
	FName CharacterSelectMap = TEXT("/Game/UI/CharacterSelect");

	UPROPERTY(EditDefaultsOnly, Category = "Menu Navigation")
	FName StageSelectMap = TEXT("/Game/UI/StageSelect");

	// Called by the input processor when Back is pressed. Returns true if the key was consumed.
	bool HandleMenuBack();

	// Called every Slate tick to finish a pending Character Select back press.
	void TickMenuBack();

	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString SelectedStage;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Fighters")
	TSubclassOf<AFighter> SelectedP1Fighter;
	
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Fighters")
	TSubclassOf<AFighter> SelectedP2Fighter;

	// Input device each player picked on the character select screen. False means keyboard.
	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input")
	bool bPlayer1UsesGamepad = false;

	UPROPERTY(BlueprintReadWrite, EditAnywhere, Category = "Input")
	bool bPlayer2UsesGamepad = false;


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

	void OpenMenuMap(FName MapPath);
	UUserWidget* FindCharacterSelectScreen() const;
	static FString SnapshotWidgetState(UUserWidget* Widget);

	TSharedPtr<IInputProcessor> MenuBackProcessor;

	// Character Select's own Back handling (undo last pick) runs after ours, so we record its state,
	// let the key through, and leave for the main menu a couple of frames later only if nothing changed.
	TWeakObjectPtr<UUserWidget> PendingBackWidget;
	FString PendingBackSnapshot;
	int32 PendingBackTicks = 0;
	bool bMenuTravelPending = false;
};