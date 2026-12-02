"""Lists a class's members, functions and components (Blueprint parents included) to Saved/describe_class.txt.

    $env:DESCRIBE_CLASS = "/Game/Blueprints/SandboxCharacter_CMC_ABP"     # a Blueprint asset, or /Script/Module.Class
    & tools\run_python.ps1 -Project <.uproject> -Script python\describe_class.py

Never guess a Blueprint variable's name: GASP's struct members carry generated suffixes.
"""
import os
import unreal

lib = unreal.OverlayKitEditorLibrary
target = os.environ.get("DESCRIBE_CLASS", "/Script/Engine.Character")
out = ["class " + target]

if target.startswith("/Script/"):
    cls = unreal.load_class(None, target)
else:
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([target.rsplit("/", 1)[0]], True)
    asset = unreal.EditorAssetLibrary.load_asset(target)
    cls = asset.generated_class() if asset and hasattr(asset, "generated_class") else None

if not cls:
    out.append("NOT FOUND")
else:
    out.append("== properties")
    out += [str(l) for l in lib.describe_class_properties(cls, True)]
    out.append("== functions")
    out += [str(l) for l in lib.describe_class_functions(cls, True)]
    out.append("== components")
    out += [str(l) for l in lib.describe_class_components(cls)]

open(os.path.join(unreal.Paths.project_saved_dir(), "describe_class.txt"), "w", encoding="utf-8").write("\n".join(out) + "\n")
unreal.log_warning("describe_class: %d lines" % len(out))
