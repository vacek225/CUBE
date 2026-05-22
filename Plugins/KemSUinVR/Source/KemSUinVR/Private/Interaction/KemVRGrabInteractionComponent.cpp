#include "Interaction/KemVRGrabInteractionComponent.h"

#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "MotionControllerComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const TCHAR* LeftGrabPressedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Left_Pressed.IA_Grab_Left_Pressed");
const TCHAR* LeftGrabReleasedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Left_Released.IA_Grab_Left_Released");
const TCHAR* RightGrabPressedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Right_Pressed.IA_Grab_Right_Pressed");
const TCHAR* RightGrabReleasedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Grab_Right_Released.IA_Grab_Right_Released");
}

UKemVRGrabInteractionComponent::UKemVRGrabInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UInputAction> LeftGrabPressedActionAsset(LeftGrabPressedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> LeftGrabReleasedActionAsset(LeftGrabReleasedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> RightGrabPressedActionAsset(RightGrabPressedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> RightGrabReleasedActionAsset(RightGrabReleasedActionPath);

    if (LeftGrabPressedActionAsset.Succeeded())
    {
        LeftGrabPressedAction = LeftGrabPressedActionAsset.Object;
    }

    if (LeftGrabReleasedActionAsset.Succeeded())
    {
        LeftGrabReleasedAction = LeftGrabReleasedActionAsset.Object;
    }

    if (RightGrabPressedActionAsset.Succeeded())
    {
        RightGrabPressedAction = RightGrabPressedActionAsset.Object;
    }

    if (RightGrabReleasedActionAsset.Succeeded())
    {
        RightGrabReleasedAction = RightGrabReleasedActionAsset.Object;
    }
}

void UKemVRGrabInteractionComponent::BeginPlay()
{
    Super::BeginPlay();
    RefreshMotionControllers();
}

void UKemVRGrabInteractionComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!IsLocalVRPawn())
    {
        ReleaseHand(EKemGrabHand::Left);
        ReleaseHand(EKemGrabHand::Right);
        return;
    }

    EnsureInputBindings();
    RefreshMotionControllers();
}

void UKemVRGrabInteractionComponent::EnsureInputBindings()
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

    if (LeftGrabPressedAction)
    {
        EnhancedInput->BindAction(LeftGrabPressedAction, ETriggerEvent::Started, this, &UKemVRGrabInteractionComponent::HandleLeftGrabPressed);
        EnhancedInput->BindAction(LeftGrabPressedAction, ETriggerEvent::Completed, this, &UKemVRGrabInteractionComponent::HandleLeftGrabReleased);
        EnhancedInput->BindAction(LeftGrabPressedAction, ETriggerEvent::Canceled, this, &UKemVRGrabInteractionComponent::HandleLeftGrabReleased);
    }

    if (LeftGrabReleasedAction)
    {
        EnhancedInput->BindAction(LeftGrabReleasedAction, ETriggerEvent::Started, this, &UKemVRGrabInteractionComponent::HandleLeftGrabReleased);
        EnhancedInput->BindAction(LeftGrabReleasedAction, ETriggerEvent::Triggered, this, &UKemVRGrabInteractionComponent::HandleLeftGrabReleased);
    }

    if (RightGrabPressedAction)
    {
        EnhancedInput->BindAction(RightGrabPressedAction, ETriggerEvent::Started, this, &UKemVRGrabInteractionComponent::HandleRightGrabPressed);
        EnhancedInput->BindAction(RightGrabPressedAction, ETriggerEvent::Completed, this, &UKemVRGrabInteractionComponent::HandleRightGrabReleased);
        EnhancedInput->BindAction(RightGrabPressedAction, ETriggerEvent::Canceled, this, &UKemVRGrabInteractionComponent::HandleRightGrabReleased);
    }

    if (RightGrabReleasedAction)
    {
        EnhancedInput->BindAction(RightGrabReleasedAction, ETriggerEvent::Started, this, &UKemVRGrabInteractionComponent::HandleRightGrabReleased);
        EnhancedInput->BindAction(RightGrabReleasedAction, ETriggerEvent::Triggered, this, &UKemVRGrabInteractionComponent::HandleRightGrabReleased);
    }

    bInputsBound = true;
}

