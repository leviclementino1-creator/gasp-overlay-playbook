// Helpers for tests that drive the game by themselves (no keys pressed), off screen, while you keep using the PC.

#pragma once

#include "CoreMinimal.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"

namespace PlaybookTest
{
	/**
	 * Cuts the test's player off from the keyboard, the mouse and the gamepad: every Enhanced Input mapping of the local
	 * player is removed and look input ignored. XInput reaches a window that has no focus: with another game open, a
	 * test's character walked, sprinted and dodged by itself whenever a pad was touched. Tests call abilities and
	 * AddMovementInput directly, so they lose nothing. Cheap to call every tick.
	 */
	inline void IsolateFromDevices(APlayerController* PC)
	{
		static TWeakObjectPtr<APlayerController> Done;
		static TWeakObjectPtr<APawn> DonePawn;
		if (!PC || (Done.Get() == PC && DonePawn.Get() == PC->GetPawn()))
		{
			return;
		}
		Done = PC;
		DonePawn = PC->GetPawn();
		if (const ULocalPlayer* Local = PC->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Input = Local->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
			{
				Input->ClearAllMappings();
			}
		}
		PC->SetIgnoreLookInput(true);
	}

	/**
	 * A spot Distance away from Around where Who's capsule fits, on the same floor as Around, with a clear line to it.
	 * Tries the preferred direction first, then turns round the circle 30 degrees at a time. Returns false and leaves
	 * OutSpot alone when there is none: then do not move the character at all. A test that teleports "150 cm from the
	 * monster" without looking puts the character inside a bench, on a ledge or behind a wall, and the failure that
	 * follows is the stage's, not the code's.
	 */
	inline bool FindFreeSpotNear(const ACharacter* Who, const AActor* Around, const FVector& PreferredDirection, float Distance, FVector& OutSpot)
	{
		const UWorld* World = Who ? Who->GetWorld() : nullptr;
		if (!World || !Around)
		{
			return false;
		}
		const UCapsuleComponent* Capsule = Who->GetCapsuleComponent();
		const float Radius = Capsule->GetScaledCapsuleRadius();
		const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
		const FVector Centre = Around->GetActorLocation();
		FVector First = PreferredDirection.GetSafeNormal2D();
		if (First.IsNearlyZero())
		{
			First = FVector::ForwardVector;
		}
		float TargetFloorZ = Centre.Z;
		if (const ACharacter* Target = Cast<ACharacter>(Around))
		{
			TargetFloorZ -= Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		}
		FCollisionQueryParams Params(SCENE_QUERY_STAT(PlaybookTestPlacement), false, Who);
		Params.AddIgnoredActor(Around);
		for (int32 Step = 0; Step < 12; ++Step)
		{
			const float Degrees = ((Step + 1) / 2) * 30.f * (Step % 2 == 0 ? 1.f : -1.f);
			const FVector Direction = First.RotateAngleAxis(Degrees, FVector::UpVector);
			FVector Spot = Centre + Direction * Distance;
			Spot.Z = TargetFloorZ + HalfHeight;
			FHitResult Floor;
			if (!World->LineTraceSingleByChannel(Floor, Spot + FVector(0, 0, HalfHeight), Spot - FVector(0, 0, HalfHeight + 150.f), ECC_Visibility, Params))
			{
				continue; // nothing to stand on
			}
			if (FMath::Abs(Floor.ImpactPoint.Z - TargetFloorZ) > 25.f)
			{
				continue; // a bench, a step or a ledge, not the target's floor
			}
			Spot.Z = Floor.ImpactPoint.Z + HalfHeight + 2.f;
			if (World->OverlapBlockingTestByChannel(Spot + FVector(0, 0, 6.f), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Radius + 6.f, HalfHeight - 4.f), Params))
			{
				continue; // inside or touching something
			}
			FHitResult Sight;
			if (World->LineTraceSingleByChannel(Sight, Spot, Centre, ECC_Visibility, Params))
			{
				continue; // something between the spot and the target
			}
			OutSpot = Spot;
			return true;
		}
		return false;
	}
}
