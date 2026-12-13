#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HW2Enemy.generated.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

UCLASS()
class MECHANICSHW1_API AHW2Enemy : public ACharacter {
    GENERATED_BODY()

public:
    AHW2Enemy();
    virtual void Tick(float DeltaTime) override;
    void ApplyTorchDamage(float DeltaTime);
    bool IsDissolving() const { return Health <= 0.0f; }

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    float PatrolRadius = 900.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    float WalkSpeed = 260.0f;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="AI")
    float ChaseSpeed = 450.0f;

protected:
    virtual void BeginPlay() override;

private:
    UPROPERTY()
    TObjectPtr<UMaterialInterface> GhostMaterial;
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> GhostMID;

    static constexpr float MaxHealth = 100.0f;
    static constexpr float DissolveDuration = 1.4f;
    float Health = MaxHealth;
    float DissolveTime = 0.0f;
};
