// StateMachine.h
#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "StateMachine.generated.h"

// Forward declaration
class UState;

/**
 * Generic State Machine that can be used for AI characters and other entities.
 */
UCLASS(Blueprintable, BlueprintType)
class DEMO_API UStateMachine : public UObject
{
    GENERATED_BODY()

public:
    // Initialize with starting state
    void Initialize(UState* InInitialState);

    // Update current state (call every tick)
    void Update(float DeltaTime);

    // Change to a new state
    void ChangeState(UState* NewState);

    UState* GetCurrentState() const { return CurrentState; }
    UState* GetPreviousState() const { return PreviousState; }
    AActor* GetOwner() const { return Owner; }
    void SetOwner(AActor* NewOwner) { Owner = NewOwner; }

private:
    UPROPERTY()
    TObjectPtr<UState> CurrentState;

    UPROPERTY()
    TObjectPtr<UState> PreviousState;

    UPROPERTY()
    TObjectPtr<AActor> Owner;
};

/**
 * Base State class for the State Machine
 */
UCLASS(Blueprintable, BlueprintType, Abstract)
class DEMO_API UState : public UObject
{
    GENERATED_BODY()

public:
    // Called when entering this state
    UFUNCTION(BlueprintNativeEvent, Category = "State")
    void EnterState(UStateMachine* StateMachine);

    // Called every frame while in this state
    UFUNCTION(BlueprintNativeEvent, Category = "State")
    void UpdateState(UStateMachine* StateMachine, float DeltaTime);

    // Called when leaving this state
    UFUNCTION(BlueprintNativeEvent, Category = "State")
    void ExitState(UStateMachine* StateMachine);
};