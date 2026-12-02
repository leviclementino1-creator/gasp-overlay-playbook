"""Dumps an asset as the editor's copy text (or one property of it) to Saved/dump_object.txt.

    $env:DUMP_ASSET = "/Game/Blueprints/Data/CHT_PoseSearchDatabases"   # GASP's pose-search chooser, for example
    $env:DUMP_PROPERTY = ""                                              # optional: one property, e.g. "RootData"
    & tools\run_python.ps1 -Project <.uproject> -Script python\dump_object.py

Choosers and pose search databases cannot be read through Python properties; their text can. To change one: edit the
text of a property and write it back with unreal.OverlayKitEditorLibrary.import_property_text(asset, name, text),
then save the asset. Chooser enum rows use the user enum's internal names (E_Gait::NewEnumerator1).
"""
import os
import unreal

lib = unreal.OverlayKitEditorLibrary
path = os.environ.get("DUMP_ASSET", "")
prop = os.environ.get("DUMP_PROPERTY", "")
out = []
if not path:
    out.append("set DUMP_ASSET")
else:
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([path.rsplit("/", 1)[0]], True)
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not asset:
        out.append("NOT FOUND " + path)
    elif prop:
        out.append(lib.export_property_text(asset, prop))
    else:
        out.append(lib.export_object_text(asset))

open(os.path.join(unreal.Paths.project_saved_dir(), "dump_object.txt"), "w", encoding="utf-8").write("\n".join(out) + "\n")
unreal.log_warning("dump_object: %d characters" % sum(len(l) for l in out))
