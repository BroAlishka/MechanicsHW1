#include "HW2Enemy.h"
#include "HW2AIController.h"
#include "Animation/AnimInstance.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AHW2Enemy::AHW2Enemy() {
    AIControllerClass = AHW2AIController::StaticClass();
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
    GetCapsuleComponent()->InitCapsuleSize(42.0f, 96.0f);
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
    GetCharacterMovement()->bOrientRotationToMovement = true;
    bUseControllerRotationYaw = false;

    static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
    if (MeshFinder.Succeeded()) GetMesh()->SetSkeletalMesh(MeshFinder.Object);
    static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed"));
    if (Animation.Succeeded()) GetMesh()->SetAnimInstanceClass(Animation.Class);
    GetMesh()->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
    GetMesh()->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));

    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ghost(TEXT("/Game/HW3/M_Ghost.M_Ghost"));
    GhostMaterial = Ghost.Object;
}

void AHW2Enemy::BeginPlay() {
    Super::BeginPlay();
    if (!GhostMaterial) return;

    GhostMID = UMaterialInstanceDynamic::Create(GhostMaterial, this);
    for (int32 Slot = 0; Slot < GetMesh()->GetNumMaterials(); ++Slot) {
        GetMesh()->SetMaterial(Slot, GhostMID);
    }
}

void AHW2Enemy::ApplyTorchDamage(float DeltaTime) {
    if (IsDissolving()) return;

    Health = FMath::Max(0.0f, Health - 34.0f * DeltaTime);
    if (GhostMID) GhostMID->SetScalarParameterValue(TEXT("Damage"), 1.0f - Health / MaxHealth);
    if (!IsDissolving()) return;

    if (AAIController* AI = Cast<AAIController>(GetController())) {
        if (UBrainComponent* Brain = AI->GetBrainComponent()) Brain->StopLogic(TEXT("Dissolving"));
        AI->StopMovement();
    }
    GetCharacterMovement()->DisableMovement();
    SetActorEnableCollision(false);
}

void AHW2Enemy::Tick(float DeltaTime) {
    Super::Tick(DeltaTime);
    if (!IsDissolving()) return;

    DissolveTime += DeltaTime;
    if (GhostMID) {
        GhostMID->SetScalarParameterValue(TEXT("Dissolve"), FMath::Min(1.0f, DissolveTime / DissolveDuration));
    }
    if (DissolveTime >= DissolveDuration) Destroy();
}