void UKemVRGrabInteractionComponent::RefreshMotionControllers()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn)
    {
        LeftGripMotionController = nullptr;
        LeftAimMotionController = nullptr;
        RightGripMotionController = nullptr;
        RightAimMotionController = nullptr;
        return;
    }

    TArray<UMotionControllerComponent*> MotionControllers;
    OwnerPawn->GetComponents<UMotionControllerComponent>(MotionControllers);

    LeftGripMotionController = nullptr;
    LeftAimMotionController = nullptr;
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
        const bool bIsLeftController = MotionSource.Contains(TEXT("Left")) || MotionSource.Contains(TEXT("left")) ||
            ComponentName.Contains(TEXT("Left")) || ComponentName.Contains(TEXT("left"));
        const bool bIsRightController = MotionSource.Contains(TEXT("Right")) || MotionSource.Contains(TEXT("right")) ||
            ComponentName.Contains(TEXT("Right")) || ComponentName.Contains(TEXT("right"));
        const bool bIsAimController = MotionSource.Contains(TEXT("Aim")) || MotionSource.Contains(TEXT("aim")) ||
            ComponentName.Contains(TEXT("Aim")) || ComponentName.Contains(TEXT("aim"));

        if (bIsLeftController)
        {
            if (bIsAimController)
            {
                LeftAimMotionController = MotionController;
            }
            else if (!LeftGripMotionController)
            {
                LeftGripMotionController = MotionController;
            }
        }
        else if (bIsRightController)
        {
            if (bIsAimController)
            {
                RightAimMotionController = MotionController;
            }
            else if (!RightGripMotionController)
            {
                RightGripMotionController = MotionController;
            }
        }
    }

    if (!LeftAimMotionController)
    {
        LeftAimMotionController = LeftGripMotionController;
    }

    if (!RightAimMotionController)
    {
        RightAimMotionController = RightGripMotionController;
    }
}

bool UKemVRGrabInteractionComponent::IsLocalVRPawn() const
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    return OwnerPawn && OwnerPawn->IsLocallyControlled();
}

USceneComponent* UKemVRGrabInteractionComponent::GetHandComponent(EKemGrabHand Hand) const
{
    if (Hand == EKemGrabHand::Left)
    {
        return LeftGripMotionController ? Cast<USceneComponent>(LeftGripMotionController.Get()) : Cast<USceneComponent>(LeftAimMotionController.Get());
    }

    return RightGripMotionController ? Cast<USceneComponent>(RightGripMotionController.Get()) : Cast<USceneComponent>(RightAimMotionController.Get());
}

UPrimitiveComponent* UKemVRGrabInteractionComponent::ResolveBestCandidateNearHand(const FVector& HandLocation) const
{
    UWorld* World = GetWorld();
    if (!World)
    {
        return nullptr;
    }

    TArray<FOverlapResult> OverlapResults;
    FCollisionObjectQueryParams ObjectQueryParams;
    ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldStatic);
    ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
    ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(KemVRGrabOverlap), false, GetOwner());
    const bool bHasOverlap = World->OverlapMultiByObjectType(
        OverlapResults,
        HandLocation,
        FQuat::Identity,
        ObjectQueryParams,
        FCollisionShape::MakeSphere(GrabRadius),
        QueryParams);

    if (!bHasOverlap)
    {
        return nullptr;
    }

    UPrimitiveComponent* BestCandidate = nullptr;
    float BestDistanceSquared = TNumericLimits<float>::Max();

    for (const FOverlapResult& OverlapResult : OverlapResults)
    {
        UPrimitiveComponent* PrimitiveComponent = OverlapResult.GetComponent();
        if (!PrimitiveComponent || !PrimitiveComponent->IsRegistered())
        {
            continue;
        }

        if (!IsComponentGrabbable(PrimitiveComponent))
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared(PrimitiveComponent->GetComponentLocation(), HandLocation);
        if (DistanceSquared < BestDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestCandidate = PrimitiveComponent;
        }
    }

    if (BestCandidate)
    {
        return BestCandidate;
    }

    // Fallback: some meshes in the level can have disabled collision after import.
    // For the target Apple mesh, allow distance-based pickup even without overlap.
    const float MaxDistanceSquared = FMath::Square(GrabRadius);
    for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
    {
        AStaticMeshActor* StaticMeshActor = *It;
        UStaticMeshComponent* StaticMeshComponent = StaticMeshActor ? StaticMeshActor->GetStaticMeshComponent() : nullptr;
        if (!StaticMeshComponent || !IsComponentGrabbable(StaticMeshComponent))
        {
            continue;
        }

        const float DistanceSquared = FVector::DistSquared(StaticMeshComponent->GetComponentLocation(), HandLocation);
        if (DistanceSquared < BestDistanceSquared && DistanceSquared <= MaxDistanceSquared)
        {
            BestDistanceSquared = DistanceSquared;
            BestCandidate = StaticMeshComponent;
        }
    }

    return BestCandidate;
}

