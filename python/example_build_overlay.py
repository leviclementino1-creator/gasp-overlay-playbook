"""Builds an overlay AnimBlueprint with GaspOverlayKit, and checks it, from a commandlet:

    tools/run_python.ps1 -Project <your .uproject> -Script python/example_build_overlay.py

Environment variables (all optional; the defaults use the engine's own tutorial mannequin, so it runs in an empty
project):
    OVERLAY_SKELETON  the skeleton asset
    OVERLAY_CARRY     a clip whose FIRST frame is the pose with the weapon held
    OVERLAY_REST      GASP's own standing idle (what "the body's motion" is measured from)
    OVERLAY_ARM_ROOT  clavicle_r (one arm) or spine_01 (the whole upper body)
    OVERLAY_OUT       where the AnimBlueprint goes
Writes Saved/example_build_overlay.txt: commandlets show only unreal.log_warning in captured output, so every script
here writes its own report file and the runner prints it.
"""
import os
import unreal

lib = unreal.OverlayKitEditorLibrary
eal = unreal.EditorAssetLibrary
TUT = "/Engine/Tutorial/SubEditors/TutorialAssets/Character/"
skeleton_path = os.environ.get("OVERLAY_SKELETON", TUT + "TutorialTPP_Skeleton")
carry_path = os.environ.get("OVERLAY_CARRY", TUT + "Tutorial_Walk_Fwd")
rest_path = os.environ.get("OVERLAY_REST", TUT + "Tutorial_Idle")
arm_root = os.environ.get("OVERLAY_ARM_ROOT", "clavicle_r")
out_path = os.environ.get("OVERLAY_OUT", "/Game/OverlayKitExample/ABP_ExampleOverlay")
report = []


def load(path):
    """A commandlet starts before the asset registry has scanned everything: EditorAssetLibrary.load_asset then says
    "could not be found in the Asset Registry" for an asset that is on disk. Scan its folder first."""
    folder = path.rsplit("/", 1)[0]
    unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous([folder], True)
    return eal.load_asset(path)


skeleton = load(skeleton_path)
carry = load(carry_path)
rest = load(rest_path)
report.append("skeleton %s, carry %s, rest %s" % (bool(skeleton), bool(carry), bool(rest)))

if skeleton and carry and rest:
    fingers = [b + "_r" for b in ("index_01", "middle_01", "ring_01", "pinky_01", "thumb_01")]
    lines = lib.build_overlay_anim_blueprint(out_path, skeleton, carry, rest, arm_root, False, fingers,
                                             "UpperBody", "spine_01")
    report += [str(l) for l in lines]
    abp = eal.load_asset(out_path)
    if abp:
        eal.save_loaded_asset(abp)
        report.append("saved %s" % out_path)
        # The generated class's members: what the graph reads (CarryOff, ArmShare, GripAlpha...).
        cls = unreal.load_object(None, out_path + "." + out_path.split("/")[-1] + "_C")
        if cls:
            report += [str(l) for l in lib.describe_class_properties(cls, True) if "Overlay" in str(l)]

    # A speed blend space from two clips, rebuilt in place on every run.
    space = lib.build_speed_blend_space("/Game/OverlayKitExample/BS_ExampleSpeed", skeleton, [rest, carry], [0.0, 150.0])
    if space:
        eal.save_loaded_asset(space)
        report.append("blend space %s with %d samples" % (space.get_name(), len(space.get_editor_property("sample_data"))))

    # Reading what Python cannot: one property of the blend space as the editor's text.
    report.append("blend parameters: " + lib.export_property_text(space, "BlendParameters")[:160])

path = os.path.join(unreal.Paths.project_saved_dir(), "example_build_overlay.txt")
open(path, "w", encoding="utf-8").write("\n".join(report) + "\n")
unreal.log_warning("example_build_overlay: %d lines, first: %s" % (len(report), report[0] if report else "-"))
