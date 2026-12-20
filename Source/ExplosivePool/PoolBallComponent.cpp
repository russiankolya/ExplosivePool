#include "PoolBallComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PoolGameRulesComponent.h"

UPoolBallComponent::UPoolBallComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPoolBallComponent::BeginPlay()
{
	Super::BeginPlay();

	if (AActor* Owner = GetOwner())
	{
		StartLocation = Owner->GetActorLocation();
	}

	ApplyBallType(BallType);
}

void UPoolBallComponent::ApplyBallType(EPoolBallType NewType)
{
	BallType = NewType;

	AActor* Owner = GetOwner();
	UStaticMeshComponent* BallMesh = Owner
		? Owner->FindComponentByClass<UStaticMeshComponent>()
		: nullptr;

	if (!BallMesh)
	{
		return;
	}
	
	BallMesh->OnComponentHit.RemoveDynamic(this, &UPoolBallComponent::OnBallHit);
	
	if (BallType == EPoolBallType::Red)
	{
		BallMesh->SetNotifyRigidBodyCollision(true);
		BallMesh->OnComponentHit.AddDynamic(
			this, &UPoolBallComponent::OnBallHit);
	}

	FLinearColor BallColor(0.9f, 0.9f, 0.9f);
	float MassKg = 3.0f;
	float Metallic = 0.0f;
	float Roughness = 0.2f;
	
	UPhysicalMaterial* PhysicalMaterial = StandardPhysicalMaterial.Get();

	switch (BallType)
	{
	case EPoolBallType::White:
		break;

	case EPoolBallType::Black:
		BallColor = FLinearColor(0.015f, 0.015f, 0.015f);
		break;

	case EPoolBallType::Red:
		BallColor = FLinearColor(0.8f, 0.03f, 0.03f);
		break;

	case EPoolBallType::Blue:
		BallColor = FLinearColor(0.03f, 0.12f, 0.65f);
		MassKg = 6.0f;
		Metallic = 1.0f;
		PhysicalMaterial = MetalPhysicalMaterial.Get();
		break;

	case EPoolBallType::Yellow:
		BallColor = FLinearColor(1.0f, 0.75f, 0.03f);
		MassKg = 1.5f;
		Roughness = 0.65f;
		PhysicalMaterial = RubberPhysicalMaterial.Get();
		break;
	}
	
	if (PhysicalMaterial)
	{
		BallMesh->SetPhysMaterialOverride(PhysicalMaterial);
	}

	BallMesh->SetMassOverrideInKg(NAME_None, MassKg, true);

	UMaterialInstanceDynamic* BallMaterial =
		BallMesh->CreateDynamicMaterialInstance(0);

	if (BallMaterial)
	{
		BallMaterial->SetVectorParameterValue(
			TEXT("BallColor"), BallColor);

		BallMaterial->SetScalarParameterValue(
			TEXT("Metallic"), Metallic);

		BallMaterial->SetScalarParameterValue(
			TEXT("Roughness"), Roughness);
	}
}

void UPoolBallComponent::HandlePocket()
{
	AActor* Owner = GetOwner();

	if (!IsValid(Owner))
	{
		return;
	}

	switch (BallType)
	{
	case EPoolBallType::Blue:
	case EPoolBallType::Yellow:
	case EPoolBallType::Black:
		{
			UWorld* World = GetWorld();

			AGameModeBase* GameMode =
				World ? World->GetAuthGameMode() : nullptr;

			UPoolGameRulesComponent* Rules = GameMode
				? GameMode->FindComponentByClass<UPoolGameRulesComponent>()
				: nullptr;

			if (Rules)
			{
				Rules->NotifyBallPocketed(BallType);
			}

			Owner->Destroy();
			return;
		}

	case EPoolBallType::White:
		{
			UStaticMeshComponent* BallMesh =
				Owner->FindComponentByClass<UStaticMeshComponent>();

			if (!BallMesh)
			{
				return;
			}

			BallMesh->SetPhysicsLinearVelocity(FVector::ZeroVector);
			BallMesh->SetPhysicsAngularVelocityInDegrees(
				FVector::ZeroVector);

			BallMesh->SetWorldLocation(
				StartLocation,
				false,
				nullptr,
				ETeleportType::TeleportPhysics);

			return;
		}

	default:
		return;
	}
}

void UPoolBallComponent::OnBallHit(
	UPrimitiveComponent* HitComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	FVector NormalImpulse,
	const FHitResult& Hit)
{
	if (BallType != EPoolBallType::Red ||
		bHasExploded ||
		!IsValid(OtherActor))
	{
		return;
	}

	UPoolBallComponent* OtherBall =
		OtherActor->FindComponentByClass<UPoolBallComponent>();

	if (!IsValid(OtherBall) || OtherBall == this)
	{
		return;
	}

	const bool bOtherIsRed =
		OtherBall->BallType == EPoolBallType::Red;

	Explode();

	if (bOtherIsRed && IsValid(OtherBall))
	{
		OtherBall->Explode();
	}
}

void UPoolBallComponent::Explode()
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();

	if (bHasExploded ||
		BallType != EPoolBallType::Red ||
		!IsValid(Owner) ||
		!World)
	{
		return;
	}

	bHasExploded = true;

	const FVector ExplosionCenter = Owner->GetActorLocation();

	Owner->SetActorEnableCollision(false);

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* OtherActor = *It;

		if (OtherActor == Owner ||
			!OtherActor->FindComponentByClass<UPoolBallComponent>())
		{
			continue;
		}

		UStaticMeshComponent* OtherMesh =
			OtherActor->FindComponentByClass<UStaticMeshComponent>();

		if (OtherMesh && OtherMesh->IsSimulatingPhysics())
		{
			OtherMesh->AddRadialImpulse(
				ExplosionCenter,
				ExplosionRadius,
				ExplosionImpulse,
				RIF_Linear,
				false);
		}
	}

	SpawnFragments(ExplosionCenter);
	Owner->Destroy();
}

void UPoolBallComponent::SpawnFragments(const FVector& Center)
{
	UWorld* World = GetWorld();

	if (!World || !FragmentClass)
	{
		return;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.TransformScaleMethod =
		ESpawnActorScaleMethod::MultiplyWithRoot;

	for (int32 Index = 0; Index < FragmentCount; ++Index)
	{
		FVector Direction = FMath::VRand();
		Direction.Z = FMath::Abs(Direction.Z) + 0.3;
		Direction.Normalize();

		const FVector SpawnLocation = Center + Direction * 5.0;
		const FRotator SpawnRotation = FMath::VRand().Rotation();

		AActor* Fragment = World->SpawnActor<AActor>(
			FragmentClass.Get(),
			SpawnLocation,
			SpawnRotation,
			SpawnParams);

		if (!Fragment)
		{
			continue;
		}

		UStaticMeshComponent* FragmentMesh =
			Fragment->FindComponentByClass<UStaticMeshComponent>();

		if (FragmentMesh && FragmentMesh->IsSimulatingPhysics())
		{
			const float Speed =
				FragmentSpeed * FMath::FRandRange(0.7f, 1.3f);

			FragmentMesh->SetPhysicsLinearVelocity(Direction * Speed);
			FragmentMesh->SetPhysicsAngularVelocityInDegrees(
				FMath::VRand() * 360.0);
		}
	}
}
