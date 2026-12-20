#include "PoolPlayerControlsComponent.h"

#include "CollisionShape.h"

#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"

#include "Engine/HitResult.h"
#include "Engine/World.h"

#include "Kismet/KismetMathLibrary.h"

#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"

#include "PoolBallComponent.h"
#include "PoolGameRulesComponent.h"

UPoolPlayerControlsComponent::UPoolPlayerControlsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPoolPlayerControlsComponent::MovePlayer(FVector2D MoveInput)
{
	APawn* PlayerPawn = Cast<APawn>(GetOwner());

	if (!IsValid(PlayerPawn))
	{
		return;
	}

	USpringArmComponent* Camera =
		PlayerPawn->FindComponentByClass<USpringArmComponent>();

	if (!IsValid(Camera))
	{
		return;
	}

	FRotator HorizontalRotation = Camera->GetComponentRotation();
	HorizontalRotation.Pitch = 0.0;
	HorizontalRotation.Roll = 0.0;

	const FVector ForwardDirection =
		UKismetMathLibrary::GetForwardVector(HorizontalRotation);

	const FVector RightDirection =
		UKismetMathLibrary::GetRightVector(HorizontalRotation);

	PlayerPawn->AddMovementInput(ForwardDirection, MoveInput.Y);
	PlayerPawn->AddMovementInput(RightDirection, MoveInput.X);
}

void UPoolPlayerControlsComponent::OrbitCamera()
{
	APawn* PlayerPawn = Cast<APawn>(GetOwner());

	if (!IsValid(PlayerPawn))
	{
		return;
	}

	APlayerController* PlayerController =
		Cast<APlayerController>(PlayerPawn->GetController());

	USpringArmComponent* Camera =
		PlayerPawn->FindComponentByClass<USpringArmComponent>();

	if (!IsValid(PlayerController) || !IsValid(Camera))
	{
		return;
	}

	float MouseX = 0.0f;
	float MouseY = 0.0f;
	PlayerController->GetInputMouseDelta(MouseX, MouseY);

	FRotator Rotation = Camera->GetRelativeRotation();

	Rotation.Yaw += MouseX * 2.0;
	Rotation.Pitch = FMath::Clamp(
		Rotation.Pitch + MouseY * 2.0,
		-85.0,
		-25.0
	);
	Rotation.Roll = 0.0;

	Camera->SetRelativeRotation(Rotation);
}

void UPoolPlayerControlsComponent::ZoomCamera(float ZoomInput)
{
	APawn* PlayerPawn = Cast<APawn>(GetOwner());

	if (!IsValid(PlayerPawn))
	{
		return;
	}

	USpringArmComponent* Camera =
		PlayerPawn->FindComponentByClass<USpringArmComponent>();

	if (!IsValid(Camera))
	{
		return;
	}

	const float NewLength =
		Camera->TargetArmLength - ZoomInput * 75.0f;

	Camera->TargetArmLength =
		FMath::Clamp(NewLength, 250.0f, 1800.0f);
}

void UPoolPlayerControlsComponent::AimCue(USceneComponent* CuePivot)
{
	if (bIsChargingShot)
	{
		return;
	}
	
	APawn* PlayerPawn = Cast<APawn>(GetOwner());

	if (!IsValid(PlayerPawn) || !IsValid(CuePivot))
	{
		return;
	}

	APlayerController* PlayerController =
		Cast<APlayerController>(PlayerPawn->GetController());

	if (!IsValid(PlayerController))
	{
		return;
	}

	FVector RayOrigin;
	FVector RayDirection;

	if (!PlayerController->DeprojectMousePositionToWorld(
		RayOrigin, RayDirection))
	{
		return;
	}

	if (FMath::IsNearlyZero(RayDirection.Z))
	{
		return;
	}

	const FVector CueLocation = CuePivot->GetComponentLocation();

	const double RayDistance =
		(CueLocation.Z - RayOrigin.Z) / RayDirection.Z;

	if (RayDistance <= 0.0)
	{
		return;
	}

	const FVector TargetPoint =
		RayOrigin + RayDirection * RayDistance;

	FVector Direction = TargetPoint - CueLocation;
	Direction.Z = 0.0;

	if (Direction.IsNearlyZero())
	{
		return;
	}

	const double Yaw = Direction.Rotation().Yaw;

	CuePivot->SetWorldRotation(FRotator(0.0, Yaw, 0.0));
}

