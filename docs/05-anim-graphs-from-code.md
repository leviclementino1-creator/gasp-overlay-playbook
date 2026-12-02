# 05 · AnimBlueprint graphs from C++

> No script API edits anim graphs. An editor module in C++ can, in about forty lines per node type.

The kit's `BuildOverlayAnimBlueprint` is a complete, compiled, tested example
([source](../Plugins/GaspOverlayKit/Source/GaspOverlayKitEditor/Private/OverlayKitEditorLibrary.cpp)). The pattern:

```cpp
// 1. The asset: create once with the factory (it brings the AnimGraph and its output node).
UAnimBlueprintFactory* Factory = NewObject<UAnimBlueprintFactory>();
Factory->TargetSkeleton = Skeleton;
Factory->ParentClass = UOverlayAnimInstance::StaticClass();   // the graph will read its members
UAnimBlueprint* Blueprint = Cast<UAnimBlueprint>(AssetTools.CreateAsset(Name, Folder, UAnimBlueprint::StaticClass(), Factory));

// 2. The graph and its schema.
UEdGraph* Graph = /* Blueprint->FunctionGraphs entry named "AnimGraph" */;
const UEdGraphSchema* Schema = Graph->GetSchema();

// 3. A node: create, set its FAnimNode struct, finalize, reconstruct (pins appear from the struct).
FGraphNodeCreator<UAnimGraphNode_LayeredBoneBlend> Creator(*Graph);
UAnimGraphNode_LayeredBoneBlend* Layer = Creator.CreateNode(false);
Creator.Finalize();
Layer->Node.LayerSetup.SetNum(1);
FBranchFilter Filter;
Filter.BoneName = TEXT("clavicle_r");
Filter.BlendDepth = 0;
Layer->Node.LayerSetup[0].BranchFilters.Add(Filter);
Layer->Node.bMeshSpaceRotationBlend = false;
Layer->ReconstructNode();                                  // now BlendPoses_0 and BlendWeights_0 exist

// 4. Links.
Schema->TryCreateConnection(From->FindPin(TEXT("Pose"), EGPD_Output), Layer->FindPin(TEXT("BasePose"), EGPD_Input));

// 5. Compile and check.
FKismetEditorUtilities::CompileBlueprint(Blueprint);
const bool bOk = Blueprint->Status == BS_UpToDate || Blueprint->Status == BS_UpToDateWithWarnings;
```

## Pin names you will need

| Node | Inputs | Output |
|---|---|---|
| `UAnimGraphNode_Root` | `Result` | — |
| `UAnimGraphNode_LinkedInputPose` (a post-process graph's input) | — | `Pose` |
| `UAnimGraphNode_SaveCachedPose` | `Pose` | — (read with Use Cached Pose) |
| `UAnimGraphNode_UseCachedPose` | — | `Pose` |
| `UAnimGraphNode_SequenceEvaluator` / `_SequencePlayer` | (`ExplicitTime`) | `Pose` |
| `UAnimGraphNode_Slot` | `Source` | `Pose` |
| `UAnimGraphNode_LayeredBoneBlend` | `BasePose`, `BlendPoses_0`, `BlendWeights_0` | `Pose` |
| `UAnimGraphNode_TwoWayBlend` | `A`, `B`, `Alpha` | `Pose` |
| `UAnimGraphNode_ApplyAdditive` | `Base`, `Additive`, `Alpha` | `Pose` |
| `UAnimGraphNode_MakeDynamicAdditive` | `Base`, `Additive` | `Pose` |
| `UAnimGraphNode_BlendSpacePlayer` | `X`, `Y` (`PlayRate` once shown) | `Pose` |
| `UAnimGraphNode_ModifyBone` (component space) | `ComponentPose`, `Translation`, `Rotation`, `Alpha` | `Pose` |
| `UAnimGraphNode_LocalToComponentSpace` | `LocalPose` | `ComponentPose` |
| `UAnimGraphNode_ComponentToLocalSpace` | `ComponentPose` | `Pose` |

When unsure, print a node's pins after `ReconstructNode()` — the kit's builder adds every link to its report as
`ok` or `FAILED`, which is how every wrong name was found.

## The traps

- **A pose output takes ONE link.** A second `TryCreateConnection` from the same output silently *moves* the link; the
  node left without a source evaluates the reference pose (arms out like a T). Cache the pose (Save Cached Pose) and
  read it with several Use Cached Pose nodes, or make a new Sequence Evaluator for each use.
- **A Use Cached Pose node finds its cache by `SaveCachedPoseNode`, and after a reload by the private `NameOfCache`.**
  Set both (`FindFProperty<FStrProperty>(..., "NameOfCache")`), or it works until the asset is reopened.
- **Reading a C++ member of the parent class**: compile the Blueprint with its parent first, then
  `UK2Node_VariableGet` + `VariableReference.SetSelfMember(GET_MEMBER_NAME_CHECKED(UMyAnimInstance, Member))`, and link
  its `GetValuePin()` to the node's pin. This is how every weight in the overlay is driven from C++.
- **A hidden pin must be shown before it exists**: a blend space player's `PlayRate` is an optional pin
  (find the entry of `ShowPinForProperties` whose `PropertyName` is `PlayRate`, set `bShowPin = true`, then
  `ReconstructNode()`).
- **A Linked Anim Graph node did not expose the target's input pose pin.** Copying the target Blueprint and splicing
  into its graph worked.
- **Curves through layers**: `CurveBlendOption` on a Layered Blend Per Bone. `UseBasePose` lets the body's curves pass
  a held pose untouched; `UseMaxValue` lets a clip's curves through a layer whose weight is low.
- **Protected asset members** (`UBlendSpace::BlendParameters`, `SampleData`) are reached through reflection,
  as the details panel does: `FindFProperty<FStructProperty>(UBlendSpace::StaticClass(), "BlendParameters")`.
- **Module dependencies**: `UnrealEd`, `BlueprintGraph`, `AnimGraph`, `AnimGraphRuntime`, `AssetTools` in an
  **Editor** module. Run-time code (the parent anim instance) lives in a Runtime module the editor module depends on.

## Building blend spaces too

`BuildSpeedBlendSpace` makes a 1D blend space by ground speed; the same reflection trick sets a sample's
`RateScale` (a gait authored for a faster body played slower). For a creature, a 2D space of speed × turn using the
pack's bent gaits and its turn-on-the-spot clips is what made turning look like an animal and not a capsule.
