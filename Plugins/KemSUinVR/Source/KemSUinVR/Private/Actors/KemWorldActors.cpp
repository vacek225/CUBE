#include "Actors/KemWorldActors.h"

#include "Actors/KemClassroomStateActor.h"
#include "Actors/KemDesktopCharacter.h"
#include "Actors/KemPlayerControlProxy.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/KemRoomSubsystem.h"
#include "Core/KemSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "GameFramework/Pawn.h"
#include "IHeadMountedDisplay.h"
#include "IXRTrackingSystem.h"
#include "UI/KemWidgets.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FName KemScreenResizeTag(TEXT("Kem.Screen.Resize"));
const FName KemScreenMoveTag(TEXT("Kem.Screen.Move"));
const FName KemScreenCloseTag(TEXT("Kem.Screen.Close"));
const FName KemScreenCopyTag(TEXT("Kem.Screen.Copy"));

void ConfigureInvisibleHandleTrigger(UBoxComponent* TriggerComponent)
{
    if (!TriggerComponent)
    {
        return;
    }

    TriggerComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    TriggerComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
    TriggerComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    TriggerComponent->SetGenerateOverlapEvents(false);
    TriggerComponent->SetHiddenInGame(true);
}

bool IsXRControlPathReady()
{
    IHeadMountedDisplay* HMDDevice = GEngine && GEngine->XRSystem.IsValid()
        ? GEngine->XRSystem->GetHMDDevice()
        : nullptr;
    const bool bHmdConnected = HMDDevice && HMDDevice->IsHMDConnected();
    const bool bHmdEnabled = HMDDevice && HMDDevice->IsHMDEnabled();
    const bool bStereoRenderingActive = GEngine && GEngine->IsStereoscopic3D();
    const bool bTrackedHMDPresent = GEngine && GEngine->XRSystem.IsValid()
        ? GEngine->XRSystem->CountTrackedDevices(EXRTrackedDeviceType::HeadMountedDisplay) > 0
        : false;
    const bool bHeadTrackingAllowed = GEngine && GEngine->XRSystem.IsValid() && GEngine->XRSystem->IsHeadTrackingAllowed();

    return bHmdConnected || bHmdEnabled || bStereoRenderingActive || bTrackedHMDPresent || bHeadTrackingAllowed;
}

float GetParticipantPanelHeightSetting()
{
    const UKemSUinVRSettings* Settings = GetDefault<UKemSUinVRSettings>();
    return Settings ? Settings->ParticipantPanelHeight : 220.0f;
}
}

AKemWidgetPanelActorBase::AKemWidgetPanelActorBase()
{
    PrimaryActorTick.bCanEverTick = true;

    SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
    RootComponent = SceneRoot;

    WidgetComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("WidgetComponent"));
    WidgetComponent->SetupAttachment(SceneRoot);
    WidgetComponent->SetWidgetSpace(EWidgetSpace::World);
    WidgetComponent->SetDrawAtDesiredSize(false);
    WidgetComponent->SetTwoSided(true);
    WidgetComponent->SetCollisionProfileName(TEXT("UI"));
    WidgetComponent->SetPivot(FVector2D(0.5f, 0.5f));
}

void AKemWidgetPanelActorBase::BeginPlay()
{
    Super::BeginPlay();
    WidgetComponent->InitWidget();
}

void AKemWidgetPanelActorBase::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    if (WidgetComponent)
    {
        WidgetComponent->InitWidget();
    }
}

void AKemWidgetPanelActorBase::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (bFaceLocalPlayer)
    {
        FaceFirstPlayer();
    }
}

void AKemWidgetPanelActorBase::FaceFirstPlayer()
{
    if (APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr)
    {
        FVector ViewLocation = FVector::ZeroVector;
        FRotator ViewRotation = FRotator::ZeroRotator;
        PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

        const FVector ToViewer = ViewLocation - GetActorLocation();
        SetActorRotation(ToViewer.Rotation());
    }
}

