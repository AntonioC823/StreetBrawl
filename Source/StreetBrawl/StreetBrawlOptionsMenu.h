#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateTypes.h"
#include "StreetBrawlOptionsMenu.generated.h"

class UButton;
class USlider;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;
class UInputMappingContext;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnOptionsMenuClosed);

// Forwards a dynamic UMG event to a C++ lambda so rows built in code can share one handler.
UCLASS()
class UStreetBrawlOptionsEventProxy : public UObject
{
	GENERATED_BODY()

public:
	TFunction<void()> OnClicked;
	TFunction<void(float)> OnValueChanged;

	UFUNCTION()
	void HandleClicked() { if (OnClicked) { OnClicked(); } }

	UFUNCTION()
	void HandleValueChanged(float Value) { if (OnValueChanged) { OnValueChanged(Value); } }
};

USTRUCT(BlueprintType)
struct FStreetBrawlRemappableContext
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls")
	TSoftObjectPtr<UInputMappingContext> Context;

	// Local player whose own copy of Context this edits (e.g. 0 = Player 1's gamepad), or -1 if every player shares it.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls")
	int32 PlayerIndex = INDEX_NONE;
};

/**
 * Options menu with Video, Audio and Controls tabs. The layout is built in C++,
 * so it works straight from "Create Widget" with this class; no widget asset needed.
 *
 * Keyboard/gamepad: D-pad/arrows to move, LB/RB to change tab, Esc/B to go back.
 */
UCLASS()
class STREETBRAWL_API UStreetBrawlOptionsMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	UStreetBrawlOptionsMenu(const FObjectInitializer& ObjectInitializer);

	// Mapping contexts listed on the Controls tab.
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Options")
	TArray<FStreetBrawlRemappableContext> RemappableContexts;

	// Fires after the menu removes itself, so the menu that opened it can take focus back.
	UPROPERTY(BlueprintAssignable, Category = "Options")
	FOnOptionsMenuClosed OnClosed;

	UFUNCTION(BlueprintCallable, Category = "Options")
	void CloseMenu();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	struct FKeyRow
	{
		TWeakObjectPtr<UInputMappingContext> Context;
		int32 MappingIndex = INDEX_NONE;
		int32 PlayerIndex = INDEX_NONE;
		bool bGamepad = false;
		TWeakObjectPtr<UTextBlock> KeyText;
	};

	// Layout helpers
	void BuildLayout();
	UWidget* BuildVideoPage();
	UWidget* BuildAudioPage();
	UWidget* BuildControlsPage();
	UTextBlock* MakeText(const FText& Text, int32 Size, const FLinearColor& Color = FLinearColor::White);
	UButton* MakeButton(const FText& Label, TFunction<void()> OnClicked, UTextBlock** OutLabel = nullptr, int32 FontSize = 20);
	void AddCycleRow(UVerticalBox* Page, const FText& Label, TFunction<void(int32)> OnStep, UTextBlock*& OutValueText);
	void AddSliderRow(UVerticalBox* Page, const FText& Label, float InitialValue, TFunction<void(float)> OnChanged);
	UStreetBrawlOptionsEventProxy* MakeProxy();

	// Tabs
	void SelectTab(int32 Index);
	void ShowNavigationHint();

	// Video
	void StepQuality(int32 Direction);
	void StepWindowMode(int32 Direction);
	void StepResolution(int32 Direction);
	void StepVSync(int32 Direction);
	void StepFrameRate(int32 Direction);
	void ApplyVideo();
	void RefreshVideoText();

	// Controls
	void BeginListening(int32 RowIndex);
	void StopListening();
	void ApplyRebind(const FKey& NewKey);
	void RefreshKeyText();
	FText DescribeMapping(const UInputMappingContext* Context, int32 MappingIndex) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStreetBrawlOptionsEventProxy>> Proxies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> FocusableButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<USlider>> FocusableSliders;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> TabButtons;

	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> PageSwitcher;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> QualityText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WindowModeText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResolutionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VSyncText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FrameRateText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	TArray<FKeyRow> KeyRows;
	int32 ListeningRow = INDEX_NONE;
	int32 CurrentTab = 0;
	TArray<FIntPoint> Resolutions;
	TSet<TWeakObjectPtr<UWidget>> FocusedLastTick;
	bool bStylesDirty = true;

	FButtonStyle NormalStyle;
	FButtonStyle FocusedStyle;
	FButtonStyle SelectedTabStyle;
};
