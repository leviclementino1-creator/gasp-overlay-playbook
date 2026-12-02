# 04 · Editor scripting in Python

> Every asset in the game is rebuilt by a script that can be run again. The editor is for looking.

## Running a script without the editor

```powershell
UnrealEditor-Cmd.exe MyGame.uproject -run=pythonscript -script="C:/MyGame/Scripts/setup.py" -unattended -nopause -nosplash [-nullrhi]
```

[`tools/run_python.ps1`](../tools/run_python.ps1) wraps this with every check below.

| Trap | What to do |
|---|---|
| **A syntax error is silent**: the commandlet exits, the old report stays, and you read yesterday's numbers | `python -m py_compile` the script first, and check the report file's date against the run's start |
| **Only `unreal.log_warning` reaches captured output** | every script writes its own report file under `Saved/`; the runner prints it |
| **Backslashes in `-script=` are eaten** | forward slashes |
| **The asset registry has not scanned everything** in a commandlet: `load_asset` says "could not be found in the Asset Registry" for a file on disk | `AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([folder], True)` first |
| **`-nullrhi` breaks** Niagara compiles and the FBX exporter (which also wants `-AllowCommandletRendering`) | render when you need it |
| **Two processes, one project**: a commandlet while the editor has the same project open | never; close the editor (ask whoever is using it) |
| **Python drops the `b` prefix on bools** (`bForceRootLock` is `force_root_lock`) | `describe_class_properties` shows the C++ names; Python uses snake case without `b` |
| **`unreal.Quat()` is all zeros, not the identity** | write `unreal.Quat(0, 0, 0, 1)`; a "no rotation" written with `Quat()` was a 180° turn |
| **A value that starts with a dash is lost through `powershell -File`** | call scripts with `&` |
| **A patch with quotes or apostrophes breaks a bash heredoc**, even quoted | write it to a file with an editor/tool, then run it |

## Reaching what Python cannot

The Python API covers properties marked editable; choosers, pose search databases, some struct arrays and Niagara module
inputs are out of reach. (Graphs are not, since UE 5.8: `unreal.BlueprintGraphEditor` creates and connects nodes, anim
graphs included. See [05](05-anim-graphs-from-code.md#from-python-ue-58).) The kit's editor library fills the gaps:

```python
lib = unreal.OverlayKitEditorLibrary
text = lib.export_property_text(chooser, "RootData")         # the editor's copy text
text = text.replace("NewEnumerator1", "NewEnumerator2")      # edit it as text
lib.import_property_text(chooser, "RootData", text)          # write it back (PostEditChange + dirty)
unreal.EditorAssetLibrary.save_loaded_asset(chooser)

for line in lib.describe_class_properties(gasp_abp_class, True):   # never guess a Blueprint variable's name
    print(line)

lib.add_blueprint_bool_variable(gasp_abp, "MyGameArmed")    # a data-only addition, then a chooser row that reads it
lib.set_niagara_parameter(system, "SpawnCount", [14])        # a module's typed-in value, by the end of its name
lib.compile_niagara_system(system)
```

[`python/dump_object.py`](../python/dump_object.py) dumps any asset (or one property) to a text file;
[`python/describe_class.py`](../python/describe_class.py) lists a class's members, functions and components.

## Idempotent setup scripts

- **Run again = same result.** Rebuild assets in place (load, clear, refill) rather than delete-and-create: deleting
  fails while something references the asset.
- **Never overwrite what a person tuned by hand.** Sockets are *seeded* only when missing; everything else reads
  them (`EnsureSkeletonSocket`). To reseed, the person deletes the socket.
- **Order matters and is written down.** A script that rewrites shared data (the hero's granted abilities) forces the
  ones after it to run again.
- **A graph rebuilt in place keeps what an older builder left.** Either wipe the graph each time (the kit's builder
  does), or put a generation number in the asset's name (`ABP_SwordOverlay_7`) and delete the old ones once nothing
  points at them. An overlay rebuilt in place for weeks held a second, forgotten hip drop.
- **A copy made with `duplicate_asset` must be saved**: unsaved, a graph that names it pointed at an asset not on disk
  and the whole body stood in its rest pose ("references an unknown" in the game's log).
- **Long scripts save stage by stage** and accept a list of stages to run (`MYGAME_STAGES=sword,bow`), so a run that
  died at minute 40 does not start over.

## Reading a clip in numbers

```python
ext = unreal.AnimPoseExtensions
pose = ext.get_anim_pose_at_time(clip, t, unreal.AnimPoseEvaluationOptions())
p = ext.get_bone_pose(pose, "hand_r", unreal.AnimPoseSpaces.WORLD).translation
```

[`python/clip_pose.py`](../python/clip_pose.py) writes any bones of any clips, frame by frame, to a text file. Most
questions about a pack ("which hand holds the weapon when", "how fast does it walk", "where is the blade at its
fastest") are twenty lines on top of that.
