#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "PoolBallComponent.generated.h"

class UPhysicalMaterial;
class UPrimitiveComponent;

UENUM(BlueprintType)
enum class EPoolBallType : uint8
{
	White  UMETA(DisplayName="White"),
	Black  UMETA(DisplayName="Black"),
	Red    UMETA(DisplayName="Red"),
	Blue   UMETA(DisplayName="Blue"),
	Yellow UMETA(DisplayName="Yellow")
};

UCLASS(ClassGroup=(Pool), meta=(
	BlueprintSpawnableComponent,
	DisplayName="Pool Ball Logic"))
class EXPLOSIVEPOOL_API UPoolBallComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPoolBallComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Pool|Ball")
	
	EPoolBallType BallType = EPoolBallType::White;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pool|Physics")
	TObjectPtr<UPhysicalMaterial> StandardPhysicalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pool|Physics")
	TObjectPtr<UPhysicalMaterial> MetalPhysicalMaterial = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Pool|Physics")
	TObjectPtr<UPhysicalMaterial> RubberPhysicalMaterial = nullptr;
	
	UFUNCTION(BlueprintCallable, Category="Pool|Ball")
	void HandlePocket();
	
	UPROPERTY(EditAnywhere, Category="Pool|Explosion",
	meta=(ClampMin="1.0"))
	float ExplosionRadius = 200.0f;

	UPROPERTY(EditAnywhere, Category="Pool|Explosion",
		meta=(ClampMin="0.0"))
	float ExplosionImpulse = 1500.0f;
	
	UPROPERTY(EditAnywhere, Category="Pool|Explosion")
	TSubclassOf<AActor> FragmentClass;

	UPROPERTY(EditAnywhere, Category="Pool|Explosion",
		meta=(ClampMin="1", ClampMax="64"))
	int32 FragmentCount = 16;

	UPROPERTY(EditAnywhere, Category="Pool|Explosion",
		meta=(ClampMin="0.0"))
	float FragmentSpeed = 300.0f;
	
	UFUNCTION(BlueprintCallable, Category="Pool|Ball")
	void ApplyBallType(EPoolBallType NewType);
	
protected:
	virtual void BeginPlay() override;
	
private:
	FVector StartLocation = FVector::ZeroVector;
	
	bool bHasExploded = false;

	UFUNCTION()
	void OnBallHit(
		UPrimitiveComponent* HitComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		FVector NormalImpulse,
		const FHitResult& Hit);

	void Explode();
	
	void SpawnFragments(const FVector& Center);
};
