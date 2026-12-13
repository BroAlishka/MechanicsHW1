#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "HW3Fire.generated.h"

UCLASS()
class MECHANICSHW1_API AHW3Fire : public AActor {
    GENERATED_BODY()

public:
    AHW3Fire();

    bool IsInSafeZone(const FVector& Location) const;
    bool IsNear(const FVector& Location) const;
    bool CanRefillAt(const FVector& Location) const;

private:
    static constexpr float SafeHalfSize = 240.0f;
};
