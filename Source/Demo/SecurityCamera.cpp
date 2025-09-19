// SecurityCamera.cpp
#include "SecurityCamera.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Character.h"
#include "DrawDebugHelpers.h"

ASecurityCamera::ASecurityCamera()
{
    // Set this actor to call Tick() every frame
    PrimaryActorTick.bCanEverTick = true;

    // Setup camera body (base)
    CameraBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CameraBody"));
	CameraBody->SetupAttachment(RootComponent);

    // Setup camera head (rotates)
    CameraHead = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CameraHead"));
    CameraHead->SetupAttachment(CameraBody);

    // Setup spot light
    SpotLight = CreateDefaultSubobject<USpotLightComponent>(TEXT("SpotLight"));
    SpotLight->SetupAttachment(CameraHead);
    SpotLight->SetLightColor(DefaultLightColor);
    SpotLight->SetOuterConeAngle(FieldOfView / 2.0f);
    SpotLight->SetAttenuationRadius(DetectionRange);
}

void ASecurityCamera::BeginPlay()
{
    Super::BeginPlay();

    // Create the state machine
    StateMachine = NewObject<UStateMachine>(this);
    StateMachine->SetOwner(this);

    // Create states
    PatrolState = NewObject<UPatrolState>(this);
    AlertState = NewObject<UAlertState>(this);

    // Initialize the state machine with patrol state
    StateMachine->Initialize(PatrolState);
}

void ASecurityCamera::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    // Update the state machine
    if (StateMachine)
    {
        StateMachine->Update(DeltaTime);

        // Check if we need to change states
        bool canSeePlayer = CanSeePlayer();

        if (canSeePlayer && StateMachine->GetCurrentState() == PatrolState)
        {
            StateMachine->ChangeState(AlertState);
        }
        else if (!canSeePlayer && StateMachine->GetCurrentState() == AlertState)
        {
            StateMachine->ChangeState(PatrolState);
        }
    }
}

bool ASecurityCamera::CanSeePlayer()
{
    APawn* PlayerPawn = GetPlayerPawn();
    if (!PlayerPawn)
    {
        return false;
    }

    // Get direction from camera to player
    FVector CameraLocation = CameraHead->GetComponentLocation();
    FVector CameraForward = CameraHead->GetForwardVector();
    FVector DirectionToPlayer = (PlayerPawn->GetActorLocation() - CameraLocation).GetSafeNormal();

    // Calculate dot product to determine if player is in camera's field of view
    float DotProduct = FVector::DotProduct(CameraForward, DirectionToPlayer);

    // Calculate the angle using the dot product
    float AngleRad = FMath::Acos(DotProduct);
    float AngleDeg = FMath::RadiansToDegrees(AngleRad);

    // Distance to player
    float DistanceToPlayer = FVector::Dist(CameraLocation, PlayerPawn->GetActorLocation());

    // Draw the vision cone regardless of whether the player is in it
    if (bDrawDebugCone)
    {
        DrawDebugCone(
            GetWorld(),
            CameraLocation,
            CameraForward,
            DetectionRange,
            FMath::DegreesToRadians(FieldOfView / 2.0f),
            FMath::DegreesToRadians(FieldOfView / 2.0f),
            12,  // Number of sides for the cone (higher = smoother)
            StateMachine->GetCurrentState() == AlertState ? FColor::Red : FColor::Green,
            false,  // Persistent lines
            0.0f,   // Life time (0 = just for this frame)
            0,      // Depth priority
            2.0f    // Thickness
        );
    }

    // Check if player is within field of view and range
    if (AngleDeg <= (FieldOfView / 2.0f) && DistanceToPlayer <= DetectionRange)
    {
        // Perform line trace to check for obstacles
        FHitResult HitResult;
        FCollisionQueryParams CollisionParams;
        CollisionParams.AddIgnoredActor(this);

        bool bHit = GetWorld()->LineTraceSingleByChannel(
            HitResult,
            CameraLocation,
            PlayerPawn->GetActorLocation(),
            ECC_Visibility,
            CollisionParams
        );

        if (bHit && HitResult.GetActor() != PlayerPawn)
        {
            return false;
        }

        // Debug visualization of line to player
        if (bDrawDebugCone)
        {
            DrawDebugLine(GetWorld(), CameraLocation, PlayerPawn->GetActorLocation(), FColor::Yellow, false, 0.0f, 0, 3.0f);
        }
        return true;
    }

    return false;
}

