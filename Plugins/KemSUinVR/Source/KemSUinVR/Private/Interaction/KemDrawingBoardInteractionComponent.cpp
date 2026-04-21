#include "Interaction/KemDrawingBoardInteractionComponent.h"

#include "Actors/KemDesktopCharacter.h"
#include "Actors/KemDrawingBoardActor.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "MotionControllerComponent.h"
#include "Engine/World.h"

namespace
{
const TCHAR* VRDrawPressedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Pressed.IA_Menu_Interact_Right_Pressed");
const TCHAR* VRDrawReleasedActionPath = TEXT("/Game/XRFramework/Input/Actions/IA_Menu_Interact_Right_Released.IA_Menu_Interact_Right_Released");
const TCHAR* VRMenuMappingContextPath = TEXT("/Game/XRFramework/Input/IMC_Menu.IMC_Menu");
const TCHAR* VRDefaultMappingContextPath = TEXT("/Game/XRFramework/Input/IMC_Default.IMC_Default");
const TCHAR* VRWeaponRightMappingContextPath = TEXT("/Game/XRFramework/Input/IMC_Weapon_Right.IMC_Weapon_Right");
const FString DesktopDrawerId(TEXT("Desktop"));
const FString VRDrawerId(TEXT("VRRight"));

FKey MakeInputKey(const TCHAR* KeyName)
{
    return FKey(FName(KeyName));
}

bool IsInputKeyActive(APlayerController* PlayerController, const FKey& Key)
{
    if (!PlayerController || !Key.IsValid())
    {
        return false;
    }

    return PlayerController->IsInputKeyDown(Key) || PlayerController->GetInputAnalogKeyState(Key) > 0.15f;
}

float GetInputKeyStrength(APlayerController* PlayerController, const FKey& Key)
{
    if (!PlayerController || !Key.IsValid())
    {
        return 0.0f;
    }

    return FMath::Max(
        PlayerController->IsInputKeyDown(Key) ? 1.0f : 0.0f,
        PlayerController->GetInputAnalogKeyState(Key));
}

bool IsFallbackVRDrawInputActive(APlayerController* PlayerController)
{
    static const FKey CandidateKeys[] = {
        MakeInputKey(TEXT("OculusTouch_Right_Trigger")),
        MakeInputKey(TEXT("OculusTouch_Right_Trigger_Axis")),
        MakeInputKey(TEXT("ValveIndex_Right_Trigger_Axis")),
        MakeInputKey(TEXT("Vive_Right_Trigger_Axis")),
        MakeInputKey(TEXT("MixedReality_Right_Trigger_Axis")),
        MakeInputKey(TEXT("Gamepad_RightTriggerAxis"))
    };

    for (const FKey& CandidateKey : CandidateKeys)
    {
        if (IsInputKeyActive(PlayerController, CandidateKey))
        {
            return true;
        }
    }

    return false;
}

float GetFallbackVRDrawInputStrength(APlayerController* PlayerController)
{
    static const FKey CandidateKeys[] = {
        MakeInputKey(TEXT("OculusTouch_Right_Trigger")),
        MakeInputKey(TEXT("OculusTouch_Right_Trigger_Axis")),
        MakeInputKey(TEXT("ValveIndex_Right_Trigger_Axis")),
        MakeInputKey(TEXT("Vive_Right_Trigger_Axis")),
        MakeInputKey(TEXT("MixedReality_Right_Trigger_Axis")),
        MakeInputKey(TEXT("Gamepad_RightTriggerAxis"))
    };

    float MaxStrength = 0.0f;
    for (const FKey& CandidateKey : CandidateKeys)
    {
        MaxStrength = FMath::Max(MaxStrength, GetInputKeyStrength(PlayerController, CandidateKey));
    }

    return MaxStrength;
}
}

