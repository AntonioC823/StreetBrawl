#include "StreetBrawlOptionsMenu.h"
#include "StreetBrawlSettings.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/KismetSystemLibrary.h"

#define LOCTEXT_NAMESPACE "StreetBrawlOptions"

namespace OptionsStyle
{
	const FLinearColor Accent(1.0f, 0.42f, 0.05f);
	const FLinearColor AccentDark(0.6f, 0.22f, 0.02f);
	const FLinearColor ButtonBase(0.06f, 0.06f, 0.07f);
	const FLinearColor Panel(0.02f, 0.02f, 0.025f, 0.97f);
	const FLinearColor Muted(0.6f, 0.6f, 0.62f);

	FButtonStyle MakeButtonStyle(const FLinearColor& Normal, const FLinearColor& Hovered, const FLinearColor& Pressed)
	{
		FButtonStyle Style;
		Style.SetNormal(FSlateRoundedBoxBrush(Normal, 6.0f));
		Style.SetHovered(FSlateRoundedBoxBrush(Hovered, 6.0f));
		Style.SetPressed(FSlateRoundedBoxBrush(Pressed, 6.0f));
		Style.SetDisabled(FSlateRoundedBoxBrush(Normal * 0.5f, 6.0f));
		Style.SetNormalPadding(FMargin(16.0f, 8.0f));
		Style.SetPressedPadding(FMargin(16.0f, 9.0f, 16.0f, 7.0f));
		return Style;
	}
}

UStreetBrawlOptionsMenu::UStreetBrawlOptionsMenu(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);

	auto AddContext = [this](const FText& Name, const TCHAR* Path, int32 PlayerIndex = INDEX_NONE)
	{
		FStreetBrawlRemappableContext& Entry = RemappableContexts.AddDefaulted_GetRef();
		Entry.DisplayName = Name;
		Entry.Context = TSoftObjectPtr<UInputMappingContext>(FSoftObjectPath(Path));
		Entry.PlayerIndex = PlayerIndex;
	};
	AddContext(LOCTEXT("P1Keyboard", "Player 1 - Keyboard"), TEXT("/Game/Input/IMC_P1_Keyboard.IMC_P1_Keyboard"));
	AddContext(LOCTEXT("P2Keyboard", "Player 2 - Keyboard"), TEXT("/Game/Input/IMC_P2_Keyboard.IMC_P2_Keyboard"));
	AddContext(LOCTEXT("P1Gamepad", "Player 1 - Gamepad"), TEXT("/Game/Input/IMC_Gamepad.IMC_Gamepad"));
	AddContext(LOCTEXT("P2Gamepad", "Player 2 - Gamepad"), TEXT("/Game/Input/IMC_P2_Gamepad.IMC_P2_Gamepad"));

	NormalStyle = OptionsStyle::MakeButtonStyle(OptionsStyle::ButtonBase, OptionsStyle::AccentDark, OptionsStyle::Accent);
	FocusedStyle = OptionsStyle::MakeButtonStyle(OptionsStyle::Accent, OptionsStyle::Accent, OptionsStyle::AccentDark);
	SelectedTabStyle = OptionsStyle::MakeButtonStyle(OptionsStyle::AccentDark, OptionsStyle::AccentDark, OptionsStyle::Accent);
}

void UStreetBrawlOptionsMenu::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// A Blueprint subclass with its own designer layout keeps that layout.
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
}

void UStreetBrawlOptionsMenu::NativeConstruct()
{
	Super::NativeConstruct();

	RefreshVideoText();
	RefreshKeyText();
	SelectTab(CurrentTab);

	if (TabButtons.Num() > 0)
	{
		TabButtons[0]->SetFocus();
	}
}

// Layout

UStreetBrawlOptionsEventProxy* UStreetBrawlOptionsMenu::MakeProxy()
{
	UStreetBrawlOptionsEventProxy* Proxy = NewObject<UStreetBrawlOptionsEventProxy>(this);
	Proxies.Add(Proxy);
	return Proxy;
}

UTextBlock* UStreetBrawlOptionsMenu::MakeText(const FText& Text, int32 Size, const FLinearColor& Color)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>();
	TextBlock->SetText(Text);
	TextBlock->SetColorAndOpacity(FSlateColor(Color));
	FSlateFontInfo Font = TextBlock->GetFont();
	Font.Size = Size;
	TextBlock->SetFont(Font);
	return TextBlock;
}

