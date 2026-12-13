#include "HWCharacter.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "EngineUtils.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "Engine/Engine.h"
#include "Perception/AISense_Hearing.h"
#include "HW3/HW3Fire.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHWCharacter::AHWCharacter() {
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
    bUseControllerRotationPitch = false;
    bUseControllerRotationYaw = false;
    bUseControllerRotationRoll = false;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
    GetCharacterMovement()->JumpZVelocity = 500.0f;
    GetCharacterMovement()->AirControl = 0.35f;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->MinAnalogWalkSpeed = 20.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2000.0f;
    GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = 400.0f;
    CameraBoom->bUsePawnControlRotation = true;
    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ember(TEXT("/Game/HW3/M_Ember.M_Ember"));
    static ConstructorHelpers::FObjectFinder<UInputAction> ToggleAction(TEXT("/Game/HW3/IA_ToggleTorch.IA_ToggleTorch"));
    ToggleTorchAction = ToggleAction.Object;

    USceneComponent* TorchMount = CreateDefaultSubobject<USceneComponent>(TEXT("TorchMount"));
    TorchMount->SetupAttachment(GetMesh(), TEXT("hand_r"));
    TorchMount->SetUsingAbsoluteRotation(true);
    TorchMount->SetRelativeLocation(FVector(7, 0, 0));

    TorchHandle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchHandle"));
    TorchHandle->SetupAttachment(TorchMount);
    TorchHandle->SetStaticMesh(Cylinder.Object);
    TorchHandle->SetRelativeScale3D(FVector(0.085f, 0.085f, 0.48f));
    TorchHandle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TorchHandle->SetCanEverAffectNavigation(false);
    TorchHandle->SetCastShadow(false);
    TorchHandle->SetVisibility(false);

    TorchTip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TorchTip"));
    TorchTip->SetupAttachment(TorchMount);
    TorchTip->SetStaticMesh(Cone.Object);
    TorchTip->SetMaterial(0, Ember.Object);
    TorchTip->SetRelativeLocation(FVector(0, 0, 32));
    TorchTip->SetRelativeScale3D(FVector(0.16f, 0.16f, 0.24f));
    TorchTip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TorchTip->SetCanEverAffectNavigation(false);
    TorchTip->SetCastShadow(false);
    TorchTip->SetVisibility(false);

    TorchLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("TorchLight"));
    TorchLight->SetupAttachment(TorchMount);
    TorchLight->SetRelativeLocation(FVector(0, 0, 48));
    TorchLight->IntensityUnits = ELightUnits::Lumens;
    TorchLight->SetLightColor(FLinearColor(1.0f, 0.51f, 0.23f));
    TorchLight->SetSourceRadius(10.0f);
    TorchLight->SetVisibility(false);
}

void AHWCharacter::BeginPlay() {
    Super::BeginPlay();
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;

    for (TActorIterator<AHW3Fire> Fire(GetWorld()); Fire; ++Fire) {
        Fires.Add(*Fire);
    }
    if (!Fires.IsEmpty()) {
        TorchHandle->SetVisibility(true);
        TorchTip->SetVisibility(true);
        TorchMaterial = TorchTip->CreateDynamicMaterialInstance(0);
        OnInteraction.AddDynamic(this, &AHWCharacter::RefillTorch);
        UpdateTorch();
    }
}

void AHWCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) {
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
    if (!Input) {
        return;
    }

    Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
    Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
    Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AHWCharacter::Move);
    Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &AHWCharacter::Look);
    Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AHWCharacter::Look);
    Input->BindAction(SprintAction, ETriggerEvent::Started, this, &AHWCharacter::StartSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &AHWCharacter::StopSprint);
    Input->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AHWCharacter::StopSprint);
    Input->BindAction(InteractAction, ETriggerEvent::Started, this, &AHWCharacter::Interact);
    if (ToggleTorchAction) {
        Input->BindAction(ToggleTorchAction, ETriggerEvent::Started, this, &AHWCharacter::ToggleTorch);
    }
}

void AHWCharacter::Move(const FInputActionValue& Value) {
    const FVector2D Input = Value.Get<FVector2D>();
    DoMove(Input.X, Input.Y);
}

void AHWCharacter::DoMove(float Right, float Forward) {
    if (!Controller) return;
    const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Forward);
    AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Right);
}

