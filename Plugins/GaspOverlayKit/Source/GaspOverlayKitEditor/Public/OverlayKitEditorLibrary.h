// Editor helpers for Python scripts (unreal.OverlayKitEditorLibrary.*). Each fills a hole the Python API leaves:
// reading and writing properties Python cannot reach, listing a Blueprint's real variable names, Niagara module
// values, and assembling whole AnimBlueprint graphs in one typed call (UE 5.8's unreal.BlueprintGraphEditor can edit
// graphs from Python too; see docs/05 for when to use which).

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "OverlayKitEditorLibrary.generated.h"

class UAnimSequence;
class UBlendSpace;
class UBlueprint;
class UNiagaraSystem;
class USkeletalMesh;
class USkeleton;

UCLASS()
class GASPOVERLAYKITEDITOR_API UOverlayKitEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// ---- Reading and writing what Python cannot -------------------------------------------------------------------

	/** The whole object as the editor's "copy" text: every property, instanced structs included. Choosers, pose search
	 *  databases and other assets whose rows Python cannot read show up here in full. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Text")
	static FString ExportObjectText(UObject* Object);

	/** One property as text (the format the editor copies a property in). */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Text")
	static FString ExportPropertyText(UObject* Object, FName PropertyName);

	/** Writes one property from text (edit what ExportPropertyText gave, then write it back). Calls PostEditChange and
	 *  dirties the package; save it yourself. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Text")
	static bool ImportPropertyText(UObject* Object, FName PropertyName, const FString& Text);

	// ---- Blueprints ------------------------------------------------------------------------------------------------

	/** Every property of a class (and its Blueprint parents) with its C++ type: the real names, generated suffixes
	 *  included. Never guess a Blueprint variable's name. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static TArray<FString> DescribeClassProperties(UClass* Class, bool bIncludeBlueprintParents = true);

	/** Every function of a class (and its Blueprint parents) with its parameters. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static TArray<FString> DescribeClassFunctions(UClass* Class, bool bIncludeBlueprintParents = true);

	/** Every component of an actor class: native ones (on the class default object) and Blueprint ones (in each
	 *  generated class's construction script), with what each is attached to. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static TArray<FString> DescribeClassComponents(UClass* ActorClass);

	/** Adds a component to a Blueprint (or returns the existing one of that name) and compiles. Returns its template:
	 *  set its properties, then save the Blueprint. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static UActorComponent* AddBlueprintComponent(UBlueprint* Blueprint, TSubclassOf<UActorComponent> ComponentClass, FName ComponentName);

	/** Adds a bool member variable to a Blueprint if it has none of that name, and compiles. A data-only way to give a
	 *  chooser something to read without touching any graph. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static bool AddBlueprintBoolVariable(UBlueprint* Blueprint, FName VariableName);

	/** Compiles a Blueprint and says whether it is up to date afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static bool CompileBlueprint(UBlueprint* Blueprint);

	/** Makes a socket on the mesh's skeleton if it has none of that name and returns the socket's transform. An
	 *  existing socket is NEVER overwritten: whoever moved it by hand in the Skeleton editor is right. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Blueprint")
	static FTransform EnsureSkeletonSocket(USkeletalMesh* Mesh, FName SocketName, FName BoneName, const FTransform& Seed, bool& bCreated);

	// ---- Niagara ---------------------------------------------------------------------------------------------------

	/** Every rapid iteration parameter (the values typed into a module's inputs) of every script of a system:
	 *  "script | name | type | numbers". */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Niagara")
	static TArray<FString> DescribeNiagaraParameters(UNiagaraSystem* System);

	/** Writes every rapid iteration parameter whose name ENDS with NameEnd (".SpawnCount", "Lifetime Min"...). Floats,
	 *  vectors and colours take that many values; ints and bools take the first value rounded. Returns how many were
	 *  set. Compile the system afterwards. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Niagara")
	static int32 SetNiagaraParameter(UNiagaraSystem* System, const FString& NameEnd, const TArray<float>& Values);

	/** Sets every emitter of the system to local space (or world space). */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Niagara")
	static int32 SetNiagaraLocalSpace(UNiagaraSystem* System, bool bLocal);

	/** Compiles a Niagara system and waits for it. Needs a renderer: never run the commandlet with -nullrhi. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Niagara")
	static bool CompileNiagaraSystem(UNiagaraSystem* System);

	// ---- Animation assets from code --------------------------------------------------------------------------------

	/** A 1D blend space of clips by ground speed (cm/s), made or rebuilt in place at PackagePath. */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Animation")
	static UBlendSpace* BuildSpeedBlendSpace(const FString& PackagePath, USkeleton* Skeleton, const TArray<UAnimSequence*>& Clips, const TArray<float>& Speeds);

	/**
	 * Builds (or rebuilds in place) an overlay AnimBlueprint whose parent class is UOverlayAnimInstance, to be put on a
	 * GASP character's mesh as its post-process instance (UGaspOverlayLibrary::ApplyOverlay). The graph:
	 *
	 *   input pose (GASP's finished pose) -> [upper-body slot layer] -> cache "Body"
	 *   carried  = CarryPose held, plus ArmShare of (Body minus RestPose)          (the held pose keeps the body's sway)
	 *   arm      = Layered Blend Per Bone from ArmRootBone: base Body, blend carried
	 *   switch   = TwoWayBlend(arm, Body) by CarryOff                              (a clip that brings its own arms)
	 *   fingers  = Layered Blend Per Bone of GripBones: the carried pose's fingers, by GripAlpha
	 *   -> output
	 *
	 * CarryPose: one clip whose first frame is the pose with the weapon held. RestPose: GASP's own standing idle (the
	 * pose the "body's motion" is measured from). ArmRootBone: "clavicle_r" for one arm, "spine_01" for the whole
	 * upper body. bRootSpace: blend rotations in the root bone's space (needed from the spine: GASP's root lags the
	 * capsule in a pivot and a mesh-space blend twists trunk against legs). GripBones: the finger roots of the hands
	 * that hold something ("index_01_r", "middle_01_r", ...): an additive pose cannot close a hand, so fingers are
	 * replaced, not added. UpperBodySlot (may be None): a slot from UpperBodyRootBone up for clips that play over
	 * locomotion. Returns a report; a line starting with "FAILED" means it did not build. Save the asset afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "Overlay Kit|Animation")
	static TArray<FString> BuildOverlayAnimBlueprint(const FString& PackagePath, USkeleton* Skeleton, UAnimSequence* CarryPose, UAnimSequence* RestPose,
		FName ArmRootBone, bool bRootSpace, const TArray<FName>& GripBones, FName UpperBodySlot, FName UpperBodyRootBone);
};