AKemHubActor::AKemHubActor()
{
    bFaceLocalPlayer = false;
    WidgetComponent->SetWidgetClass(UKemHubMenuWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(1100.0f, 1200.0f));
    SetActorScale3D(FVector(0.08f));
}

void AKemHubActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr;
    SetActorHiddenInGame(RoomSubsystem ? RoomSubsystem->GetCurrentRoomInfo().bIsInRoom : false);
}

AKemRoomCodeDisplayActor::AKemRoomCodeDisplayActor()
{
    bFaceLocalPlayer = false;
    WidgetComponent->SetWidgetClass(UKemRoomCodeWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(700.0f, 280.0f));
    SetActorScale3D(FVector(0.08f));
}

void AKemRoomCodeDisplayActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr)
    {
        SetActorHiddenInGame(!RoomSubsystem->IsHost());
    }
}

AKemTeacherControlPanelActor::AKemTeacherControlPanelActor()
{
    bFaceLocalPlayer = false;
    WidgetComponent->SetWidgetClass(UKemTeacherControlWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(900.0f, 1200.0f));
    SetActorScale3D(FVector(0.07f));
}

void AKemTeacherControlPanelActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr)
    {
        SetActorHiddenInGame(!RoomSubsystem->IsHost());
    }
}

AKemBrowserDeskActor::AKemBrowserDeskActor()
{
    bFaceLocalPlayer = false;
    DeskScreenGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_DeskScreen"));
    DeskScreenGroupRoot->SetupAttachment(SceneRoot);

    WidgetComponent->SetupAttachment(DeskScreenGroupRoot);
    WidgetComponent->SetWidgetClass(UKemBrowserDeskWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(1920.0f, 1080.0f));
    WidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));

    DeskScreenBackdropVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_DeskScreenBackdrop"));
    DeskScreenBackdropVisual->SetupAttachment(DeskScreenGroupRoot);
    DeskScreenBackdropVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    DeskScreenBackdropVisual->SetRelativeLocation(FVector(0.0f, 0.0f, -5.0f));
    DeskScreenBackdropVisual->SetRelativeScale3D(FVector(16.5f, 9.3f, 0.08f));

    DeskKeyboardGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_DeskKeyboard"));
    DeskKeyboardGroupRoot->SetupAttachment(SceneRoot);
    DeskKeyboardGroupRoot->SetRelativeLocation(FVector(0.0f, 115.0f, -24.0f));

    DeskKeyboardVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_DeskKeyboard"));
    DeskKeyboardVisual->SetupAttachment(DeskKeyboardGroupRoot);
    DeskKeyboardVisual->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    DeskKeyboardVisual->SetRelativeScale3D(FVector(7.5f, 2.7f, 0.2f));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        DeskScreenBackdropVisual->SetStaticMesh(CubeMesh.Object);
        DeskKeyboardVisual->SetStaticMesh(CubeMesh.Object);
    }

    SetActorScale3D(FVector(0.05f));
}

void AKemBrowserDeskActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr)
    {
        SetActorHiddenInGame(!RoomSubsystem->IsHost());
    }
}

