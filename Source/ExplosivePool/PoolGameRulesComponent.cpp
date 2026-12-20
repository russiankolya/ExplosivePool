#include "PoolGameRulesComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "PoolBallComponent.h"
#include "TimerManager.h"

UPoolGameRulesComponent::UPoolGameRulesComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UPoolGameRulesComponent::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();

	if (!World)
	{
		return;
	}
	
	RemainingBlueBalls = 0;
	RemainingYellowBalls = 0;
	
	bGameOver = false;
	bWaitingForVictory = false;
	
	if (!SpawnBalls())
	{
		bGameOver = true;

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				100,
				30.0f,
				FColor::Red,
				TEXT("Ошибка создания шаров."));
		}

		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		UPoolBallComponent* Ball =
			It->FindComponentByClass<UPoolBallComponent>();

		if (!Ball)
		{
			continue;
		}

		if (Ball->BallType == EPoolBallType::Blue)
		{
			++RemainingBlueBalls;
		}
		else if (Ball->BallType == EPoolBallType::Yellow)
		{
			++RemainingYellowBalls;
		}
	}

	ShowCounters();
}

void UPoolGameRulesComponent::ShowCounters() const
{
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			100,
			8.0f,
			FColor::Cyan,
			FString::Printf(
				TEXT("Синих осталось: %d | Жёлтых осталось: %d"),
				RemainingBlueBalls,
				RemainingYellowBalls));
	}
}

void UPoolGameRulesComponent::NotifyBallPocketed(
	EPoolBallType PocketedType)
{
	if (bGameOver)
	{
		return;
	}

	switch (PocketedType)
	{
	case EPoolBallType::Blue:
		RemainingBlueBalls =
			FMath::Max(0, RemainingBlueBalls - 1);
		break;

	case EPoolBallType::Yellow:
		RemainingYellowBalls =
			FMath::Max(0, RemainingYellowBalls - 1);
		break;

	case EPoolBallType::Black:
		bGameOver = true;
		
		bWaitingForVictory = false;

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(VictoryCheckTimer);
		}

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				100,
				30.0f,
				FColor::Red,
				TEXT("Поражение: чёрный шар попал в лузу."));
		}

		return;

	default:
		return;
	}

	ShowCounters();
	
	if (RemainingBlueBalls == 0 &&
	RemainingYellowBalls == 0 &&
	!bWaitingForVictory)
	{
		UWorld* World = GetWorld();

		if (!World)
		{
			return;
		}

		bWaitingForVictory = true;

		World->GetTimerManager().SetTimer(
			VictoryCheckTimer,
			this,
			&UPoolGameRulesComponent::CheckVictory,
			0.1f,
			true);

		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(
				100,
				30.0f,
				FColor::Yellow,
				TEXT("Синие и жёлтые забиты. Ждём остановки шаров..."));
		}
	}
}

void UPoolGameRulesComponent::CheckVictory()
{
	UWorld* World = GetWorld();

	if (!World || bGameOver || !bWaitingForVictory)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* BallActor = *It;

		if (BallActor->IsActorBeingDestroyed() ||
			!BallActor->FindComponentByClass<UPoolBallComponent>())
		{
			continue;
		}

		UStaticMeshComponent* BallMesh =
			BallActor->FindComponentByClass<UStaticMeshComponent>();

		if (BallMesh &&
			BallMesh->IsSimulatingPhysics() &&
			BallMesh->IsAnyRigidBodyAwake())
		{
			return;
		}
	}

	World->GetTimerManager().ClearTimer(VictoryCheckTimer);

	bWaitingForVictory = false;
	bGameOver = true;

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(
			100,
			30.0f,
			FColor::Green,
			TEXT("Победа! Все синие и жёлтые шары забиты."));
	}
}

bool UPoolGameRulesComponent::FindFreeBallLocation(
	FVector& OutLocation,
	const AActor* IgnoredActor) const
{
	UWorld* World = GetWorld();

	if (!World)
	{
		return false;
	}

	const float MinimumDistanceSquared =
		FMath::Square(MinimumBallDistance);

	for (int32 Attempt = 0; Attempt < 100; ++Attempt)
	{
		const FVector Candidate = PlacementCenter + FVector(
			FMath::FRandRange(
				-PlacementHalfSize.X, PlacementHalfSize.X),
			FMath::FRandRange(
				-PlacementHalfSize.Y, PlacementHalfSize.Y),
			0.0);

		bool bFree = true;

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* OtherActor = *It;

			if (OtherActor == IgnoredActor ||
				OtherActor->IsActorBeingDestroyed() ||
				!OtherActor->FindComponentByClass<UPoolBallComponent>())
			{
				continue;
			}

			if (FVector::DistSquared2D(
					Candidate, OtherActor->GetActorLocation())
				< MinimumDistanceSquared)
			{
				bFree = false;
				break;
			}
		}

		if (bFree)
		{
			OutLocation = Candidate;
			return true;
		}
	}

	return false;
}

bool UPoolGameRulesComponent::SpawnBalls()
{
	UWorld* World = GetWorld();

	if (!World || !BallClass)
	{
		UE_LOG(LogTemp, Error, TEXT("В Rules не задан BallClass."));
		return false;
	}

	const EPoolBallType BallTypes[] =
	{
		EPoolBallType::White,
		EPoolBallType::Black,
		EPoolBallType::Red,
		EPoolBallType::Red,
		EPoolBallType::Red,
		EPoolBallType::Blue,
		EPoolBallType::Blue,
		EPoolBallType::Blue,
		EPoolBallType::Yellow,
		EPoolBallType::Yellow,
		EPoolBallType::Yellow
	};

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride =
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.TransformScaleMethod =
		ESpawnActorScaleMethod::MultiplyWithRoot;

	for (EPoolBallType Type : BallTypes)
	{
		FVector SpawnLocation = WhiteStartLocation;

		if (Type != EPoolBallType::White &&
			!FindFreeBallLocation(SpawnLocation))
		{
			UE_LOG(LogTemp, Error,
				TEXT("Не найдено свободное место для шара."));
			return false;
		}

		AActor* BallActor = World->SpawnActor<AActor>(
			BallClass.Get(),
			SpawnLocation,
			FRotator::ZeroRotator,
			SpawnParams);

		if (!IsValid(BallActor))
		{
			return false;
		}

		UPoolBallComponent* Ball =
			BallActor->FindComponentByClass<UPoolBallComponent>();

		if (!Ball)
		{
			UE_LOG(LogTemp, Error,
				TEXT("У созданного шара нет PoolBallComponent."));

			BallActor->Destroy();
			return false;
		}

		Ball->ApplyBallType(Type);
	}

	return true;
}
