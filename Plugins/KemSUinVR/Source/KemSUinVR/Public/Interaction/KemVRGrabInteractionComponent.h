#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KemVRGrabInteractionComponent.generated.h"

class UInputAction;
class UMotionControllerComponent;
class UPrimitiveComponent;
class USceneComponent;

UCLASS(ClassGroup=(KemSUinVR), meta=(BlueprintSpawnableComponent))
class KEMSUINVR_API UKemVRGrabInteractionComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UKemVRGrabInteractionComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    enum class EKemGrabHand : uint8
    {
        Left,
        Right
    };

    struct FGrabState
    {
        TWeakObjectPtr<UPrimitiveComponent> HeldComponent;
        bool bWasSimulatingPhysics = false;
        ECollisionEnabled::Type CollisionBeforeGrab = ECollisionEnabled::NoCollision;
    };

    void EnsureInputBindings();
    void RefreshMotionControllers();
    bool IsLocalVRPawn() const;
    USceneComponent* GetHandComponent(EKemGrabHand Hand) const;
    UPrimitiveComponent* ResolveBestCandidateNearHand(const FVector& HandLocation) const;
    bool IsComponentGrabbable(const UPrimitiveComponent* PrimitiveComponent) const;
    bool TryGrab(EKemGrabHand Hand);
    void ReleaseHand(EKemGrabHand Hand);
    FGrabState& GetGrabState(EKemGrabHand Hand);
    const FGrabState& GetGrabState(EKemGrabHand Hand) const;

    UFUNCTION()
    void HandleLeftGrabPressed();

    UFUNCTION()
    void HandleLeftGrabReleased();

    UFUNCTION()
    void HandleRightGrabPressed();

    UFUNCTION()
    void HandleRightGrabReleased();

private:
    UPROPERTY(Transient)
    TObjectPtr<UInputAction> LeftGrabPressedAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> LeftGrabReleasedAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> RightGrabPressedAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> RightGrabReleasedAction;

    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> LeftGripMotionController;

    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> LeftAimMotionController;

    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> RightGripMotionController;

    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> RightAimMotionController;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|Grab")
    float GrabRadius = 22.0f;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|Grab")
    FName GrabbableTag = TEXT("Kem.Grabbable");

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|Grab")
    FString TargetStaticMeshPath = TEXT("/Game/KUB/lobby/AppleLowPoly.AppleLowPoly");

    bool bInputsBound = false;
    FGrabState LeftGrabState;
    FGrabState RightGrabState;
};
