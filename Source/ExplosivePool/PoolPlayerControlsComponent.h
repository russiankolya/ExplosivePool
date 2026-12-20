#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PoolPlayerControlsComponent.generated.h"

class USceneComponent;

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class EXPLOSIVEPOOL_API UPoolPlayerControlsComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPoolPlayerControlsComponent();
    
    UFUNCTION(BlueprintCallable, Category="Pool|Movement")
    void MovePlayer(FVector2D MoveInput);

    UFUNCTION(BlueprintCallable, Category="Pool|Camera")
    void OrbitCamera();
    
    UFUNCTION(BlueprintCallable, Category="Pool|Camera")
    void ZoomCamera(float ZoomInput);
    
    UFUNCTION(BlueprintCallable, Category="Pool|Aiming")
    void AimCue(USceneComponent* CuePivot);
    
    UFUNCTION(BlueprintCallable, Category="Pool|Shot")
    void StrikeBall(
        USceneComponent* CuePivot,
        float ImpulseStrength = 1000.0f);
    
    UPROPERTY(EditAnywhere, Category="Pool|Shot", meta=(ClampMin="0.0"))
    float MinShotImpulse = 250.0f;

    UPROPERTY(EditAnywhere, Category="Pool|Shot", meta=(ClampMin="0.0"))
    float MaxShotImpulse = 2000.0f;

    UPROPERTY(EditAnywhere, Category="Pool|Shot", meta=(ClampMin="0.01"))
    float FullChargeTime = 1.5f;
    
    UFUNCTION(BlueprintCallable, Category="Pool|Shot")
    void BeginCharge();

    UFUNCTION(BlueprintCallable, Category="Pool|Shot")
    void ReleaseShot(USceneComponent* CuePivot);

    UFUNCTION(BlueprintCallable, Category="Pool|Shot")
    void CancelCharge();
    
    UFUNCTION(BlueprintPure, Category="Pool|Shot")
    float GetChargeAlpha() const;

private:
    bool bIsChargingShot = false;
    bool bHasMadeFirstShot = false;
    double ChargeStartTime = 0.0;
};
