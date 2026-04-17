#include "Interaction/KemVRWidgetInteractorComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/WidgetInteractionComponent.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "MotionControllerComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const TCHAR* ToggleLaserActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Right_Pressed.IA_Grab_Right_Pressed");
const TCHAR* InteractPressedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Pressed.IA_Menu_Interact_Right_Pressed");
const TCHAR* InteractReleasedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Released.IA_Menu_Interact_Right_Released");
const TCHAR* CubeMeshPath = TEXT("/Engine/BasicShapes/Cube.Cube");
const TCHAR* SphereMeshPath = TEXT("/Engine/BasicShapes/Sphere.Sphere");
}

UKemVRWidgetInteractorComponent::UKemVRWidgetInteractorComponent()
{
    PrimaryComponentTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UInputAction> ToggleLaserActionAsset(ToggleLaserActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> InteractPressedActionAsset(InteractPressedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> InteractReleasedActionAsset(InteractReleasedActionPath);

    if (ToggleLaserActionAsset.Succeeded())
    {
        ToggleLaserAction = ToggleLaserActionAsset.Object;
    }

    if (InteractPressedActionAsset.Succeeded())
    {
        InteractPressedAction = InteractPressedActionAsset.Object;
    }

    if (InteractReleasedActionAsset.Succeeded())
    {
        InteractReleasedAction = InteractReleasedActionAsset.Object;
    }
}

void UKemVRWidgetInteractorComponent::BeginPlay()
{
    Super::BeginPlay();

    EnsureInteractorComponents();
    RefreshMotionControllers();
    SetLaserEnabled(false);
}

void UKemVRWidgetInteractorComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!IsLocalVRPawn())
    {
        SetLaserEnabled(false);
        return;
    }

    EnsureInteractorComponents();
    EnsureInputBindings();
    RefreshMotionControllers();
    UpdateLaserVisuals();
}

void UKemVRWidgetInteractorComponent::EnsureInteractorComponents()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn)
    {
        return;
    }

    if (!WidgetInteraction)
    {
        WidgetInteraction = NewObject<UWidgetInteractionComponent>(OwnerPawn, TEXT("KemVRWidgetInteraction"));
        if (WidgetInteraction)
        {
            WidgetInteraction->SetupAttachment(OwnerPawn->GetRootComponent());
            WidgetInteraction->InteractionSource = EWidgetInteractionSource::World;
            WidgetInteraction->InteractionDistance = LaserDistance;
            WidgetInteraction->TraceChannel = ECC_Visibility;
            WidgetInteraction->bEnableHitTesting = true;
            WidgetInteraction->bShowDebug = false;
            WidgetInteraction->PointerIndex = 1;
            WidgetInteraction->RegisterComponent();
            OwnerPawn->AddInstanceComponent(WidgetInteraction);
        }
    }

    if (!LaserBeamVisual)
    {
        LaserBeamVisual = NewObject<UStaticMeshComponent>(OwnerPawn, TEXT("KemVRLaserBeam"));
        if (LaserBeamVisual)
        {
            LaserBeamVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            LaserBeamVisual->SetCastShadow(false);
            LaserBeamVisual->SetGenerateOverlapEvents(false);
            LaserBeamVisual->SetHiddenInGame(true);
            LaserBeamVisual->SetMobility(EComponentMobility::Movable);
            if (UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, CubeMeshPath))
            {
                LaserBeamVisual->SetStaticMesh(CubeMesh);
            }
            LaserBeamVisual->RegisterComponent();
            OwnerPawn->AddInstanceComponent(LaserBeamVisual);
        }
    }

    if (!LaserCursorVisual)
    {
        LaserCursorVisual = NewObject<UStaticMeshComponent>(OwnerPawn, TEXT("KemVRLaserCursor"));
        if (LaserCursorVisual)
        {
            LaserCursorVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            LaserCursorVisual->SetCastShadow(false);
            LaserCursorVisual->SetGenerateOverlapEvents(false);
            LaserCursorVisual->SetHiddenInGame(true);
            LaserCursorVisual->SetMobility(EComponentMobility::Movable);
            if (UStaticMesh* SphereMesh = LoadObject<UStaticMesh>(nullptr, SphereMeshPath))
            {
                LaserCursorVisual->SetStaticMesh(SphereMesh);
            }
            LaserCursorVisual->RegisterComponent();
            OwnerPawn->AddInstanceComponent(LaserCursorVisual);
        }
    }
}