AKemSharedLectureScreenActor::AKemSharedLectureScreenActor()
{
    bFaceLocalPlayer = false;
    LocalLectureScreenActorClass = AKemLocalLectureScreenActor::StaticClass();
    ScreenGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_Screen"));
    ScreenGroupRoot->SetupAttachment(SceneRoot);

    WidgetComponent->SetupAttachment(ScreenGroupRoot);
    WidgetComponent->SetWidgetClass(UKemLectureScreenWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(1600.0f, 1100.0f));
    WidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
    WidgetComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

    ScreenBackdropVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_ScreenBackdrop"));
    ScreenBackdropVisual->SetupAttachment(ScreenGroupRoot);
    ScreenBackdropVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ScreenBackdropVisual->SetRelativeLocation(FVector(0.0f, 0.0f, -4.0f));
    ScreenBackdropVisual->SetRelativeScale3D(FVector(13.5f, 9.0f, 0.08f));

    ControlsGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_Controls"));
    ControlsGroupRoot->SetupAttachment(SceneRoot);
    ControlsGroupRoot->SetRelativeLocation(FVector(0.0f, 0.0f, 56.0f));

    CopyHandleVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_CopyHandle"));
    CopyHandleVisual->SetupAttachment(ControlsGroupRoot);
    CopyHandleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CopyHandleVisual->SetRelativeLocation(FVector(48.0f, 0.0f, 0.0f));
    CopyHandleVisual->SetRelativeScale3D(FVector(1.3f, 1.3f, 0.18f));

    CopyHandleTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger_CopyHandle"));
    CopyHandleTrigger->SetupAttachment(CopyHandleVisual);
    CopyHandleTrigger->SetBoxExtent(FVector(22.0f, 22.0f, 8.0f));
    CopyHandleTrigger->ComponentTags.Add(KemScreenCopyTag);
    ConfigureInvisibleHandleTrigger(CopyHandleTrigger);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        ScreenBackdropVisual->SetStaticMesh(CubeMesh.Object);
        CopyHandleVisual->SetStaticMesh(CubeMesh.Object);
    }

    SetActorScale3D(FVector(0.09f));
}

void AKemSharedLectureScreenActor::BeginPlay()
{
    Super::BeginPlay();

    if (UKemLectureScreenWidget* ScreenWidget = Cast<UKemLectureScreenWidget>(WidgetComponent->GetUserWidgetObject()))
    {
        ScreenWidget->SetAllowLocalCloneButton(false);
    }
}

bool AKemSharedLectureScreenActor::IsCopyHandle(const UPrimitiveComponent* Component) const
{
    return Component == CopyHandleTrigger;
}

AKemLocalLectureScreenActor* AKemSharedLectureScreenActor::SpawnLocalCopyForController(APlayerController* PlayerController) const
{
    if (!PlayerController || !GetWorld())
    {
        return nullptr;
    }

    FVector ViewLocation = FVector::ZeroVector;
    FRotator ViewRotation = FRotator::ZeroRotator;
    PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    UClass* LocalScreenClass = LocalLectureScreenActorClass ? LocalLectureScreenActorClass.Get() : AKemLocalLectureScreenActor::StaticClass();
    AKemLocalLectureScreenActor* NewScreen = GetWorld()->SpawnActor<AKemLocalLectureScreenActor>(
        LocalScreenClass,
        ViewLocation + ViewRotation.Vector() * 220.0f,
        ViewRotation,
        SpawnParameters);

    if (NewScreen)
    {
        NewScreen->SetActorScale3D(FVector(0.75f));
    }

    return NewScreen;
}

