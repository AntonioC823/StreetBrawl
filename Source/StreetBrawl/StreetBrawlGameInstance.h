#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "StreetBrawlGameInstance.generated.h"

UCLASS()
class STREETBRAWL_API UStreetBrawlGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadWrite, EditAnywhere)
	FString SelectedStage;
};