void UKemVRWidgetInteractorComponent::EnsureInputBindings()
{
    if (bInputsBound)
    {
        return;
    }

    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
    UEnhancedInputComponent* EnhancedInput = PlayerController ? Cast<UEnhancedInputComponent>(PlayerController->InputComponent) : nullptr;
    if (!EnhancedInput)
    {
        return;
    }

    if (ToggleLaserAction)
    {
        EnhancedInput->BindAction(ToggleLaserAction, ETriggerEvent::Started, this, &UKemVRWidgetInteractorComponent::HandleToggleLaser);
    }

    if (InteractPressedAction)
    {
        EnhancedInput->BindAction(InteractPressedAction, ETriggerEvent::Started, this, &UKemVRWidgetInteractorComponent::HandleInteractPressed);
        EnhancedInput->BindAction(InteractPressedAction, ETriggerEvent::Completed, this, &UKemVRWidgetInteractorComponent::HandleInteractReleased);
        EnhancedInput->BindAction(InteractPressedAction, ETriggerEvent::Canceled, this, &UKemVRWidgetInteractorComponent::HandleInteractReleased);
    }

    if (InteractReleasedAction)
    {
        EnhancedInput->BindAction(InteractReleasedAction, ETriggerEvent::Started, this, &UKemVRWidgetInteractorComponent::HandleInteractReleased);
        EnhancedInput->BindAction(InteractReleasedAction, ETriggerEvent::Triggered, this, &UKemVRWidgetInteractorComponent::HandleInteractReleased);
    }

    bInputsBound = true;
}

void UKemVRWidgetInteractorComponent::RefreshMotionControllers()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn)
    {
        RightGripMotionController = nullptr;
        RightAimMotionController = nullptr;
        return;
    }

    if (RightGripMotionController && RightGripMotionController->IsRegistered() &&
        (!RightAimMotionController || RightAimMotionController->IsRegistered()))
    {
        return;
    }

    TArray<UMotionControllerComponent*> MotionControllers;
    OwnerPawn->GetComponents<UMotionControllerComponent>(MotionControllers);

    RightGripMotionController = nullptr;
    RightAimMotionController = nullptr;
    for (UMotionControllerComponent* MotionController : MotionControllers)
    {
        if (!MotionController)
        {
            continue;
        }

        const FString MotionSource = MotionController->MotionSource.ToString();
        const FString ComponentName = MotionController->GetName();
        const bool bIsRightController = MotionSource.Contains(TEXT("Right")) || MotionSource.Contains(TEXT("right")) ||
            ComponentName.Contains(TEXT("Right")) || ComponentName.Contains(TEXT("right"));
        if (!bIsRightController)
        {
            continue;
        }

        const bool bIsAimController = MotionSource.Contains(TEXT("Aim")) || MotionSource.Contains(TEXT("aim")) ||
            ComponentName.Contains(TEXT("Aim")) || ComponentName.Contains(TEXT("aim"));
        if (bIsAimController)
        {
            RightAimMotionController = MotionController;
        }
        else if (!RightGripMotionController)
        {
            RightGripMotionController = MotionController;
        }
    }

    if (!RightGripMotionController && MotionControllers.Num() > 0)
    {
        RightGripMotionController = MotionControllers.Last();
    }

    if (!RightAimMotionController)
    {
        RightAimMotionController = RightGripMotionController;
    }

    if (RightAimMotionController)
    {
        if (WidgetInteraction)
        {
            WidgetInteraction->AttachToComponent(RightAimMotionController, FAttachmentTransformRules::SnapToTargetIncludingScale);
            WidgetInteraction->SetRelativeLocation(FVector::ZeroVector);
            WidgetInteraction->SetRelativeRotation(FRotator::ZeroRotator);
        }
    }

    if (RightGripMotionController)
    {
        if (LaserBeamVisual)
        {
            LaserBeamVisual->AttachToComponent(RightGripMotionController, FAttachmentTransformRules::KeepRelativeTransform);
        }

        if (LaserCursorVisual)
        {
            LaserCursorVisual->AttachToComponent(RightGripMotionController, FAttachmentTransformRules::KeepWorldTransform);
        }
    }
}