void AHWCharacter::Look(const FInputActionValue& Value) {
    const FVector2D Input = Value.Get<FVector2D>();
    DoLook(Input.X, Input.Y);
}

void AHWCharacter::DoLook(float Yaw, float Pitch) {
    AddControllerYawInput(Yaw);
    AddControllerPitchInput(Pitch);
}

void AHWCharacter::StartSprint() {
    if (Stamina <= 0.0f) return;
    bIsSprinting = true;
    GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AHWCharacter::StopSprint() {
    bIsSprinting = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AHWCharacter::Interact() {
    OnInteraction.Broadcast();
}

void AHWCharacter::ToggleTorch() {
    if (Fires.IsEmpty() || TorchFuel <= 0.0f) return;
    bTorchOn = !bTorchOn;
    UpdateTorch();
}

void AHWCharacter::UpdateTorch() {
    const float FuelFraction = TorchFuel / MaxTorchFuel;
    const float BrightnessFraction = FMath::Square(FuelFraction);
    TorchLight->SetVisibility(bTorchOn);
    TorchLight->SetIntensity(FMath::Lerp(180.0f, 1800.0f, BrightnessFraction));
    TorchLight->SetAttenuationRadius(FMath::Lerp(380.0f, 870.0f, FuelFraction));
    if (TorchMaterial) {
        const float Glow = bTorchOn ? FMath::Lerp(0.03f, 1.8f, BrightnessFraction) : 0.03f;
        TorchMaterial->SetScalarParameterValue(TEXT("Glow"), Glow);
    }
}

bool AHWCharacter::IsTorchLighting(const AActor& Actor) const {
    const FVector Origin = TorchLight->GetComponentLocation();
    const FVector Target = Actor.GetActorLocation();
    if (!bTorchOn || FVector::DistSquared(Origin, Target) > FMath::Square(TorchLight->AttenuationRadius)) {
        return false;
    }

    FCollisionQueryParams Trace(SCENE_QUERY_STAT(TorchLight), false, this);
    Trace.AddIgnoredActor(&Actor);
    return !GetWorld()->LineTraceTestByChannel(Origin, Target, ECC_Visibility, Trace);
}

AHW3Fire* AHWCharacter::GetSafeFire() const {
    for (const TWeakObjectPtr<AHW3Fire>& Fire : Fires) {
        if (Fire.IsValid() && Fire->IsInSafeZone(GetActorLocation())) return Fire.Get();
    }
    return nullptr;
}

void AHWCharacter::RefillTorch() {
    for (const TWeakObjectPtr<AHW3Fire>& Fire : Fires) {
        if (Fire.IsValid() && Fire->CanRefillAt(GetActorLocation())) {
            TorchFuel = MaxTorchFuel;
            UpdateTorch();
            return;
        }
    }
}

void AHWCharacter::Tick(float DeltaTime) {
    Super::Tick(DeltaTime);
    if (bTorchOn) {
        TorchFuel = FMath::Max(0.0f, TorchFuel - DeltaTime);
        if (TorchFuel <= 0.0f) bTorchOn = false;
        UpdateTorch();
    }

    if (bIsSprinting) {
        Stamina = FMath::Max(0.0f, Stamina - StaminaDrain * DeltaTime);
        if (Stamina <= 0.0f) StopSprint();
        NoiseTimer += DeltaTime;
        if (NoiseTimer >= 0.6f && GetVelocity().Size2D() > 100.0f) {
            UAISense_Hearing::ReportNoiseEvent(GetWorld(), GetActorLocation(), 1.0f, this);
            NoiseTimer = 0.0f;
        }
    } else {
        Stamina = FMath::Min(100.0f, Stamina + StaminaRecovery * DeltaTime);
        NoiseTimer = 0.0f;
    }

    if (GEngine && IsLocallyControlled()) {
        FString Status = FString::Printf(TEXT("Stamina: %.0f / 100"), Stamina);
        if (!Fires.IsEmpty()) {
            Status += FString::Printf(TEXT("\nTorch fuel: %d s"), FMath::CeilToInt(TorchFuel));
        }
        GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Green, Status);
    }
}

void AHWCharacter::DoJumpStart() {
    Jump();
}
void AHWCharacter::DoJumpEnd() {
    StopJumping();
}
