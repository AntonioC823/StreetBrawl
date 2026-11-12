#include "StreetBrawlSettings.h"
#include "StreetBrawlGameInstance.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"

UStreetBrawlSettings* UStreetBrawlSettings::Get()
{
	return GEngine ? Cast<UStreetBrawlSettings>(GEngine->GetGameUserSettings()) : nullptr;
}

void UStreetBrawlSettings::SetToDefaults()
{
	Super::SetToDefaults();
	MasterVolume = 1.0f;
	MusicVolume = 1.0f;
	SFXVolume = 1.0f;
}

// Audio

void UStreetBrawlSettings::SetMasterVolume(float Value)
{
	MasterVolume = FMath::Clamp(Value, 0.0f, 1.0f);
	ApplyAudioSettings(nullptr);
}

void UStreetBrawlSettings::SetMusicVolume(float Value)
{
	MusicVolume = FMath::Clamp(Value, 0.0f, 1.0f);
}

void UStreetBrawlSettings::SetSFXVolume(float Value)
{
	SFXVolume = FMath::Clamp(Value, 0.0f, 1.0f);
}

void UStreetBrawlSettings::ApplyAudioSettings(const UObject* WorldContext)
{
	if (GEngine)
	{
		if (FAudioDevice* AudioDevice = GEngine->GetMainAudioDeviceRaw())
		{
			AudioDevice->SetTransientPrimaryVolume(MasterVolume);
		}
	}

	// Music/SFX need sound classes and a sound mix, set on BP_StreetBrawlGameInstance.
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	UStreetBrawlGameInstance* GameInstance = World ? World->GetGameInstance<UStreetBrawlGameInstance>() : nullptr;
	if (!GameInstance || !GameInstance->VolumeSoundMix)
	{
		return;
	}

	if (GameInstance->MusicSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, GameInstance->VolumeSoundMix, GameInstance->MusicSoundClass, MusicVolume, 1.0f, 0.0f);
	}
	if (GameInstance->SFXSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, GameInstance->VolumeSoundMix, GameInstance->SFXSoundClass, SFXVolume, 1.0f, 0.0f);
	}
	UGameplayStatics::PushSoundMixModifier(World, GameInstance->VolumeSoundMix);
}

// Key remapping

const FStreetBrawlKeyOverride* UStreetBrawlSettings::FindOverride(const UInputMappingContext* BaseContext, const UInputAction* Action, const FKey& DefaultKey) const
{
	if (!BaseContext || !Action)
	{
		return nullptr;
	}

	const FString ContextPath = BaseContext->GetPathName();
	const FString ActionPath = Action->GetPathName();

	return KeyOverrides.FindByPredicate([&](const FStreetBrawlKeyOverride& Override)
	{
		return Override.ContextPath == ContextPath
			&& Override.ActionPath == ActionPath
			&& Override.DefaultKey == DefaultKey;
	});
}

UInputMappingContext* UStreetBrawlSettings::GetRemappedContext(const UInputMappingContext* BaseContext)
{
	if (!BaseContext)
	{
		return nullptr;
	}

	UInputMappingContext* Key = const_cast<UInputMappingContext*>(BaseContext);
	if (TObjectPtr<UInputMappingContext>* Existing = RemappedContexts.Find(Key))
	{
		return *Existing;
	}

	// Work on a transient copy so the asset itself (and the editor's copy in PIE) is never modified.
	UInputMappingContext* Copy = DuplicateObject<UInputMappingContext>(BaseContext, GetTransientPackage());
	RemappedContexts.Add(Key, Copy);
	RefreshRemappedContext(BaseContext);
	return Copy;
}

void UStreetBrawlSettings::RefreshRemappedContext(const UInputMappingContext* BaseContext)
{
	TObjectPtr<UInputMappingContext>* CopyPtr = RemappedContexts.Find(const_cast<UInputMappingContext*>(BaseContext));
	if (!CopyPtr || !*CopyPtr)
	{
		return;
	}

	UInputMappingContext* Copy = *CopyPtr;
	const TArray<FEnhancedActionKeyMapping>& BaseMappings = BaseContext->GetMappings();
	const int32 Count = FMath::Min(BaseMappings.Num(), Copy->GetMappings().Num());

	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FEnhancedActionKeyMapping& Base = BaseMappings[Index];
		const FStreetBrawlKeyOverride* Override = FindOverride(BaseContext, Base.Action, Base.Key);
		// Editing the key in place keeps the mapping's modifiers and triggers (e.g. WASD swizzle/negate).
		Copy->GetMapping(Index).Key = Override ? Override->NewKey : Base.Key;
	}
}

FKey UStreetBrawlSettings::GetBoundKey(const UInputMappingContext* BaseContext, int32 MappingIndex) const
{
	if (!BaseContext || !BaseContext->GetMappings().IsValidIndex(MappingIndex))
	{
		return EKeys::Invalid;
	}

	const FEnhancedActionKeyMapping& Base = BaseContext->GetMappings()[MappingIndex];
	const FStreetBrawlKeyOverride* Override = FindOverride(BaseContext, Base.Action, Base.Key);
	return Override ? Override->NewKey : Base.Key;
}

void UStreetBrawlSettings::RemapKey(const UInputMappingContext* BaseContext, int32 MappingIndex, const FKey& NewKey)
{
	if (!BaseContext || !BaseContext->GetMappings().IsValidIndex(MappingIndex) || !NewKey.IsValid())
	{
		return;
	}

	const FEnhancedActionKeyMapping& Base = BaseContext->GetMappings()[MappingIndex];
	if (!Base.Action)
	{
		return;
	}

	const FString ContextPath = BaseContext->GetPathName();
	const FString ActionPath = Base.Action->GetPathName();
	KeyOverrides.RemoveAll([&](const FStreetBrawlKeyOverride& Override)
	{
		return Override.ContextPath == ContextPath
			&& Override.ActionPath == ActionPath
			&& Override.DefaultKey == Base.Key;
	});

	if (NewKey != Base.Key)
	{
		FStreetBrawlKeyOverride& Override = KeyOverrides.AddDefaulted_GetRef();
		Override.ContextPath = ContextPath;
		Override.ActionPath = ActionPath;
		Override.DefaultKey = Base.Key;
		Override.NewKey = NewKey;
	}

	RefreshRemappedContext(BaseContext);
	RebuildAllPlayerMappings();
	SaveSettings();
}

void UStreetBrawlSettings::ResetAllKeys()
{
	KeyOverrides.Reset();

	TArray<TObjectPtr<UInputMappingContext>> BaseContexts;
	RemappedContexts.GetKeys(BaseContexts);
	for (UInputMappingContext* BaseContext : BaseContexts)
	{
		RefreshRemappedContext(BaseContext);
	}

	RebuildAllPlayerMappings();
	SaveSettings();
}

void UStreetBrawlSettings::RebuildAllPlayerMappings() const
{
	if (!GEngine)
	{
		return;
	}

	for (const FWorldContext& Context : GEngine->GetWorldContexts())
	{
		UGameInstance* GameInstance = Context.OwningGameInstance;
		if (!GameInstance)
		{
			continue;
		}

		for (ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				Subsystem->RequestRebuildControlMappings();
			}
		}
	}
}
