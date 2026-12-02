#include "OverlayAnimInstance.h"

#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

float UOverlayAnimInstance::ComputeWantedCarryOff() const
{
	if (bCarryHeldOff)
	{
		return 1.f;
	}
	float Want = 0.f;
	const USkeletalMeshComponent* Mesh = GetOwningComponent();
	const UAnimInstance* Main = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (Main && Main != this)
	{
		// The body's blended curve. On its own it stays high long after a clip has mostly left (0.7 with a tenth of the
		// clip left), so a clip that is blending out counts by its own weight as well.
		Want = Main->GetCurveValue(OffCurve);
		if (Want > 0.f)
		{
			float Strongest = 0.f;
			for (const FAnimMontageInstance* Instance : Main->MontageInstances)
			{
				if (Instance && Instance->Montage)
				{
					Strongest = FMath::Max(Strongest, Instance->GetWeight());
				}
			}
			if (Main->MontageInstances.Num() > 0)
			{
				Want = FMath::Min(Want, Strongest);
			}
		}
	}
	// A clip on this overlay's own slots (an upper-body swing, a draw on the move) holds the carry off while it is ACTIVE,
	// not while it is merely blending out: otherwise the carry comes back only after the clip is gone and the arms pass
	// through the body's loose pose on the way.
	for (const FAnimMontageInstance* Instance : MontageInstances)
	{
		if (Instance && Instance->Montage && Instance->IsActive())
		{
			Want = 1.f;
		}
	}
	return FMath::Clamp(Want, 0.f, 1.f);
}

void UOverlayAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);
	Wanted = ComputeWantedCarryOff();
	if (Wanted > Linear)
	{
		// Wait a little before giving way, then go over CarryRise.
		HeldFor += DeltaSeconds;
		if (HeldFor >= CarryHold || Wanted >= 1.f && bCarryHeldOff)
		{
			Linear = FMath::Min(Wanted, Linear + DeltaSeconds / FMath::Max(CarryRise, 0.01f));
		}
	}
	else
	{
		HeldFor = 0.f;
		Linear = FMath::Max(Wanted, Linear - DeltaSeconds / FMath::Max(CarryFall, 0.01f));
	}
	// Eased: a linear blend between two poses reads as a mechanical slide.
	CarryOff = FMath::SmoothStep(0.f, 1.f, Linear);
}
