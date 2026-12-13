#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_RetreatFromLight.generated.h"

UCLASS()
class MECHANICSHW1_API UBTTask_RetreatFromLight : public UBTTaskNode {
    GENERATED_BODY()

public:
    UBTTask_RetreatFromLight();
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
