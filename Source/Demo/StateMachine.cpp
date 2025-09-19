// StateMachine.cpp
#include "StateMachine.h"

void UStateMachine::Initialize(UState* InInitialState)
{
    // Set the initial state and enter it
    if (InInitialState)
    {
        CurrentState = InInitialState;
        PreviousState = nullptr;
        CurrentState->EnterState(this);
    }
}

void UStateMachine::Update(float DeltaTime)
{
    // If we have a current state, update it
    if (CurrentState)
    {
        CurrentState->UpdateState(this, DeltaTime);
    }
}

void UStateMachine::ChangeState(UState* NewState)
{
    if (!NewState || NewState == CurrentState)
    {
        return;
    }

    // Exit the current state
    if (CurrentState)
    {
        CurrentState->ExitState(this);
    }

    // Store current state as previous
    PreviousState = CurrentState;

    // Set and enter the new state
    CurrentState = NewState;
    CurrentState->EnterState(this);
}

void UState::EnterState_Implementation(UStateMachine* StateMachine)
{
    // Base implementation does nothing - override in derived classes
}

void UState::UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime)
{
    // Base implementation does nothing - override in derived classes
}

void UState::ExitState_Implementation(UStateMachine* StateMachine)
{
    // Base implementation does nothing - override in derived classes
}