bool UKemVRGrabInteractionComponent::IsComponentGrabbable(const UPrimitiveComponent* PrimitiveComponent) const
{
    if (!PrimitiveComponent)
    {
        return false;
    }

    const AActor* OwnerActor = PrimitiveComponent->GetOwner();
    if (OwnerActor && OwnerActor->ActorHasTag(GrabbableTag))
    {
        return true;
    }

    if (PrimitiveComponent->ComponentHasTag(GrabbableTag))
    {
        return true;
    }

    const UStaticMeshComponent* StaticMeshComponent = Cast<UStaticMeshComponent>(PrimitiveComponent);
    const UStaticMesh* StaticMesh = StaticMeshComponent ? StaticMeshComponent->GetStaticMesh() : nullptr;
    if (!StaticMesh)
    {
        return false;
    }

    const FString MeshPath = StaticMesh->GetPathName();
    return MeshPath.Equals(TargetStaticMeshPath, ESearchCase::IgnoreCase) ||
        MeshPath.Contains(TEXT("/Game/KUB/lobby/AppleLowPoly"), ESearchCase::IgnoreCase);
}

bool UKemVRGrabInteractionComponent::TryGrab(EKemGrabHand Hand)
{
    FGrabState& GrabState = GetGrabState(Hand);
    if (GrabState.HeldComponent.IsValid())
    {
        return true;
    }

    USceneComponent* HandComponent = GetHandComponent(Hand);
    if (!HandComponent)
    {
        return false;
    }

    UPrimitiveComponent* CandidateComponent = ResolveBestCandidateNearHand(HandComponent->GetComponentLocation());
    if (!CandidateComponent)
    {
        return false;
    }

    if (CandidateComponent == GetGrabState(Hand == EKemGrabHand::Left ? EKemGrabHand::Right : EKemGrabHand::Left).HeldComponent.Get())
    {
        ReleaseHand(Hand == EKemGrabHand::Left ? EKemGrabHand::Right : EKemGrabHand::Left);
    }

    GrabState.HeldComponent = CandidateComponent;
    GrabState.bWasSimulatingPhysics = CandidateComponent->IsSimulatingPhysics();
    GrabState.CollisionBeforeGrab = CandidateComponent->GetCollisionEnabled();

    CandidateComponent->SetMobility(EComponentMobility::Movable);
    if (GrabState.bWasSimulatingPhysics)
    {
        CandidateComponent->SetSimulatePhysics(false);
    }

    CandidateComponent->AttachToComponent(HandComponent, FAttachmentTransformRules::KeepWorldTransform);
    return true;
}

void UKemVRGrabInteractionComponent::ReleaseHand(EKemGrabHand Hand)
{
    FGrabState& GrabState = GetGrabState(Hand);
    UPrimitiveComponent* HeldComponent = GrabState.HeldComponent.Get();
    if (!HeldComponent)
    {
        GrabState = FGrabState();
        return;
    }

    HeldComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
    HeldComponent->SetCollisionEnabled(GrabState.CollisionBeforeGrab);

    if (GrabState.bWasSimulatingPhysics)
    {
        HeldComponent->SetSimulatePhysics(true);
    }

    GrabState = FGrabState();
}

UKemVRGrabInteractionComponent::FGrabState& UKemVRGrabInteractionComponent::GetGrabState(EKemGrabHand Hand)
{
    return Hand == EKemGrabHand::Left ? LeftGrabState : RightGrabState;
}

const UKemVRGrabInteractionComponent::FGrabState& UKemVRGrabInteractionComponent::GetGrabState(EKemGrabHand Hand) const
{
    return Hand == EKemGrabHand::Left ? LeftGrabState : RightGrabState;
}

void UKemVRGrabInteractionComponent::HandleLeftGrabPressed()
{
    TryGrab(EKemGrabHand::Left);
}

void UKemVRGrabInteractionComponent::HandleLeftGrabReleased()
{
    ReleaseHand(EKemGrabHand::Left);
}

void UKemVRGrabInteractionComponent::HandleRightGrabPressed()
{
    TryGrab(EKemGrabHand::Right);
}

void UKemVRGrabInteractionComponent::HandleRightGrabReleased()
{
    ReleaseHand(EKemGrabHand::Right);
}
