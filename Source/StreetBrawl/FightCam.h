#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "FightCam.generated.h"

UCLASS(
    AutoExpandCategories = ("Configure Camera"),
    meta = (PrioritizeCategories = "Configure Camera")
)
class STREETBRAWL_API AFightCam : public ACameraActor
{
    GENERATED_BODY()

// Search for "Configure Camera" in the Details panel to mess with these settings.
public:
    AFightCam();

    virtual void Tick(float DeltaTime) override;

    // Fighters
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, 
        Category = "Configure Camera", meta = (DisplayPriority = "1", ExposeOnSpawn = "true"))
	TObjectPtr<AActor> Player1 = nullptr;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, 
        Category = "Configure Camera", meta = (DisplayPriority = "2", ExposeOnSpawn = "true"))
	TObjectPtr<AActor> Player2 = nullptr;

    // Position and zoom
    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "3", ClampMin = "0.0"))
    float MinDistance = 250.0f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "4", ClampMin = "0.0"))
    float MaxDistance = 700.0f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "5", ClampMin = "0.0"))
    float BaseDistance = 200.0f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "6", ClampMin = "0.0"))
    float ZoomMultiplier = 0.5f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "7"))
    float HeightOffset = 20.0f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "8", ClampMin = "0.0"))
    float SmoothSpeed = 3.0f;

    // Camera rotation
    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "9",
            ClampMin = "0.0", ClampMax = "90.0"))
    float RotationDeadZone = 4.0f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "10", ClampMin = "0.0"))
    float RecenterDelay = 0.1f;

    UPROPERTY(EditAnywhere, Category = "Configure Camera",
        meta = (DisplayPriority = "11", ClampMin = "0.0"))
    float RotationSmoothSpeed = 7.0f;

protected:
    virtual void BeginPlay() override;

private:
    // Current tracking values
    FVector CurrentCameraCenter = FVector::ZeroVector;
    float CurrentCameraDistance = 0.0f;

    // Screen order and jump tracking
    bool bPlayer1LeftSide = true;
    bool bWasAirborne = false;

    FVector CameraRightAtJumpStart = FVector::RightVector;
    float ScreenSeparationAtJumpStart = 0.0f;

    // Rotation timing
    bool bIsRecentering = false;
    float TimeOutsideDeadZone = 0.0f;

    float CalculateCameraDistance(
        const FVector& Player1Position,
        const FVector& Player2Position) const;
};