void UKemVRWidgetInteractorComponent::UpdateLaserVisuals()
{
    if (!WidgetInteraction || !LaserBeamVisual || !LaserCursorVisual || !RightGripMotionController || !RightAimMotionController)
    {
        return;
    }

    WidgetInteraction->InteractionDistance = LaserDistance;

    if (!bLaserEnabled)
    {
        LaserBeamVisual->SetHiddenInGame(true);
        LaserCursorVisual->SetHiddenInGame(true);
        return;
    }

    const FVector TraceStart = GetTraceStart();
    const FVector TraceDirection = GetTraceDirection();
    const FVector TraceEnd = TraceStart + TraceDirection * LaserDistance;

    FHitResult HitResult;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(KemVRWidgetLaserTrace), true, GetOwner());
    const bool bHit = GetWorld() && GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);

    const FVector BeamEnd = bHit ? HitResult.ImpactPoint : TraceEnd;
    const float Distance = FVector::Distance(TraceStart, BeamEnd);
    const FVector MidPoint = TraceStart + TraceDirection * (Distance * 0.5f);

    LaserBeamVisual->SetHiddenInGame(false);
    LaserBeamVisual->SetWorldLocation(MidPoint);
    LaserBeamVisual->SetWorldRotation((BeamEnd - TraceStart).Rotation() + BeamRelativeRotation);
    LaserBeamVisual->SetWorldScale3D(FVector(Distance / 100.0f, LaserThickness / 100.0f, LaserThickness / 100.0f));

    LaserCursorVisual->SetHiddenInGame(!bHit);
    if (bHit)
    {
        LaserCursorVisual->SetWorldLocation(BeamEnd);
        LaserCursorVisual->SetWorldScale3D(FVector(CursorScale));
    }
}

void UKemVRWidgetInteractorComponent::SetLaserEnabled(bool bEnabled)
{
    bLaserEnabled = bEnabled;

    if (!bLaserEnabled)
    {
        EndWidgetInteraction();
    }

    if (LaserBeamVisual)
    {
        LaserBeamVisual->SetHiddenInGame(!bLaserEnabled);
    }

    if (LaserCursorVisual)
    {
        LaserCursorVisual->SetHiddenInGame(true);
    }
}

void UKemVRWidgetInteractorComponent::ToggleLaser()
{
    SetLaserEnabled(!bLaserEnabled);
}

void UKemVRWidgetInteractorComponent::BeginWidgetInteraction()
{
    if (!bLaserEnabled || !WidgetInteraction)
    {
        return;
    }

    if (bPointerPressed)
    {
        WidgetInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
        bPointerPressed = false;
    }

    WidgetInteraction->PressPointerKey(EKeys::LeftMouseButton);
    bPointerPressed = true;
}

void UKemVRWidgetInteractorComponent::EndWidgetInteraction()
{
    if (!WidgetInteraction || !bPointerPressed)
    {
        bPointerPressed = false;
        return;
    }

    WidgetInteraction->ReleasePointerKey(EKeys::LeftMouseButton);
    bPointerPressed = false;
}

FVector UKemVRWidgetInteractorComponent::GetTraceStart() const
{
    return RightGripMotionController
        ? RightGripMotionController->GetComponentLocation() + RightGripMotionController->GetForwardVector() * BeamRelativeOffset.X
        : FVector::ZeroVector;
}

FVector UKemVRWidgetInteractorComponent::GetTraceDirection() const
{
    return RightAimMotionController ? RightAimMotionController->GetForwardVector() : FVector::ForwardVector;
}

bool UKemVRWidgetInteractorComponent::IsLocalVRPawn() const
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    return OwnerPawn && OwnerPawn->IsLocallyControlled();
}

void UKemVRWidgetInteractorComponent::HandleToggleLaser()
{
    ToggleLaser();
}

void UKemVRWidgetInteractorComponent::HandleInteractPressed()
{
    BeginWidgetInteraction();
}

void UKemVRWidgetInteractorComponent::HandleInteractReleased()
{
    EndWidgetInteraction();
}
