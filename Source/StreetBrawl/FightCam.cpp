#include "FightCam.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

AFightCam::AFightCam()
{
    PrimaryActorTick.bCanEverTick = true;
}

// Ignore height differences when calculating zoom.
float AFightCam::CalculateCameraDistance(
    const FVector& Player1Position,
    const FVector& Player2Position) const
{
    const float HorizontalSeparation =
        FVector::Dist2D(Player1Position, Player2Position);

    return FMath::Min(
        MaxDistance,
        FMath::Max(MinDistance, BaseDistance + HorizontalSeparation * ZoomMultiplier)
    );
}

void AFightCam::BeginPlay()
{
    Super::BeginPlay();

    if (!IsValid(Player1.Get()) || !IsValid(Player2.Get()))
    {
        return;
    }

    const FVector Player1Position = Player1->GetActorLocation();
    const FVector Player2Position = Player2->GetActorLocation();

    FVector BetweenFighters = Player2Position - Player1Position;
    BetweenFighters.Z = 0.0f;

    // Check which fighter starts on the left.
    const float ScreenSeparation = FVector::DotProduct(
        BetweenFighters,
        GetActorRightVector().GetSafeNormal2D()
    );

    if (FMath::Abs(ScreenSeparation) > 15.0f)
    {
        bPlayer1LeftSide = ScreenSeparation > 0.0f;
    }

    // Start centered so the camera does not jump into place.
    CurrentCameraCenter =
        ((Player1Position + Player2Position) * 0.5f) +
        FVector(0.0f, 0.0f, HeightOffset);

    CurrentCameraDistance =
        CalculateCameraDistance(Player1Position, Player2Position);
}

void AFightCam::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (!IsValid(Player1.Get()) || !IsValid(Player2.Get()))
    {
        return;
    }

    const FVector Player1Position = Player1->GetActorLocation();
    const FVector Player2Position = Player2->GetActorLocation();

    const FVector FighterMidpoint = (Player1Position + Player2Position) * 0.5f;
    const float TargetCameraDistance =
        CalculateCameraDistance(Player1Position, Player2Position);

    FVector BetweenFighters = Player2Position - Player1Position;
    BetweenFighters.Z = 0.0f;
    const ACharacter* Character1 = Cast<ACharacter>(Player1.Get());
    const ACharacter* Character2 = Cast<ACharacter>(Player2.Get());

    const bool bAnyAirborne =
        (Character1 &&
            Character1->GetCharacterMovement()->IsFalling()) ||
        (Character2 &&
            Character2->GetCharacterMovement()->IsFalling());

    // Compare fighter positions using the camera angle at takeoff.
    if (bAnyAirborne && !bWasAirborne)
    {
        CameraRightAtJumpStart =
            GetActorRightVector().GetSafeNormal2D();

        ScreenSeparationAtJumpStart = FVector::DotProduct(
            BetweenFighters,
            CameraRightAtJumpStart
        );
    }

    if (!bAnyAirborne && bWasAirborne)
    {
        const float ScreenSeparationAtLanding = FVector::DotProduct(
            BetweenFighters,
            CameraRightAtJumpStart
        );

        constexpr float SideSwitchTolerance = 15.0f;

        const bool bClearlySeparated =
            FMath::Abs(ScreenSeparationAtJumpStart) > SideSwitchTolerance &&
            FMath::Abs(ScreenSeparationAtLanding) > SideSwitchTolerance;

        // A sign change means the fighters switched sides.
        if (bClearlySeparated &&
            ScreenSeparationAtJumpStart * ScreenSeparationAtLanding < 0.0f)
        {
            bPlayer1LeftSide = ScreenSeparationAtLanding > 0.0f;
        }
    }
    if (bAnyAirborne || bWasAirborne)
    {
        bIsRecentering = false;
        TimeOutsideDeadZone = 0.0f;
    }

    bWasAirborne = bAnyAirborne;
    FRotator CameraRotation = GetActorRotation();

    if (!bAnyAirborne &&
        BetweenFighters.SizeSquared() > 100.0f)
    {
        const FVector DirectionBetweenFighters =
            BetweenFighters.GetSafeNormal();

        // A side view keeps both fighters at roughly equal depth.
        FVector DesiredCameraForward = FVector::CrossProduct(
            DirectionBetweenFighters,
            FVector::UpVector
        );

        if (!bPlayer1LeftSide)
        {
            DesiredCameraForward *= -1.0f;
        }

        const float DesiredYaw = DesiredCameraForward.Rotation().Yaw;

        const float YawError = FMath::Abs(
            FMath::FindDeltaAngleDegrees(
                CameraRotation.Yaw,
                DesiredYaw
            )
        );

        if (!bIsRecentering)
        {
            if (YawError > RotationDeadZone)
            {
                TimeOutsideDeadZone += DeltaTime;

                if (TimeOutsideDeadZone >= RecenterDelay)
                {
                    bIsRecentering = true;
                }
            }
            else
            {
                TimeOutsideDeadZone = 0.0f;
            }
        }

        if (bIsRecentering)
        {
            const FRotator TargetRotation(
                CameraRotation.Pitch,
                DesiredYaw,
                CameraRotation.Roll
            );

            CameraRotation = FMath::RInterpTo(
                CameraRotation,
                TargetRotation,
                DeltaTime,
                RotationSmoothSpeed
            );

            const float RemainingYawError = FMath::Abs(
                FMath::FindDeltaAngleDegrees(
                    CameraRotation.Yaw,
                    DesiredYaw
                )
            );

            if (RemainingYawError <= 1.0f)
            {
                CameraRotation.Yaw = DesiredYaw;
                bIsRecentering = false;
                TimeOutsideDeadZone = 0.0f;
            }
        }
    }
    const FVector TargetCameraCenter =
        FighterMidpoint + FVector(0.0f, 0.0f, HeightOffset);

    CurrentCameraCenter = FMath::VInterpTo(
        CurrentCameraCenter,
        TargetCameraCenter,
        DeltaTime,
        SmoothSpeed
    );

    CurrentCameraDistance = FMath::FInterpTo(
        CurrentCameraDistance,
        TargetCameraDistance,
        DeltaTime,
        SmoothSpeed
    );
    SetActorRotation(CameraRotation);

    // Position the camera behind its center as it rotates.
    SetActorLocation(
        CurrentCameraCenter -
        CameraRotation.Vector() * CurrentCameraDistance
    );
}