AKemLocalLectureScreenActor::AKemLocalLectureScreenActor()
{
    bReplicates = false;
    bFaceLocalPlayer = false;
    ScreenGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_Screen"));
    ScreenGroupRoot->SetupAttachment(SceneRoot);

    WidgetComponent->SetupAttachment(ScreenGroupRoot);
    WidgetComponent->SetWidgetClass(UKemLectureScreenWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(1200.0f, 850.0f));
    WidgetComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -6.0f));

    ScreenBackdropVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_ScreenBackdrop"));
    ScreenBackdropVisual->SetupAttachment(ScreenGroupRoot);
    ScreenBackdropVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ScreenBackdropVisual->SetRelativeLocation(FVector(0.0f, 0.0f, -10.0f));
    ScreenBackdropVisual->SetRelativeScale3D(FVector(10.0f, 7.0f, 0.08f));

    ControlsGroupRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Group_Controls"));
    ControlsGroupRoot->SetupAttachment(SceneRoot);
    ControlsGroupRoot->SetRelativeLocation(FVector(0.0f, 0.0f, 58.0f));

    ResizeHandleVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_ResizeHandle"));
    ResizeHandleVisual->SetupAttachment(ControlsGroupRoot);
    ResizeHandleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ResizeHandleVisual->SetRelativeLocation(FVector(-58.0f, 0.0f, 0.0f));
    ResizeHandleVisual->SetRelativeScale3D(FVector(1.3f, 1.3f, 0.18f));

    MoveHandleVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_MoveHandle"));
    MoveHandleVisual->SetupAttachment(ControlsGroupRoot);
    MoveHandleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    MoveHandleVisual->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
    MoveHandleVisual->SetRelativeScale3D(FVector(4.8f, 1.3f, 0.18f));

    CloseHandleVisual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual_CloseHandle"));
    CloseHandleVisual->SetupAttachment(ControlsGroupRoot);
    CloseHandleVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CloseHandleVisual->SetRelativeLocation(FVector(58.0f, 0.0f, 0.0f));
    CloseHandleVisual->SetRelativeScale3D(FVector(1.3f, 1.3f, 0.18f));

    ResizeHandleTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger_ResizeHandle"));
    ResizeHandleTrigger->SetupAttachment(ResizeHandleVisual);
    ResizeHandleTrigger->SetBoxExtent(FVector(20.0f, 20.0f, 8.0f));
    ResizeHandleTrigger->ComponentTags.Add(KemScreenResizeTag);
    ConfigureInvisibleHandleTrigger(ResizeHandleTrigger);

    MoveHandleTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger_MoveHandle"));
    MoveHandleTrigger->SetupAttachment(MoveHandleVisual);
    MoveHandleTrigger->SetBoxExtent(FVector(72.0f, 20.0f, 8.0f));
    MoveHandleTrigger->ComponentTags.Add(KemScreenMoveTag);
    ConfigureInvisibleHandleTrigger(MoveHandleTrigger);

    CloseHandleTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger_CloseHandle"));
    CloseHandleTrigger->SetupAttachment(CloseHandleVisual);
    CloseHandleTrigger->SetBoxExtent(FVector(20.0f, 20.0f, 8.0f));
    CloseHandleTrigger->ComponentTags.Add(KemScreenCloseTag);
    ConfigureInvisibleHandleTrigger(CloseHandleTrigger);

    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (CubeMesh.Succeeded())
    {
        ScreenBackdropVisual->SetStaticMesh(CubeMesh.Object);
        ResizeHandleVisual->SetStaticMesh(CubeMesh.Object);
        MoveHandleVisual->SetStaticMesh(CubeMesh.Object);
        CloseHandleVisual->SetStaticMesh(CubeMesh.Object);
    }

    SetActorScale3D(FVector(0.07f));
}

void AKemLocalLectureScreenActor::BeginPlay()
{
    Super::BeginPlay();

    if (UKemLectureScreenWidget* ScreenWidget = Cast<UKemLectureScreenWidget>(WidgetComponent->GetUserWidgetObject()))
    {
        ScreenWidget->SetAllowLocalCloneButton(false);
    }
}

EKemScreenHandleType AKemLocalLectureScreenActor::ResolveHandleType(const UPrimitiveComponent* Component) const
{
    if (Component == ResizeHandleTrigger)
    {
        return EKemScreenHandleType::Resize;
    }

    if (Component == MoveHandleTrigger)
    {
        return EKemScreenHandleType::Move;
    }

    if (Component == CloseHandleTrigger)
    {
        return EKemScreenHandleType::Close;
    }

    return EKemScreenHandleType::None;
}

AKemParticipantModeratorActor::AKemParticipantModeratorActor()
{
    bReplicates = false;
    bFaceLocalPlayer = false;
    WidgetComponent->SetWidgetClass(UKemParticipantModeratorWidget::StaticClass());
    WidgetComponent->SetDrawSize(FVector2D(700.0f, 620.0f));
    SetActorScale3D(FVector(0.06f));
}

void AKemParticipantModeratorActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!ObservedPawn.IsValid())
    {
        Destroy();
        return;
    }

    SetActorLocation(ObservedPawn->GetActorLocation() + FVector(0.0f, 0.0f, GetParticipantPanelHeightSetting()));
}

void AKemParticipantModeratorActor::BindToParticipant(APawn* TargetPawn, const FKemParticipantInfo& ParticipantInfo)
{
    ObservedPawn = TargetPawn;
    CachedParticipantInfo = ParticipantInfo;

    if (UKemParticipantModeratorWidget* ModeratorWidget = Cast<UKemParticipantModeratorWidget>(WidgetComponent->GetUserWidgetObject()))
    {
        ModeratorWidget->SetParticipantInfo(CachedParticipantInfo);
    }
}

bool AKemParticipantModeratorActor::IsBoundToPawn(const APawn* Pawn) const
{
    return ObservedPawn.Get() == Pawn;
}

AKemHostModeratorManagerActor::AKemHostModeratorManagerActor()
{
    PrimaryActorTick.bCanEverTick = true;
    ParticipantModeratorActorClass = AKemParticipantModeratorActor::StaticClass();
}

void AKemHostModeratorManagerActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    RefreshAccumulator += DeltaSeconds;
    if (RefreshAccumulator < 0.5f)
    {
        return;
    }
    RefreshAccumulator = 0.0f;

    UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr;
    AKemClassroomStateActor* RoomState = RoomSubsystem ? RoomSubsystem->GetCurrentClassroomState() : nullptr;
    if (!RoomSubsystem || !RoomSubsystem->IsHost() || !RoomState)
    {
        for (TPair<TWeakObjectPtr<APawn>, TObjectPtr<AKemParticipantModeratorActor>>& Entry : ModeratorPanels)
        {
            if (Entry.Value)
            {
                Entry.Value->Destroy();
            }
        }
        ModeratorPanels.Reset();
        return;
    }

    APawn* LocalPawn = GetWorld() && GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
    TSet<TWeakObjectPtr<APawn>> SeenPawns;

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PlayerController = It->Get();
        APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
        if (!Pawn || Pawn == LocalPawn || !PlayerController->PlayerState)
        {
            continue;
        }

        const FString ParticipantId = PlayerController->PlayerState->GetUniqueId().IsValid()
            ? PlayerController->PlayerState->GetUniqueId()->ToString()
            : PlayerController->PlayerState->GetPlayerName();

        const FKemParticipantInfo* Participant = RoomState->GetParticipants().FindByPredicate([&ParticipantId](const FKemParticipantInfo& Entry)
        {
            return Entry.ParticipantId == ParticipantId;
        });

        if (!Participant)
        {
            continue;
        }

        SeenPawns.Add(Pawn);

        TObjectPtr<AKemParticipantModeratorActor>* ExistingPanel = ModeratorPanels.Find(Pawn);
        if (!ExistingPanel || !*ExistingPanel)
        {
            FActorSpawnParameters SpawnParameters;
            SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            UClass* ModeratorPanelClass = ParticipantModeratorActorClass ? ParticipantModeratorActorClass.Get() : AKemParticipantModeratorActor::StaticClass();
            AKemParticipantModeratorActor* NewPanel = GetWorld()->SpawnActor<AKemParticipantModeratorActor>(ModeratorPanelClass, Pawn->GetActorLocation() + FVector(0.0f, 0.0f, GetParticipantPanelHeightSetting()), FRotator::ZeroRotator, SpawnParameters);
            if (NewPanel)
            {
                NewPanel->BindToParticipant(Pawn, *Participant);
                ModeratorPanels.Add(Pawn, NewPanel);
            }
        }
        else
        {
            (*ExistingPanel)->BindToParticipant(Pawn, *Participant);
        }
    }

    for (auto It = ModeratorPanels.CreateIterator(); It; ++It)
    {
        if (!It.Key().IsValid() || !SeenPawns.Contains(It.Key()))
        {
            if (It.Value())
            {
                It.Value()->Destroy();
            }
            It.RemoveCurrent();
        }
    }
}