UButton* UStreetBrawlOptionsMenu::MakeButton(const FText& Label, TFunction<void()> OnClicked, UTextBlock** OutLabel, int32 FontSize)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	Button->SetStyle(NormalStyle);

	UTextBlock* LabelText = MakeText(Label, FontSize);
	LabelText->SetJustification(ETextJustify::Center);
	if (UButtonSlot* ButtonSlot = Cast<UButtonSlot>(Button->AddChild(LabelText)))
	{
		ButtonSlot->SetHorizontalAlignment(HAlign_Center);
		ButtonSlot->SetVerticalAlignment(VAlign_Center);
	}

	UStreetBrawlOptionsEventProxy* Proxy = MakeProxy();
	Proxy->OnClicked = MoveTemp(OnClicked);
	Button->OnClicked.AddDynamic(Proxy, &UStreetBrawlOptionsEventProxy::HandleClicked);

	FocusableButtons.Add(Button);
	if (OutLabel)
	{
		*OutLabel = LabelText;
	}
	return Button;
}

void UStreetBrawlOptionsMenu::BuildLayout()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;

	// Dim whatever is behind the menu.
	UBorder* Dim = WidgetTree->ConstructWidget<UBorder>();
	Dim->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	if (UOverlaySlot* DimSlot = Root->AddChildToOverlay(Dim))
	{
		DimSlot->SetHorizontalAlignment(HAlign_Fill);
		DimSlot->SetVerticalAlignment(VAlign_Fill);
	}

	USizeBox* PanelSize = WidgetTree->ConstructWidget<USizeBox>();
	PanelSize->SetWidthOverride(1000.0f);
	PanelSize->SetHeightOverride(720.0f);
	if (UOverlaySlot* PanelSlot = Root->AddChildToOverlay(PanelSize))
	{
		PanelSlot->SetHorizontalAlignment(HAlign_Center);
		PanelSlot->SetVerticalAlignment(VAlign_Center);
	}

	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrush(FSlateRoundedBoxBrush(OptionsStyle::Panel, 12.0f, OptionsStyle::Accent, 2.0f));
	Panel->SetPadding(FMargin(36.0f, 28.0f));
	PanelSize->AddChild(Panel);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Panel->SetContent(Column);

	// Title
	UTextBlock* Title = MakeText(LOCTEXT("Title", "OPTIONS"), 40, OptionsStyle::Accent);
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));

	// Tabs
	UHorizontalBox* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>();
	const FText TabNames[] = { LOCTEXT("TabVideo", "VIDEO"), LOCTEXT("TabAudio", "AUDIO"), LOCTEXT("TabControls", "CONTROLS") };
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(TabNames); ++Index)
	{
		UButton* Tab = MakeButton(TabNames[Index], [this, Index]() { SelectTab(Index); });
		TabButtons.Add(Tab);
		UHorizontalBoxSlot* TabSlot = Tabs->AddChildToHorizontalBox(Tab);
		TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TabSlot->SetPadding(FMargin(Index == 0 ? 0.0f : 6.0f, 0.0f, 0.0f, 0.0f));
	}
	Column->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));

	// Pages
	PageSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	PageSwitcher->AddChild(BuildVideoPage());
	PageSwitcher->AddChild(BuildAudioPage());
	PageSwitcher->AddChild(BuildControlsPage());
	Column->AddChildToVerticalBox(PageSwitcher)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// Footer
	UHorizontalBox* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
	HintText = MakeText(FText::GetEmpty(), 14, OptionsStyle::Muted);
	UHorizontalBoxSlot* HintSlot = Footer->AddChildToHorizontalBox(HintText);
	HintSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	HintSlot->SetVerticalAlignment(VAlign_Center);

	UButton* Back = MakeButton(LOCTEXT("Back", "BACK"), [this]() { CloseMenu(); });
	Footer->AddChildToHorizontalBox(Back);
	Column->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
}