APawn* ASecurityCamera::GetPlayerPawn() const
{
    APlayerController* PlayerController = UGameplayStatics::GetPlayerController(GetWorld(), 0);
    if (PlayerController)
    {
        return PlayerController->GetPawn();
    }

    return nullptr;
}

void ASecurityCamera::SetLightColor(const FLinearColor& Color)
{
    if (SpotLight)
    {
        SpotLight->SetLightColor(Color);
    }
}

void ASecurityCamera::LookAtPosition(const FVector& Position)
{
    if (CameraHead)
    {
        FVector Direction = (Position - CameraHead->GetComponentLocation()).GetSafeNormal();
        FRotator NewRotation = Direction.Rotation();

        // Only update Yaw and Pitch, keep Roll as is
        FRotator CurrentRotation = CameraHead->GetComponentRotation();
        NewRotation.Roll = CurrentRotation.Roll;

        CameraHead->SetWorldRotation(NewRotation);
    }
}

// Patrol State Implementation
void UPatrolState::EnterState_Implementation(UStateMachine* StateMachine)
{
    UE_LOG(LogTemp, Warning, TEXT("Camera entering Patrol State"));

    ASecurityCamera* Camera = Cast<ASecurityCamera>(StateMachine->GetOwner());
    if (Camera)
    {
        // Set light color to default (green)
        Camera->SetLightColor(Camera->DefaultLightColor);
    }

    // Initialize patrol parameters
    CurrentRotation = 0.0f;
    RotationDirection = 1.0f;
}

void UPatrolState::UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime)
{
    ASecurityCamera* Camera = Cast<ASecurityCamera>(StateMachine->GetOwner());
    if (!Camera || !Camera->CameraHead)
    {
        return;
    }

    // Update the current rotation based on rotation speed and direction
    CurrentRotation += Camera->RotationSpeed * RotationDirection * DeltaTime;

    // Check if we've reached max rotation in either direction
    if (FMath::Abs(CurrentRotation) >= Camera->MaxRotationAngle)
    {
        // Clamp rotation to max angle
        CurrentRotation = FMath::Clamp(CurrentRotation, -Camera->MaxRotationAngle, Camera->MaxRotationAngle);

        // Reverse direction
        RotationDirection *= -1.0f;
    }

    // Apply rotation to camera head (only yaw)
    FRotator BaseRotation = Camera->GetActorRotation();
    FRotator NewRotation = FRotator(0.0f, BaseRotation.Yaw + CurrentRotation, 0.0f);
    Camera->CameraHead->SetWorldRotation(NewRotation);
}

void UPatrolState::ExitState_Implementation(UStateMachine* StateMachine)
{
    UE_LOG(LogTemp, Warning, TEXT("Camera exiting Patrol State"));
}

// Alert State Implementation
void UAlertState::EnterState_Implementation(UStateMachine* StateMachine)
{
    UE_LOG(LogTemp, Warning, TEXT("Camera entering Alert State"));

    ASecurityCamera* Camera = Cast<ASecurityCamera>(StateMachine->GetOwner());
    if (Camera)
    {
        // Set light color to alert (red)
        Camera->SetLightColor(Camera->AlertLightColor);
    }
}

void UAlertState::UpdateState_Implementation(UStateMachine* StateMachine, float DeltaTime)
{
    ASecurityCamera* Camera = Cast<ASecurityCamera>(StateMachine->GetOwner());
    if (!Camera)
    {
        return;
    }

    APawn* PlayerPawn = Camera->GetPlayerPawn();
    if (PlayerPawn)
    {
        // Look at the player
        Camera->LookAtPosition(PlayerPawn->GetActorLocation());
    }
}

void UAlertState::ExitState_Implementation(UStateMachine* StateMachine)
{
    UE_LOG(LogTemp, Warning, TEXT("Camera exiting Alert State"));
}