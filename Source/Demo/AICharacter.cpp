// AICharacter.cpp
#include "AICharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "NavigationSystem.h"

AAICharacter::AAICharacter()
{
    // Set this character to call Tick() every frame
    PrimaryActorTick.bCanEverTick = true;
}

void AAICharacter::BeginPlay()
{
    Super::BeginPlay();

    // Create the state machine
    StateMachine = NewObject<UStateMachine>(this);
    StateMachine->SetOwner(this);

    // Create states
    FollowPlayerState = NewObject<UFollowPlayerState>(this);
    WanderState = NewObject<UWanderState>(this);

    // Initialize the state machine with the wander state
    StateMachine->Initialize(WanderState);
}

void AAICharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Update the state machine
    if (StateMachine)
    {
        StateMachine->Update(DeltaTime);

        // Check if we need to change states
        bool isPlayerLooking = IsPlayerLookingAtMe();

        if (isPlayerLooking && StateMachine->GetCurrentState() == FollowPlayerState)
        {
            StateMachine->ChangeState(WanderState);
        }
        else if (!isPlayerLooking && StateMachine->GetCurrentState() == WanderState)
        {
            StateMachine->ChangeState(FollowPlayerState);
        }

        // Draw debug information
        if (bDrawDebugCone)
        {
            DrawDebugInfo();
        }
    }
}

void AAICharacter::DrawDebugInfo()
{
    // Draw a colored sphere above the character to indicate its state
    FColor StateColor;
    FString StateText;

    if (StateMachine->GetCurrentState() == FollowPlayerState)
    {
        StateColor = FColor::Red;  // Red for following
        StateText = "Following";
    }
    else if (StateMachine->GetCurrentState() == WanderState)
    {
        StateColor = FColor::Green;  // Green for wandering
        StateText = "Wandering";
    }
    else
    {
        StateColor = FColor::White;  // Default
        StateText = "Unknown";
    }

    // Draw a sphere above the character
    DrawDebugSphere(
        GetWorld(),
        GetActorLocation() + FVector(0, 0, 100),  // Position above the character
        20.0f,  // Radius
        8,      // Segments
        StateColor,
        false,  // Persistent lines
        0.0f,   // Lifetime
        0,      // Depth priority
        2.0f    // Thickness
    );

    // Draw the state text
    DrawDebugString(
        GetWorld(),
        GetActorLocation() + FVector(0, 0, 150),  // Position above the sphere
        StateText,
        nullptr,  // Actor
        StateColor,
        0.0f,     // Duration
        true,     // Draw shadow
        1.0f      // Font scale
    );

    // Draw additional state info
    APawn* PlayerPawn = GetPlayerPawn();
    if (PlayerPawn)
    {
        bool isPlayerFacingMe = IsPlayerLookingAtMe();
        FString FacingText = isPlayerFacingMe ? "Player sees me" : "Player doesn't see me";

        DrawDebugString(
            GetWorld(),
            GetActorLocation() + FVector(0, 0, 180),  // Position above the state text
            FacingText,
            nullptr,  // Actor
            isPlayerFacingMe ? FColor::Yellow : FColor::Purple,
            0.0f,     // Duration
            true,     // Draw shadow
            0.8f      // Font scale
        );
    }
}

bool AAICharacter::IsPlayerLookingAtMe()
{
    APawn* PlayerPawn = GetPlayerPawn();
    if (!PlayerPawn)
    {
        return false;
    }

    // Get player's forward vector
    FVector PlayerForward = PlayerPawn->GetActorForwardVector();
    FVector PlayerLocation = PlayerPawn->GetActorLocation();

    // Get direction from player to this character
    FVector DirectionToThis = (GetActorLocation() - PlayerLocation).GetSafeNormal();

    // Calculate dot product to determine if player is looking at this character
    float DotProduct = FVector::DotProduct(PlayerForward, DirectionToThis);

    // Distance to player
    float DistanceToPlayer = FVector::Dist(GetActorLocation(), PlayerLocation);

    // Draw debug visualization if enabled
    if (bDrawDebugCone)
    {
        // Draw player's forward direction as a line
        DrawDebugLine(
            GetWorld(),
            PlayerLocation,
            PlayerLocation + (PlayerForward * 300),
            FColor::Blue,
            false,
            0.0f,
            0,
            3.0f
        );

        // Draw a line from player to AI
        DrawDebugLine(
            GetWorld(),
            PlayerLocation,
            GetActorLocation(),
            DotProduct > 0 ? FColor::Yellow : FColor::Purple,
            false,
            0.0f,
            0,
            2.0f
        );

        // Draw a semicircle behind the player to represent the "follow zone"
        const int NumSegments = 12;
        const float Radius = 200.0f;
        FVector RightVector = FVector::CrossProduct(PlayerForward, FVector::UpVector);

        for (int i = 0; i < NumSegments; i++)
        {
            float Angle1 = FMath::DegreesToRadians(90 + (i * 180.0f / NumSegments));
            float Angle2 = FMath::DegreesToRadians(90 + ((i + 1) * 180.0f / NumSegments));

            FVector Start = PlayerLocation + (PlayerForward * -FMath::Cos(Angle1) * Radius) + (RightVector * FMath::Sin(Angle1) * Radius);
            FVector End = PlayerLocation + (PlayerForward * -FMath::Cos(Angle2) * Radius) + (RightVector * FMath::Sin(Angle2) * Radius);

            DrawDebugLine(
                GetWorld(),
                Start,
                End,
                FColor::Red,
                false,
                0.0f,
                0,
                2.0f
            );
        }
    }

    // Player is looking at this character if the dot product is positive (character is in front of player)
    // and within detection range
    return (DotProduct > 0) && (DistanceToPlayer <= DetectionRange);
}

APawn* AAICharacter::GetPlayerPawn() const
{
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        return PlayerController->GetPawn();
    }

    return nullptr;
}

FVector AAICharacter::GetRandomLocation()
{
    UNavigationSystemV1* NavSystem = UNavigationSystemV1::GetNavigationSystem(GetWorld());
    if (NavSystem)
    {
        FNavLocation RandomLocation;
        if (NavSystem->GetRandomReachablePointInRadius(GetActorLocation(), WanderDistance, RandomLocation))
        {
            return RandomLocation.Location;
        }
    }

    // Fallback to a random point around the current location
    float RandomX = FMath::RandRange(-WanderRadius, WanderRadius);
    float RandomY = FMath::RandRange(-WanderRadius, WanderRadius);

    return GetActorLocation() + FVector(RandomX, RandomY, 0.0f);
}

void AAICharacter::MoveToLocation(const FVector& TargetLocation)
{
    AAIController* AIController = Cast<AAIController>(GetController());
    if (AIController)
    {
        AIController->MoveToLocation(TargetLocation);
    }
}