#include "GaspOverlayLibrary.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "UObject/UnrealType.h"

namespace
{
	template <typename TProperty>
	TProperty* FindByPrefix(const UObject* Target, const FString& Prefix)
	{
		if (!Target)
		{
			return nullptr;
		}
		// Exact name first, then the first one that starts with it.
		for (TFieldIterator<TProperty> It(Target->GetClass()); It; ++It)
		{
			if (It->GetName() == Prefix)
			{
				return *It;
			}
		}
		for (TFieldIterator<TProperty> It(Target->GetClass()); It; ++It)
		{
			if (It->GetName().StartsWith(Prefix))
			{
				return *It;
			}
		}
		return nullptr;
	}
}

void UGaspOverlayLibrary::ApplyOverlay(USkeletalMeshComponent* Mesh, TSubclassOf<UAnimInstance> OverlayClass)
{
	if (!Mesh)
	{
		return;
	}
	// false: do not restart the main instance. Then initialise the anim script instances without resetting the main one,
	// which is what makes the new post-process instance.
	Mesh->SetOverridePostProcessAnimBP(OverlayClass, false);
	Mesh->InitializeAnimScriptInstance(false);
}

bool UGaspOverlayLibrary::SetBoolByPrefix(UObject* Target, const FString& Prefix, bool bValue)
{
	if (FBoolProperty* Property = FindByPrefix<FBoolProperty>(Target, Prefix))
	{
		Property->SetPropertyValue_InContainer(Target, bValue);
		return true;
	}
	return false;
}

bool UGaspOverlayLibrary::SetFloatByPrefix(UObject* Target, const FString& Prefix, float Value)
{
	if (FDoubleProperty* AsDouble = FindByPrefix<FDoubleProperty>(Target, Prefix))
	{
		AsDouble->SetPropertyValue_InContainer(Target, Value);
		return true;
	}
	if (FFloatProperty* AsFloat = FindByPrefix<FFloatProperty>(Target, Prefix))
	{
		AsFloat->SetPropertyValue_InContainer(Target, Value);
		return true;
	}
	return false;
}

bool UGaspOverlayLibrary::SetByteByPrefix(UObject* Target, const FString& Prefix, uint8 Value)
{
	if (FByteProperty* AsByte = FindByPrefix<FByteProperty>(Target, Prefix))
	{
		AsByte->SetPropertyValue_InContainer(Target, Value);
		return true;
	}
	if (FEnumProperty* AsEnum = FindByPrefix<FEnumProperty>(Target, Prefix))
	{
		AsEnum->GetUnderlyingProperty()->SetIntPropertyValue(AsEnum->ContainerPtrToValuePtr<void>(Target), static_cast<int64>(Value));
		return true;
	}
	return false;
}

int32 UGaspOverlayLibrary::GetByteByPrefix(UObject* Target, const FString& Prefix)
{
	if (const FByteProperty* AsByte = FindByPrefix<FByteProperty>(Target, Prefix))
	{
		return AsByte->GetPropertyValue_InContainer(Target);
	}
	if (const FEnumProperty* AsEnum = FindByPrefix<FEnumProperty>(Target, Prefix))
	{
		return static_cast<int32>(AsEnum->GetUnderlyingProperty()->GetSignedIntPropertyValue(AsEnum->ContainerPtrToValuePtr<void>(Target)));
	}
	return -1;
}

bool UGaspOverlayLibrary::NudgeMotionMatching(UAnimInstance* GaspInstance, const FString& StanceName, const FString& LastFrameName)
{
	const int32 Stance = GetByteByPrefix(GaspInstance, StanceName);
	if (Stance < 0)
	{
		return false;
	}
	// GASP's update does "Stance_LastFrame = Stance; Stance = <the character's>". Writing the OTHER value into Stance
	// (and its last-frame twin) at the end of this frame makes the next update copy a stance that differs from the one
	// it then reads from the character: a change of stance, so motion matching searches again. Writing only the
	// last-frame member does nothing (the update overwrites it first). The stance enum has two values (stand, crouch).
	const uint8 Other = static_cast<uint8>(Stance == 0 ? 1 : 0);
	SetByteByPrefix(GaspInstance, LastFrameName, Other);
	// (exact name first: "Stance" would otherwise also match "Stance_LastFrame")
	return SetByteByPrefix(GaspInstance, StanceName, Other);
}
