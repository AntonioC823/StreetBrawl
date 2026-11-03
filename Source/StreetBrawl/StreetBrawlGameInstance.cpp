#include "StreetBrawlGameInstance.h"
#include "MoviePlayer.h"  
#include "Blueprint/UserWidget.h"

void UStreetBrawlGameInstance::Init()
{
	Super::Init();

	FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UStreetBrawlGameInstance::BeginLoadingScreen);
	FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UStreetBrawlGameInstance::EndLoadingScreen);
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
	UE_LOG(LogTemp, Log, TEXT("Loading screen finished"));
}