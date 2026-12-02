# 05 · AnimBlueprint graphs from code (C++ or Python)

> Two ways to build an AnimGraph from code: an editor module in **C++** (what the kit does), or, since UE 5.8,
> **Python** through `unreal.BlueprintGraphEditor`. C++ is typed and language-proof; Python needs no build.

## From Python (UE 5.8)

The engine's `BlueprintEditorLibrary` module exposes graph editing to Python: `unreal.BlueprintGraphEditor` (one per
graph), `unreal.BlueprintEditorLibrary` (static helpers) and `unreal.BlueprintGraphPin`. It works on AnimGraphs too.
Tested on 5.8.4, in a commandlet: a Layered Blend Per Bone created in an AnimGraph, its pins listed
(`BasePose, BlendPoses_0, BlendWeights_0, Pose`) and a cached pose connected into it.

```python
B, G = unreal.BlueprintEditorLibrary, unreal.BlueprintGraphEditor
ed = G.get_graph_editor_by_name(anim_blueprint, "AnimGraph")
names = [str(n) for n in ed.list_available_nodes([])]          # every node the graph's menu offers, "Category|Name"
layer = ed.create_node_from_name(next(n for n in names if n.startswith("Animation|Blends|")
                                      and "layered" in n.lower()), unreal.Vector2D(0, 400), [])
cached = next(n for n in ed.list_all_nodes() if n.get_class().get_name() == "AnimGraphNode_UseCachedPose")
B.find_output_pin(cached, "Pose").try_create_connection(B.find_input_pin(layer, "BasePose"))
getter = ed.add_get_member_variable_node("MyWeight")                 # read a member of the parent class
B.compile_blueprint(anim_blueprint)
```

Traps found on the way:

- **Node names are the editor's menu names, in the editor's language.** On a Portuguese editor the Layered Blend
  Per Bone is `Animation|Blends|Mesclagememcamadasporosso`. A script that hard-codes English names breaks on another
  language: pick nodes by category plus a test, or by the node's class after creating it.
- Every argument is required, even the empty ones: `list_available_nodes(context_pins)`,
  `create_node_from_name(name, location, context_pins)`.
- The menu lists 30,000+ actions; filter on `Animation|` (52 entries on a stock 5.8 editor).
- A node's own settings live in its `node` struct: read it with `get_editor_property("node")`, change it, write it
  back (a third-party GASP kit swaps a Sequence Evaluator's clip this way). Only that case has been seen working;
  `LayerSetup` branch filters were not tried from Python.
- Hidden pins (a Motion Matching node's `SearchThrottleTime`) need their entry in `show_pin_for_properties` set and
  the node reconstructed. The same kit does that by re-setting the node's `update_function` with
  `notify_mode=ALWAYS`.

Use Python for small, local edits to an existing graph (add a variable, wire one pin, swap a clip). Use C++ for a graph
you build whole and rebuild often: it compiles with the project, it is typed, and it does not depend on menu names.

## From C++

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
