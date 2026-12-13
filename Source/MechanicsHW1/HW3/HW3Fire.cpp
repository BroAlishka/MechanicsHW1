#include "HW3Fire.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "NavAreas/NavArea_Null.h"
#include "UObject/ConstructorHelpers.h"

AHW3Fire::AHW3Fire() {
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Cone(TEXT("/Engine/BasicShapes/Cone.Cone"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Ember(TEXT("/Game/HW3/M_Ember.M_Ember"));

    UStaticMeshComponent* Stand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stand"));
    Stand->SetupAttachment(RootComponent);
    Stand->SetStaticMesh(Cylinder.Object);
    Stand->SetRelativeLocation(FVector(0, 0, 45));
    Stand->SetRelativeScale3D(FVector(0.35f, 0.35f, 0.9f));
    Stand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Stand->SetCanEverAffectNavigation(false);

    UStaticMeshComponent* Flame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flame"));
    Flame->SetupAttachment(RootComponent);
    Flame->SetStaticMesh(Cone.Object);
    Flame->SetMaterial(0, Ember.Object);
    Flame->SetRelativeLocation(FVector(0, 0, 110));
    Flame->SetRelativeScale3D(FVector(0.32f, 0.32f, 0.55f));
    Flame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flame->SetCanEverAffectNavigation(false);
    Flame->SetCastShadow(false);

    UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
    Light->SetupAttachment(RootComponent);
    Light->SetRelativeLocation(FVector(0, 0, 122));
    Light->SetMobility(EComponentMobility::Movable);
    Light->IntensityUnits = ELightUnits::Lumens;
    Light->SetLightColor(FLinearColor(1.0f, 0.39f, 0.12f));
    Light->SetIntensity(1850.0f);
    Light->SetAttenuationRadius(480.0f);
    Light->SetSourceRadius(15.0f);

    UBoxComponent* SafeZone = CreateDefaultSubobject<UBoxComponent>(TEXT("SafeZone"));
    SafeZone->SetupAttachment(RootComponent);
    SafeZone->InitBoxExtent(FVector(SafeHalfSize, SafeHalfSize, 180.0f));
    SafeZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SafeZone->SetGenerateOverlapEvents(false);
    SafeZone->bDynamicObstacle = true;
    SafeZone->SetAreaClassOverride(UNavArea_Null::StaticClass());
}

bool AHW3Fire::IsInSafeZone(const FVector& Location) const {
    const FVector Offset = Location - GetActorLocation();
    return FMath::Abs(Offset.X) <= SafeHalfSize && FMath::Abs(Offset.Y) <= SafeHalfSize
        && FMath::Abs(Offset.Z) <= 180.0f;
}

bool AHW3Fire::IsNear(const FVector& Location) const {
    return FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(510.0f);
}

bool AHW3Fire::CanRefillAt(const FVector& Location) const {
    return IsInSafeZone(Location) && FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(165.0f);
}