UKemDrawingBoardInteractionComponent::UKemDrawingBoardInteractionComponent()
{
    PrimaryComponentTick.bCanEverTick = true;

    static ConstructorHelpers::FObjectFinder<UInputAction> DrawPressedActionAsset(VRDrawPressedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputAction> DrawReleasedActionAsset(VRDrawReleasedActionPath);
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> MenuMappingContextAsset(VRMenuMappingContextPath);
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextAsset(VRDefaultMappingContextPath);
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> WeaponRightMappingContextAsset(VRWeaponRightMappingContextPath);
    if (DrawPressedActionAsset.Succeeded())
    {
        VRDrawPressedAction = DrawPressedActionAsset.Object;
    }

    if (DrawReleasedActionAsset.Succeeded())
    {
        VRDrawReleasedAction = DrawReleasedActionAsset.Object;
    }

    if (MenuMappingContextAsset.Succeeded())
    {
        VRMenuMappingContext = MenuMappingContextAsset.Object;
    }

    if (DefaultMappingContextAsset.Succeeded())
    {
        VRDefaultMappingContext = DefaultMappingContextAsset.Object;
    }

    if (WeaponRightMappingContextAsset.Succeeded())
    {
        VRWeaponRightMappingContext = WeaponRightMappingContextAsset.Object;
    }
}

void UKemDrawingBoardInteractionComponent::BeginPlay()
{
    Super::BeginPlay();
    RefreshMotionControllers();
    EnsureInputBindings();
    ResolveVRDrawInputKey();
}

void UKemDrawingBoardInteractionComponent::TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (!IsLocalPawn())
    {
        SetActiveBoard(nullptr, DesktopDrawerId);
        SetActiveBoard(nullptr, VRDrawerId);
        return;
    }

    EnsureInputBindings();
    ResolveVRDrawInputKey();
    RefreshMotionControllers();
    UpdateDesktopDrawing();
    UpdateVRDrawing();
}

void UKemDrawingBoardInteractionComponent::EnsureInputBindings()
{
    if (bInputsBound)
    {
        return;
    }

    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
    UEnhancedInputComponent* EnhancedInput = PlayerController ? Cast<UEnhancedInputComponent>(PlayerController->InputComponent) : nullptr;
    if (!EnhancedInput || !VRDrawPressedAction)
    {
        return;
    }

    EnhancedInput->BindAction(VRDrawPressedAction, ETriggerEvent::Started, this, &UKemDrawingBoardInteractionComponent::HandleVRDrawPressed);

    if (VRDrawReleasedAction)
    {
        EnhancedInput->BindAction(VRDrawReleasedAction, ETriggerEvent::Started, this, &UKemDrawingBoardInteractionComponent::HandleVRDrawReleased);
        EnhancedInput->BindAction(VRDrawReleasedAction, ETriggerEvent::Triggered, this, &UKemDrawingBoardInteractionComponent::HandleVRDrawReleased);
    }

    bInputsBound = true;
}

void UKemDrawingBoardInteractionComponent::ResolveVRDrawInputKey()
{
    if (VRDrawInputKey.IsValid() || !VRDrawPressedAction)
    {
        return;
    }

    const TObjectPtr<UInputMappingContext> MappingContexts[] = {
        VRMenuMappingContext,
        VRDefaultMappingContext,
        VRWeaponRightMappingContext
    };

    for (const TObjectPtr<UInputMappingContext>& MappingContext : MappingContexts)
    {
        if (!MappingContext)
        {
            continue;
        }

        for (const FEnhancedActionKeyMapping& Mapping : MappingContext->GetMappings())
        {
            if (Mapping.Action == VRDrawPressedAction && Mapping.Key.IsValid())
            {
                VRDrawInputKey = Mapping.Key;
                UE_LOG(LogTemp, Log, TEXT("KemSUinVR: Drawing board VR input key resolved to %s."), *VRDrawInputKey.ToString());
                return;
            }
        }
    }
}