void UStreetBrawlOptionsMenu::AddCycleRow(UVerticalBox* Page, const FText& Label, TFunction<void(int32)> OnStep, UTextBlock*& OutValueText)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(MakeText(Label, 20));
	LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	LabelSlot->SetVerticalAlignment(VAlign_Center);

	Row->AddChildToHorizontalBox(MakeButton(FText::FromString(TEXT("<")), [OnStep]() { OnStep(-1); }));

	USizeBox* ValueBox = WidgetTree->ConstructWidget<USizeBox>();
	ValueBox->SetWidthOverride(240.0f);
	OutValueText = MakeText(FText::GetEmpty(), 20, OptionsStyle::Accent);
	OutValueText->SetJustification(ETextJustify::Center);
	ValueBox->AddChild(OutValueText);
	Row->AddChildToHorizontalBox(ValueBox)->SetVerticalAlignment(VAlign_Center);

	Row->AddChildToHorizontalBox(MakeButton(FText::FromString(TEXT(">")), [OnStep]() { OnStep(1); }));

	Page->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 6.0f));
}

void UStreetBrawlOptionsMenu::AddSliderRow(UVerticalBox* Page, const FText& Label, float InitialValue, TFunction<void(float)> OnChanged)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>();
	LabelBox->SetWidthOverride(260.0f);
	LabelBox->AddChild(MakeText(Label, 20));
	Row->AddChildToHorizontalBox(LabelBox)->SetVerticalAlignment(VAlign_Center);

	// The default bar is ~2px, which can round to nothing at lower DPI scales, so use a thick rounded bar.
	FSliderStyle SliderStyle;
	const FSlateRoundedBoxBrush BarBrush(FLinearColor::White, 4.0f);
	const FSlateRoundedBoxBrush ThumbBrush(FLinearColor::White, 10.0f, FVector2f(20.0f, 20.0f));
	SliderStyle.SetNormalBarImage(BarBrush);
	SliderStyle.SetHoveredBarImage(BarBrush);
	SliderStyle.SetDisabledBarImage(BarBrush);
	SliderStyle.SetNormalThumbImage(ThumbBrush);
	SliderStyle.SetHoveredThumbImage(ThumbBrush);
	SliderStyle.SetDisabledThumbImage(ThumbBrush);
	SliderStyle.SetBarThickness(8.0f);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>();
	Slider->SetWidgetStyle(SliderStyle);
	Slider->SetMinValue(0.0f);
	Slider->SetMaxValue(1.0f);
	Slider->SetStepSize(0.05f);
	Slider->SetValue(InitialValue);
	Slider->SetSliderBarColor(FLinearColor(0.35f, 0.35f, 0.38f));
	Slider->SetSliderHandleColor(FLinearColor::White);
	FocusableSliders.Add(Slider);
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider);
	SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	USizeBox* PercentBox = WidgetTree->ConstructWidget<USizeBox>();
	PercentBox->SetWidthOverride(90.0f);
	UTextBlock* Percent = MakeText(FText::AsPercent(InitialValue), 20, OptionsStyle::Accent);
	Percent->SetJustification(ETextJustify::Right);
	PercentBox->AddChild(Percent);
	Row->AddChildToHorizontalBox(PercentBox)->SetVerticalAlignment(VAlign_Center);

	UStreetBrawlOptionsEventProxy* Proxy = MakeProxy();
	Proxy->OnValueChanged = [Percent, OnChanged](float Value)
	{
		Percent->SetText(FText::AsPercent(Value));
		OnChanged(Value);
	};
	Slider->OnValueChanged.AddDynamic(Proxy, &UStreetBrawlOptionsEventProxy::HandleValueChanged);

	Page->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 10.0f));
}

UWidget* UStreetBrawlOptionsMenu::BuildVideoPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();

	UTextBlock* Value = nullptr;
	AddCycleRow(Page, LOCTEXT("Quality", "Graphics Quality"), [this](int32 Dir) { StepQuality(Dir); }, Value);
	QualityText = Value;
	AddCycleRow(Page, LOCTEXT("WindowMode", "Window Mode"), [this](int32 Dir) { StepWindowMode(Dir); }, Value);
	WindowModeText = Value;
	AddCycleRow(Page, LOCTEXT("Resolution", "Resolution"), [this](int32 Dir) { StepResolution(Dir); }, Value);
	ResolutionText = Value;
	AddCycleRow(Page, LOCTEXT("VSync", "V-Sync"), [this](int32 Dir) { StepVSync(Dir); }, Value);
	VSyncText = Value;
	AddCycleRow(Page, LOCTEXT("FrameRate", "Frame Rate Limit"), [this](int32 Dir) { StepFrameRate(Dir); }, Value);
	FrameRateText = Value;

	return Page;
}

