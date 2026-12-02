// The parent class of an overlay AnimBlueprint (a post-process anim instance that sits after GASP's whole graph).
//
// The graph built by UOverlayKitEditorLibrary::BuildOverlayAnimBlueprint reads these members with plain
// "Get" nodes. Everything that decides HOW MUCH of the overlay shows is worked out here, in C++, once a frame,
// and not with curve nodes inside the graph: a graph cannot easily wait, ease or remember, and a carry that
// follows a curve directly snaps (see docs: "CarryOff, not the curve").

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "OverlayAnimInstance.generated.h"

UCLASS(Blueprintable)
class GASPOVERLAYKIT_API UOverlayAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** 0: the carried pose shows. 1: the body's own pose shows (a clip that brings its own arms is playing). Eased. */
	UPROPERTY(BlueprintReadOnly, Category = "Overlay")
	float CarryOff = 0.f;

	/** How much of the body's own motion (GASP's sway, breathing, run) is added back onto the held pose. 0 = a frozen
	 *  pose glued to the chest (looks stiff), 1 = all of it (the held weapon swings with every stride). Arms holding one
	 *  handle with two hands want 0 to 0.1; a free arm 0.3 to 0.5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float ArmShare = 0.3f;

	/** Weight of the fingers' layer (the carried pose's fingers on top of everything). 1 almost always. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float GripAlpha = 1.f;

	/** The curve a clip carries at 1 when it brings its own arms (an attack, a draw, a reaction). Read from the MAIN
	 *  anim instance of the mesh (GASP's), not from this one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	FName OffCurve = TEXT("overlay_off");

	/** Seconds the curve must stay up before the carry starts to give way (short blips do not flicker the arms). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float CarryHold = 0.15f;

	/** Seconds for the carry to give way completely. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float CarryRise = 0.5f;

	/** Seconds for the carry to come back. Too fast and a two-handed weapon's second hand leaves the handle on the way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Overlay")
	float CarryFall = 0.3f;

	/** Gameplay can hold the carry off by hand (while a weapon is put away, for example). */
	UPROPERTY(BlueprintReadWrite, Category = "Overlay")
	bool bCarryHeldOff = false;

	/** The raw, un-eased value this frame (for debugging and for films). */
	UFUNCTION(BlueprintPure, Category = "Overlay")
	float GetWantedCarryOff() const { return Wanted; }

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	/** What the carry should be now, before easing: override to add your own reasons (an aim, a mount...). */
	virtual float ComputeWantedCarryOff() const;

private:
	float Wanted = 0.f;
	float Linear = 0.f;
	float HeldFor = 0.f;
};
