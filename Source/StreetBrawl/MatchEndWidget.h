#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MatchEndWidget.generated.h"

class UButton;
class UTextBlock;

/**
 * Base class for the end-of-match screen. The layout is made in a Widget Blueprint (WBP_MatchEnd)
 * whose parent is this class. The widget names in the WBP must match the BindWidget names below exactly.
 */
UCLASS(Abstract)
class STREETBRAWL_API UMatchEndWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	// meta = (BindWidget): C++ grabs the widget with this exact name from the WBP.
	// The WBP won't compile until widgets with these names exist.
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> VictorText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RematchButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CharacterSelectButton;

private:
	// UFUNCTION() is required so the button's OnClicked event can call these
	UFUNCTION()
	void HandleRematchClicked();

	UFUNCTION()
	void HandleCharacterSelectClicked();

	void DisableButtons();
};