void UPoolPlayerControlsComponent::StrikeBall(
	USceneComponent* CuePivot,
	float ImpulseStrength)
{
	UWorld* World = GetWorld();

	if (!IsValid(CuePivot) ||
		!IsValid(World) ||
		ImpulseStrength <= 0.0f)
	{
		return;
	}
	
	AGameModeBase* GameMode = World->GetAuthGameMode();

	UPoolGameRulesComponent* Rules = GameMode
		? GameMode->FindComponentByClass<UPoolGameRulesComponent>()
		: nullptr;

	if (Rules && (Rules->bGameOver || Rules->bWaitingForVictory))
	{
		return;
	}

	const FVector Direction =
		CuePivot->GetForwardVector().GetSafeNormal2D();

	if (Direction.IsNearlyZero())
	{
		return;
	}

	const FVector Start =
		CuePivot->GetComponentLocation() - Direction * 15.0;

	const FVector End = Start + Direction * 50.0;

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(GetOwner());
	QueryParams.bFindInitialOverlaps = true;

	FHitResult Hit;

	const bool bHit = World->SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECC_Visibility,
		FCollisionShape::MakeSphere(1.5f),
		QueryParams
	);

	if (!bHit)
	{
		return;
	}

	UPrimitiveComponent* HitComponent = Hit.GetComponent();

	if (!IsValid(HitComponent) ||
		!HitComponent->IsSimulatingPhysics())
	{
		return;
	}

	AActor* HitActor = HitComponent->GetOwner();

	UPoolBallComponent* BallLogic = IsValid(HitActor)
		? HitActor->FindComponentByClass<UPoolBallComponent>()
		: nullptr;

	if (!IsValid(BallLogic))
	{
		return;
	}

	if (!bHasMadeFirstShot &&
		BallLogic->BallType != EPoolBallType::White)
	{
		return;
	}

	HitComponent->AddImpulse(Direction * ImpulseStrength);
	bHasMadeFirstShot = true;
}

void UPoolPlayerControlsComponent::BeginCharge()
{
	UWorld* World = GetWorld();

	if (!IsValid(World))
	{
		return;
	}
	
	AGameModeBase* GameMode = World->GetAuthGameMode();

	UPoolGameRulesComponent* Rules = GameMode
		? GameMode->FindComponentByClass<UPoolGameRulesComponent>()
		: nullptr;

	if (Rules && (Rules->bGameOver || Rules->bWaitingForVictory))
	{
		return;
	}

	ChargeStartTime = World->GetTimeSeconds();
	bIsChargingShot = true;
}

void UPoolPlayerControlsComponent::ReleaseShot(
	USceneComponent* CuePivot)
{
	if (!bIsChargingShot)
	{
		return;
	}

	bIsChargingShot = false;

	UWorld* World = GetWorld();

	if (!IsValid(World))
	{
		return;
	}

	const float HeldTime = static_cast<float>(
		World->GetTimeSeconds() - ChargeStartTime);

	const float ChargeAlpha = FMath::Clamp(
		HeldTime / FMath::Max(FullChargeTime, 0.01f),
		0.0f,
		1.0f
	);

	const float MinImpulse = FMath::Max(0.0f, MinShotImpulse);
	const float MaxImpulse = FMath::Max(MinImpulse, MaxShotImpulse);

	const float ImpulseStrength = FMath::Lerp(
		MinImpulse,
		MaxImpulse,
		ChargeAlpha
	);

	StrikeBall(CuePivot, ImpulseStrength);
}

void UPoolPlayerControlsComponent::CancelCharge()
{
	bIsChargingShot = false;
}

float UPoolPlayerControlsComponent::GetChargeAlpha() const
{
	UWorld* World = GetWorld();

	if (!bIsChargingShot || !IsValid(World))
	{
		return 0.0f;
	}

	const float HeldTime = static_cast<float>(
		World->GetTimeSeconds() - ChargeStartTime);

	return FMath::Clamp(
		HeldTime / FMath::Max(FullChargeTime, 0.01f),
		0.0f,
		1.0f
	);
}