void UKemDrawingBoardInteractionComponent::RefreshMotionControllers()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn)
    {
        RightGripMotionController = nullptr;
        RightAimMotionController = nullptr;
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

    if (!RightAimMotionController)
    {
        RightAimMotionController = RightGripMotionController;
    }
}

void UKemDrawingBoardInteractionComponent::UpdateDesktopDrawing()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn || !OwnerPawn->IsA<AKemDesktopCharacter>())
    {
        SetActiveBoard(nullptr, DesktopDrawerId);
        bDesktopDrawDownLastFrame = false;
        return;
    }

    APlayerController* PlayerController = ResolvePlayerController();
    if (!PlayerController)
    {
        SetActiveBoard(nullptr, DesktopDrawerId);
        bDesktopDrawDownLastFrame = false;
        return;
    }

    const bool bDrawPressedNow = PlayerController->IsInputKeyDown(EKeys::LeftMouseButton);
    FHitResult Hit;
    FVector2D BoardUV = FVector2D::ZeroVector;
    AKemDrawingBoardActor* HitBoard = nullptr;
    const bool bHitBoard = TraceBoardFromCursorOrView(Hit) &&
        (HitBoard = Cast<AKemDrawingBoardActor>(Hit.GetActor())) &&
        HitBoard->ResolveHitToBoardUV(Hit, BoardUV);

    if (bDrawPressedNow && bHitBoard)
    {
        if (!bDesktopDrawDownLastFrame || ActiveDesktopBoard != HitBoard)
        {
            SetActiveBoard(HitBoard, DesktopDrawerId);
            HitBoard->StartDraw(DesktopDrawerId, BoardUV);
        }
        else
        {
            HitBoard->UpdateDraw(DesktopDrawerId, BoardUV);
        }
    }
    else if (!bDrawPressedNow && bDesktopDrawDownLastFrame)
    {
        SetActiveBoard(nullptr, DesktopDrawerId);
    }
    else if (bDrawPressedNow && !bHitBoard)
    {
        SetActiveBoard(nullptr, DesktopDrawerId);
    }

    bDesktopDrawDownLastFrame = bDrawPressedNow;
}

void UKemDrawingBoardInteractionComponent::UpdateVRDrawing()
{
    APawn* OwnerPawn = Cast<APawn>(GetOwner());
    if (!OwnerPawn || OwnerPawn->IsA<AKemDesktopCharacter>())
    {
        SetActiveBoard(nullptr, VRDrawerId);
        return;
    }

    APlayerController* PlayerController = ResolvePlayerController();
    const bool bDrawPressedNow = IsVRDrawInputActive(PlayerController);
    if (!bDrawPressedNow)
    {
        SetActiveBoard(nullptr, VRDrawerId);
        return;
    }

    const FVector TraceStart = GetVRTraceStart();
    const FVector TraceDirection = GetVRTraceDirection();

    FHitResult Hit;
    FVector2D BoardUV = FVector2D::ZeroVector;
    AKemDrawingBoardActor* HitBoard = nullptr;
    const bool bHitBoard = TraceBoardFromMotionController(Hit) &&
        (HitBoard = Cast<AKemDrawingBoardActor>(Hit.GetActor())) &&
        HitBoard->ResolveHitToBoardUV(Hit, BoardUV);

    if (!bHitBoard && ActiveVRBoard && ActiveVRBoard->ResolveRayToBoardUV(TraceStart, TraceDirection, BoardUV))
    {
        HitBoard = ActiveVRBoard;
    }

    if (HitBoard)
    {
        if (ActiveVRBoard != HitBoard)
        {
            SetActiveBoard(HitBoard, VRDrawerId);
            HitBoard->StartDraw(VRDrawerId, BoardUV);
        }
        else
        {
            HitBoard->UpdateDraw(VRDrawerId, BoardUV);
        }
    }
    else
    {
        // Do not stop the active draw session on a brief trace miss.
        // VR controller rays can flicker for a frame, and dropping the session
        // here turns a line into separate box stamps.
    }
}