UWidget* UStreetBrawlOptionsMenu::BuildAudioPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return Page;
	}

	AddSliderRow(Page, LOCTEXT("Master", "Master Volume"), Settings->GetMasterVolume(), [Settings](float Value)
	{
		Settings->SetMasterVolume(Value);
	});
	AddSliderRow(Page, LOCTEXT("Music", "Music Volume"), Settings->GetMusicVolume(), [this, Settings](float Value)
	{
		Settings->SetMusicVolume(Value);
		Settings->ApplyAudioSettings(this);
	});
	AddSliderRow(Page, LOCTEXT("SFX", "Sound Effects Volume"), Settings->GetSFXVolume(), [this, Settings](float Value)
	{
		Settings->SetSFXVolume(Value);
		Settings->ApplyAudioSettings(this);
	});

	return Page;
}

UWidget* UStreetBrawlOptionsMenu::BuildControlsPage()
{
	UVerticalBox* Page = WidgetTree->ConstructWidget<UVerticalBox>();
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Page->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	for (const FStreetBrawlRemappableContext& Entry : RemappableContexts)
	{
		UInputMappingContext* Context = Entry.Context.LoadSynchronous();
		if (!Context)
		{
			continue;
		}

		UTextBlock* Header = MakeText(Entry.DisplayName, 24, OptionsStyle::Accent);
		if (UScrollBoxSlot* HeaderSlot = Cast<UScrollBoxSlot>(Scroll->AddChild(Header)))
		{
			HeaderSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 6.0f));
		}

		const TArray<FEnhancedActionKeyMapping>& Mappings = Context->GetMappings();
		for (int32 Index = 0; Index < Mappings.Num(); ++Index)
		{
			const FEnhancedActionKeyMapping& Mapping = Mappings[Index];
			// Sticks and mouse axes can't be swapped for a button press, so they aren't listed.
			if (!Mapping.Action || Mapping.Key.IsAnalog())
			{
				continue;
			}

			const int32 RowIndex = KeyRows.Num();
			FKeyRow& KeyRow = KeyRows.AddDefaulted_GetRef();
			KeyRow.Context = Context;
			KeyRow.MappingIndex = Index;
			KeyRow.PlayerIndex = Entry.PlayerIndex;
			KeyRow.bGamepad = Mapping.Key.IsGamepadKey();

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(MakeText(DescribeMapping(Context, Index), 18));
			LabelSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			LabelSlot->SetVerticalAlignment(VAlign_Center);

			USizeBox* KeyBox = WidgetTree->ConstructWidget<USizeBox>();
			KeyBox->SetWidthOverride(260.0f);
			UTextBlock* KeyLabel = nullptr;
			KeyBox->AddChild(MakeButton(FText::GetEmpty(), [this, RowIndex]() { BeginListening(RowIndex); }, &KeyLabel, 18));
			KeyRow.KeyText = KeyLabel;
			Row->AddChildToHorizontalBox(KeyBox);

			if (UScrollBoxSlot* RowSlot = Cast<UScrollBoxSlot>(Scroll->AddChild(Row)))
			{
				RowSlot->SetPadding(FMargin(0.0f, 3.0f, 12.0f, 3.0f));
			}
		}
	}

	UButton* Reset = MakeButton(LOCTEXT("ResetControls", "RESET CONTROLS TO DEFAULT"), [this]()
	{
		StopListening();
		if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
		{
			Settings->ResetAllKeys();
		}
		RefreshKeyText();
	});
	UVerticalBoxSlot* ResetSlot = Page->AddChildToVerticalBox(Reset);
	ResetSlot->SetPadding(FMargin(0.0f, 12.0f, 0.0f, 0.0f));
	ResetSlot->SetHorizontalAlignment(HAlign_Left);

	return Page;
}

// Tabs and focus

void UStreetBrawlOptionsMenu::SelectTab(int32 Index)
{
	if (!PageSwitcher)
	{
		return;
	}

	StopListening();
	CurrentTab = FMath::Clamp(Index, 0, PageSwitcher->GetNumWidgets() - 1);
	PageSwitcher->SetActiveWidgetIndex(CurrentTab);
	bStylesDirty = true;
}

