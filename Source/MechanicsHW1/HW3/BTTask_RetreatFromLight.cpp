#include "BTTask_RetreatFromLight.h"
#include "HW3Fire.h"
#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "NavigationSystem.h"

UBTTask_RetreatFromLight::UBTTask_RetreatFromLight() {
    NodeName = TEXT("Choose point away from light");
}

EBTNodeResult::Type UBTTask_RetreatFromLight::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) {
    AAIController* Controller = OwnerComp.GetAIOwner();
    UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
    if (!Controller || !Controller->GetPawn() || !Blackboard) return EBTNodeResult::Failed;

    const AActor* Light = Cast<AActor>(Blackboard->GetValueAsObject(TEXT("LightThreat")));
    if (!Light) return EBTNodeResult::Failed;

    const FVector Start = Controller->GetPawn()->GetActorLocation();
    const FVector Center = Light->GetActorLocation();
    const float Distance = FVector::Dist2D(Start, Center);
    if (const AHW3Fire* Fire = Cast<AHW3Fire>(Light)) {
        if (!Fire->IsNear(Start)) return EBTNodeResult::Failed;
    }

    UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(Controller->GetWorld());
    if (!Nav) return EBTNodeResult::Failed;
    const ANavigationData* NavData = Nav->GetDefaultNavDataInstance();
    if (!NavData) return EBTNodeResult::Failed;

    FVector Away = (Start - Center).GetSafeNormal2D();
    if (Away.IsNearlyZero()) Away = Controller->GetPawn()->GetActorForwardVector();

    for (const float Angle : {0.0f, 40.0f, -40.0f, 80.0f, -80.0f}) {
        const FVector Candidate = Start + 360.0f * Away.RotateAngleAxis(Angle, FVector::UpVector);
        FNavLocation Point;
        if (!Nav->ProjectPointToNavigation(Candidate, Point, FVector(90, 90, 160))) continue;
        if (FVector::Dist2D(Point.Location, Center) < Distance + 75.0f) continue;

        FPathFindingQuery Path(Controller, *NavData, Start, Point.Location);
        Path.SetAllowPartialPaths(false);
        if (!Nav->TestPathSync(Path)) continue;

        Blackboard->SetValueAsVector(TEXT("MoveLocation"), Point.Location);
        return EBTNodeResult::Succeeded;
    }

    return EBTNodeResult::Failed;
}