AKemClassroomBootstrapActor::AKemClassroomBootstrapActor()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AKemClassroomBootstrapActor::BeginPlay()
{
    Super::BeginPlay();

    if (HasAuthority())
    {
        EnsurePlayerControlProxies();
    }
}

void AKemClassroomBootstrapActor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (HasAuthority())
    {
        ProxyRefreshAccumulator += DeltaSeconds;
        if (ProxyRefreshAccumulator >= 0.5f)
        {
            ProxyRefreshAccumulator = 0.0f;
            EnsurePlayerControlProxies();
        }
    }

    EnsureLocalPlayerControlMode();
    TeleportLocalPawnToTaggedSpawnIfNeeded();
    EnsureLocalLayoutInitialized();
}

void AKemClassroomBootstrapActor::TeleportLocalPawnToTaggedSpawnIfNeeded()
{
    if (bLocalAuditoriumSpawnApplied || !GetWorld())
    {
        return;
    }

    APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
    APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
    UKemRoomSubsystem* RoomSubsystem = GetGameInstance() ? GetGameInstance()->GetSubsystem<UKemRoomSubsystem>() : nullptr;
    if (!PlayerController || !PlayerPawn || !RoomSubsystem || !RoomSubsystem->GetCurrentRoomInfo().bIsInRoom)
    {
        return;
    }

    for (TActorIterator<AActor> It(GetWorld()); It; ++It)
    {
        AActor* Candidate = *It;
        if (!Candidate || !Candidate->ActorHasTag(AuditoriumSpawnTag))
        {
            continue;
        }

        PlayerPawn->SetActorLocationAndRotation(Candidate->GetActorLocation(), Candidate->GetActorRotation());
        bLocalAuditoriumSpawnApplied = true;
        UE_LOG(LogTemp, Log, TEXT("KemSUinVR: Local pawn teleported to tagged auditorium spawn: %s"), *AuditoriumSpawnTag.ToString());
        return;
    }
}

void AKemClassroomBootstrapActor::EnsureLocalLayoutInitialized()
{
    APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
    if (!PlayerController || !PlayerPawn)
    {
        return;
    }

    const bool bShouldRefreshLayout = !bLocalLayoutInitialized || LastLayoutPawn.Get() != PlayerPawn;
    if (!bShouldRefreshLayout)
    {
        return;
    }

    const FVector LayoutOrigin = PlayerPawn->GetActorLocation();
    const FRotator LayoutRotation(0.0f, PlayerController->GetControlRotation().Yaw, 0.0f);

    SpawnIfMissing<AKemHubActor>(HubActorClass, BuildLayoutTransform(LayoutOrigin, LayoutRotation, HubOffset));
    SpawnIfMissing<AKemRoomCodeDisplayActor>(RoomCodeActorClass, BuildLayoutTransform(LayoutOrigin, LayoutRotation, RoomCodeOffset));
    SpawnIfMissing<AKemTeacherControlPanelActor>(TeacherControlPanelActorClass, BuildLayoutTransform(LayoutOrigin, LayoutRotation, TeacherPanelOffset));
    SpawnIfMissing<AKemBrowserDeskActor>(BrowserDeskActorClass, BuildLayoutTransform(LayoutOrigin, LayoutRotation, BrowserDeskOffset));
    SpawnIfMissing<AKemSharedLectureScreenActor>(SharedLectureScreenActorClass, BuildLayoutTransform(LayoutOrigin, LayoutRotation, SharedScreenOffset, 180.0f));
    SpawnIfMissing<AKemHostModeratorManagerActor>(HostModeratorManagerActorClass, GetActorTransform());

    bLocalLayoutInitialized = true;
    LastLayoutPawn = PlayerPawn;
    UE_LOG(LogTemp, Log, TEXT("KemSUinVR: Local layout refreshed around pawn %s at %s."),
        *PlayerPawn->GetName(),
        *LayoutOrigin.ToCompactString());
}