void UStreetBrawlOptionsMenu::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// Buttons have no built-in focus look, so highlight whichever one the keyboard/gamepad is on.
	TSet<TWeakObjectPtr<UWidget>> FocusedNow;
	for (UButton* Button : FocusableButtons)
	{
		if (Button && Button->HasAnyUserFocus())
		{
			FocusedNow.Add(Button);
		}
	}
	for (USlider* Slider : FocusableSliders)
	{
		if (Slider && Slider->HasAnyUserFocus())
		{
			FocusedNow.Add(Slider);
		}
	}

	if (!bStylesDirty && FocusedNow.Num() == FocusedLastTick.Num() && FocusedNow.Includes(FocusedLastTick))
	{
		return;
	}

	for (UButton* Button : FocusableButtons)
	{
		const bool bSelectedTab = TabButtons.IsValidIndex(CurrentTab) && TabButtons[CurrentTab] == Button;
		const FButtonStyle& Style = FocusedNow.Contains(Button) ? FocusedStyle : (bSelectedTab ? SelectedTabStyle : NormalStyle);
		Button->SetStyle(Style);
	}
	for (USlider* Slider : FocusableSliders)
	{
		Slider->SetSliderHandleColor(FocusedNow.Contains(Slider) ? OptionsStyle::Accent : FLinearColor::White);
	}

	FocusedLastTick = MoveTemp(FocusedNow);
	bStylesDirty = false;
}

void UStreetBrawlOptionsMenu::ShowNavigationHint()
{
	if (HintText)
	{
		HintText->SetText(LOCTEXT("NavHint", "LB / RB: change tab     Esc / B: back"));
	}
}

FReply UStreetBrawlOptionsMenu::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	if (KeyRows.IsValidIndex(ListeningRow))
	{
		if (Key == EKeys::Escape)
		{
			StopListening();
		}
		else if (Key.IsGamepadKey() == KeyRows[ListeningRow].bGamepad && !Key.IsAnalog())
		{
			ApplyRebind(Key);
		}
		// Swallow everything while waiting so the key doesn't also move focus or press a button.
		return FReply::Handled();
	}

	if (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right)
	{
		CloseMenu();
		return FReply::Handled();
	}
	if (Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder)
	{
		const int32 NumTabs = TabButtons.Num();
		const int32 NewTab = (CurrentTab + (Key == EKeys::Gamepad_RightShoulder ? 1 : -1) + NumTabs) % FMath::Max(NumTabs, 1);
		SelectTab(NewTab);
		if (TabButtons.IsValidIndex(NewTab))
		{
			TabButtons[NewTab]->SetFocus();
		}
		return FReply::Handled();
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UStreetBrawlOptionsMenu::CloseMenu()
{
	StopListening();
	if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
	{
		Settings->SaveSettings();
	}
	RemoveFromParent();
	OnClosed.Broadcast();
}

// Video

void UStreetBrawlOptionsMenu::StepQuality(int32 Direction)
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return;
	}

	const int32 Current = Settings->GetOverallScalabilityLevel();
	const int32 Base = Current < 0 ? 3 : Current; // -1 means "custom"; start from Epic.
	Settings->SetOverallScalabilityLevel(FMath::Clamp(Base + (Current < 0 ? 0 : Direction), 0, 4));
	ApplyVideo();
}

void UStreetBrawlOptionsMenu::StepWindowMode(int32 Direction)
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return;
	}

	static const EWindowMode::Type Modes[] = { EWindowMode::Fullscreen, EWindowMode::WindowedFullscreen, EWindowMode::Windowed };
	int32 Index = 0;
	for (int32 i = 0; i < UE_ARRAY_COUNT(Modes); ++i)
	{
		if (Modes[i] == Settings->GetFullscreenMode())
		{
			Index = i;
		}
	}
	Index = (Index + Direction + UE_ARRAY_COUNT(Modes)) % UE_ARRAY_COUNT(Modes);
	Settings->SetFullscreenMode(Modes[Index]);
	ApplyVideo();
}

