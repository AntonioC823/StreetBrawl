#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "InputCoreTypes.h"
#include "StreetBrawlSettings.generated.h"

class UInputMappingContext;
class UInputAction;

// One player-made key change: in Context, the mapping of Action that defaults to DefaultKey now uses NewKey.
// PlayerIndex is the local player it belongs to (each player's gamepad), or INDEX_NONE when shared (the keyboard).
USTRUCT()
struct FStreetBrawlKeyOverride
{
	GENERATED_BODY()

	UPROPERTY(config)
	FString ContextPath;

	UPROPERTY(config)
	int32 PlayerIndex = INDEX_NONE;

	UPROPERTY(config)
	FString ActionPath;

	UPROPERTY(config)
	FKey DefaultKey;

	UPROPERTY(config)
	FKey NewKey;
};

// A runtime copy of a mapping context with one player's overrides applied.
USTRUCT()
struct FStreetBrawlRemappedContext
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Base;

	int32 PlayerIndex = INDEX_NONE;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> Copy;
};

/**
 * Game user settings for Street Brawl. Video settings come from UGameUserSettings;
 * this adds audio volumes and key remapping. Everything saves to GameUserSettings.ini.
 */
UCLASS(config = GameUserSettings, configdonotcheckdefaults)
class STREETBRAWL_API UStreetBrawlSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Settings", meta = (DisplayName = "Get Street Brawl Settings"))
	static UStreetBrawlSettings* Get();

	// Audio (0..1)
	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetMasterVolume() const { return MasterVolume; }

	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetMusicVolume() const { return MusicVolume; }

	UFUNCTION(BlueprintPure, Category = "Settings|Audio")
	float GetSFXVolume() const { return SFXVolume; }

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMasterVolume(float Value);

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetMusicVolume(float Value);

	UFUNCTION(BlueprintCallable, Category = "Settings|Audio")
	void SetSFXVolume(float Value);

	// Pushes the stored volumes to the audio engine. WorldContext is needed for the music/SFX sound classes.
	void ApplyAudioSettings(const UObject* WorldContext);

	// Key remapping
	/**
	 * Returns a runtime copy of BaseContext with the player's key overrides applied.
	 * Add this to the Enhanced Input subsystem instead of the asset itself.
	 * PlayerIndex selects that local player's own overrides (e.g. their gamepad); INDEX_NONE is the shared set.
	 */
	UInputMappingContext* GetRemappedContext(const UInputMappingContext* BaseContext, int32 PlayerIndex = INDEX_NONE);

	// Key currently bound to the mapping at MappingIndex in BaseContext.
	FKey GetBoundKey(const UInputMappingContext* BaseContext, int32 MappingIndex, int32 PlayerIndex = INDEX_NONE) const;

	// Rebinds one mapping of BaseContext and saves.
	void RemapKey(const UInputMappingContext* BaseContext, int32 MappingIndex, const FKey& NewKey, int32 PlayerIndex = INDEX_NONE);

	// Clears every key override and saves.
	void ResetAllKeys();

	virtual void SetToDefaults() override;

protected:
	UPROPERTY(config)
	float MasterVolume = 1.0f;

	UPROPERTY(config)
	float MusicVolume = 1.0f;

	UPROPERTY(config)
	float SFXVolume = 1.0f;

	UPROPERTY(config)
	TArray<FStreetBrawlKeyOverride> KeyOverrides;

private:
	const FStreetBrawlKeyOverride* FindOverride(const UInputMappingContext* BaseContext, const UInputAction* Action, const FKey& DefaultKey, int32 PlayerIndex) const;
	void RefreshRemappedContext(const FStreetBrawlRemappedContext& Entry);
	void RebuildAllPlayerMappings() const;

	// Runtime copies handed to the input subsystem, one per source asset and player.
	UPROPERTY(Transient)
	TArray<FStreetBrawlRemappedContext> RemappedContexts;
};
