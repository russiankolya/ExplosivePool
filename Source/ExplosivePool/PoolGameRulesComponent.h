#pragma once

#include "Engine/TimerHandle.h"
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PoolBallComponent.h"
#include "Templates/SubclassOf.h"
#include "PoolGameRulesComponent.generated.h"

UCLASS(ClassGroup=(Pool), meta=(
	BlueprintSpawnableComponent,
	DisplayName="Pool Game Rules"))
class EXPLOSIVEPOOL_API UPoolGameRulesComponent
	: public UActorComponent
{
	GENERATED_BODY()

public:
	UPoolGameRulesComponent();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pool|Rules")
	int32 RemainingBlueBalls = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pool|Rules")
	int32 RemainingYellowBalls = 0;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pool|Rules")
	bool bGameOver = false;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Pool|Rules")
	bool bWaitingForVictory = false;

	UFUNCTION(BlueprintCallable, Category="Pool|Rules")
	void NotifyBallPocketed(EPoolBallType PocketedType);
	
	UPROPERTY(EditAnywhere, Category="Pool|Placement")
	FVector PlacementCenter = FVector(0.0, 0.0, 121.0);

	UPROPERTY(EditAnywhere, Category="Pool|Placement")
	FVector2D PlacementHalfSize = FVector2D(350.0, 150.0);

	UPROPERTY(EditAnywhere, Category="Pool|Placement",
		meta=(ClampMin="21.0"))
	float MinimumBallDistance = 40.0f;

	bool FindFreeBallLocation(
		FVector& OutLocation,
		const AActor* IgnoredActor = nullptr) const;
	
	UPROPERTY(EditAnywhere, Category="Pool|Placement")
	TSubclassOf<AActor> BallClass;

	UPROPERTY(EditAnywhere, Category="Pool|Placement")
	FVector WhiteStartLocation = FVector(0.0, 0.0, 121.0);

protected:
	virtual void BeginPlay() override;
	
private:
	void ShowCounters() const;
	
	FTimerHandle VictoryCheckTimer;

	void CheckVictory();
	
	bool SpawnBalls();
};