bool UKemDrawingBoardInteractionComponent::IsVRDrawInputActive(APlayerController* PlayerController)
{
    (void)PlayerController;
    return bVRDrawPressed;
}

bool UKemDrawingBoardInteractionComponent::TraceBoardFromCursorOrView(FHitResult& OutHit) const
{
    APlayerController* PlayerController = ResolvePlayerController();
    UWorld* World = GetWorld();
    if (!PlayerController || !World)
    {
        return false;
    }

    FVector TraceStart = FVector::ZeroVector;
    FRotator ViewRotation = FRotator::ZeroRotator;
    PlayerController->GetPlayerViewPoint(TraceStart, ViewRotation);
    const FVector TraceDirection = ViewRotation.Vector();

    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(KemDrawingBoardDesktopTrace), true, GetOwner());
    return World->LineTraceSingleByChannel(OutHit, TraceStart, TraceStart + TraceDirection * DesktopTraceDistance, ECC_Visibility, QueryParams);
}

bool UKemDrawingBoardInteractionComponent::TraceBoardFromMotionController(FHitResult& OutHit) const
{
    UWorld* World = GetWorld();
    if (!World || (!RightAimMotionController && !RightGripMotionController))
    {
        return false;
    }

    const FVector TraceStart = GetVRTraceStart();
    const FVector TraceDirection = GetVRTraceDirection();
    const FVector TraceEnd = TraceStart + TraceDirection * VRTraceDistance;
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(KemDrawingBoardVRTrace), true, GetOwner());
    return World->LineTraceSingleByChannel(OutHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
}

FVector UKemDrawingBoardInteractionComponent::GetVRTraceStart() const
{
    if (RightGripMotionController)
    {
        return RightGripMotionController->GetComponentLocation() + RightGripMotionController->GetForwardVector() * VRTraceStartOffset;
    }

    return RightAimMotionController ? RightAimMotionController->GetComponentLocation() : FVector::ZeroVector;
}

FVector UKemDrawingBoardInteractionComponent::GetVRTraceDirection() const
{
    if (RightAimMotionController)
    {
        return RightAimMotionController->GetForwardVector().GetSafeNormal();
    }

    return RightGripMotionController ? RightGripMotionController->GetForwardVector().GetSafeNormal() : FVector::ForwardVector;
}

void UKemDrawingBoardInteractionComponent::HandleVRDrawPressed()
{
    bVRDrawPressed = true;
}

void UKemDrawingBoardInteractionComponent::HandleVRDrawReleased()
{
    bVRDrawPressed = false;
}

void UKemDrawingBoardInteractionComponent::SetActiveBoard(AKemDrawingBoardActor* NewBoard, const FString& DrawerId)
{
    if (DrawerId == DesktopDrawerId)
    {
        AKemDrawingBoardActor* PreviousBoard = ActiveDesktopBoard;
        if (PreviousBoard && PreviousBoard != NewBoard)
        {
            PreviousBoard->StopDraw(DrawerId);
        }

        ActiveDesktopBoard = NewBoard;
        if (!NewBoard && PreviousBoard)
        {
            PreviousBoard->StopDraw(DrawerId);
        }
        return;
    }

    AKemDrawingBoardActor* PreviousBoard = ActiveVRBoard;
    if (PreviousBoard && PreviousBoard != NewBoard)
    {
        PreviousBoard->StopDraw(DrawerId);
    }

    ActiveVRBoard = NewBoard;
    if (!NewBoard && PreviousBoard)
    {
        PreviousBoard->StopDraw(DrawerId);
    }
}

bool UKemDrawingBoardInteractionComponent::IsLocalPawn() const
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    return OwnerPawn && OwnerPawn->IsLocallyControlled();
}

APlayerController* UKemDrawingBoardInteractionComponent::ResolvePlayerController() const
{
    const APawn* OwnerPawn = Cast<APawn>(GetOwner());
    return OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
}