void UStreetBrawlOptionsMenu::StepResolution(int32 Direction)
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return;
	}

	if (Resolutions.Num() == 0)
	{
		UKismetSystemLibrary::GetSupportedFullscreenResolutions(Resolutions);
		if (Resolutions.Num() == 0)
		{
			Resolutions = { {1280, 720}, {1600, 900}, {1920, 1080}, {2560, 1440}, {3840, 2160} };
		}
	}

	const FIntPoint Current = Settings->GetScreenResolution();
	int32 Index = Resolutions.IndexOfByKey(Current);
	if (Index == INDEX_NONE)
	{
		Resolutions.Add(Current);
		Resolutions.Sort([](const FIntPoint& A, const FIntPoint& B) { return A.X * A.Y < B.X * B.Y; });
		Index = Resolutions.IndexOfByKey(Current);
	}

	Index = FMath::Clamp(Index + Direction, 0, Resolutions.Num() - 1);
	Settings->SetScreenResolution(Resolutions[Index]);
	ApplyVideo();
}

void UStreetBrawlOptionsMenu::StepVSync(int32 Direction)
{
	if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
	{
		Settings->SetVSyncEnabled(!Settings->IsVSyncEnabled());
		ApplyVideo();
	}
}

static const float GFrameRateOptions[] = { 30.0f, 60.0f, 120.0f, 144.0f, 240.0f, 0.0f };

void UStreetBrawlOptionsMenu::StepFrameRate(int32 Direction)
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return;
	}

	const int32 Count = UE_ARRAY_COUNT(GFrameRateOptions);
	int32 Index = Count - 1;
	for (int32 i = 0; i < Count; ++i)
	{
		if (FMath::IsNearlyEqual(GFrameRateOptions[i], Settings->GetFrameRateLimit()))
		{
			Index = i;
		}
	}
	Index = FMath::Clamp(Index + Direction, 0, Count - 1);
	Settings->SetFrameRateLimit(GFrameRateOptions[Index]);
	ApplyVideo();
}

void UStreetBrawlOptionsMenu::ApplyVideo()
{
	if (UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get())
	{
		Settings->ApplySettings(false); // Also saves to GameUserSettings.ini.
	}
	RefreshVideoText();
}

void UStreetBrawlOptionsMenu::RefreshVideoText()
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings || !QualityText)
	{
		return;
	}

	static const FText QualityNames[] = {
		LOCTEXT("Low", "Low"), LOCTEXT("Medium", "Medium"), LOCTEXT("High", "High"),
		LOCTEXT("Epic", "Epic"), LOCTEXT("Cinematic", "Cinematic") };
	const int32 Quality = Settings->GetOverallScalabilityLevel();
	QualityText->SetText(Quality >= 0 && Quality < UE_ARRAY_COUNT(QualityNames) ? QualityNames[Quality] : LOCTEXT("Custom", "Custom"));

	switch (Settings->GetFullscreenMode())
	{
	case EWindowMode::Fullscreen: WindowModeText->SetText(LOCTEXT("Fullscreen", "Fullscreen")); break;
	case EWindowMode::WindowedFullscreen: WindowModeText->SetText(LOCTEXT("Borderless", "Borderless")); break;
	default: WindowModeText->SetText(LOCTEXT("Windowed", "Windowed")); break;
	}

	const FIntPoint Resolution = Settings->GetScreenResolution();
	ResolutionText->SetText(FText::FromString(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y)));

	VSyncText->SetText(Settings->IsVSyncEnabled() ? LOCTEXT("On", "On") : LOCTEXT("Off", "Off"));

	const float Limit = Settings->GetFrameRateLimit();
	FrameRateText->SetText(Limit <= 0.0f ? LOCTEXT("Unlimited", "Unlimited") : FText::AsNumber(FMath::RoundToInt(Limit)));
}

// Controls

