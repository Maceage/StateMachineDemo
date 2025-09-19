// AICharacter.h
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "StateMachine.h"
#include "AIController.h"
#include "AICharacter.generated.h"

class APlayerController;
class APawn;

/**
 * AI Character that uses a state machine to control its behavior
 */
UCLASS()
class DEMO_API AAICharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AAICharacter();

    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // Check if the player is looking at this character
    UFUNCTION(BlueprintCallable, Category = "AI")
    bool IsPlayerLookingAtMe();

    // Get the player character
    UFUNCTION(BlueprintCallable, Category = "AI")
    APawn* GetPlayerPawn() const;

    // Get a random location to move to
    UFUNCTION(BlueprintCallable, Category = "AI")
    FVector GetRandomLocation();

    // Move to target
    UFUNCTION(BlueprintCallable, Category = "AI")
    void MoveToLocation(const FVector& TargetLocation);

    // Draw debug information about the character's state
    UFUNCTION(BlueprintCallable, Category = "Debug")
    void DrawDebugInfo();

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    float DetectionRange = 1000.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    float WanderRadius = 500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AI")
    float WanderDistance = 1000.0f;

    // Debug visualization
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
    bool bDrawDebugCone = true;

private:
    // The state machine that controls this character's behavior
    UPROPERTY()
    TObjectPtr<UStateMachine> StateMachine;

    // States for this character
    UPROPERTY()
    TObjectPtr<UState> FollowPlayerState;

    UPROPERTY()
    TObjectPtr<UState> WanderState;
};

/**
 * State for following the player
 */
UCLASS()
class DEMO_API UFollowPlayerState : public UState
{
    GENERATED_BODY()

public:
    virtual void EnterState_Implementation(UStateMachine* StateMachine) override
    {
        UE_LOG(LogTemp, Warning, TEXT("Entering Follow Player State"));
    }

    virtual void UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime) override
    {
        AAICharacter* AIChar = Cast<AAICharacter>(StateMachine->GetOwner());
        if (!AIChar) return;

        APawn* PlayerPawn = AIChar->GetPlayerPawn();
        if (PlayerPawn)
        {
            // Move toward the player
            AIChar->MoveToLocation(PlayerPawn->GetActorLocation());
        }
    }

    virtual void ExitState_Implementation(UStateMachine* StateMachine) override
    {
        UE_LOG(LogTemp, Warning, TEXT("Exiting Follow Player State"));

        // Stop moving when exiting
        AAIController* AIController = Cast<AAIController>(
            Cast<AAICharacter>(StateMachine->GetOwner())->GetController()
        );
        if (AIController)
        {
            AIController->StopMovement();
        }
    }
};


/**
 * State for wandering randomly
 */
UCLASS()
class DEMO_API UWanderState : public UState
{
    GENERATED_BODY()

public:
    virtual void EnterState_Implementation(UStateMachine* StateMachine) override
    {
        UE_LOG(LogTemp, Warning, TEXT("Entering Wander State"));

        AAICharacter* AIChar = Cast<AAICharacter>(StateMachine->GetOwner());
        if (!AIChar) return;

        // Get a random location and start moving there
        TargetLocation = AIChar->GetRandomLocation();
        TimeUntilNextWanderUpdate = WanderUpdateInterval;
        AIChar->MoveToLocation(TargetLocation);
    }

    virtual void UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime) override
    {
        TimeUntilNextWanderUpdate -= DeltaTime;

        // Time to pick a new random location?
        if (TimeUntilNextWanderUpdate <= 0.0f)
        {
            AAICharacter* AIChar = Cast<AAICharacter>(StateMachine->GetOwner());
            if (!AIChar) return;

            TargetLocation = AIChar->GetRandomLocation();
            TimeUntilNextWanderUpdate = WanderUpdateInterval;
            AIChar->MoveToLocation(TargetLocation);
        }
    }

private:
    FVector TargetLocation;
    float TimeUntilNextWanderUpdate;
    const float WanderUpdateInterval = 3.0f;
};