void AKemClassroomBootstrapActor::EnsurePlayerControlProxies()
{
    if (!HasAuthority() || !GetWorld())
    {
        return;
    }

    for (auto It = PlayerControlProxies.CreateIterator(); It; ++It)
    {
        if (!IsValid(It->Get()))
        {
            It.RemoveCurrent();
        }
    }

    for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
    {
        APlayerController* PlayerController = It->Get();
        if (!PlayerController)
        {
            continue;
        }

        const bool bHasProxy = PlayerControlProxies.ContainsByPredicate([PlayerController](const AKemPlayerControlProxy* Proxy)
        {
            return Proxy && Proxy->GetOwner() == PlayerController;
        });

        if (bHasProxy)
        {
            continue;
        }

        FActorSpawnParameters SpawnParameters;
        SpawnParameters.Owner = PlayerController;
        SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        if (AKemPlayerControlProxy* Proxy = GetWorld()->SpawnActor<AKemPlayerControlProxy>(SpawnParameters))
        {
            PlayerControlProxies.Add(Proxy);
        }
    }
}

void AKemClassroomBootstrapActor::EnsureLocalPlayerControlMode()
{
    APlayerController* PlayerController = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
    APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
    if (!PlayerController || !PlayerPawn || PlayerPawn->IsA<AKemDesktopCharacter>() || !ShouldUseDesktopFallback())
    {
        return;
    }

    AKemPlayerControlProxy* LocalProxy = nullptr;
    for (const TObjectPtr<AKemPlayerControlProxy>& Proxy : PlayerControlProxies)
    {
        if (Proxy && Proxy->GetOwner() == PlayerController)
        {
            LocalProxy = Proxy;
            break;
        }
    }

    if (!LocalProxy && GetWorld())
    {
        for (TActorIterator<AKemPlayerControlProxy> It(GetWorld()); It; ++It)
        {
            AKemPlayerControlProxy* CandidateProxy = *It;
            if (CandidateProxy && CandidateProxy->GetOwner() == PlayerController)
            {
                LocalProxy = CandidateProxy;
                PlayerControlProxies.AddUnique(CandidateProxy);
                break;
            }
        }
    }

    if (LocalProxy)
    {
        if (HasAuthority())
        {
            LocalProxy->ActivateDesktopModeForOwner();
        }
        else
        {
            LocalProxy->ServerRequestDesktopMode();
        }
    }
}

bool AKemClassroomBootstrapActor::ShouldUseDesktopFallback() const
{
    if (IsXRControlPathReady())
    {
        return false;
    }

    if (!GetWorld())
    {
        return true;
    }

    return GetWorld()->GetTimeSeconds() >= DesktopFallbackDelaySeconds;
}

FTransform AKemClassroomBootstrapActor::BuildLayoutTransform(const FVector& LayoutOrigin, const FRotator& LayoutRotation, const FVector& RelativeOffset, float AdditionalYaw) const
{
    const FTransform LayoutTransform(LayoutRotation, LayoutOrigin, FVector::OneVector);
    const FVector WorldLocation = LayoutTransform.TransformPosition(RelativeOffset);
    FRotator WorldRotation = LayoutRotation;
    WorldRotation.Yaw += AdditionalYaw;
    return FTransform(WorldRotation, WorldLocation, FVector::OneVector);
}

template <typename TActorClass>
TActorClass* AKemClassroomBootstrapActor::SpawnIfMissing(TSubclassOf<TActorClass> ActorClass, const FTransform& SpawnTransform)
{
    for (TActorIterator<TActorClass> It(GetWorld()); It; ++It)
    {
        return *It;
    }

    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    UClass* ClassToSpawn = ActorClass ? ActorClass.Get() : TActorClass::StaticClass();
    return GetWorld()->SpawnActor<TActorClass>(ClassToSpawn, SpawnTransform, SpawnParameters);
}
