#include "StreetBrawlGameInstance.h"
#include "MoviePlayer.h"  
#include "Blueprint/UserWidget.h"
#include "StreetBrawlSettings.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Widget.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

namespace
{
	// Sees every key before any widget does, so Back works whichever widget has focus.
	class FMenuBackInputProcessor : public IInputProcessor
	{
	public:
		explicit FMenuBackInputProcessor(UStreetBrawlGameInstance* InOwner) : Owner(InOwner) {}

		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override
		{
			if (UStreetBrawlGameInstance* GameInstance = Owner.Get())
			{
				GameInstance->TickMenuBack();
			}
		}

		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override
		{
			if (InKeyEvent.IsRepeat())
			{
				return false;
			}

			const FKey Key = InKeyEvent.GetKey();
			const bool bIsBack = Key == EKeys::Escape
				|| Key == EKeys::Gamepad_FaceButton_Right
				|| SlateApp.GetNavigationActionFromKey(InKeyEvent) == EUINavigationAction::Back;

			UStreetBrawlGameInstance* GameInstance = Owner.Get();
			return bIsBack && GameInstance && GameInstance->HandleMenuBack();
		}

		virtual const TCHAR* GetDebugName() const override { return TEXT("StreetBrawlMenuBack"); }

	private:
		TWeakObjectPtr<UStreetBrawlGameInstance> Owner;
	};
}

void UStreetBrawlGameInstance::Init()
{
	Super::Init();

	if (FSlateApplication::IsInitialized() && !IsRunningDedicatedServer())
	{
		MenuBackProcessor = MakeShared<FMenuBackInputProcessor>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(MenuBackProcessor);
	}

	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UStreetBrawlGameInstance::BeginLoadingScreen);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UStreetBrawlGameInstance::EndLoadingScreen);

	if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
	{
		Settings->ApplyAudioSettings(nullptr);
	}
}

void UStreetBrawlGameInstance::BeginLoadingScreen(const FString& MapName)
{
	if (IsRunningDedicatedServer() || !LoadingWidgetClass)
	{
		return;
	}

	UUserWidget* LoadingWidget = CreateWidget<UUserWidget>(this, LoadingWidgetClass);
	
	if (!LoadingWidget)
	{
		return;
	}

	FLoadingScreenAttributes Attributes;
	Attributes.bAutoCompleteWhenLoadingCompletes = true;
	Attributes.MinimumLoadingScreenDisplayTime = MinimumLoadingScreenTime;
	Attributes.WidgetLoadingScreen = LoadingWidget->TakeWidget();

	GetMoviePlayer()->SetupLoadingScreen(Attributes);

	UE_LOG(LogTemp, Log, TEXT("Loading screen started for map: %s"), *MapName);
}

void UStreetBrawlGameInstance::EndLoadingScreen(UWorld* LoadedWorld)
{
	bMenuTravelPending = false;
	PendingBackWidget.Reset();
	PendingBackTicks = 0;

	if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
	{
		Settings->ApplyAudioSettings(LoadedWorld);
	}

	UE_LOG(LogTemp, Log, TEXT("Loading screen finished"));
}

void UStreetBrawlGameInstance::Shutdown()
{
	if (MenuBackProcessor.IsValid() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(MenuBackProcessor);
	}
	MenuBackProcessor.Reset();

	Super::Shutdown();
}

bool UStreetBrawlGameInstance::HandleMenuBack()
{
	UWorld* World = GetWorld();
	if (!World || bMenuTravelPending)
	{
		return false;
	}

	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(World);

	if (CurrentMap == FPackageName::GetShortName(StageSelectMap))
	{
		OpenMenuMap(CharacterSelectMap);
		return true;
	}

	if (CurrentMap == FPackageName::GetShortName(CharacterSelectMap))
	{
		// Let the screen undo its last pick first; TickMenuBack decides whether to leave.
		if (UUserWidget* Screen = FindCharacterSelectScreen())
		{
			if (!PendingBackWidget.IsValid())
			{
				PendingBackWidget = Screen;
				PendingBackSnapshot = SnapshotWidgetState(Screen);
				PendingBackTicks = 0;
			}
			return false;
		}

		OpenMenuMap(MainMenuMap);
		return true;
	}

	return false;
}

void UStreetBrawlGameInstance::TickMenuBack()
{
	if (!PendingBackWidget.IsValid())
	{
		return;
	}

	// Give the widget's own key handling a couple of frames to run before comparing.
	if (++PendingBackTicks < 2)
	{
		return;
	}

	UUserWidget* Screen = PendingBackWidget.Get();
	const bool bNothingUndone = SnapshotWidgetState(Screen) == PendingBackSnapshot;
	PendingBackWidget.Reset();
	PendingBackSnapshot.Reset();

	if (bNothingUndone && !bMenuTravelPending)
	{
		OpenMenuMap(MainMenuMap);
	}
}

void UStreetBrawlGameInstance::OpenMenuMap(FName MapPath)
{
	if (MapPath.IsNone())
	{
		return;
	}

	bMenuTravelPending = true;
	UGameplayStatics::OpenLevel(this, MapPath);
}

UUserWidget* UStreetBrawlGameInstance::FindCharacterSelectScreen() const
{
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(GetWorld(), Widgets, UUserWidget::StaticClass(), true);

	for (UUserWidget* Widget : Widgets)
	{
		if (Widget && Widget->IsInViewport() && Widget->GetClass()->GetName().StartsWith(TEXT("BPCharacterSelectScreen")))
		{
			return Widget;
		}
	}
	return nullptr;
}

FString UStreetBrawlGameInstance::SnapshotWidgetState(UUserWidget* Widget)
{
	FString State;
	if (!Widget)
	{
		return State;
	}

	TArray<UUserWidget*> UserWidgets = { Widget };
	if (Widget->WidgetTree)
	{
		Widget->WidgetTree->ForEachWidget([&State, &UserWidgets](UWidget* Child)
		{
			State += FString::Printf(TEXT("%s=%d;"), *Child->GetName(), static_cast<int32>(Child->GetVisibility()));
			if (UUserWidget* ChildUserWidget = Cast<UUserWidget>(Child))
			{
				UserWidgets.Add(ChildUserWidget);
			}
		});
	}

	// Blueprint variables (selected character, which player is picking, ...) of the screen and its child widgets.
	for (UUserWidget* UserWidget : UserWidgets)
	{
		for (TFieldIterator<FProperty> It(UserWidget->GetClass()); It; ++It)
		{
			const FProperty* Property = *It;
			if (!Cast<UBlueprintGeneratedClass>(Property->GetOwnerClass())
				|| Property->GetFName() == TEXT("UberGraphFrame")
				|| Property->IsA<FMulticastDelegateProperty>())
			{
				continue;
			}

			Property->ExportTextItem_InContainer(State, UserWidget, nullptr, nullptr, PPF_None);
			State += TEXT("|");
		}
	}
	return State;
}
