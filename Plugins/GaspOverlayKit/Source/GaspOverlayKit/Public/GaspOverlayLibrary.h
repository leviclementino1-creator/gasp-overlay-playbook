// Run-time helpers for an overlay over GASP. Each one exists because the obvious call did something wrong.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "GaspOverlayLibrary.generated.h"

class USkeletalMeshComponent;
class UAnimInstance;

UCLASS()
class GASPOVERLAYKIT_API UGaspOverlayLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Puts an overlay class on as the mesh's post-process anim instance (or clears it with null), restarting ONLY that
	 * instance. SetOverridePostProcessAnimBP's default (bReinitAnimInstances = true) restarts every anim instance on the
	 * mesh: GASP's motion matching starts over, the playing montage is cut, and for one frame the body shows a bare
	 * pose. Changing the overlay in the middle of a move is then a visible glitch.
	 */
	UFUNCTION(BlueprintCallable, Category = "GASP Overlay")
	static void ApplyOverlay(USkeletalMeshComponent* Mesh, TSubclassOf<UAnimInstance> OverlayClass);

	/**
	 * Writes a bool member of an anim instance (or any object) found by the START of its name. Blueprint struct members
	 * and some variables carry generated suffixes ("WantsToStrafe_12_ABCD..."); matching by prefix survives that.
	 * Returns false when no bool property starts with Prefix.
	 */
	UFUNCTION(BlueprintCallable, Category = "GASP Overlay")
	static bool SetBoolByPrefix(UObject* Target, const FString& Prefix, bool bValue);

	/** The same for a float or double member. */
	UFUNCTION(BlueprintCallable, Category = "GASP Overlay")
	static bool SetFloatByPrefix(UObject* Target, const FString& Prefix, float Value);

	/** The same for a byte or enum member (GASP's Gait, Stance, MovementState are Blueprint enums: bytes). */
	UFUNCTION(BlueprintCallable, Category = "GASP Overlay")
	static bool SetByteByPrefix(UObject* Target, const FString& Prefix, uint8 Value);

	/** Reads a byte or enum member by prefix (-1 when there is none). */
	UFUNCTION(BlueprintPure, Category = "GASP Overlay")
	static int32 GetByteByPrefix(UObject* Target, const FString& Prefix);

	/**
	 * Asks GASP's motion matching to search again on the next update, by writing the other stance into the AnimBP's own
	 * Stance (and Stance_LastFrame), so the next update sees a change when it reads the character's real stance. GASP only leaves its current clip when movement state, gait or stance changed since the last frame
	 * (its Get_MMInterruptMode); a standing body that raises a guard changes none of them, so a new database offered by
	 * the chooser is ignored until the body moves. Call it on the frame a flag your chooser reads changes, AT THE END of
	 * the frame (TG_PostUpdateWork), after GASP has written its own state.
	 * StanceName and LastFrameName are prefixes ("Stance", "Stance_LastFrame" in GASP 5.8).
	 */
	UFUNCTION(BlueprintCallable, Category = "GASP Overlay")
	static bool NudgeMotionMatching(UAnimInstance* GaspInstance, const FString& StanceName = TEXT("Stance"), const FString& LastFrameName = TEXT("Stance_LastFrame"));
};
