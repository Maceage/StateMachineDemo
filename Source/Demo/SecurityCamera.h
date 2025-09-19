// SecurityCamera.h 
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StateMachine.h"
#include "Components/SpotLightComponent.h"
#include "SecurityCamera.generated.h"

/**
 * Security camera that turns by default, changes to red light and follows player when detected
 */
UCLASS()
class DEMO_API ASecurityCamera : public AActor
{
    GENERATED_BODY()

public:
    ASecurityCamera();

    // Called every frame
    virtual void Tick(float DeltaTime) override;

    // Called when the game starts or when spawned
    virtual void BeginPlay() override;

    // Check if camera can see the player
    UFUNCTION(BlueprintCallable, Category = "Camera")
    bool CanSeePlayer();

    // Get player character
    UFUNCTION(BlueprintCallable, Category = "Camera")
    APawn* GetPlayerPawn() const;

    // Set light color
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void SetLightColor(const FLinearColor& Color);

    // Rotate camera to look at a position
    UFUNCTION(BlueprintCallable, Category = "Camera")
    void LookAtPosition(const FVector& Position);

    // Components
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* CameraBody;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    UStaticMeshComponent* CameraHead;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
    USpotLightComponent* SpotLight;

    // Configuration
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float DetectionRange = 1500.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float FieldOfView = 60.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float RotationSpeed = 30.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    float MaxRotationAngle = 90.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    FLinearColor DefaultLightColor = FLinearColor(0.0f, 1.0f, 0.0f, 1.0f); // Green

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
    FLinearColor AlertLightColor = FLinearColor(1.0f, 0.0f, 0.0f, 1.0f); // Red

    // Debug visualization
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Debug")
    bool bDrawDebugCone = true;

private:
    // The state machine that controls this camera's behavior
    UPROPERTY()
    UStateMachine* StateMachine;

    // States for this camera
    UPROPERTY()
    UState* PatrolState;

    UPROPERTY()
    UState* AlertState;
};

/**
 * State for patrolling (rotating back and forth)
 */
UCLASS()
class DEMO_API UPatrolState : public UState
{
    GENERATED_BODY()

public:
    virtual void EnterState_Implementation(UStateMachine* StateMachine) override;
    virtual void UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime) override;
    virtual void ExitState_Implementation(UStateMachine* StateMachine) override;

private:
    float CurrentRotation = 0.0f;
    float RotationDirection = 1.0f; // 1 for clockwise, -1 for counter-clockwise
};

/**
 * State for alerting and following the player
 */
UCLASS()
class DEMO_API UAlertState : public UState
{
    GENERATED_BODY()

public:
    virtual void EnterState_Implementation(UStateMachine* StateMachine) override;
    virtual void UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime) override;
    virtual void ExitState_Implementation(UStateMachine* StateMachine) override;
};