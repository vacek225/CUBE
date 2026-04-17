#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KemVRWidgetInteractorComponent.generated.h"

class UEnhancedInputComponent;
class UInputAction;
class UMotionControllerComponent;
class UStaticMeshComponent;
class UWidgetInteractionComponent;

UCLASS(ClassGroup=(KemSUinVR), meta=(BlueprintSpawnableComponent))
class KEMSUINVR_API UKemVRWidgetInteractorComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UKemVRWidgetInteractorComponent();

    virtual void BeginPlay() override;
    virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    void EnsureInteractorComponents();
    void EnsureInputBindings();
    void RefreshMotionControllers();
    void UpdateLaserVisuals();
    void SetLaserEnabled(bool bEnabled);
    void ToggleLaser();
    void BeginWidgetInteraction();
    void EndWidgetInteraction();
    FVector GetTraceStart() const;
    FVector GetTraceDirection() const;
    bool IsLocalVRPawn() const;

    UFUNCTION()
    void HandleToggleLaser();

    UFUNCTION()
    void HandleInteractPressed();

    UFUNCTION()
    void HandleInteractReleased();

private:
    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> RightGripMotionController;

    UPROPERTY(Transient)
    TObjectPtr<UMotionControllerComponent> RightAimMotionController;

    UPROPERTY(Transient)
    TObjectPtr<UWidgetInteractionComponent> WidgetInteraction;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> LaserBeamVisual;

    UPROPERTY(Transient)
    TObjectPtr<UStaticMeshComponent> LaserCursorVisual;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> ToggleLaserAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> InteractPressedAction;

    UPROPERTY(Transient)
    TObjectPtr<UInputAction> InteractReleasedAction;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|VR UI")
    float LaserDistance = 2500.0f;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|VR UI")
    float LaserThickness = 1.2f;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|VR UI")
    float CursorScale = 0.035f;

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|VR UI")
    FVector BeamRelativeOffset = FVector(12.0f, 0.0f, 0.0f);

    UPROPERTY(EditAnywhere, Category = "KemSUinVR|VR UI")
    FRotator BeamRelativeRotation = FRotator::ZeroRotator;

    bool bLaserEnabled = false;
    bool bPointerPressed = false;
    bool bInputsBound = false;
};