FText UStreetBrawlOptionsMenu::DescribeMapping(const UInputMappingContext* Context, int32 MappingIndex) const
{
	const FEnhancedActionKeyMapping& Mapping = Context->GetMappings()[MappingIndex];

	FString Name = Mapping.Action->GetName();
	Name.RemoveFromStart(TEXT("IA_P2_"));
	Name.RemoveFromStart(TEXT("IA_"));
	Name = FName::NameToDisplayString(Name, false);

	// Axis actions like Move use modifiers to turn each key into a direction.
	if (Mapping.Action->ValueType != EInputActionValueType::Boolean)
	{
		bool bNegate = false;
		bool bSwizzle = false;
		for (const UInputModifier* Modifier : Mapping.Modifiers)
		{
			bNegate |= Modifier && Modifier->IsA<UInputModifierNegate>();
			bSwizzle |= Modifier && Modifier->IsA<UInputModifierSwizzleAxis>();
		}
		const TCHAR* Direction = bSwizzle ? (bNegate ? TEXT("Down") : TEXT("Up")) : (bNegate ? TEXT("Left") : TEXT("Right"));
		Name = FString::Printf(TEXT("%s %s"), *Name, Direction);
	}

	// Number repeated entries, e.g. "Move Left" on both WASD and the arrow keys.
	int32 Earlier = 0;
	for (int32 Index = 0; Index < MappingIndex; ++Index)
	{
		const FEnhancedActionKeyMapping& Other = Context->GetMappings()[Index];
		if (Other.Action && !Other.Key.IsAnalog() && DescribeMapping(Context, Index).ToString() == Name)
		{
			++Earlier;
		}
	}
	if (Earlier > 0)
	{
		Name = FString::Printf(TEXT("%s (Alt %d)"), *Name, Earlier);
	}

	return FText::FromString(Name);
}

void UStreetBrawlOptionsMenu::BeginListening(int32 RowIndex)
{
	StopListening();
	if (!KeyRows.IsValidIndex(RowIndex))
	{
		return;
	}

	ListeningRow = RowIndex;
	if (UTextBlock* KeyText = KeyRows[RowIndex].KeyText.Get())
	{
		KeyText->SetText(LOCTEXT("PressKey", "Press a key..."));
	}
	if (HintText)
	{
		HintText->SetText(KeyRows[RowIndex].bGamepad
			? LOCTEXT("ListenGamepad", "Press a gamepad button.  Esc: cancel")
			: LOCTEXT("ListenKeyboard", "Press a keyboard key.  Esc: cancel"));
	}
}

void UStreetBrawlOptionsMenu::StopListening()
{
	if (ListeningRow != INDEX_NONE)
	{
		ListeningRow = INDEX_NONE;
		RefreshKeyText();
	}
	ShowNavigationHint();
}

void UStreetBrawlOptionsMenu::ApplyRebind(const FKey& NewKey)
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings || !KeyRows.IsValidIndex(ListeningRow))
	{
		return;
	}

	const FKeyRow& Target = KeyRows[ListeningRow];
	const FKey OldKey = Settings->GetBoundKey(Target.Context.Get(), Target.MappingIndex, Target.PlayerIndex);

	// If another action already uses this key on the same device, swap them. Both keyboard players
	// share one keyboard, but each player has their own gamepad, so gamepad swaps stay within one player.
	for (int32 Index = 0; Index < KeyRows.Num(); ++Index)
	{
		const FKeyRow& Other = KeyRows[Index];
		const bool bSameDevice = Other.bGamepad == Target.bGamepad && (!Target.bGamepad || Other.PlayerIndex == Target.PlayerIndex);
		if (Index != ListeningRow && bSameDevice
			&& Settings->GetBoundKey(Other.Context.Get(), Other.MappingIndex, Other.PlayerIndex) == NewKey)
		{
			Settings->RemapKey(Other.Context.Get(), Other.MappingIndex, OldKey, Other.PlayerIndex);
		}
	}

	Settings->RemapKey(Target.Context.Get(), Target.MappingIndex, NewKey, Target.PlayerIndex);
	StopListening();
	RefreshKeyText();
}

void UStreetBrawlOptionsMenu::RefreshKeyText()
{
	UStreetBrawlSettings* Settings = UStreetBrawlSettings::Get();
	if (!Settings)
	{
		return;
	}

	for (int32 Index = 0; Index < KeyRows.Num(); ++Index)
	{
		const FKeyRow& Row = KeyRows[Index];
		if (UTextBlock* KeyText = Row.KeyText.Get())
		{
			if (Index != ListeningRow)
			{
				KeyText->SetText(Settings->GetBoundKey(Row.Context.Get(), Row.MappingIndex, Row.PlayerIndex).GetDisplayName(false));
			}
		}
	}
}

#undef LOCTEXT_NAMESPACE
